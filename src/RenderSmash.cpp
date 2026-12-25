/**
 * @file RenderSmash.cpp
 * @brief What is left of the small things by the road when a car has run them over (docs/DESIGN.md "Loose things"): planks
 *        and melons, a puddle, a sheet round the bonnet, a swarm of bees with a grudge.
 * @author Rene Weller
 */
#include "Gpu.h"
#include "Render.h"

#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace grave
{

namespace
{

// The particles' textures (Render.cpp's list).
constexpr int TexSoft = 0, TexSmoke = 1, TexChip = 8;

constexpr float StuckTime = 3.2f;   ///< how long a sheet stays on a car
constexpr float SwarmTime = 7.5f;   ///< how long the bees are cross

/** @return whether a model is round: it rolls on when it has come down */
float ballOf( const std::string &model )
{
    return model.rfind( "ball_", 0 ) == 0 ? 0.32f : 0.0f;
}

}   // namespace

void Renderer::smashEvent( const Event &e, const World &w )
{
    const ModelDef *md = g_data.model( e.m_text );
    if ( !md ) return;
    const SmashDef &s = md->m_smash;
    Vector2         v = { 0, 0 };
    if ( e.m_other >= 0 && e.m_other < (int)w.m_loose.size() ) v = w.m_loose[(size_t)e.m_other].m_vel;
    float sp = len( v );
    if ( sp > 32.0f ) v = mul( v, 32.0f / sp ), sp = 32.0f;
    const Vector2 way = sp > 0.5f ? norm( v ) : Vector2{ 0, 1 }, across = perp( way );
    // Its pieces: up and along with the car, each a little to its side.
    for ( const auto &[name, count] : s.m_shed )
    {
        int n = m_quality == 0 ? ( count + 1 ) / 2 : count;
        for ( int k = 0; k < n; ++k )
        {
            Debris d;
            d.m_model = name;
            d.m_ball = ballOf( name );
            float x = n > 1 ? 2.0f * k / ( n - 1 ) - 1.0f : 0.0f, y = m_rng.range( 0.5f, 1.7f );
            d.m_pos = { e.m_pos.x + across.x * x * 0.9f, y, e.m_pos.y + across.y * x * 0.9f };
            float push = m_rng.range( 0.25f, 0.95f ), up = m_rng.range( 2.5f, 6.5f ), side = x * m_rng.range( 1.5f, 5.0f ) + m_rng.range( -0.8f, 0.8f );
            d.m_vel = { v.x * push + across.x * side, up, v.y * push + across.y * side };
            d.m_rot = d.m_ball > 0 ? headingOf( { d.m_vel.x, d.m_vel.z } ) + Pi : m_rng.range( 0.0f, 2 * Pi );
            d.m_spin = d.m_ball > 0 ? 0.0f : m_rng.range( -6.0f, 6.0f );
            d.m_tumble = true;
            d.m_air = ( up + std::sqrt( up * up + 36.0f * y ) ) / 18.0f;   // gravity 18, as in ageDebris
            d.m_flips = std::floor( m_rng.range( 1.0f, 2.99f ) ) * ( m_rng.chance( 0.5f ) ? 1.0f : -1.0f );
            d.m_paint = { 182, 182, 182, 255 };
            trimDebris();
            m_debris.push_back( d );
        }
    }
    for ( const SmashDef::Dust &u : s.m_dust )
    {
        Color a = u.m_color, b = { a.r, a.g, a.b, 0 };
        int   n = m_quality == 0 ? ( u.m_n + 1 ) / 2 : u.m_n;
        Vector3 at = { e.m_pos.x + v.x * 0.03f, 0.9f, e.m_pos.y + v.y * 0.03f };
        size_t  from = m_parts.size();
        if ( u.m_how == "chip" )
            puff( at, n, 5.0f + sp * 0.14f, 0.17f, { a.r, a.g, a.b, 240 }, b, 1.0f, TexChip, false );
        else
            puff( at, n, 3.0f + sp * 0.06f, u.m_how == "soft" ? 0.6f : 1.1f, { a.r, a.g, a.b, (unsigned char)( u.m_how == "soft" ? 220 : 150 ) }, b, 1.3f, u.m_how == "soft" ? TexSoft : TexSmoke, false );
        for ( size_t k = std::min( from, m_parts.size() ); k < m_parts.size(); ++k ) m_parts[k].m_vel.x += v.x * 0.35f, m_parts[k].m_vel.z += v.y * 0.35f;
    }
    // The puddle: lobes of it along the way it went.
    if ( s.m_spill.a > 0 && !m_marks.empty() )
        for ( int k = 0; k < 9; ++k )
        {
            Vector2 p = add( e.m_pos, add( mul( way, k * 0.42f ), mul( across, m_rng.range( -0.7f, 0.7f ) ) ) );
            for ( int coat = 0; coat < 2; ++coat )
            {
                m_marks[m_markNext] = Mark{ p, p, m_rng.range( 0.5f, 1.15f ) * ( 1.0f - k * 0.05f ), 0.85f, s.m_spill };
                m_markNext = ( m_markNext + 1 ) % m_marks.size();
            }
        }
    if ( !s.m_stick.empty() && e.m_car >= 0 && sp > 4.0f )
    {
        m_stuck.erase( std::remove_if( m_stuck.begin(), m_stuck.end(), [&]( const Stuck &q ) { return q.m_car == e.m_car; } ), m_stuck.end() );
        m_stuck.push_back( { s.m_stick, e.m_car, 0.0f, m_rng.range( -0.25f, 0.25f ) } );
    }
    if ( s.m_bees && e.m_car >= 0 ) m_swarms.push_back( { e.m_car, 0.0f, e.m_pos, e.m_pos } );
}

void Renderer::smashLife( const World &w, float dt )
{
    for ( Stuck &q : m_stuck )
    {
        q.m_t += dt;
        const bool there = q.m_car < (int)w.m_cars.size() && !w.m_cars[(size_t)q.m_car].m_gone;
        if ( q.m_t < StuckTime || !there ) continue;
        // The wind takes it: over the roof and away.
        q.m_car = there ? q.m_car : -1;
        if ( q.m_car >= 0 )
        {
            const Car &c = w.m_cars[(size_t)q.m_car];
            Debris     d;
            d.m_model = q.m_model;
            d.m_pos = { c.m_pos.x, c.m_y + 1.7f, c.m_pos.y };
            d.m_vel = { c.m_vel.x * 0.45f + m_rng.range( -2.0f, 2.0f ), 6.5f, c.m_vel.y * 0.45f + m_rng.range( -2.0f, 2.0f ) };
            d.m_rot = c.m_head;
            d.m_spin = m_rng.range( -4.0f, 4.0f );
            d.m_tumble = true;
            d.m_air = ( 6.5f + std::sqrt( 42.0f + 36.0f * d.m_pos.y ) ) / 18.0f;
            d.m_flips = -1.0f;
            d.m_paint = { 182, 182, 182, 255 };
            trimDebris();
            m_debris.push_back( d );
        }
        q.m_car = -1;
    }
    m_stuck.erase( std::remove_if( m_stuck.begin(), m_stuck.end(), []( const Stuck &q ) { return q.m_car < 0; } ), m_stuck.end() );
    for ( Swarm &b : m_swarms )
    {
        b.m_t += dt;
        // As fast as a car for a while, then home; a wreck they leave in peace.
        const bool cross = b.m_t < SwarmTime && b.m_car < (int)w.m_cars.size() && !w.m_cars[(size_t)b.m_car].m_wrecked;
        if ( !cross && b.m_t < SwarmTime ) b.m_t = SwarmTime;
        Vector2 to = sub( cross ? w.m_cars[(size_t)b.m_car].m_pos : b.m_home, b.m_pos );
        float   d = len( to ), go = std::min( d, ( cross ? 30.0f : 12.0f ) * dt );
        if ( d > 0.01f ) b.m_pos = add( b.m_pos, mul( to, go / d ) );
    }
    m_swarms.erase( std::remove_if( m_swarms.begin(), m_swarms.end(), []( const Swarm &b ) { return b.m_t > SwarmTime + 4.0f; } ), m_swarms.end() );
}

void Renderer::drawSmash( const World &w, const Material &mat )
{
    for ( const Stuck &q : m_stuck )
    {
        if ( q.m_car < 0 || q.m_car >= (int)w.m_cars.size() ) continue;
        const Car &c = w.m_cars[(size_t)q.m_car];
        // Draped over bonnet and windscreen, its hem flapping; at the end it tears itself loose.
        float flap = std::sin( m_time * 23.0f ) * 4.0f + std::sin( m_time * 37.0f + 1.0f ) * 3.0f + 26.0f * clampf( q.m_t - StuckTime + 0.35f, 0.0f, 1.0f );
        Vector2 at = add( add( c.m_pos, mul( c.fwd(), c.m_len * 0.14f ) ), mul( c.right(), q.m_side ) );
        Matrix  xf = MatrixMultiply( MatrixMultiply( MatrixRotateX( flap * Deg ), MatrixRotateZ( std::sin( m_time * 17.0f ) * 3.0f * Deg ) ), MatrixRotateY( -c.m_head ) );
        drawModel( q.m_model, MatrixMultiply( xf, MatrixTranslate( at.x, c.m_y + 1.18f, at.y ) ), mat );
    }
    const int many = m_quality == 0 ? 14 : 26;
    for ( const Swarm &b : m_swarms )
    {
        if ( dist2( b.m_pos, m_view.m_focus ) > 80.0f * 80.0f ) continue;
        const float out = std::min( 1.0f, b.m_t * 1.5f );   // they come out of the hive
        for ( int k = 0; k < many; ++k )
        {
            float p = k * 2.399f, f = 3.1f + 0.23f * ( k * 7 % 11 ), t = b.m_t;
            float r = out * ( 0.9f + 1.5f * ( ( k * 13 ) % 17 ) / 17.0f );
            Vector3 at = { b.m_pos.x + r * std::cos( f * t + p ) + 0.35f * std::sin( 9.0f * t + p ), 1.5f + 0.7f * std::sin( f * 1.3f * t + 2.0f * p ) * out,
                           b.m_pos.y + r * std::sin( f * 0.83f * t + p * 1.7f ) + 0.35f * std::cos( 8.0f * t + 3.0f * p ) };
            float head = headingOf( { -r * f * std::sin( f * t + p ), r * f * 0.83f * std::cos( f * 0.83f * t + p * 1.7f ) } );
            drawModel( "bee", MatrixMultiply( MatrixRotateY( -head ), MatrixTranslate( at.x, at.y, at.z ) ), mat );
        }
    }
}

}   // namespace grave
