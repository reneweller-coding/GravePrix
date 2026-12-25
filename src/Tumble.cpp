/**
 * @file Tumble.cpp
 * @brief Cars that roll over: a mine under the sill, a train in the side, a jump landed across, a wreck at full speed.
 *        How it ends is settled when it begins (the driver's car comes down on its wheels, a wreck where chance leaves
 *        it), so that nobody lies on the roof waiting; the hops between are what the ground makes of it.
 * @author Rene Weller
 */
#include "Data.h"
#include "Sim.h"
#include "Track.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

constexpr float TumbleFall = 13.0f;    ///< as a leap's (Sim.cpp LeapFall)
constexpr float TumbleWait = 9.0f;     ///< seconds a car that rolled over does not do so again
constexpr float TumbleEase = 1.6f;     ///< how much quicker it turns at first than at the end

}   // namespace

bool World::canTumble( const Car &c ) const
{
    return !( s_without & NO_TUMBLE ) && c.m_tip == 0 && c.m_dunk <= 0 && !c.m_gone && c.m_tow < 0 && c.m_stage < 0 &&
           ( m_truck < 0 || &c != &m_cars[(size_t)m_truck] ) && m_phase != PhaseE::COUNTDOWN && ( c.m_wrecked || m_time - c.m_tipAt > TumbleWait );
}

void World::tumble( int i, Vector2 push, float up, int by )
{
    Car &c = m_cars[i];
    if ( !canTumble( c ) ) return;
    // Heavy cars leave the ground less willingly.
    up *= clampf( std::sqrt( 1400.0f / c.m_mass ), 0.72f, 1.15f );
    float side = dot( push, c.right() ), ahead = dot( push, c.fwd() );
    // Over its side, or, thrown hard from the front or the rear, over its nose or its tail.
    c.m_tip = std::fabs( ahead ) > 1.4f * std::fabs( side ) && up > 6.4f ? 2 : 1;
    float way = c.m_tip == 2 ? ( ahead >= 0 ? 1.0f : -1.0f ) : ( side >= 0 ? 1.0f : -1.0f );
    // The hops: each less than half as long as the one before.
    float first = 2.0f * up / ( TumbleFall * m_rules.m_fall );
    c.m_tipFor = first * 1.62f;
    c.m_tipTime = 0;
    c.m_tipHop = first;
    float turns = c.m_tip == 1 && up > 6.6f ? 2.0f : 1.0f;
    float end = 0.0f;   // of a turn, beyond whole ones
    if ( c.m_wrecked )
    {
        float chance = m_rng.unit();
        if ( c.m_tip == 2 ) end = chance < 0.6f ? 0.5f : 0.0f;
        else end = chance < 0.42f ? 0.5f : chance < 0.60f ? 0.25f : chance < 0.78f ? 0.75f : 0.0f;
        if ( end > 0 && up < 5.0f ) turns = 0.0f;   // hardly thrown: only onto its side or its roof
    }
    c.m_tipGoal = way * ( turns + end ) * 2.0f * Pi;
    c.m_tipFor *= clampf( std::sqrt( turns + end ), 0.75f, 1.25f );
    c.m_tipAngle = 0;
    c.m_tipAt = m_time;
    c.m_air = true;
    c.m_airTime = 0;
    c.m_vy = up;
    c.m_y = std::max( c.m_y, 0.02f );
    c.m_firing = false;
    ++c.m_tumbles;
    event( EvE::TUMBLE, i, c.m_pos, up, 0, by );
}

void World::tumbleOn( int i )
{
    // Each step: how far round it is, and the scraping along that costs it speed.
    Car &c = m_cars[i];
    if ( !c.m_tip || c.m_tipTime >= c.m_tipFor ) return;
    c.m_tipTime += Dt;
    float u = clampf( c.m_tipTime / c.m_tipFor, 0, 1 );
    c.m_tipAngle = c.m_tipGoal * ( 1.0f - std::pow( 1.0f - u, TumbleEase ) );
}

void World::tumbleLand( int i, float ground )
{
    Car  &c = m_cars[i];
    float left = c.m_tipFor - c.m_tipTime, hard = -c.m_vy;
    c.m_y = ground;
    c.m_airTime = 0;
    if ( left > 0.1f )
    {
        // Up again, less high; what touches the ground tears at it.
        c.m_tipHop = std::min( left, std::max( 0.14f, c.m_tipHop * 0.46f ) );
        c.m_vy = 0.5f * TumbleFall * m_rules.m_fall * c.m_tipHop;
        c.m_vel = mul( c.m_vel, c.m_wrecked ? 0.8f : 0.86f );
        c.m_yaw += m_rng.range( -0.5f, 0.5f );
        event( EvE::TUMBLE, i, c.m_pos, hard, 1 );
        if ( !c.m_wrecked )
        {
            m_source = 3;
            damage( i, 1.5f + hard * 0.5f, -1, c.m_pos );
        }
        return;
    }
    c.m_vy = 0;
    c.m_air = false;
    c.m_yaw *= 0.4f;
    c.m_tipAngle = c.m_tipGoal;
    c.m_tipTime = c.m_tipFor;
    event( EvE::TUMBLE, i, c.m_pos, hard, 2 );
    if ( !c.m_wrecked )
    {
        // On its wheels, and on it goes.
        c.m_tip = 0;
        c.m_tipAngle = 0;
        // (it points where it goes again, at least roughly: a car across the road after all that would be cruel)
        float v = len( c.m_vel );
        if ( v > 5.0f )
        {
            float off = wrapRad( headingOf( c.m_vel ) - c.m_head );
            if ( std::fabs( off ) > 0.5f * Pi ) off = wrapRad( off + Pi );
            c.m_yaw = clampf( off * 2.0f, -2.0f, 2.0f );
        }
        applaud( i, StyleE::ROLLED, 150.0f );
    }
}

}   // namespace grave
