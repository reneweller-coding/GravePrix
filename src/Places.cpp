/**
 * @file Places.cpp
 * @brief What only one place has (docs/DESIGN.md "The underground, the lake, the airport"): the airport's planes that
 *        taxi over the road and its engines that blow cars off it, the lake's thin ice that cracks under the cars until
 *        a hole stays open, the underground's failing light. All of it follows the race clock and the cars' weight, so
 *        the same race runs the same way.
 * @author Rene Weller
 */
#include "Sim.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

constexpr float PlaneSpeed = 9.5f;     ///< m/s, taxiing
constexpr float PlaneTurn = 7.0f;      ///< seconds to turn round at the end of its way
constexpr float PlaneHalf = 15.0f;     ///< from its middle to its nose
constexpr float BlastReach = 36.0f;    ///< metres an engine blows

/** @brief What of a plane stands low enough to hit a car: right of its middle, ahead of it, a radius (its model). */
struct Low
{
    float m_x, m_z, m_r;
};
const Low Lows[] = { { 0, 8.1f, 0.55f }, { -1.9f, -1.6f, 0.75f }, { 1.9f, -1.6f, 0.75f }, { -5.0f, 2.6f, 0.95f },
                     { -5.0f, 0.8f, 0.95f }, { 5.0f, 2.6f, 0.95f }, { 5.0f, 0.8f, 0.95f } };

}   // namespace

// ---------------------------------------------------------------------------------------------- the track's side

void Track::findIce()
{
    m_ice.clear();
    if ( !m_venue || m_venue->m_name != "lake" || m_s.empty() || !m_def || m_def->m_medals[0] > 0 ) return;
    Rng      rng;
    uint32_t h = 2166136261u;
    for ( char c : m_name ) h = ( h ^ (unsigned char)c ) * 16777619u;
    rng.seed( h ^ 0x1ce1ce1cu );
    float end = m_arena ? m_length : m_length - 60.0f;
    for ( float s = m_arena ? 10.0f : 95.0f; s < end; s += rng.range( m_arena ? 34.0f : 60.0f, m_arena ? 60.0f : 110.0f ) )
    {
        const TrackSample &t = sampleAt( s );
        IceSpot            i;
        i.m_r = rng.range( 2.2f, 3.3f );
        // Near the line, so the field wears it down, but one side of the road stays whole.
        float side = std::fabs( t.m_line ) > 0.8f ? ( t.m_line > 0 ? 1.0f : -1.0f ) : rng.chance( 0.5f ) ? 1.0f : -1.0f;
        float lat = side * std::max( 0.0f, t.m_half - i.m_r * rng.range( 0.55f, 1.0f ) );
        i.m_s = s;
        i.m_lat = lat;
        i.m_pos = pointAt( s, lat );
        bool ok = t.m_half + t.m_shoulder + std::fabs( lat ) - i.m_r > 6.0f && !t.m_bridge;
        // Not where the cars slide anyway: in a tight bend, or on swept ice before it.
        if ( !m_arena )
        {
            for ( float d = -30.0f; d <= 12.0f; d += 6.0f ) ok = ok && std::fabs( sampleAt( s + d ).m_lineCurv ) < 1.0f / 75.0f;
            for ( const PatchSpot &pa : m_patches )
                ok = ok && ( ( pa.m_surface != SurfaceE::ICE && pa.m_surface != SurfaceE::WATER ) || delta( pa.m_s1, s ) < -12.0f || delta( pa.m_s1, s ) > 40.0f );
        }
        for ( const MoverSpot &m : m_movers ) ok = ok && ( m.m_kind == "blackout" || std::fabs( delta( s, m.m_s ) ) > m.m_len * 0.5f + 22.0f );
        for ( const RampSpot &r : m_ramps ) ok = ok && ( delta( s, r.m_s ) < -34.0f || delta( s, r.m_s ) > 34.0f );
        for ( const PieceSpot &p : m_pieces ) ok = ok && std::fabs( delta( s, p.m_s ) ) > 34.0f;
        for ( const Shortcut &c : m_cuts ) ok = ok && std::fabs( delta( s, c.m_s0 ) ) > 26.0f && std::fabs( delta( s, c.m_s1 ) ) > 26.0f;
        for ( const ObstacleSpot &o : m_obstacles ) ok = ok && dist2( o.m_pos, i.m_pos ) > 14.0f * 14.0f;
        for ( const IceSpot &o : m_ice ) ok = ok && dist2( o.m_pos, i.m_pos ) > 22.0f * 22.0f;
        // Another part of the track runs there: its cars would have to know it.
        if ( ok )
            for ( size_t k = 0; k < m_s.size(); k += 2 )
                if ( std::fabs( delta( m_s[k].m_s, s ) ) > 30.0f && dist2( m_s[k].m_pos, i.m_pos ) < ( m_reach + 5.0f ) * ( m_reach + 5.0f ) ) ok = false;
        if ( ok ) m_ice.push_back( i );
    }
    auto over = [&]( Vector2 p, float r ) {
        for ( const IceSpot &i : m_ice )
            if ( dist2( p, i.m_pos ) < ( i.m_r + r ) * ( i.m_r + r ) ) return true;
        return false;
    };
    m_loose.erase( std::remove_if( m_loose.begin(), m_loose.end(), [&]( const LooseSpot &l ) { return over( l.m_pos, 0.6f ); } ), m_loose.end() );
    for ( PickupSpot &p : m_pickups )
        if ( over( p.m_pos, 1.6f ) ) p.m_pos = pointAt( p.m_s + 14.0f, 0.0f );
    m_hazards.erase( std::remove_if( m_hazards.begin(), m_hazards.end(), [&]( const HazardSpot &z ) { return over( z.m_pos, z.m_r ); } ), m_hazards.end() );
}

void Track::clearMovers()
{
    // A plane needs its way: a strip as wide as its wings, as long as it rolls; an engine's stand its place.
    int none = -1;
    for ( const MoverSpot &m : m_movers )
    {
        if ( m.m_kind != "plane" && m.m_kind != "blast" && m.m_kind != "train" ) continue;
        bool plane = m.m_kind == "plane", train = m.m_kind == "train";
        auto inWay = [&]( Vector2 p, float r ) {
            Vector2 d = sub( p, m.m_pos );
            float   u = std::fabs( dot( d, m.m_dir ) ), v = dot( d, m.m_right );
            if ( train ) return u < 2.6f + r && std::fabs( v ) < m.m_half + 60.0f;
            if ( plane ) return u < 15.5f + r && std::fabs( v ) < m.m_reach + 18.0f;
            float w = v * m.m_side;   // the stand's own ground and what the engine blows at beyond the road
            return u < 4.5f + r && w > -m.m_half - 22.0f && w < m.m_half + 18.0f;
        };
        m_props.erase( std::remove_if( m_props.begin(), m_props.end(), [&]( const PropSpot &p ) { return inWay( p.m_pos, 1.5f ); } ), m_props.end() );
        m_loose.erase( std::remove_if( m_loose.begin(), m_loose.end(), [&]( const LooseSpot &l ) { return plane && inWay( l.m_pos, -9.0f ); } ), m_loose.end() );
        if ( !plane && !train ) continue;
        // Its wheels need a gap in the walls: a low kerb there.
        for ( size_t k = 0; k < m_wallStyles.size(); ++k )
            if ( m_wallStyles[k] == "none" ) none = (int)k;
        if ( none < 0 )
        {
            none = (int)m_wallStyles.size();
            m_wallStyles.push_back( "none" );
        }
        for ( TrackSample &t : m_s )
            if ( std::fabs( delta( t.m_s, m.m_s ) ) < ( train ? 2.6f : 7.5f ) ) t.m_wall = t.m_wall2 = none;
    }
}

// ----------------------------------------------------------------------------------------------- the race's side

World::PlaneAt World::planeAt( const MoverSpot &m, float ahead ) const
{
    // There and back again: it waits, taxis over the road, turns round, waits, and comes back.
    PlaneAt q;
    float   t = m_time + ahead + m.m_offset, way = 2.0f * m.m_reach, pass = way / PlaneSpeed;
    int     cycle = (int)std::floor( t / m.m_period );
    float   p = t - (float)cycle * m.m_period, dir = ( cycle & 1 ) ? -1.0f : 1.0f;
    float   x = clampf( ( p - MoverWarn ) / pass, 0.0f, 1.0f );
    // It gathers way and slows down gently at the ends.
    constexpr float Soft = 0.12f;
    float e = x < Soft ? x * x / ( 2 * Soft ) : x > 1 - Soft ? ( 1 - Soft ) - ( 1 - x ) * ( 1 - x ) / ( 2 * Soft ) : x - Soft * 0.5f;
    e /= 1.0f - Soft;
    q.m_v = dir * ( -m.m_reach + e * way );
    q.m_dir = mul( m.m_right, dir );
    q.m_pos = add( m.m_pos, mul( m.m_right, q.m_v ) );
    q.m_speed = x > 0 && x < 1 ? PlaneSpeed / ( 1.0f - Soft ) * std::min( { 1.0f, x / Soft, ( 1 - x ) / Soft } ) : 0.0f;
    q.m_state = p < MoverWarn ? 1 : x < 1 ? 2 : 0;
    // Its turn at the end of the way.
    float turn = clampf( ( p - MoverWarn - pass - 1.0f ) / PlaneTurn, 0.0f, 1.0f );
    turn = turn * turn * ( 3 - 2 * turn );
    q.m_dir = headingDir( headingOf( q.m_dir ) + turn * PI );
    q.m_thrust = q.m_state == 1 ? 0.25f + 0.75f * p / MoverWarn : q.m_state == 2 ? 1.0f : turn > 0 && turn < 1 ? 0.7f : 0.15f;
    return q;
}

int World::blastState( const MoverSpot &m, float &amount ) const
{
    float p = moverPhase( m, m_time );
    amount = 0.0f;
    if ( p < 2.0f )
    {
        amount = 0.3f * p / 2.0f;
        return 1;
    }
    if ( p < 2.0f + m.m_blow )
    {
        amount = std::min( { 1.0f, 0.3f + ( p - 2.0f ) * 2.0f, ( 2.0f + m.m_blow - p ) * 1.6f } );
        return 2;
    }
    return 0;
}

float World::lightsOut( float ahead ) const
{
    for ( const MoverSpot &m : m_track->m_movers )
    {
        if ( m.m_kind != "blackout" ) continue;
        float p = moverPhase( m, m_time + ahead );
        if ( p < 1.2f ) return std::fmod( p * p * 7.0f, 1.0f ) < 0.45f ? 0.85f : 0.1f;   // it flickers, faster and faster
        if ( p < 1.2f + m.m_blow ) return 1.0f;
        if ( p < 2.0f + m.m_blow ) return std::fmod( p * 9.0f, 1.0f ) < 0.4f ? 0.8f : 0.0f;
    }
    return 0.0f;
}

void World::blow( Vector2 from, Vector2 dir, float wide, float force )
{
    // A jet: strongest near the engine and in its middle, wider and weaker further off.
    auto share = [&]( Vector2 p ) {
        Vector2 d = sub( p, from );
        float   u = dot( d, dir ), v = std::fabs( cross( dir, d ) );
        if ( u < 0 || u > BlastReach ) return 0.0f;
        float w = wide + u * 0.09f;
        return clampf( ( w - v ) / ( w * 0.5f ), 0.0f, 1.0f ) * ( 1.0f - u / BlastReach );
    };
    for ( size_t i = 0; i < m_cars.size(); ++i )
    {
        Car &c = m_cars[i];
        if ( c.m_gone || c.m_tow >= 0 ) continue;
        float k = share( c.m_pos );
        if ( k <= 0 ) continue;
        c.m_vel = add( c.m_vel, mul( dir, force * k * Dt * 1200.0f / c.m_mass ) );
        c.m_yaw += force * 0.05f * k * Dt * cross( c.fwd(), dir );   // it turns the nose away a little
        c.m_blown = std::max( c.m_blown, k );
    }
    for ( Loose &l : m_loose )
        if ( float k = l.m_gone ? 0.0f : share( l.m_pos ); k > 0.15f )
        {
            if ( !l.m_hit ) knock( l, mul( dir, 9.0f * k ), dir, -1 );
            else l.m_vel = add( l.m_vel, mul( dir, force * 1.4f * k * Dt ) );
        }
    for ( Hazard &z : m_hazards )
        if ( z.m_kind == Hazard::SMOKE ) z.m_pos = add( z.m_pos, mul( dir, share( z.m_pos ) * 14.0f * Dt ) );
}

void World::venueThings()
{
    const Track &T = *m_track;
    for ( Car &c : m_cars ) c.m_blown = std::max( 0.0f, c.m_blown - Dt * 3.0f );
    for ( const MoverSpot &m : T.m_movers )
    {
        if ( m.m_kind == "blast" )
        {
            float   amount;
            int     st = blastState( m, amount );
            float   before = moverPhase( m, m_time - Dt ), now = moverPhase( m, m_time );
            Vector2 out = mul( m.m_right, m.m_side ), at = add( m.m_pos, mul( out, m.m_half + m.m_off ) );
            if ( now < before ) event( EvE::BLAST, -1, at, 1, 0 );
            if ( before < 2.0f && now >= 2.0f ) event( EvE::BLAST, -1, at, 1, 1 );
            if ( st == 2 ) blow( at, mul( out, -1.0f ), 2.6f, 21.0f * amount );
        }
        else if ( m.m_kind == "blackout" )
        {
            float before = moverPhase( m, m_time - Dt ), now = moverPhase( m, m_time );
            if ( now < before ) event( EvE::BLACKOUT, -1, { 0, 0 }, 1, 0 );
            if ( before < 1.2f && now >= 1.2f ) event( EvE::BLACKOUT, -1, { 0, 0 }, 1, 1 );
            if ( before < 1.2f + m.m_blow && now >= 1.2f + m.m_blow ) event( EvE::BLACKOUT, -1, { 0, 0 }, 1, 2 );
        }
        else if ( m.m_kind == "plane" )
        {
            PlaneAt q = planeAt( m, 0.0f );
            float   before = moverPhase( m, m_time - Dt ), now = moverPhase( m, m_time );
            if ( now < before ) event( EvE::PLANE, -1, q.m_pos, 1, 0 );
            if ( before < MoverWarn && now >= MoverWarn ) event( EvE::PLANE, -1, q.m_pos, 1, 1 );
            Vector2 fw = q.m_dir, rt = perp( fw ), vel = mul( fw, q.m_speed );
            if ( q.m_thrust > 0.5f )
                for ( float x : { -5.0f, 5.0f } ) blow( add( q.m_pos, add( mul( rt, x ), mul( fw, -0.6f ) ) ), mul( fw, -1.0f ), 1.8f, 15.0f * q.m_thrust );
            for ( size_t i = 0; i < m_cars.size(); ++i )
            {
                Car &c = m_cars[i];
                if ( c.m_gone || dist2( c.m_pos, q.m_pos ) > 400.0f ) continue;
                Vector2 d = sub( c.m_pos, q.m_pos );
                float   x = dot( d, rt ), z = dot( d, fw );
                // Under its belly, between the nose wheel and the others: the stands love it.
                bool under = std::fabs( x ) < 1.7f && std::fabs( z ) < 9.5f;
                if ( under && q.m_speed > 1.0f && c.speed() > 7.0f && !c.m_wrecked && c.m_air == false ) c.m_under = true;
                else if ( c.m_under && !under )
                {
                    c.m_under = false;
                    if ( m_time - c.m_moverHit > 1.0f && !c.m_wrecked ) applaud( (int)i, StyleE::UNDER, 160.0f );
                }
                if ( c.m_y > 1.2f ) continue;
                for ( const Low &l : Lows )
                {
                    Vector2 at = add( q.m_pos, add( mul( rt, l.m_x ), mul( fw, l.m_z ) ) );
                    // The nearest point of the car's box.
                    Vector2 r = sub( at, c.m_pos );
                    float   qx = dot( r, c.right() ), qy = dot( r, c.fwd() );
                    Vector2 near = { clampf( qx, -c.m_wid * 0.5f, c.m_wid * 0.5f ), clampf( qy, -c.m_len * 0.5f, c.m_len * 0.5f ) };
                    Vector2 gap = { near.x - qx, near.y - qy };
                    float   dl = len( gap );
                    if ( dl >= l.m_r ) continue;
                    Vector2 out = dl > 1e-3f ? mul( add( mul( c.right(), gap.x ), mul( c.fwd(), gap.y ) ), 1.0f / dl ) : norm( sub( c.m_pos, at ) );
                    c.m_pos = add( c.m_pos, mul( out, l.m_r - dl ) );
                    float vn = dot( sub( c.m_vel, vel ), out );
                    if ( vn >= 0 ) continue;
                    c.m_vel = sub( c.m_vel, mul( out, vn * 1.25f ) );
                    c.m_yaw += clampf( cross( add( mul( c.right(), near.x ), mul( c.fwd(), near.y ) ), out ) * -vn * 0.12f, -3.0f, 3.0f );
                    c.m_under = false;
                    if ( -vn > 5.0f && m_time - c.m_moverHit > 0.6f )
                    {
                        c.m_moverHit = m_time;
                        m_source = 5;
                        event( EvE::CRASH, (int)i, at, -vn );
                        damage( (int)i, std::min( 60.0f, ( -vn - 3.0f ) * 1.6f ), -1, at );
                    }
                }
            }
        }
    }
    ice();
}

void World::ice()
{
    const Track &T = *m_track;
    if ( m_ice.size() != T.m_ice.size() ) m_ice.assign( T.m_ice.size(), Ice() );
    for ( size_t k = 0; k < m_ice.size(); ++k )
    {
        const IceSpot &p = T.m_ice[k];
        Ice           &q = m_ice[k];
        if ( q.m_open )
        {
            q.m_t += Dt;
            continue;
        }
        float was = q.m_load;
        for ( const Car &c : m_cars )
        {
            if ( c.m_gone || c.m_y > 0.3f || dist2( c.m_pos, p.m_pos ) > p.m_r * p.m_r ) continue;
            // Its weight, and how hard it rolls over it; what stands there is heavy too.
            q.m_load += Dt * c.m_mass / 1200.0f * ( 0.45f + len( c.m_vel ) / 28.0f );
        }
        for ( int step = 0; step < 2; ++step )
            if ( float at = step == 0 ? 0.3f : 0.7f; was < at && q.m_load >= at ) event( EvE::ICE, (int)k, p.m_pos, p.m_r, 0 );
        if ( q.m_load < 1.0f || m_phase == PhaseE::COUNTDOWN ) continue;
        q.m_open = true;
        q.m_t = 0;
        event( EvE::ICE, (int)k, p.m_pos, p.m_r, 1 );
    }
    for ( size_t i = 0; i < m_cars.size(); ++i )
    {
        Car &c = m_cars[i];
        if ( c.m_dunk > 0 )
        {
            c.m_dunk -= Dt;
            c.m_vel = mul( c.m_vel, std::max( 0.0f, 1.0f - Dt * 9.0f ) );
            c.m_yaw *= 0.95f;
            if ( c.m_dunk <= 0 && !c.m_wrecked )
            {
                // Out of the water: a bit behind, wet, cold and cross.
                c.m_dunk = 0;
                float wait = c.m_resetAt;
                c.m_resetAt = -100.0f;
                if ( !resetCar( (int)i ) ) c.m_resetAt = wait;
            }
            continue;
        }
        if ( c.m_gone || c.m_tow >= 0 || c.m_y > 0.15f || c.m_air || m_time < c.m_ghostUntil ) continue;
        for ( size_t k = 0; k < m_ice.size(); ++k )
        {
            if ( !m_ice[k].m_open ) continue;
            if ( c.m_stage >= 0 && m_ice[k].m_t < 2.0f ) continue;   // a monster's long wheelbase gets over what breaks under it
            const IceSpot &p = T.m_ice[k];
            float          r = p.m_r - 0.7f;
            if ( dist2( c.m_pos, p.m_pos ) > r * r ) continue;
            c.m_dunk = 1.5f;
            event( EvE::ICE, (int)i, p.m_pos, p.m_r, 2 );
            m_source = 5;
            if ( !c.m_wrecked ) damage( (int)i, c.m_maxHp * 0.09f, -1, c.m_pos );
            break;
        }
    }
}

float World::holeLane( float s, float lat, float half ) const
{
    // Round the nearest hole ahead (or ice about to go), on the side with more room.
    float best = 1e9f, to = lat;
    for ( size_t k = 0; k < m_ice.size(); ++k )
    {
        const IceSpot &p = m_track->m_ice[k];
        if ( !m_ice[k].m_open && m_ice[k].m_load < 0.72f ) continue;
        float ds = m_track->delta( s, p.m_s );
        if ( ds < -6.0f || ds > 60.0f || ds > best ) continue;
        // Where the lane will be at the hole, not where it is now: the line moves across the road.
        const TrackSample &h = m_track->sampleAt( p.m_s );
        float              there = clampf( lat - m_track->sampleAt( s ).m_line + h.m_line, -h.m_half + 1.4f, h.m_half - 1.4f );
        float              need = p.m_r + 1.7f;
        if ( std::fabs( there - p.m_lat ) >= need ) continue;
        best = ds;
        float left = p.m_lat - need, right = p.m_lat + need;
        bool  goLeft = left < -half + 1.2f ? false : right > half - 1.2f ? true : there < p.m_lat;
        float t = clampf( ( 60.0f - ds ) / 34.0f, 0.0f, 1.0f );
        to = lat + ( ( goLeft ? left : right ) - lat ) * t * t * ( 3 - 2 * t );
    }
    return to;
}

}   // namespace grave
