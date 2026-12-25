/**
 * @file Cortege.cpp
 * @brief "Trauerzug" (ModeE::CORTEGE): three against three round a hearse. One side guards it, the other stops it; at half
 *        time they swap. Whose hearse gets further wins. Wrecks come back from the airship behind the procession.
 * @author Rene Weller
 */
#include "Sim.h"
#include "Util.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

constexpr float BreakFor = 4.5f;     ///< seconds between the end of the first half and the second grid
constexpr float BackAfter = 0.9f;    ///< seconds from the hook lifting a car to its return
constexpr float DropFrom = 4.0f;     ///< metres over the road the airship lets go of it

}   // namespace

bool World::mates( int a, int b ) const
{
    if ( m_mode != ModeE::CORTEGE || a < 0 || b < 0 || a == b ) return false;
    return m_cars[(size_t)a].m_setup.m_team > 0 && m_cars[(size_t)a].m_setup.m_team == m_cars[(size_t)b].m_setup.m_team;
}

Paint World::hearsePaint( int team )
{
    // Graves & Sons in black and gold, Prunk & Pomp in white and violet.
    Paint p;
    p.m_c[0] = team == 1 ? Color{ 24, 24, 28, 255 } : Color{ 226, 222, 230, 255 };
    p.m_c[1] = team == 1 ? Color{ 196, 160, 72, 255 } : Color{ 116, 58, 168, 255 };
    p.m_c[2] = team == 1 ? Color{ 60, 60, 66, 255 } : Color{ 150, 110, 190, 255 };
    return p;
}

float World::fieldArmor() const
{
    // It grows with the league as the guns do.
    float hp = 0;
    int   n = 0;
    for ( const Car &c : m_cars )
        if ( !c.m_setup.m_escort ) hp += carStats( c.m_setup ).m_hp, ++n;
    return n ? hp / n : 200.0f;
}

std::vector<std::pair<Vector2, float>> World::cortegeGrid() const
{
    // The hearse in front, its guards behind it, the others behind them.
    std::vector<std::pair<Vector2, float>> grid = m_track->grid( (int)m_cars.size() ), out( m_cars.size() );
    TrackPos                               tp = m_track->locate( grid[0].first, -1 );
    float                                  s = m_track->wrap( tp.m_s + 16.0f );
    const TrackSample                     &ts = m_track->sampleAt( s );
    if ( m_truck >= 0 ) out[(size_t)m_truck] = { m_track->pointAt( s, ts.m_line ), headingOf( ts.m_dir ) };
    size_t at = 0;
    for ( int pass = 0; pass < 2; ++pass )
        for ( size_t i = 0; i < m_cars.size(); ++i )
            if ( (int)i != m_truck && ( m_cars[i].m_setup.m_team == m_guard ) == ( pass == 0 ) && at < grid.size() ) out[i] = grid[at++];
    return out;
}

void World::renew( int i, Vector2 at, float head )
{
    // As it came to the race, but with what it did so far, and with the gear it has left.
    Car old = m_cars[(size_t)i], c = prepare( old.m_setup, i, at, head );
    c.m_hp = c.m_maxHp;
    c.m_panels = c.m_partsLost = 0;
    c.m_wrecks = old.m_wrecks;
    c.m_shots = old.m_shots;
    c.m_hits = old.m_hits;
    c.m_cash = old.m_cash;
    c.m_pot = old.m_pot;
    c.m_damage = old.m_damage;
    c.m_dealt = old.m_dealt;
    c.m_bestLap = old.m_bestLap;
    c.m_tumbles = old.m_tumbles;
    c.m_lapStart = m_time;
    c.m_place = old.m_place;
    c.m_ammo = std::max( old.m_ammo, c.m_maxAmmo * 0.6f );
    std::copy( std::begin( old.m_rear ), std::end( old.m_rear ), std::begin( c.m_rear ) );
    std::copy( std::begin( old.m_front ), std::end( old.m_front ), std::begin( c.m_front ) );
    c.m_rearSel = old.m_rearSel;
    c.m_frontSel = old.m_frontSel;
    c.m_nitro = old.m_nitro;
    c.m_ghostUntil = m_time + 2.0f;
    m_cars[(size_t)i] = c;
}

void World::comeBack( int i )
{
    // The airship puts it down again behind the procession: a guard close to it, an attacker further back.
    const Car   &h = m_cars[(size_t)m_truck];
    const Track &T = *m_track;
    const bool   guard = m_cars[(size_t)i].m_setup.m_team == m_guard;
    float        back = guard ? 24.0f : 58.0f, bestS = T.wrap( h.m_s - back ), bestLat = T.sampleAt( bestS ).m_line, best = -1.0f, bestBack = back;
    for ( int k = 0; k < 6 && best < 7.0f; ++k, back += 9.0f )
    {
        float s = T.wrap( h.m_s - back );
        bool  busy = false;
        for ( const MoverSpot &m : T.m_movers )
            if ( m.m_kind != "rockfall" && m.m_kind != "blackout" && std::fabs( T.delta( m.m_s, s ) ) < m.m_len * 0.5f + 12.0f ) busy = true;
        for ( const RampSpot &r : T.m_ramps )
            if ( std::fabs( T.delta( r.m_s, s ) ) < r.m_len + 20.0f ) busy = true;
        if ( busy ) continue;
        const TrackSample &t = T.sampleAt( s );
        for ( float lat : { t.m_line, t.m_line * 0.4f, t.m_line - 3.0f, t.m_line + 3.0f } )
        {
            lat = clampf( lat, -t.m_half + 2.2f, t.m_half - 2.2f );
            Vector2 p = T.pointAt( s, lat );
            float   room = 30.0f;
            for ( size_t o = 0; o < m_cars.size(); ++o )
                if ( (int)o != i ) room = std::min( room, len( sub( m_cars[o].m_pos, p ) ) - 2.5f );
            for ( const ObstacleSpot &o : T.m_obstacles ) room = std::min( room, len( sub( o.m_pos, p ) ) - o.m_r );
            for ( const Rock &o : m_rocks ) room = std::min( room, len( sub( o.m_pos, p ) ) - o.m_r );
            for ( const Hazard &z : m_hazards )
                if ( !z.m_gone ) room = std::min( room, len( sub( z.m_pos, p ) ) - z.m_r );
            if ( room <= best + 0.5f ) continue;
            best = room;
            bestS = s;
            bestLat = lat;
            bestBack = back;
        }
    }
    const TrackSample &ts = T.sampleAt( bestS );
    renew( i, T.pointAt( bestS, bestLat ), headingOf( ts.m_dir ) );
    Car &c = m_cars[(size_t)i];
    c.m_dist = h.m_dist - bestBack;
    c.m_lap = std::max( 0, (int)std::floor( c.m_dist / T.m_length ) );
    c.m_vel = mul( ts.m_dir, std::max( 12.0f, h.speed() ) );
    c.m_y = DropFrom;
    c.m_air = true;
    event( EvE::BACK, i, c.m_pos );
}

void World::secondHalf()
{
    m_half = 1;
    m_guard = 3 - m_guard;
    m_breakTime = -1.0f;
    CarSetup &s = m_cars[(size_t)m_truck].m_setup;
    s.m_team = m_guard;
    s.m_paint = hearsePaint( m_guard );
    m_bullets.clear();
    m_rockets.clear();
    m_ropes.clear();
    m_hazards.erase( std::remove_if( m_hazards.begin(), m_hazards.end(), []( const Hazard &h ) { return h.m_owner >= 0; } ), m_hazards.end() );
    auto grid = cortegeGrid();
    for ( size_t i = 0; i < m_cars.size(); ++i )
    {
        renew( (int)i, grid[i].first, grid[i].second );
        m_cars[i].m_ghostUntil = -1.0f;
    }
    Car &h = m_cars[(size_t)m_truck];
    for ( int r = 0; r < (int)RearE::COUNT; ++r ) h.m_rear[r] = h.m_setup.m_rear[r];
    m_phase = PhaseE::COUNTDOWN;
    m_countdown = 4.5f;
    event( EvE::HALF, m_truck, h.m_pos, 1, 2 );
}

void World::cortege()
{
    if ( m_truck < 0 || m_teamWon ) return;
    if ( m_breakTime >= 0 )
    {
        m_breakTime += Dt;
        if ( m_breakTime > BreakFor ) secondHalf();
        return;
    }
    Car        &h = m_cars[(size_t)m_truck];
    const float way = std::max( 1.0f, m_track->m_length * m_laps );
    m_share[m_half] = h.m_finished ? 1.0f : clampf( h.m_dist / way, 0.0f, 0.999f );
    m_left[m_half] = h.m_finished ? clampf( h.m_hp / std::max( 1.0f, h.m_maxHp ), 0.0f, 1.0f ) : 0.0f;
    for ( size_t i = 0; i < m_cars.size(); ++i )
        if ( (int)i != m_truck && m_cars[i].m_gone && m_cars[i].m_tow > TowLift + BackAfter ) comeBack( (int)i );
    // Past the mark of the first half: nothing left to stop.
    bool past = m_half == 1 && m_share[0] < 1.0f && m_share[1] > m_share[0] + 1.0f / way;
    if ( !h.m_wrecked && !h.m_finished && !past ) return;
    if ( m_half == 0 )
    {
        m_breakTime = 0.0f;
        event( EvE::HALF, m_truck, h.m_pos, m_share[0], h.m_finished ? 1 : 0, h.m_wreckedBy );
        return;
    }
    // (both arrived: the hearse with more armour left)
    float a = m_share[1] + m_left[1], b = m_share[0] + m_left[0];
    m_teamWon = a > b ? m_guard : 3 - m_guard;
    event( EvE::HALF, m_truck, h.m_pos, m_share[1], h.m_finished ? 1 : 0, h.m_wreckedBy );
    std::vector<int> o = order();
    for ( size_t p = 0; p < o.size(); ++p )
    {
        Car &c = m_cars[(size_t)o[p]];
        c.m_place = (int)p + 1;
        if ( o[p] == m_truck || !c.racing() ) continue;
        c.m_finished = true;
        c.m_finishTime = m_time;
        m_finishOrder.push_back( o[p] );
        event( EvE::FINISH, o[p], c.m_pos, 1, c.m_setup.m_team == m_teamWon ? 1 : 4 );
    }
}

}   // namespace grave
