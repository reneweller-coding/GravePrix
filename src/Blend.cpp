/**
 * @file Blend.cpp
 * @brief The picture between two steps of the race (see Blend.h).
 * @author Rene Weller
 */
#include "Blend.h"

#include <cmath>

namespace grave
{

Blend::Pose Blend::pose( const Car &c )
{
    return { c.m_pos, c.m_head, c.m_y, c.m_lean, c.m_pitch, c.m_wheelTurn, c.m_steerVis };
}

void Blend::set( Car &c, const Pose &p )
{
    c.m_pos = p.m_pos;
    c.m_head = p.m_head;
    c.m_y = p.m_y;
    c.m_lean = p.m_lean;
    c.m_pitch = p.m_pitch;
    c.m_wheelTurn = p.m_wheel;
    c.m_steerVis = p.m_steer;
}

void Blend::shift( World &w, float seconds )
{
    for ( Bullet &b : w.m_bullets ) b.m_pos = add( b.m_pos, mul( b.m_vel, seconds ) );
    for ( Rocket &r : w.m_rockets ) r.m_pos = add( r.m_pos, mul( r.m_vel, seconds ) );
    for ( Hazard &h : w.m_hazards ) h.m_pos = add( h.m_pos, mul( h.m_vel, seconds ) );
    for ( Loose &l : w.m_loose )
        if ( l.m_hit ) l.m_pos = add( l.m_pos, mul( l.m_vel, seconds ) );
}

void Blend::before( const World &w )
{
    m_was.resize( w.m_cars.size() );
    for ( size_t i = 0; i < w.m_cars.size(); ++i ) m_was[i] = pose( w.m_cars[i] );
}

void Blend::apply( World &w, float t )
{
    if ( m_on || m_was.size() != w.m_cars.size() || t >= 1.0f ) return;
    m_true.resize( w.m_cars.size() );
    for ( size_t i = 0; i < w.m_cars.size(); ++i )
    {
        Car  &c = w.m_cars[i];
        Pose  now = m_true[i] = pose( c );
        const Pose &was = m_was[i];
        // A jump (put back on the track, lifted away) is no way driven.
        if ( dist2( was.m_pos, now.m_pos ) > 9.0f ) continue;
        auto mix = [t]( float a, float b ) { return a + ( b - a ) * t; };
        Pose p;
        p.m_pos = { mix( was.m_pos.x, now.m_pos.x ), mix( was.m_pos.y, now.m_pos.y ) };
        p.m_head = was.m_head + std::remainder( now.m_head - was.m_head, 2.0f * PI ) * t;
        p.m_y = mix( was.m_y, now.m_y );
        p.m_lean = mix( was.m_lean, now.m_lean );
        p.m_pitch = mix( was.m_pitch, now.m_pitch );
        p.m_wheel = mix( was.m_wheel, now.m_wheel );
        p.m_steer = mix( was.m_steer, now.m_steer );
        set( c, p );
    }
    m_shift = ( t - 1.0f ) * Dt;
    shift( w, m_shift );
    m_on = true;
}

void Blend::restore( World &w )
{
    if ( !m_on ) return;
    m_on = false;
    if ( m_true.size() != w.m_cars.size() ) return;
    for ( size_t i = 0; i < w.m_cars.size(); ++i ) set( w.m_cars[i], m_true[i] );
    shift( w, -m_shift );
}

void Blend::forget()
{
    m_was.clear();
    m_on = false;
}

}   // namespace grave
