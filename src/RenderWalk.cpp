/**
 * @file RenderWalk.cpp
 * @brief The funeral on foot (docs/DESIGN.md "Moving props"): an undertaker, four bearers with the coffin, the widow, the
 *        mourners, along the cemetery's wall and back. When a car comes close they drop everything and run for it; when it
 *        is quiet they come back, shut the lid and walk on.
 * @author Rene Weller
 */
#include "Gpu.h"
#include "People.h"
#include "Render.h"

#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace grave
{

namespace
{

constexpr float Pace = 0.95f;       ///< metres a second, as one walks behind a coffin
constexpr float CoffinBack = 3.2f;  ///< how far behind the first one the coffin's middle is
constexpr float CoffinUp = 0.62f;   ///< its bottom, carried by the handles
constexpr float Tall = 1.22f;       ///< the figures' size (they are read from far above)

/** @brief One of the procession: its look, how far behind the first, how far beside the line. */
struct Role
{
    const char *m_outfit;
    float       m_back, m_side;
};
const Role Roles[] = { { "undertaker_l", 0.0f, 0.0f }, { "bearer", 2.55f, -0.74f }, { "bearer", 2.55f, 0.74f }, { "bearer", 3.9f, -0.74f },
                       { "bearer", 3.9f, 0.74f },     { "widow", 6.0f, 0.0f },     { "mourner", 7.4f, -0.5f }, { "mourner_w", 7.5f, 0.5f },
                       { "mourner_w", 8.9f, -0.5f },  { "mourner", 9.0f, 0.55f },  { "tramp", 11.6f, 0.2f } };

/** @return an angle's way to another, the short way round */
float turnTo( float from, float to ) { return std::remainder( to - from, 2 * Pi ); }

}   // namespace

void Renderer::buildFuneral()
{
    m_funeral = Funeral();
    const std::vector<Vector2> &p = m_track->m_walk;
    if ( p.size() < 8 ) return;
    m_funeral.m_way = p;
    m_funeral.m_way.push_back( p[0] );
    m_funeral.m_at.assign( 1, 0.0f );
    for ( size_t k = 1; k < m_funeral.m_way.size(); ++k )
        m_funeral.m_at.push_back( m_funeral.m_at.back() + len( sub( m_funeral.m_way[k], m_funeral.m_way[k - 1] ) ) );
    if ( people().ready() ) people().needWalk();
    m_funeral.m_u = m_funeral.m_at.back() * 0.35f;
    for ( size_t k = 0; k < std::size( Roles ); ++k )
    {
        Walker w;
        w.m_seed = std::fmod( 0.13f + k * 0.271f, 0.6f );   // (over 0.62 one stands with folded arms)
        m_funeral.m_walkers.push_back( w );
        Vector2 way;
        Vector2 at = funeralAt( Roles[k].m_back, Roles[k].m_side, way );
        m_funeral.m_walkers.back().m_pos = at;
        m_funeral.m_walkers.back().m_head = headingOf( way );
    }
    m_funeral.m_boxY = CoffinUp;
}

Vector2 Renderer::funeralAt( float back, float side, Vector2 &way ) const
{
    const Funeral &f = m_funeral;
    const float    all = f.m_at.back();
    auto           at = [&]( float u ) {
        u = std::fmod( std::fmod( u, all ) + all, all );
        size_t k = (size_t)( std::upper_bound( f.m_at.begin(), f.m_at.end(), u ) - f.m_at.begin() );
        k = std::clamp( k, (size_t)1, f.m_at.size() - 1 );
        float t = ( u - f.m_at[k - 1] ) / std::max( 0.01f, f.m_at[k] - f.m_at[k - 1] );
        return add( f.m_way[k - 1], mul( sub( f.m_way[k], f.m_way[k - 1] ), t ) );
    };
    Vector2 p = at( f.m_u - back ), d = sub( at( f.m_u - back + 0.8f ), at( f.m_u - back - 0.8f ) );
    way = len( d ) > 0.01f ? norm( d ) : Vector2{ 0, -1 };
    return add( p, mul( perp( way ), side ) );
}

void Renderer::funeralLife( const World &w, float dt )
{
    Funeral &f = m_funeral;
    if ( f.m_walkers.empty() ) return;
    Vector2 way;
    if ( f.m_t < 0 ) f.m_box = funeralAt( CoffinBack, 0.0f, way ), f.m_boxHead = headingOf( way );
    // The nearest car, and whether one comes too close too fast.
    float   best = 1e9f;
    bool    scare = false;
    Vector2 from = f.m_box;
    for ( const Car &c : w.m_cars )
    {
        if ( c.m_wrecked || c.m_gone ) continue;
        const float speed = len( c.m_vel );
        for ( size_t k = 0; k < f.m_walkers.size(); k += 5 )
        {
            float d = len( sub( c.m_pos, f.m_walkers[k].m_pos ) );
            if ( d < best && speed > 5.0f ) best = d, from = c.m_pos;
            scare = scare || ( d < 17.0f && speed > 11.0f );
        }
    }
    f.m_quiet = best < 26.0f ? 0.0f : f.m_quiet + dt;
    if ( scare && f.m_t < 0 )
    {
        f.m_t = 0.0f;
        f.m_boxVy = 0.8f;
        m_cues.push_back( { 4, f.m_box } );
        for ( Walker &k : f.m_walkers )
        {
            // Away from the road, each its own way; the old hands start at once, the mourners look first.
            Vector2 away = norm( sub( k.m_pos, m_track->pointAt( m_track->locate( k.m_pos, -1 ).m_s, 0.0f ) ) );
            float   a = headingOf( away ) + m_rng.range( -0.95f, 0.95f );
            k.m_state = 1;
            k.m_wait = m_rng.range( 0.0f, 0.35f );
            k.m_run = m_rng.range( 1.2f, 2.3f );
            k.m_goal = a;
        }
    }
    if ( f.m_t >= 0 ) f.m_t += dt;
    const bool quiet = f.m_t > 3.0f && f.m_quiet > 2.5f;
    bool       all = true;
    int        hands = 0;
    for ( size_t i = 0; i < f.m_walkers.size(); ++i )
    {
        Walker &k = f.m_walkers[i];
        Vector2 line, to = funeralAt( Roles[i].m_back, Roles[i].m_side, line );
        k.m_clock += dt * ( k.m_state == 1 && k.m_wait <= 0 ? 2.6f : k.m_state == 3 ? 1.5f : 0.8f );
        switch ( k.m_state )
        {
        case 0:   // in the line
            if ( f.m_t < 0 )
            {
                k.m_pos = to;
                k.m_head = headingOf( line );
            }
            break;
        case 1:   // running
            if ( ( k.m_wait -= dt ) > 0 ) break;
            k.m_head += turnTo( k.m_head, k.m_goal ) * std::min( 1.0f, dt * 9.0f );
            k.m_pos = add( k.m_pos, mul( headingDir( k.m_head ), dt * 4.3f * std::min( 1.0f, k.m_run * 2.0f ) ) );
            if ( ( k.m_run -= dt ) <= 0 ) k.m_state = 2;
            break;
        case 2:   // out of breath, eyes on the road
            k.m_head += turnTo( k.m_head, headingOf( sub( from, k.m_pos ) ) ) * std::min( 1.0f, dt * 4.0f );
            if ( quiet ) k.m_state = 3;
            break;
        default:   // back to its place
        {
            Vector2 d = sub( to, k.m_pos );
            float   far = len( d );
            if ( far < 0.12f )
            {
                k.m_pos = to;
                k.m_head += turnTo( k.m_head, headingOf( line ) ) * std::min( 1.0f, dt * 6.0f );
                if ( std::fabs( turnTo( k.m_head, headingOf( line ) ) ) < 0.05f ) k.m_state = 0;
                break;
            }
            k.m_head += turnTo( k.m_head, headingOf( d ) ) * std::min( 1.0f, dt * 6.0f );
            k.m_pos = add( k.m_pos, mul( d, std::min( 1.0f, dt * 2.0f / far ) ) );
        }
        }
        all = all && k.m_state == 0;
        hands += i >= 1 && i <= 4 && k.m_state == 0;
    }
    if ( f.m_t < 0 )
    {
        f.m_u += Pace * dt;
        return;
    }
    // The coffin: down with a bump, the lid off, and somebody looks who is making that noise.
    if ( hands < 4 || f.m_t < 1.0f )
    {
        f.m_boxVy -= 9.81f * dt;
        f.m_boxY += f.m_boxVy * dt;
        if ( f.m_boxY <= 0 )
        {
            if ( f.m_boxVy < -2.0f ) puffAt( { f.m_box.x, 0.2f, f.m_box.y } );
            f.m_boxY = 0;
            f.m_boxVy = f.m_boxVy < -1.0f ? -f.m_boxVy * 0.25f : 0.0f;
        }
    }
    const float sit = f.m_t > 1.1f && hands == 0 ? 1.0f : 0.0f, open = f.m_t > 0.35f && hands < 2 ? 1.0f : 0.0f;
    f.m_sit += clampf( sit - f.m_sit, -2.2f * dt, 1.6f * dt );
    if ( open > f.m_lid || f.m_sit < 0.05f ) f.m_lid += clampf( open - f.m_lid, -1.6f * dt, 2.6f * dt );
    if ( hands == 4 && f.m_t > 1.0f && f.m_lid < 0.02f ) f.m_boxY += clampf( CoffinUp - f.m_boxY, 0.0f, 0.7f * dt );
    if ( all && f.m_lid < 0.02f && f.m_boxY > CoffinUp - 0.01f && f.m_t > 1.0f )
    {
        f.m_t = -1.0f;
        f.m_boxVy = 0.0f;
        f.m_boxY = CoffinUp;
    }
}

int Renderer::drawFuneral( bool shadow, const Material &mat )
{
    const Funeral &f = m_funeral;
    const float    near = m_view.m_height * 1.3f + 30.0f;
    if ( f.m_walkers.empty() || dist2( f.m_box, m_view.m_focus ) > near * near ) return 0;
    const float   tilt = f.m_t >= 0 && f.m_boxY < 0.3f ? 0.06f : 0.0f;
    const Matrix  box = MatrixMultiply( MatrixMultiply( MatrixMultiply( MatrixScale( Tall, Tall, Tall ), MatrixRotateZ( tilt ) ), MatrixRotateY( -f.m_boxHead ) ),
                                        MatrixTranslate( f.m_box.x, f.m_boxY, f.m_box.y ) );
    drawModel( "walk_coffin", box, mat );
    // The lid slides off to one side and leans there.
    const float l = f.m_lid, hop = std::sin( l * Pi ) * 0.5f;
    drawModel( "walk_lid", MatrixMultiply( MatrixMultiply( MatrixRotateZ( -l * 0.55f ), MatrixTranslate( 0.95f * l, 0.37f * ( 1.0f - l ) + 0.16f * l + hop, 0.15f * l ) ), box ), mat );
    if ( l > 0.02f )
    {
        // He lies with his head to the front (-z), sits up about the hip and looks left and right.
        float up = f.m_sit * f.m_sit * ( 3.0f - 2.0f * f.m_sit ), look = f.m_sit > 0.9f ? std::sin( m_time * 1.7f ) * 0.5f : 0.0f;
        drawModel( "walk_legs", MatrixMultiply( MatrixTranslate( 0, 0.16f, 0.1f ), box ), mat );
        drawModel( "walk_dead", MatrixMultiply( MatrixMultiply( MatrixMultiply( MatrixRotateY( look ), MatrixRotateX( -( 1.0f - up ) * 1.5f ) ), MatrixTranslate( 0, 0.18f, 0.1f ) ), box ), mat );
    }
    int drawn = 0;
    for ( size_t i = 0; i < f.m_walkers.size(); ++i )
    {
        const Walker &k = f.m_walkers[i];
        const bool    runs = k.m_state == 1 && k.m_wait <= 0, walks = k.m_state == 3 || ( k.m_state == 0 && f.m_t < 0 );
        PersonAct     act = runs ? PersonAct::RUN : walks ? PersonAct::WALK : k.m_state == 2 && i % 3 == 1 ? PersonAct::FOLD : PersonAct::IDLE;
        Matrix        xf = MatrixMultiply( MatrixMultiply( MatrixScale( Tall, Tall, Tall ), MatrixRotateY( -k.m_head ) ), MatrixTranslate( k.m_pos.x, 0, k.m_pos.y ) );
        float         clock = std::floor( ( walks || runs ? k.m_clock : m_time ) * 30.0f + k.m_seed ) / 30.0f;
        drawn += figure( 2200 + (int)i, Roles[i].m_outfit, act, clock, k.m_seed, xf, shadow ) ? 1 : 0;
    }
    return drawn;
}

void Renderer::funeralLights()
{
    const Funeral &f = m_funeral;
    if ( f.m_walkers.empty() || dist2( f.m_box, m_view.m_focus ) > 90.0f * 90.0f ) return;
    // The torches: the undertaker's before the coffin, the mourners' behind it.
    const float flick = 1.0f + 0.08f * std::sin( m_time * 13.0f ) + 0.05f * std::sin( m_time * 29.0f );
    Vector2     a = f.m_walkers[0].m_pos, b = mul( add( f.m_walkers[6].m_pos, f.m_walkers[9].m_pos ), 0.5f );
    addLight( { a.x, 2.6f, a.y }, { 255, 176, 92, 255 }, 9.0f, 1.0f * flick );
    addLight( { b.x, 2.8f, b.y }, { 255, 176, 92, 255 }, 11.0f, 1.2f * flick );
}

void Renderer::puffAt( Vector3 p ) { puff( p, m_quality == 0 ? 5 : 9, 2.4f, 0.8f, { 150, 140, 122, 130 }, { 150, 140, 122, 0 }, 1.0f, 1, false ); }

}   // namespace grave
