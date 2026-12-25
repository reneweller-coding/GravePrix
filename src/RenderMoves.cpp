/**
 * @file RenderMoves.cpp
 * @brief Props that move by themselves (docs/DESIGN.md "Moving props"): cranes, roller coasters, pump jacks, cable cars;
 *        and what smokes, steams, burns and sprays out of the props by the road.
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
constexpr int TexSoft = 0, TexSmoke = 1, TexSpark = 2, TexFlame = 6, TexChip = 8;

}   // namespace

void Renderer::addMoving( const PropSpot &p, const ModelMesh &m, const Matrix &xf )
{
    int which = -1;
    if ( !m.m_moves.empty() )
    {
        Moving q;
        q.m_model = p.m_model;
        q.m_xf = xf;
        q.m_at = p.m_pos;
        q.m_r = m.m_sweep * p.m_scale;
        q.m_phase = std::fmod( std::fabs( p.m_pos.x * 7.13f + p.m_pos.y * 3.71f ), 97.0f );   // two of a kind out of step
        which = (int)m_moving.size();
        m_moving.push_back( q );
    }
    for ( const VentSpot &v : m.m_vents ) m_vents.push_back( { v, xf, which, 0.0f } );
}

void Renderer::drawMoving( const Material &mat, Vector2 focus, float reach )
{
    for ( const Moving &q : m_moving )
    {
        if ( dist2( q.m_at, focus ) > ( reach + q.m_r ) * ( reach + q.m_r ) ) continue;
        const ModelMesh &m = propMesh( q.m_model );
        moveParts( m.m_moves, m_time + q.m_phase, m_moveAt );
        for ( size_t k = 0; k < m_moveAt.size() && k < m.m_moveMesh.size(); ++k )
            if ( m.m_moveMesh[k].vertexCount )
                for ( const Matrix &at : m_moveAt[k] ) drawMesh( m.m_moveMesh[k], mat, MatrixMultiply( at, q.m_xf ) );
    }
}

void Renderer::ventLife( float dt )
{
    const Vector2 f = m_view.m_focus;
    const float   reach = m_view.m_height * 1.1f + 25.0f;
    for ( Vent &e : m_vents )
    {
        const VentSpot &v = e.m_v;
        Matrix          xf = e.m_xf;
        Vector3         at = Vector3Transform( v.m_pos, xf );
        if ( dist2( { at.x, at.z }, f ) > reach * reach ) continue;
        float t = m_time;
        if ( e.m_moving >= 0 && v.m_move >= 0 )
        {
            // On a moving group: where that is now (the first of several).
            const Moving &q = m_moving[(size_t)e.m_moving];
            t += q.m_phase;
            moveParts( propMesh( q.m_model ).m_moves, t, m_moveAt );
            if ( m_moveAt[(size_t)v.m_move].empty() ) continue;
            xf = MatrixMultiply( m_moveAt[(size_t)v.m_move][0], q.m_xf );
            at = Vector3Transform( v.m_pos, xf );
        }
        else if ( e.m_moving >= 0 ) t += m_moving[(size_t)e.m_moving].m_phase;
        if ( v.m_every > 0 )
            if ( float now = std::fmod( t, v.m_every ); now < v.m_from || now > v.m_to ) continue;
        if ( v.m_kind == VentSpot::GLOW || v.m_kind == VentSpot::FIRE )
            m_glows.push_back( { { at.x, at.y + 0.8f, at.z }, v.m_kind == VentSpot::GLOW ? v.m_color : Color{ 255, 140, 50, 255 }, v.m_kind == VentSpot::GLOW ? v.m_r : 8.0f + v.m_r * 5.0f,
                                 v.m_kind == VentSpot::GLOW ? 2.0f : 2.0f + 0.5f * std::sin( m_time * 13.0f + at.x ), 0, dt * 1.5f } );
        if ( v.m_rate <= 0 ) continue;
        Vector3 dir = Vector3Subtract( Vector3Transform( v.m_dir, xf ), Vector3Transform( { 0, 0, 0 }, xf ) );
        e.m_owed = std::min( e.m_owed + dt * v.m_rate * ( m_quality == 0 ? 0.6f : 1.0f ), 4.0f );
        for ( ; e.m_owed >= 1.0f; e.m_owed -= 1.0f )
        {
            Particle p;
            float    a = m_rng.range( 0, 2 * Pi ), out = v.m_wide * std::sqrt( m_rng.range( 0, 1 ) ), wild = 0.18f * Vector3Length( dir ) + 0.1f;
            p.m_pos = { at.x + std::cos( a ) * out, at.y, at.z + std::sin( a ) * out };
            p.m_vel = { dir.x + m_rng.range( -wild, wild ), dir.y * m_rng.range( 0.8f, 1.2f ), dir.z + m_rng.range( -wild, wild ) };
            p.m_c0 = v.m_color;
            p.m_c1 = { v.m_color.r, v.m_color.g, v.m_color.b, 0 };
            p.m_rot = m_rng.range( 0, 6.28f );
            p.m_spin = m_rng.range( -0.6f, 0.6f );
            p.m_size0 = v.m_r * m_rng.range( 0.7f, 1.1f );
            p.m_size1 = p.m_size0 * 2.4f;
            p.m_add = false;
            p.m_drag = 0.35f;
            p.m_rise = 0.35f;
            switch ( v.m_kind )
            {
            case VentSpot::SMOKE:
            case VentSpot::STEAM:
                p.m_tex = TexSmoke;
                p.m_vel.x += 0.7f;   // the wind
                p.m_life = m_rng.range( 2.6f, 4.0f );
                break;
            case VentSpot::FIRE:
                p.m_tex = TexFlame;
                p.m_add = true;
                p.m_c1 = { 255, 60, 10, 0 };
                p.m_size1 = p.m_size0 * 0.6f;
                p.m_rise = 2.0f;
                p.m_rot = m_rng.range( -0.5f, 0.5f );
                p.m_life = m_rng.range( 0.5f, 0.9f );
                if ( m_rng.chance( 0.16f ) )
                {
                    Particle s = p;   // its soot
                    s.m_tex = TexSmoke;
                    s.m_add = false;
                    s.m_c0 = { 36, 33, 30, 150 };
                    s.m_c1 = { 48, 45, 42, 0 };
                    s.m_pos.y += v.m_r * 1.3f;
                    s.m_size1 = s.m_size0 * 2.6f;
                    s.m_life = m_rng.range( 2.0f, 3.2f );
                    s.m_vel.x += 0.7f;
                    spawn( s );
                }
                break;
            case VentSpot::SPRAY:
                p.m_tex = TexSoft;
                p.m_rise = -9.0f;
                p.m_drag = 0.0f;
                p.m_size1 = p.m_size0 * 2.0f;
                p.m_life = std::max( 0.3f, ( dir.y + std::sqrt( std::max( 0.0f, dir.y * dir.y + 18.0f * at.y ) ) ) / 9.0f );
                break;
            case VentSpot::WISP:
                p.m_tex = TexSoft;
                p.m_add = true;
                p.m_size1 = p.m_size0 * 0.5f;
                p.m_rise = 0.0f;
                p.m_life = m_rng.range( 1.6f, 3.0f );
                break;
            case VentSpot::SPARK:
                p.m_tex = TexSpark;
                p.m_add = true;
                p.m_rise = -9.0f;
                p.m_size1 = p.m_size0 * 0.3f;
                p.m_vel.x += m_rng.range( -2.0f, 2.0f ), p.m_vel.z += m_rng.range( -2.0f, 2.0f );
                p.m_life = m_rng.range( 0.4f, 0.9f );
                break;
            case VentSpot::BUBBLE:
                p.m_tex = TexSoft;
                p.m_rise = 0.0f;
                p.m_size1 = p.m_size0 * 1.5f;
                p.m_life = m_rng.range( 0.5f, 1.0f );
                break;
            default: continue;
            }
            spawn( p );
        }
    }
}

}   // namespace grave
