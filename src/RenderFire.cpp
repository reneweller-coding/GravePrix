/**
 * @file RenderFire.cpp
 * @brief What explodes and burns: fireballs that cool to soot, brands thrown in high arcs, fires left on the road, and
 *        the drawing of fire and smoke (docs/DESIGN.md "Fire").
 * @author Rene Weller
 */
#include "Fire.h"
#include "Gpu.h"
#include "Render.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace grave
{

void Renderer::blast( Vector3 at, float r )
{
    bool  low = m_quality == 0;
    float big = 0.92f * r;
    auto  way = [&]( float a ) { return Vector3{ std::cos( a ), 0, std::sin( a ) }; };
    // The fireball: one in the middle, lumps thrown out of it a moment later.
    auto ball = [&]( Vector3 p, Vector3 v, float s0, float s1, float life, float late, float boost ) {
        Particle q;
        q.m_pos = p;
        q.m_vel = v;
        q.m_size0 = s0;
        q.m_size1 = s1;
        q.m_life = life;
        q.m_age = -late;
        q.m_c0 = { 255, 255, 255, 255 };
        q.m_c1 = { 255, 235, 215, 120 };
        q.m_tex = T_BLAST;
        q.m_add = false;
        q.m_drag = 2.6f;
        q.m_rise = 1.6f;
        q.m_rot = m_rng.range( 0, 2 * PI );
        q.m_spin = m_rng.range( -0.5f, 0.5f );
        q.m_boost = boost;
        spawn( q );
    };
    ball( { at.x, 0.9f + big * 0.35f, at.z }, { 0, 1.0f, 0 }, big * 0.8f, big * 1.2f, 0.85f + 0.05f * r, 0.0f, 1.7f );
    int lumps = low ? 4 : 7;
    for ( int k = 0; k < lumps; ++k )
    {
        Vector3 d = way( ( k + m_rng.range( -0.35f, 0.35f ) ) * 2 * PI / lumps );
        float   far = r * m_rng.range( 0.25f, 0.55f ), s = r * m_rng.range( 0.32f, 0.5f );
        ball( { at.x + d.x * far, 0.7f + s * 0.4f, at.z + d.z * far }, { d.x * r * 1.5f, m_rng.range( 0.5f, 2.5f ), d.z * r * 1.5f }, s, s * 1.55f,
              m_rng.range( 0.55f, 1.05f ) + 0.03f * r, m_rng.range( 0.0f, 0.10f ), 1.35f );
    }
    // Soot rolls out of it as it cools, and drifts off.
    for ( int k = 0; k < ( low ? 4 : 5 + (int)r ); ++k )
    {
        Vector3  d = way( m_rng.range( 0, 2 * PI ) );
        float    far = r * m_rng.range( 0.0f, 0.55f ), s = r * m_rng.range( 0.30f, 0.45f );
        Particle q;
        q.m_pos = { at.x + d.x * far, 1.2f + s * 0.5f, at.z + d.z * far };
        q.m_vel = { d.x * r * 0.5f + m_rng.range( 0.0f, 1.2f ), m_rng.range( 0.6f, 1.6f ), d.z * r * 0.5f - m_rng.range( 0.0f, 0.8f ) };
        q.m_size0 = s;
        q.m_size1 = s * 2.3f;
        q.m_c0 = { 52, 47, 43, 215 };
        q.m_c1 = { 78, 74, 70, 0 };
        q.m_life = m_rng.range( 1.6f, 3.0f );
        q.m_age = -m_rng.range( 0.22f, 0.5f );
        q.m_tex = T_SMOKE;
        q.m_add = false;
        q.m_drag = 1.6f;
        q.m_rise = 1.0f;
        q.m_rot = m_rng.range( 0, 2 * PI );
        q.m_spin = m_rng.range( -0.8f, 0.8f );
        spawn( q );
    }
    // Dust driven outwards over the ground.
    Color dust = m_venue ? m_venue->m_shoulderColor : Color{ 140, 130, 115, 255 };
    dust = { (unsigned char)( 60 + dust.r * 0.7f ), (unsigned char)( 60 + dust.g * 0.7f ), (unsigned char)( 60 + dust.b * 0.7f ), 120 };
    for ( int k = 0; k < ( low ? 8 : 16 ); ++k )
    {
        Vector3  d = way( ( k + m_rng.range( -0.4f, 0.4f ) ) * 2 * PI / ( low ? 8 : 16 ) );
        Particle q;
        q.m_pos = { at.x + d.x * r * 0.5f, 0.45f, at.z + d.z * r * 0.5f };
        float sp = r * m_rng.range( 3.4f, 5.2f );
        q.m_vel = { d.x * sp, 0.4f, d.z * sp };
        q.m_size0 = 0.35f + 0.05f * r;
        q.m_size1 = 0.9f + 0.18f * r;
        q.m_c0 = dust;
        q.m_c1 = { dust.r, dust.g, dust.b, 0 };
        q.m_life = m_rng.range( 0.6f, 1.0f );
        q.m_tex = T_SMOKE;
        q.m_add = false;
        q.m_drag = 3.4f;
        q.m_rise = 0.4f;
        q.m_rot = m_rng.range( 0, 2 * PI );
        q.m_spin = m_rng.range( -1.5f, 1.5f );
        spawn( q );
    }
    puff( { at.x, 1.0f, at.z }, (int)( 10 + r * 2 ), r * 4.5f, 0.30f, { 255, 230, 160, 255 }, { 255, 80, 10, 0 }, 0.8f, T_SPARK, true );
    Particle ring;
    ring.m_pos = { at.x, 0.3f, at.z };
    ring.m_size0 = 0.6f;
    ring.m_size1 = r * 2.3f;
    ring.m_c0 = { 255, 214, 170, 110 };
    ring.m_c1 = { 255, 150, 80, 0 };
    ring.m_life = 0.24f;
    ring.m_tex = T_RING;
    ring.m_boost = 1.0f;
    spawn( ring );
    // First a white flash, then the fire's own light.
    m_glows.push_back( { { at.x, 3.5f, at.z }, { 255, 226, 180, 255 }, r * 7.0f, 5.5f, 0, 0.14f } );
    m_glows.push_back( { { at.x, 2.5f, at.z }, { 255, 140, 52, 255 }, r * 5.0f, 3.4f, 0, 0.95f } );
    // Burning pieces fly in high arcs; larger blasts leave fires where they were.
    bool hold = m_blazes.size() > 14;
    for ( int k = 0, n = r < 4.0f ? 2 : low ? 4 : 5 + (int)( r * 0.5f ); k < n && !hold; ++k )
    {
        Vector3 d = way( m_rng.range( 0, 2 * PI ) );
        float   out = m_rng.range( 3.0f, 10.0f );
        Brand   b;
        b.m_pos = { at.x + d.x, 1.0f, at.z + d.z };
        b.m_vel = { d.x * out, m_rng.range( 6.0f, 12.5f ), d.z * out };
        b.m_size = m_rng.range( 0.22f, 0.45f );
        b.m_life = m_rng.range( 1.6f, 3.4f );
        m_brands.push_back( b );
    }
    float damp = std::max( m_wet, m_wetRace );
    if ( r >= 4.0f && !hold )
        for ( int k = 0, n = 2 + (int)( r * 0.3f ); k < n; ++k )
        {
            Vector3 d = way( m_rng.range( 0, 2 * PI ) );
            float   far = r * m_rng.range( 0.1f, 0.6f );
            m_blazes.push_back( { { at.x + d.x * far, at.z + d.z * far }, m_rng.range( 0.45f, 0.9f ), -m_rng.range( 0.1f, 0.4f ), m_rng.range( 2.2f, 5.0f ) * ( 1.0f - 0.55f * damp ) } );
        }
}

void Renderer::ageFires( float dt )
{
    // A tongue of flame, its foot at p.
    auto tongue = [&]( Vector3 p, float s, float life ) {
        Particle q;
        q.m_pos = { p.x, p.y + s * 0.4f, p.z };
        q.m_vel = { m_rng.range( -0.4f, 0.4f ), 0.5f, m_rng.range( -0.4f, 0.4f ) };
        q.m_size0 = s;
        q.m_size1 = s * 0.7f;
        q.m_c0 = { 255, 186, 84, 235 };
        q.m_c1 = { 255, 66, 12, 0 };
        q.m_life = life;
        q.m_tex = T_FLAME;
        q.m_rise = 1.5f;
        q.m_rot = m_rng.range( -0.5f, 0.5f );
        q.m_spin = m_rng.range( -0.8f, 0.8f );
        q.m_boost = 1.6f;
        spawn( q );
    };
    auto near = [&]( float x, float z ) { return dist2( { x, z }, m_view.m_focus ) < 85.0f * 85.0f; };
    for ( Brand &b : m_brands )
    {
        b.m_age += dt;
        if ( !b.m_down )
        {
            b.m_vel.y -= 16.0f * dt;
            b.m_pos = Vector3Add( b.m_pos, Vector3Scale( b.m_vel, dt ) );
            if ( b.m_pos.y < 0.1f )
            {
                b.m_pos.y = 0.1f;
                if ( b.m_vel.y < -7.0f )
                {
                    b.m_vel = { b.m_vel.x * 0.45f, -b.m_vel.y * 0.28f, b.m_vel.z * 0.45f };
                    if ( near( b.m_pos.x, b.m_pos.z ) ) puff( b.m_pos, 4, 3.0f, 0.18f, { 255, 210, 130, 255 }, { 255, 80, 10, 0 }, 0.4f, T_SPARK, true );
                }
                else
                    b.m_down = true;
            }
        }
        if ( !near( b.m_pos.x, b.m_pos.z ) ) continue;
        float left = std::clamp( ( b.m_life - b.m_age ) / 0.8f, 0.0f, 1.0f );
        if ( m_rng.chance( std::min( 1.0f, dt * ( m_quality == 0 ? 14.0f : b.m_down ? 16.0f : 32.0f ) ) ) ) tongue( b.m_pos, b.m_size * ( 0.6f + 0.6f * left ) * ( b.m_down ? 1.3f : 1.0f ), 0.32f );
        if ( m_rng.chance( std::min( 1.0f, dt * ( b.m_down ? 3.0f : 14.0f ) ) ) )
            puff( { b.m_pos.x, b.m_pos.y + 0.3f, b.m_pos.z }, 1, 0.3f, b.m_size * 1.1f, { 60, 55, 51, 150 }, { 84, 80, 76, 0 }, 1.1f, T_SMOKE, false );
    }
    m_brands.erase( std::remove_if( m_brands.begin(), m_brands.end(), []( const Brand &b ) { return b.m_age >= b.m_life; } ), m_brands.end() );
    int lit = 0;
    for ( Blaze &b : m_blazes )
    {
        b.m_age += dt;
        if ( b.m_age < 0 || !near( b.m_at.x, b.m_at.y ) ) continue;
        float left = std::clamp( ( b.m_life - b.m_age ) / 1.4f, 0.0f, 1.0f ) * std::clamp( b.m_age / 0.25f, 0.0f, 1.0f );
        if ( m_rng.chance( std::min( 1.0f, dt * ( m_quality == 0 ? 9.0f : 17.0f ) * b.m_r * 1.5f ) ) )
        {
            float a = m_rng.range( 0, 2 * PI ), d = b.m_r * m_rng.range( 0.0f, 0.8f ) * left;
            tongue( { b.m_at.x + std::cos( a ) * d, 0.12f, b.m_at.y + std::sin( a ) * d }, b.m_r * m_rng.range( 0.6f, 1.0f ) * ( 0.35f + 0.65f * left ), m_rng.range( 0.35f, 0.6f ) );
        }
        if ( m_rng.chance( dt * 3.0f ) )
            puff( { b.m_at.x, 1.0f, b.m_at.y }, 1, 0.5f, b.m_r * 1.1f, { 48, 44, 40, 130 }, { 76, 72, 68, 0 }, 1.9f, T_SMOKE, false );
        if ( ++lit <= 4 )
            m_glows.push_back( { { b.m_at.x, 1.0f, b.m_at.y }, { 255, 132, 44, 255 }, 5.0f + 4.0f * b.m_r, ( 1.5f + 0.4f * std::sin( m_time * 19.0f + b.m_at.x ) ) * left, 0, dt * 1.5f } );
    }
    m_blazes.erase( std::remove_if( m_blazes.begin(), m_blazes.end(), []( const Blaze &b ) { return b.m_age >= b.m_life; } ), m_blazes.end() );
}

void Renderer::drawBodies( Shader s, Texture2D book, Vector3 right, Vector3 up, Vector3 toCam )
{
    // Fire and smoke together, the older under the newer: soot rolls over the flames it came from.
    bool any = false;
    for ( const Particle &p : m_parts ) any = any || p.body();
    if ( !any ) return;
    rlSetBlendMode( RL_BLEND_ALPHA_PREMULTIPLY );
    BeginShaderMode( s );
    SetShaderValue( s, uniformAt( s, "camRight" ), &right, SHADER_UNIFORM_VEC3 );
    SetShaderValue( s, uniformAt( s, "camUp" ), &up, SHADER_UNIFORM_VEC3 );
    rlSetTexture( book.id );
    rlBegin( RL_QUADS );
    for ( const Particle &p : m_parts )
    {
        if ( !p.body() || p.m_age < 0 ) continue;
        float t = std::min( p.m_age / p.m_life, 1.0f ), size = lerpf( p.m_size0, p.m_size1, t );
        FireSheet q;
        auto      mix = [&]( unsigned char a, unsigned char b ) { return (unsigned char)( a + ( b - a ) * t ); };
        q.m_color = { mix( p.m_c0.r, p.m_c1.r ), mix( p.m_c0.g, p.m_c1.g ), mix( p.m_c0.b, p.m_c1.b ), mix( p.m_c0.a, p.m_c1.a ) };
        q.m_right = Vector3Scale( right, size );
        q.m_up = Vector3Scale( up, size );
        q.m_rot = p.m_rot;
        q.m_boost = p.m_boost;
        if ( p.m_tex == T_BLAST )
            q.m_picture = (float)FIRE_BLAST + 31.0f * t;
        else if ( p.m_tex == T_FLAME )
            q.m_picture = (float)FIRE_FLAME + std::fmod( std::fabs( p.m_rot ) * 7.0f + p.m_age * 26.0f, 16.0f );
        else
        {
            // Small puffs do not live long enough to turn: they begin a little later in the book.
            q.m_picture = (float)FIRE_SMOKE + 15.0f * ( 0.06f + 0.82f * t );
            q.m_right = Vector3Scale( q.m_right, 1.15f );
            q.m_up = Vector3Scale( q.m_up, 1.15f );
        }
        // A big one comes forward by a good part of its size: a sheet inside a car would cut its body in slices.
        q.m_at = p.m_pos;
        if ( size > 0.35f ) q.m_at = Vector3Add( q.m_at, Vector3Scale( toCam, std::min( 0.7f * ( size - 0.35f ), p.m_tex == T_FLAME ? 0.6f : 1.2f ) ) );
        fireSheet( q );
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlSetTexture( 0 );
    EndShaderMode();
    rlSetBlendMode( RL_BLEND_ALPHA );
}

}   // namespace grave
