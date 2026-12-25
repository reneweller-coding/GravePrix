/**
 * @file RenderPlaces.cpp
 * @brief The pictures of what only one place has (Places.cpp): the airport's planes and engines with their jets, the
 *        underground's power cut and its trains' headlights, the lake's cracks, holes and floes.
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
constexpr int TexSoft = 0, TexSmoke = 1, TexSpark = 2, TexFlame = 6, TexDrop = 7, TexChip = 8;

Matrix at( Vector2 p, float head, float y = 0.0f, float scale = 1.0f )
{
    return MatrixMultiply( MatrixMultiply( MatrixScale( scale, scale, scale ), MatrixRotateY( -head ) ), MatrixTranslate( p.x, y, p.y ) );
}

/** @return an engine stand's middle beside the road, and the way it blows */
Vector2 standOf( const MoverSpot &m, Vector2 &way )
{
    way = mul( m.m_right, -m.m_side );
    return add( m.m_pos, mul( m.m_right, m.m_side * ( m.m_half + m.m_off ) ) );
}

}   // namespace

void Renderer::placeLights( const World &w )
{
    m_lightsOut = w.lightsOut();
    m_iceAt.clear();
    const Track &t = *w.m_track;
    // The thin places nearest to the view.
    std::vector<std::pair<float, int>> near;
    for ( size_t k = 0; k < t.m_ice.size(); ++k )
        if ( float d = dist2( t.m_ice[k].m_pos, m_view.m_focus ); d < 110.0f * 110.0f ) near.push_back( { d, (int)k } );
    std::sort( near.begin(), near.end() );
    for ( auto &[d, k] : near )
    {
        if ( m_iceAt.size() >= 8 ) break;
        const IceSpot &p = t.m_ice[(size_t)k];
        Ice            q = (size_t)k < w.m_ice.size() ? w.m_ice[(size_t)k] : Ice();
        m_iceAt.push_back( { p.m_pos.x, p.m_pos.y, p.m_r, q.m_open ? 2.0f + q.m_t : std::min( 0.999f, q.m_load ) } );
    }
    if ( !m_dark ) return;
    funeralLights();
    for ( const MoverSpot &m : t.m_movers )
    {
        if ( dist2( m.m_pos, m_view.m_focus ) > 120.0f * 120.0f ) continue;
        float amount;
        if ( m.m_kind == "train" && m_venue && m_venue->m_indoor )
        {
            // The train lights the tunnel before it.
            int   st = w.moverState( m, amount );
            float front = st == 2 ? w.trainFront( m ) : -( m.m_half + 18.0f );
            if ( st == 0 || ( st == 2 && amount > 0.9f ) || m_spotPos.size() >= 8 ) continue;
            Vector2 p = add( m.m_pos, mul( m.m_right, front + 0.5f ) );
            Vector3 dir = Vector3Normalize( { m.m_right.x, -0.12f, m.m_right.y } );
            m_spotPos.push_back( { p.x, 1.5f, p.y, 62.0f } );
            m_spotDir.push_back( { dir.x, dir.y, dir.z, std::cos( 24.0f * Deg ) } );
            m_spotCol.push_back( { 1.0f, 0.95f, 0.85f, st == 1 ? 1.6f : 4.2f } );
            m_spotCar.push_back( -1 );
        }
        else if ( m.m_kind == "plane" )
        {
            World::PlaneAt q = w.planeAt( m );
            Vector2        nose = add( q.m_pos, mul( q.m_dir, 15.0f ) );
            addLight( { nose.x, 1.6f, nose.y }, { 255, 246, 226, 255 }, 20.0f, 1.8f );
            addLight( { q.m_pos.x, 5.8f, q.m_pos.y }, { 255, 50, 40, 255 }, 26.0f, std::fmod( w.m_time, 1.2f ) < 0.25f ? 2.4f : 0.0f );
        }
        else if ( m.m_kind == "blast" )
        {
            int st = w.blastState( m, amount );
            if ( st == 0 ) continue;
            Vector2 way, p = standOf( m, way );
            p = add( p, mul( way, 3.4f ) );
            addLight( { p.x, 2.4f, p.y }, { 255, 140, 60, 255 }, 18.0f, 2.6f * amount * ( 0.9f + 0.1f * std::sin( m_time * 41.0f ) ) );
        }
    }
}

void Renderer::drawPlane( const World &w, const MoverSpot &m, const Material &mat )
{
    if ( m.m_kind == "blast" )
    {
        Vector2 way, p = standOf( m, way );
        float   amount;
        int     st = w.blastState( m, amount );
        float   shake = st ? 0.02f * amount * std::sin( m_time * 90.0f ) : 0.0f;
        drawModel( "jet_test", at( p, headingOf( way ), shake ), mat );
        return;
    }
    World::PlaneAt q = w.planeAt( m );
    if ( dist2( q.m_pos, m_view.m_focus ) < 130.0f * 130.0f ) drawModel( "plane_taxi", at( q.m_pos, headingOf( q.m_dir ) ), mat );
    // Where it crosses: a sign on either side of the road.
    for ( int side = -1; side <= 1; side += 2 )
    {
        Vector2 p = add( add( m.m_pos, mul( m.m_right, side * ( m.m_half + 1.4f ) ) ), mul( m.m_dir, -side * 16.0f ) );
        drawModel( "taxi_sign", at( p, headingOf( mul( m.m_dir, (float)-side ) ) ), mat );
    }
}

void Renderer::drawFloes( const World &w, const Material &mat )
{
    for ( size_t k = 0; k < w.m_ice.size(); ++k )
    {
        if ( !w.m_ice[k].m_open ) continue;
        const IceSpot &p = w.m_track->m_ice[k];
        if ( dist2( p.m_pos, m_view.m_focus ) > 90.0f * 90.0f ) continue;
        float t = w.m_ice[k].m_t;
        for ( int i = 0; i < 3 + (int)( k % 3 ); ++i )
        {
            // Broken off in the middle, they drift to the edge, one further than the other, and rock there.
            float dice = std::fmod( ( i * 7.31f + (float)k * 3.77f ) * 0.618f, 1.0f );
            float a = i * 1.35f + dice * 0.9f + (float)k * 0.9f + 0.10f * std::sin( t * 0.4f + i );
            float out = p.m_r * ( 0.15f + ( 0.25f + 0.32f * dice ) * std::min( 1.0f, t / 3.0f ) );
            float rock = 0.10f * std::sin( t * 1.7f + i * 2.1f ) + ( t < 1.2f ? 0.7f * ( 1.2f - t ) * std::sin( t * 9.0f + i ) : 0.0f );
            float size = 0.34f + 0.62f * std::fmod( dice * 5.3f, 1.0f );
            Matrix xf = MatrixMultiply( MatrixMultiply( MatrixScale( size, size, size ), MatrixRotateX( rock ) ),
                                        at( { p.m_pos.x + std::cos( a ) * out, p.m_pos.y + std::sin( a ) * out }, a * 2.0f, 0.02f + 0.03f * std::sin( t * 1.3f + i ) ) );
            drawModel( "ice_chunk", xf, mat );
        }
    }
}

void Renderer::iceEvent( const Event &e, const World &w )
{
    Vector3 p = { e.m_pos.x, 0.2f, e.m_pos.y };
    Color   ice = { 220, 238, 248, 240 }, clear = { 220, 238, 248, 0 };
    if ( e.m_kind == 0 )
    {
        puff( p, 8, 3.0f, 0.16f, ice, clear, 0.5f, TexChip, false );
        return;
    }
    if ( e.m_kind == 1 )
    {
        puff( p, 26, 6.5f, 0.32f, ice, clear, 1.0f, TexChip, false );
        puff( p, 12, 4.0f, 1.0f, { 190, 220, 235, 150 }, { 190, 220, 235, 0 }, 1.0f, TexSoft, false );
        m_waves.push_back( { p, e.m_power * 1.4f, 0.0f, 0.5f } );
        return;
    }
    // A car goes in: a fountain and drops that fall back.
    (void)w;
    for ( int k = 0; k < 46; ++k )
    {
        Particle q;
        float    a = m_rng.range( 0.0f, 2 * PI ), s = m_rng.range( 1.0f, 5.5f );
        q.m_pos = { p.x + std::cos( a ) * 0.8f, 0.2f, p.z + std::sin( a ) * 0.8f };
        q.m_vel = { std::cos( a ) * s, m_rng.range( 4.0f, 11.0f ), std::sin( a ) * s };
        q.m_rise = -14.0f;
        q.m_size0 = m_rng.range( 0.25f, 0.6f );
        q.m_size1 = q.m_size0 * 1.6f;
        q.m_c0 = { 205, 228, 240, 220 };
        q.m_c1 = { 205, 228, 240, 0 };
        q.m_life = m_rng.range( 0.7f, 1.4f );
        q.m_tex = TexSoft;
        q.m_add = false;
        spawn( q );
    }
    puff( p, 10, 3.0f, 1.8f, { 225, 236, 244, 130 }, { 225, 236, 244, 0 }, 1.6f, TexSmoke, false );
}

void Renderer::drawBreaks( const World &w, const Material &mat, bool shadow )
{
    const Track &t = *w.m_track;
    float        reach = m_view.m_height * 1.35f + 34.0f;
    for ( size_t k = 0; k < w.m_breaks.size(); ++k )
    {
        const BreakSpot &p = t.m_breaks[k];
        if ( dist2( p.m_pos, m_view.m_focus ) > reach * reach ) continue;
        bool gone = w.m_breaks[k].m_gone;
        if ( gone && ( p.m_roof || shadow ) ) continue;
        Matrix xf = at( p.m_pos, headingOf( p.m_dir ) );
        if ( !p.m_roof ) xf = MatrixMultiply( MatrixScale( p.m_w / 2.6f, 1.0f, 1.0f ), xf );
        drawModel( gone ? p.m_rest : p.m_model, xf, mat );
    }
}

void Renderer::trimDebris()
{
    size_t most = m_quality >= 2 ? 150 : m_quality == 1 ? 110 : 60;
    if ( m_debris.size() > most ) m_debris.erase( m_debris.begin() );
}

void Renderer::breakEvent( const Event &e, const World &w )
{
    if ( e.m_other < 0 || e.m_other >= (int)w.m_breaks.size() ) return;
    const BreakSpot &p = w.m_track->m_breaks[(size_t)e.m_other];
    Vector2          v = w.m_breaks[(size_t)e.m_other].m_vel;
    /** @brief What flies off a panel of each material, and the colour of its dust. */
    struct Bits
    {
        const char *m_a, *m_b;
        int         m_n;
        Color       m_dust;
    };
    static const Bits bits[] = { { "chk_plank", "chk_plank_b", 6, { 176, 150, 116, 120 } },   { "chk_brick", "chk_brick_b", 7, { 178, 150, 132, 200 } },
                                 { "chk_cloth", "chk_cloth", 2, { 200, 190, 170, 60 } },      { "chk_sheet", "chk_sheet", 3, { 150, 140, 130, 90 } },
                                 { "chk_glass", "chk_glass", 5, { 210, 230, 226, 60 } },      { "chk_ice", "chk_ice", 6, { 225, 238, 248, 180 } },
                                 { "chk_leaf", "chk_leaf", 5, { 90, 110, 70, 90 } } };
    Bits b = bits[(int)p.m_mat];
    if ( p.m_model.find( "stone" ) != std::string::npos || p.m_model.find( "tile" ) != std::string::npos ) b.m_a = "chk_stone";
    if ( p.m_model.find( "dark" ) != std::string::npos || p.m_model.find( "mourn" ) != std::string::npos ) b.m_a = b.m_b = "chk_cloth_dark";
    const bool crypt = p.m_model.find( "crypt" ) != std::string::npos;
    if ( crypt )
    {
        b.m_a = p.m_mat == BreakSpot::WOOD ? "chk_crypt_door" : "chk_crypt_stone";
        b.m_b = p.m_mat == BreakSpot::WOOD ? "chk_crypt_door" : p.m_roof ? "chk_roof_grey" : "chk_crypt_slab";
        b.m_dust = { 176, 172, 160, (unsigned char)( p.m_roof ? 90 : 150 ) };
    }
    float reach = 0.5f, high = 1.4f;
    if ( p.m_roof )
    {
        // The whole roof: beams and slabs, thrown up and forwards.
        bool light = p.m_mat == BreakSpot::CLOTH;
        bool grey = p.m_mat == BreakSpot::METAL || p.m_mat == BreakSpot::BRICK;
        if ( !light && !crypt ) b.m_a = "chk_beam";
        if ( !light && !crypt && p.m_mat != BreakSpot::GLASS ) b.m_b = grey ? "chk_roof_grey" : "chk_roof";
        b.m_n = light ? 12 : 16;
        reach = 4.0f;
        high = 3.2f;
    }
    if ( m_quality == 0 ) b.m_n = ( b.m_n + 1 ) / 2;
    float   sp = len( v );
    Vector2 across = perp( p.m_dir );
    for ( int k = 0; k < b.m_n; ++k )
    {
        Debris d;
        d.m_model = k % 2 ? b.m_b : b.m_a;
        if ( crypt && p.m_roof && k % 4 == 0 ) d.m_model = k % 8 ? "chk_bone" : "chk_crypt_dome";
        float x = m_rng.range( -1.0f, 1.0f ) * ( p.m_roof ? 4.8f : p.m_w * 0.45f ), z = m_rng.range( -reach, reach ) * ( p.m_roof ? 0.9f : 0.3f );
        d.m_pos = { p.m_pos.x + across.x * x + p.m_dir.x * z, m_rng.range( 0.5f, 1.0f ) * high, p.m_pos.y + across.y * x + p.m_dir.y * z };
        float push = m_rng.range( 0.15f, 0.75f ), up = m_rng.range( 2.0f, 5.5f ) * ( p.m_roof ? 1.25f : 1.0f );
        d.m_vel = { v.x * push + across.x * x * 1.6f + m_rng.range( -2.0f, 2.0f ), up, v.y * push + across.y * x * 1.6f + m_rng.range( -2.0f, 2.0f ) };
        d.m_rot = m_rng.range( 0.0f, 2 * PI );
        d.m_spin = m_rng.range( -7.0f, 7.0f );
        d.m_tumble = true;
        // In the air until it falls on the ground (gravity 18, as in ageDebris).
        d.m_air = ( up + std::sqrt( up * up + 36.0f * d.m_pos.y ) ) / 18.0f;
        d.m_flips = (float)m_rng.range( 1, 3 ) * ( k % 2 ? 1.0f : -1.0f );
        d.m_paint = { 182, 182, 182, 255 };
        trimDebris();
        m_debris.push_back( d );
    }
    Color   clear = { b.m_dust.r, b.m_dust.g, b.m_dust.b, 0 };
    Vector3 c = { p.m_pos.x + v.x * 0.04f, 0.9f, p.m_pos.y + v.y * 0.04f };
    puff( c, p.m_roof ? ( crypt ? 11 : 22 ) : 6, p.m_roof ? 6.0f : 3.0f + sp * 0.06f, p.m_roof ? 2.0f : 1.2f, b.m_dust, clear, 1.5f, TexSmoke, false );
    Color chips = { b.m_dust.r, b.m_dust.g, b.m_dust.b, 235 };
    puff( c, p.m_roof ? 26 : 12, 5.0f + sp * 0.12f, 0.16f, chips, clear, 0.8f, TexChip, false );
    if ( p.m_mat == BreakSpot::BRICK && !p.m_roof ) m_waves.push_back( { { c.x, 0.5f, c.z }, 2.5f, 0.0f, 0.3f } );
    if ( !crypt || !p.m_roof ) return;
    // A hundred years of quiet are over: what hung under the ceiling leaves, and so does somebody's soul or two.
    Flock f;
    f.m_home = p.m_pos;
    f.m_t = 0.0f;
    f.m_size = 0.72f;
    for ( int k = m_quality == 0 ? 12 : 22; k > 0; --k )
    {
        Bird    q;
        float   a = m_rng.range( 0.0f, 2 * PI ), s = m_rng.range( 4.0f, 10.0f );
        Vector2 way = add( { std::cos( a ) * s, std::sin( a ) * s }, mul( v, 0.15f ) );
        q.m_pos = { p.m_pos.x + std::cos( a ) * m_rng.range( 0.5f, 4.0f ), m_rng.range( 1.6f, 3.2f ), p.m_pos.y + std::sin( a ) * m_rng.range( 0.5f, 3.2f ) };
        q.m_vel = { way.x, m_rng.range( 2.5f, 5.5f ), way.y };
        q.m_head = headingOf( way );
        q.m_phase = m_rng.range( 0.0f, 6.0f );
        f.m_birds.push_back( q );
    }
    m_flocks.push_back( f );
    m_cues.push_back( { 0, f.m_home } );
    m_glows.push_back( { { c.x, 2.6f, c.z }, { 130, 255, 190, 255 }, 15.0f, 0.8f, 0, 1.6f } );
    for ( int k = 0; k < 7; ++k )
    {
        Particle q;
        q.m_pos = { p.m_pos.x + m_rng.range( -4.0f, 4.0f ), m_rng.range( 0.6f, 1.6f ), p.m_pos.y + m_rng.range( -3.0f, 3.0f ) };
        q.m_vel = { m_rng.range( -0.8f, 0.8f ), m_rng.range( 1.6f, 3.4f ), m_rng.range( -0.8f, 0.8f ) };
        q.m_size0 = m_rng.range( 0.5f, 0.9f );
        q.m_size1 = q.m_size0 * 2.6f;
        q.m_c0 = { 120, 235, 180, 95 };
        q.m_c1 = { 120, 220, 255, 0 };
        q.m_life = m_rng.range( 1.6f, 2.8f );
        q.m_tex = TexSoft;
        q.m_add = true;
        spawn( q );
    }
}

void Renderer::stageEvent( const Event &e, const World &w )
{
    // A blast at its flank, sparks and splinters of paint, and its parts tumble over the road and stay.
    if ( e.m_car < 0 || e.m_car >= (int)w.m_cars.size() ) return;
    const Car &c = w.m_cars[(size_t)e.m_car];
    if ( !c.m_st ) return;
    Color p = c.m_setup.m_paint.m_c[0];
    size_t from = m_parts.size();
    blast( { e.m_pos.x, 0, e.m_pos.y }, 5.0f );
    puff( { e.m_pos.x, 1.4f, e.m_pos.y }, 26, 13.0f, 0.36f, { 255, 230, 160, 255 }, { 255, 90, 10, 0 }, 0.9f, TexSpark, true );
    puff( { e.m_pos.x, 1.2f, e.m_pos.y }, 24, 10.0f, 0.3f, p, { p.r, p.g, p.b, 0 }, 1.4f, TexChip, false );
    for ( size_t k = std::min( from, m_parts.size() ); k < m_parts.size(); ++k )
    {
        // It goes on with the car for a while.
        m_parts[k].m_vel.x += c.m_vel.x * 0.7f;
        m_parts[k].m_vel.z += c.m_vel.y * 0.7f;
    }
    m_glows.push_back( { { e.m_pos.x, 3.0f, e.m_pos.y }, { 255, 150, 60, 255 }, 32.0f, 4.0f, 0, 0.6f } );
    m_waves.push_back( { { e.m_pos.x, 0.6f, e.m_pos.y }, 6.0f, 0.0f, 0.5f } );
    for ( const StageDef::Loss &l : c.m_st->m_losses )
    {
        if ( l.m_burst ) continue;   // World::m_lost: it slides and blows up
        Vector2 out = add( mul( c.right(), l.m_at.x ), mul( c.fwd(), -l.m_at.z ) ), at2 = add( e.m_pos, out );
        Vector2 way = len( out ) > 0.3f ? norm( out ) : c.right();
        Debris  d;
        d.m_model = l.m_model;
        d.m_car = c.m_def;
        d.m_paints = c.m_setup.m_paint;
        d.m_pos = { at2.x, std::max( 0.4f, l.m_at.y ), at2.y };
        float up = m_rng.range( 6.0f, 8.0f ), push = m_rng.range( 3.0f, 6.0f );
        d.m_vel = { c.m_vel.x * 0.75f + way.x * push, up, c.m_vel.y * 0.75f + way.y * push };
        d.m_rot = c.m_head;
        d.m_spin = m_rng.range( -4.0f, 4.0f );
        d.m_tumble = true;
        d.m_air = ( up + std::sqrt( up * up + 36.0f * d.m_pos.y ) ) / 18.0f;
        d.m_flips = m_rng.chance( 0.5f ) ? 1.0f : -1.0f;
        d.m_paint = { 182, 182, 182, 255 };
        trimDebris();
        m_debris.push_back( d );
    }
}

void Renderer::bossParticles( const World &w, float dt )
{
    // Burning fuel on the road.
    float often = dt * ( m_quality == 0 ? 9.0f : 17.0f );
    for ( const Hazard &h : w.m_hazards )
    {
        if ( h.m_kind != Hazard::FIRE ) continue;
        float left = clampf( h.m_life - h.m_age, 0.0f, 1.0f ), x = m_rng.range( -1.0f, 1.0f ) * h.m_r, z = m_rng.range( -1.0f, 1.0f ) * h.m_r;
        if ( h.m_age < dt * 1.5f )
        {
            Mark mk;
            mk.m_a = mk.m_b = h.m_pos;
            mk.m_w = h.m_r * 1.5f;
            mk.m_alpha = 0.6f;
            mk.m_color = { 8, 6, 5, 255 };
            m_marks[m_markNext] = mk;
            m_markNext = ( m_markNext + 1 ) % m_marks.size();
        }
        if ( m_rng.chance( often * left ) )
            puff( { h.m_pos.x + x, 0.35f, h.m_pos.y + z }, 1, 0.8f, 1.15f, { 255, 186, 80, 255 }, { 255, 52, 8, 0 }, 0.55f, TexFlame, true );
        if ( m_rng.chance( often * 0.16f ) )
            puff( { h.m_pos.x + x, 1.3f, h.m_pos.y + z }, 1, 0.8f, 1.3f, { 38, 35, 32, 150 }, { 60, 56, 52, 0 }, 2.0f, TexSmoke, false );
        if ( m_rng.chance( dt * 4.0f ) ) m_glows.push_back( { { h.m_pos.x, 1.2f, h.m_pos.y }, { 255, 130, 40, 255 }, 9.0f, 1.5f * left, 0, 0.35f } );
    }
    // What it lost lies there with its fuse burning: flames, faster and higher as the time runs out.
    for ( const Lost &l : w.m_lost )
    {
        float hot = clampf( 1.0f - l.m_fuse / 1.8f, 0.0f, 1.0f );
        for ( int k = 0; k < ( hot > 0.5f ? 2 : 1 ); ++k )
            puff( { l.m_pos.x + m_rng.range( -1.0f, 1.0f ), l.m_y + 1.2f, l.m_pos.y + m_rng.range( -1.0f, 1.0f ) }, 1, 1.4f + 2.0f * hot, 1.0f + hot, { 255, 190, 90, 255 }, { 255, 60, 10, 0 },
                  0.45f, TexFlame, true );
        puff( { l.m_pos.x, l.m_y + 2.0f, l.m_pos.y }, 1, 1.0f, 1.5f, { 40, 37, 34, 190 }, { 66, 62, 58, 0 }, 1.8f, TexSmoke, false );
        if ( m_rng.chance( dt * 12.0f ) ) m_glows.push_back( { { l.m_pos.x, 2.0f, l.m_pos.y }, { 255, 140, 50, 255 }, 12.0f + 8.0f * hot, 1.5f + 2.0f * hot, 0, 0.12f } );
    }
    for ( const Car &c : w.m_cars )
    {
        if ( c.m_stage < 0 || c.m_wrecked || c.m_gone ) continue;
        Vector2 f = c.fwd(), r = c.right();
        auto    flame = [&]( float x, float z, float y, float size ) {
            puff( { c.m_pos.x + r.x * x - f.x * z, y, c.m_pos.y + r.y * x - f.y * z }, 1, 0.9f, size, { 255, 186, 86, 255 }, { 255, 54, 8, 0 }, 0.42f, TexFlame, true );
            Vector3 &v = m_parts.back().m_vel;   // it stays with the car, torn back by the wind
            v = { v.x + c.m_vel.x * 0.82f, v.y + 1.2f, v.z + c.m_vel.y * 0.82f };
        };
        if ( c.m_st->m_burning )
        {
            // Ashes to ashes: the whole back burns.
            for ( int k = 0; k < ( m_quality == 0 ? 2 : 4 ); ++k ) flame( m_rng.range( -0.75f, 0.75f ), m_rng.range( -0.2f, 2.6f ), m_rng.range( 1.75f, 2.1f ), m_rng.range( 0.3f, 0.62f ) );
            if ( m_rng.chance( 0.4f ) ) puff( { c.m_pos.x - f.x * 2.0f, 2.4f, c.m_pos.y - f.y * 2.0f }, 1, 1.0f, 1.6f, { 36, 33, 31, 190 }, { 60, 57, 54, 0 }, 2.0f, TexSmoke, false );
            if ( m_rng.chance( dt * 10.0f ) ) m_glows.push_back( { { c.m_pos.x, 2.2f, c.m_pos.y }, { 255, 130, 44, 255 }, 16.0f, 2.0f, 0, 0.15f } );
        }
        else if ( c.m_st->m_trail && m_rng.chance( 0.6f ) )
            flame( m_rng.range( -0.3f, 0.3f ), c.m_len * 0.5f, 0.7f, 0.7f );   // the leak at its back
        if ( c.m_st->m_regen > 0 && w.m_time - c.m_lastHitTime > 1.5f && c.m_hp < c.m_maxHp && m_rng.chance( dt * 9.0f ) )
            puff( { c.m_pos.x + m_rng.range( -1.0f, 1.0f ), 2.4f, c.m_pos.y + m_rng.range( -1.0f, 1.0f ) }, 1, 0.6f, 0.45f, { 120, 255, 150, 255 }, { 120, 255, 150, 0 }, 0.9f, TexSpark, true );   // it mends itself
    }
}

void Renderer::placeParticles( const World &w, float dt )
{
    const Track &t = *w.m_track;
    auto         jet = [&]( Vector2 from, Vector2 way, float y, float wide, float power, bool hot ) {
        if ( dist2( from, m_view.m_focus ) > 95.0f * 95.0f || power < 0.2f ) return;
        // Thin streaks of air and grit torn along, with a little haze.
        float n = dt * 90.0f * power;
        for ( int k = (int)n + ( m_rng.chance( n - std::floor( n ) ) ? 1 : 0 ); k > 0; --k )
        {
            Particle q;
            float    u = m_rng.range( 0.5f, 22.0f ), v = m_rng.range( -1.0f, 1.0f ) * ( wide + u * 0.09f );
            bool     haze = m_rng.chance( 0.35f );
            q.m_pos = { from.x + way.x * u - way.y * v, y * m_rng.range( 0.1f, 1.3f ), from.y + way.y * u + way.x * v };
            float s = m_rng.range( 16.0f, 30.0f ) * power;
            q.m_vel = { way.x * s, m_rng.range( -0.3f, 0.8f ), way.y * s };
            q.m_life = m_rng.range( 0.25f, 0.55f );
            q.m_add = false;
            q.m_drag = 1.0f;
            if ( haze )
            {
                q.m_tex = TexSmoke;
                q.m_size0 = 0.8f;
                q.m_size1 = 2.4f;
                q.m_c0 = hot && u < 6.0f ? Color{ 255, 176, 100, 130 } : Color{ 214, 214, 220, 84 };
            }
            else
            {
                q.m_tex = TexChip;
                q.m_size0 = q.m_size1 = 0.13f;
                q.m_c0 = { 196, 186, 164, 230 };
            }
            q.m_c1 = { q.m_c0.r, q.m_c0.g, q.m_c0.b, 0 };
            spawn( q );
        }
    };
    for ( const MoverSpot &m : t.m_movers )
    {
        if ( m.m_kind == "blast" )
        {
            Vector2 way, p = standOf( m, way );
            float   amount;
            w.blastState( m, amount );
            jet( add( p, mul( way, 3.0f ) ), way, 2.4f, 1.6f, amount, true );
        }
        else if ( m.m_kind == "plane" )
        {
            World::PlaneAt q = w.planeAt( m );
            Vector2        right = perp( q.m_dir );
            for ( float x : { -5.0f, 5.0f } )
                jet( add( q.m_pos, add( mul( right, x ), mul( q.m_dir, -0.4f ) ) ), mul( q.m_dir, -1.0f ), 1.5f, 0.9f, q.m_thrust * 0.7f, false );
        }
    }
    // Water drips from the tunnel's roof.
    if ( m_venue && m_venue->m_indoor && m_rng.chance( dt * 16.0f ) )
    {
        Particle q;
        q.m_pos = { m_view.m_focus.x + m_rng.range( -34.0f, 34.0f ), 7.0f, m_view.m_focus.y + m_rng.range( -24.0f, 24.0f ) };
        q.m_vel = { 0, -9.0f, 0 };
        q.m_size0 = q.m_size1 = 0.16f;
        q.m_life = 0.75f;
        q.m_tex = TexDrop;
        q.m_add = false;
        q.m_c0 = { 190, 210, 225, 190 };
        q.m_c1 = { 190, 210, 225, 120 };
        spawn( q );
    }
}

}   // namespace grave
