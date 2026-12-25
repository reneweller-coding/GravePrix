/**
 * @file Sim.cpp
 * @brief The race: physics, collisions, guns and gear, pickups, laps and places.
 * @author Rene Weller
 */
#include "Sim.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace grave
{

namespace
{

constexpr float TruckHp = 48.0f;   ///< a heist: the money truck's armour for every car after it

constexpr float LatAccel = 15.0f;     ///< side grip of an ordinary car on asphalt (m/s²)
constexpr float BrakeAccel = 13.0f;   ///< braking of an ordinary car (m/s²)
constexpr float SteerRate = 2.4f;     ///< full lock at low speed (radians a second)
constexpr float SteerSpread = 0.5f;   ///< how much of a car's `steer` counts (1.22 turns 11 % quicker, not 22 %)
// The arcade tyres (docs/DESIGN.md "Driving and the assist"), by tyre row: 0 without the assist (and every computer
// driver), 1 with it.
constexpr float TyreHold[2] = { 1.3f, 1.5f };     ///< the most they hold sideways (times LatAccel)
constexpr float TyreBite[2] = { 10.0f, 16.0f };   ///< how quickly they swing the path round to the nose (1/s)
constexpr float TyreAlign[2] = { 2.5f, 5.0f };    ///< how firmly they swing the nose back to the path (1/s per radian)
constexpr float Scrub = 1.0f;         ///< slowing (m/s²) per m/s² of held turn beyond what the tyres carry
constexpr float ScrubMost = 1.0f;     ///< the most that slowing takes (times the side grip)
constexpr float ScrubDrive = 1.0f;    ///< the share of the drive lost: this times the share of the turn not carried
constexpr float LockRate = 4.0f;      ///< how quickly held steering counts for the scrub (1/s): taps barely do
// The slipstream (World::draft): behind another car the air is thin.
constexpr float DraftTop = 0.08f;     ///< the top speed it adds
constexpr float DraftRivals = 0.85f;  ///< how much of it the computer's cars get (a leader stays catchable, not doomed)
constexpr float DraftReach = 24.0f;   ///< metres behind the other car's tail
constexpr float ChainHold = 6.0f;     ///< seconds a chain of tricks waits for the next one
constexpr float TripSpeed = 16.0f;    ///< from this speed a car landing across trips over its wheels (m/s)
constexpr float TripAcross = 0.55f;   ///< .. when it slides so steeply (33 degrees off its nose)
constexpr float TipBlast = 24.0f;     ///< an explosion that would do this much damage may throw it over
constexpr float TipRam = 15.0f;       ///< a ram into the side this hard (m/s) may roll it over
constexpr float LeapFall = 13.0f;     ///< a leap's (m/s²): a little more than the real one, so nobody flies for ever

/** @return the share of the steering rate at a speed: quick at low speed, only a little calmer at full speed */
float steerShare( float sp, float top )
{
    return clampf( sp / 6.0f, 0, 1 ) * ( 1.0f - 0.35f * clampf( sp / ( top * 1.1f ), 0, 1 ) );
}

/** @return a car's tyre row: 0 without the assist (every computer driver), 1 with it */
int tyreRow( const Car &c ) { return c.m_setup.m_assist > 0 ? 1 : 0; }

}   // namespace

float sideGrip( const Car &c ) { return LatAccel * TyreHold[tyreRow( c )] * c.m_grip * ( 0.4f + 0.6f * std::max( 1.0f, c.m_hunt ) ) * ( c.m_wheelOff >= 0 ? World::WheelGrip : 1.0f ); }

float fullLock( const Car &c, float speed )
{
    // Half of a car's `steer` counts: it used to tell only at low speed, now it turns the nose at every speed too.
    return SteerRate * ( 1.0f + SteerSpread * ( c.m_steerF - 1.0f ) ) * steerShare( std::fabs( speed ), c.m_top );
}

namespace
{

/** @brief The car comes apart as its armour goes: at every one of these shares a panel flies off. */
constexpr float PanelOff[PanelCount] = { 0.82f, 0.66f, 0.51f, 0.38f, 0.25f, 0.12f };

/** @return the first gear of a kind (nullptr none) */
const GearDef *gearOf( GearE kind )
{
    for ( const std::string &n : g_data.m_gearOrder )
    {
        const GearDef &g = g_data.m_gear.at( n );
        if ( g.m_kind == kind ) return &g;
    }
    return nullptr;
}

/** @brief A gear's value or a default when the data has none. */
template <typename F> float gearVal( GearE kind, F f, float def )
{
    const GearDef *g = gearOf( kind );
    return g ? f( *g ) : def;
}

const CarDef &fallbackCar()
{
    static CarDef c;
    c.m_name = "?";
    c.m_model = "?";
    return c;
}

const GunDef &fallbackGun()
{
    static GunDef g;
    g.m_name = "mg";
    g.m_damage = { 2, 4 };
    g.m_rate = { 8, 12 };
    return g;
}

/** @return a slab test of segment a-b against the box |x| <= hx, |y| <= hy (t of entry, or -1) */
float segBox( Vector2 a, Vector2 b, float hx, float hy )
{
    float t0 = 0, t1 = 1;
    Vector2 d = sub( b, a );
    float   p[2] = { a.x, a.y }, dd[2] = { d.x, d.y }, h[2] = { hx, hy };
    for ( int k = 0; k < 2; ++k )
    {
        if ( std::fabs( dd[k] ) < 1e-8f )
        {
            if ( p[k] < -h[k] || p[k] > h[k] ) return -1;
            continue;
        }
        float u0 = ( -h[k] - p[k] ) / dd[k], u1 = ( h[k] - p[k] ) / dd[k];
        if ( u0 > u1 ) std::swap( u0, u1 );
        t0 = std::max( t0, u0 );
        t1 = std::min( t1, u1 );
        if ( t0 > t1 ) return -1;
    }
    return t0;
}

/** @return a point in a car's frame: x to its right, y forwards */
Vector2 local( const Car &c, Vector2 p )
{
    Vector2 d = sub( p, c.m_pos );
    return { dot( d, c.right() ), dot( d, c.fwd() ) };
}

}   // namespace

CarStats carStats( const CarSetup &s )
{
    const CarDef   &d = g_data.car( s.m_car ) ? *g_data.car( s.m_car ) : fallbackCar();
    const GunDef   *gp = g_data.gun( s.m_gun.empty() ? d.m_gun : s.m_gun );
    const GunDef   &gun = gp ? *gp : fallbackGun();
    const UpgradeDef *ue = g_data.upgrade( "engine" ), *ut = g_data.upgrade( "tires" ), *ua = g_data.upgrade( "armor" );
    CarStats st;
    st.m_power = d.m_power * ( 1.0f + s.m_engine * ( ue ? ue->m_power : 0.07f ) );
    st.m_top = d.m_top * ( 1.0f + s.m_engine * ( ue ? ue->m_top : 0.025f ) );
    st.m_grip = d.m_grip * ( 1.0f + s.m_tires * ( ut ? ut->m_grip : 0.05f ) );
    st.m_brake = d.m_brake * ( 1.0f + s.m_tires * ( ut ? ut->m_brake : 0.05f ) );
    st.m_offroad = d.m_offroad * ( 1.0f + s.m_tires * ( ut ? ut->m_offroad : 0.05f ) );
    st.m_steer = d.m_steer;
    // Every upgrade has its price on the road: a stronger engine makes the rear nervous under full throttle, soft tyres
    // cost top speed, armour weighs (slower off the line and on the brakes, harder in a crash).
    st.m_slip = s.m_engine * ( ue ? ue->m_slip : 0.0f );
    st.m_top *= 1.0f - s.m_tires * ( ut ? ut->m_drag : 0.0f );
    st.m_mass = d.m_mass * ( 1.0f + s.m_armor * ( ua ? ua->m_mass : 0.0f ) );
    float light = d.m_mass / std::max( 1.0f, st.m_mass );
    st.m_power *= light;
    st.m_brake *= std::sqrt( light );
    // HpScale: the data's armour is relative; races last about two and a half minutes and should leave one or two
    // wrecks, not four.
    constexpr float HpScale = 1.6f;
    st.m_hp = HpScale * d.m_armor * ( 1.0f + s.m_armor * ( ua ? ua->m_hp : 0.18f ) ) +
              s.m_plating * gearVal( GearE::PLATING, []( const GearDef &g ) { return g.m_hp; }, 40.0f );
    float t = d.m_upGun > 0 ? clampf( s.m_gunLv / (float)d.m_upGun, 0, 1 ) : 0.0f;
    st.m_ammo = gun.m_ammo.at( t ) * d.m_ammo;
    st.m_damage = gun.m_damage.at( t );
    st.m_rate = gun.m_rate.at( t );
    return st;
}

void World::init( const Track &track, const std::vector<CarSetup> &cars, ModeE mode, int difficulty, uint32_t seed )
{
    m_track = &track;
    m_mode = mode;
    m_difficulty = difficulty;
    m_seed = seed;
    m_rng.seed( seed );
    m_phase = PhaseE::COUNTDOWN;
    m_countdown = mode == ModeE::TRIAL ? 1.5f : 3.5f;
    m_time = 0;
    m_laps = std::max( 1, track.m_laps );
    m_round = 2;   // the first lap sorts the field, nobody goes yet
    m_truck = -1;
    m_half = 0;
    m_guard = 1;
    m_teamWon = 0;
    m_breakTime = -1.0f;
    m_share[0] = m_share[1] = m_left[0] = m_left[1] = 0.0f;
    m_crackTime = -1.0f;
    m_wetness = m_rain = m_fogAdd = 0.0f;   // the weather of the last race is over
    m_rainEnd = -1.0f;
    m_weatherTurned = false;
    if ( mode == ModeE::LAST ) m_laps = std::max( 2, (int)cars.size() );   // a lap to sort the field, then one car less with every lap
    m_cars.clear();
    m_bullets.clear();
    m_ruts.clear();
    m_dried.clear();
    m_rocks.clear();
    m_ropes.clear();
    m_moverCycle.clear();
    m_pieces.clear();
    m_ice.assign( track.m_ice.size(), Ice() );
    m_breaks.assign( mode == ModeE::TRIAL ? 0 : track.m_breaks.size(), Break() );   // against the clock every way is open
    m_rockets.clear();
    m_hazards.clear();
    m_pickups.clear();
    m_barrels.clear();
    m_finishOrder.clear();
    m_loose.clear();
    for ( size_t i = 0; i < track.m_loose.size(); ++i )
    {
        Loose l;
        l.m_spot = (int)i;
        l.m_pos = track.m_loose[i].m_pos;
        l.m_rot = track.m_loose[i].m_rot * Deg;
        m_loose.push_back( l );
    }
    auto grid = track.grid( (int)cars.size() );
    if ( mode == ModeE::HEIST )
        for ( size_t i = 0; i < cars.size(); ++i )
            if ( cars[i].m_escort )
            {
                // The money truck has a start of a few lengths, on the racing line.
                m_truck = (int)i;
                m_truckChasers = cars.size() - 1;
                TrackPos           tp = track.locate( grid[0].first, -1 );
                float              s = track.wrap( tp.m_s + 45.0f );
                const TrackSample &ts = track.sampleAt( s );
                std::rotate( grid.begin(), grid.begin() + ( grid.size() - 1 ), grid.end() );   // the others move up a place
                grid[0] = { track.pointAt( s, ts.m_line ), headingOf( ts.m_dir ) };
                if ( i > 0 ) std::rotate( grid.begin(), grid.begin() + 1, grid.begin() + i + 1 );
                break;
            }
    for ( size_t i = 0; i < cars.size(); ++i )
    {
        m_cars.push_back( prepare( cars[i], (int)i, grid[i].first, grid[i].second ) );
        if ( cars[i].m_boss ) bossInit( (int)i );
    }
    if ( mode == ModeE::CORTEGE )
    {
        for ( size_t i = 0; i < m_cars.size(); ++i )
            if ( m_cars[i].m_setup.m_escort ) m_truck = (int)i;
        grid = cortegeGrid();
        for ( size_t i = 0; i < m_cars.size(); ++i ) m_cars[i] = prepare( cars[i], (int)i, grid[i].first, grid[i].second );
    }
    if ( m_boss >= 0 ) bossMatch();
    for ( const PickupSpot &p : track.m_pickups )
        if ( !m_rules.m_unarmed || p.m_kind == "cash" || p.m_kind == "wrench" || p.m_kind == "nitro" ) m_pickups.push_back( { p.m_kind, p.m_pos, 0.0f, m_rng.range( 0, 6 ), p.m_air } );
    for ( const HazardSpot &h : track.m_hazards )
    {
        if ( h.m_kind == "barrel" )
        {
            m_barrels.push_back( { h.m_pos, 12.0f, false } );
            continue;
        }
        Hazard z;
        z.m_pos = h.m_pos;
        z.m_r = h.m_r;
        z.m_life = 1e9f;
        z.m_arm = 0.0f;
        if ( h.m_kind == "mine" )
        {
            z.m_kind = Hazard::MINE;
            z.m_damage = gearVal( GearE::MINE, []( const GearDef &g ) { return g.m_damage; }, 40.0f );
            z.m_radius = gearVal( GearE::MINE, []( const GearDef &g ) { return g.m_radius; }, 4.0f );
            z.m_r = 0.6f;
        }
        else
            z.m_kind = Hazard::OIL;
        m_hazards.push_back( z );
    }
    places();
}

void World::parade( const CarSetup &car )
{
    m_cars.clear();
    m_rules = HouseRules();
    m_truck = -1;
    m_cars.push_back( prepare( car, 0, { 0, 0 }, 0.0f ) );
}

Car World::prepare( const CarSetup &setup, int i, Vector2 at, float head )
{
    const DifficultyDef &dif = g_data.difficulty( m_difficulty );
    Car c;
    c.m_setup = setup;
    c.m_def = g_data.car( c.m_setup.m_car );
    if ( !c.m_def ) c.m_def = &fallbackCar();
    c.m_gun = g_data.gun( c.m_setup.m_gun.empty() ? c.m_def->m_gun : c.m_setup.m_gun );
    if ( !c.m_gun ) c.m_gun = &fallbackGun();
    CarStats st = carStats( c.m_setup );
    c.m_power = st.m_power;
    c.m_top = st.m_top;
    c.m_grip = st.m_grip * m_rules.m_grip;
    c.m_brakeF = st.m_brake;
    c.m_steerF = st.m_steer;
    c.m_offroad = st.m_offroad;
    c.m_maxHp = st.m_hp;
    // The money truck's armour goes by how many are after it, the hearse's is always the same.
    if ( i == m_truck ) c.m_maxHp = m_mode == ModeE::CORTEGE ? s_hearse * fieldArmor() : TruckHp * (float)( std::max<size_t>( 1, m_truckChasers ) );
    c.m_hp = c.m_maxHp * clampf( c.m_setup.m_hpShare, 0.05f, 1.0f );
    // A car that comes unrepaired has lost its panels already.
    static const int gone[PanelCount] = { 0, 3, 2, 1, 4, 5 };
    while ( c.m_partsLost < PanelCount && c.m_hp < PanelOff[c.m_partsLost] * c.m_maxHp ) c.m_panels |= 1 << gone[c.m_partsLost++];
    c.m_maxAmmo = c.m_ammo = m_rules.m_unarmed ? 0.0f : st.m_ammo;
    c.m_mass = st.m_mass > 0 ? st.m_mass : c.m_def->m_mass;
    c.m_slip = st.m_slip;
    c.m_len = c.m_def->m_length;
    c.m_wid = c.m_def->m_width;
    c.m_inertia = c.m_mass * ( c.m_len * c.m_len + c.m_wid * c.m_wid ) / 12.0f;
    if ( c.m_setup.m_player )
    {
        c.m_dmgTaken = dif.m_damageTaken;
        c.m_dmgDealt = dif.m_damageDealt;
    }
    else
    {
        // The computer's pace: the difficulty's share of the ideal, and its own skill.
        float k = dif.m_aiSpeed * ( 0.9f + 0.1f * c.m_setup.m_skill ) * c.m_setup.m_pace;
        c.m_power *= k;
        c.m_top *= 0.94f + 0.06f * k;
    }
    c.m_dmgTaken *= m_rules.m_hurt;
    for ( int r = 0; r < (int)RearE::COUNT; ++r ) c.m_rear[r] = c.m_setup.m_rear[r];
    c.m_rear[(int)RearE::MINE] += m_rules.m_unarmed ? 0 : c.m_def->m_mines;
    for ( int f = 0; f < (int)FrontE::COUNT; ++f ) c.m_front[f] = c.m_setup.m_front[f];
    if ( s_without & NO_NEW_GEAR ) c.m_front[(int)FrontE::HARPOON] = c.m_front[(int)FrontE::WREATH] = c.m_rear[(int)RearE::COFFIN] = 0;
    c.m_nitro = c.m_setup.m_nitro + c.m_def->m_nitro;
    c.m_pos = at;
    c.m_head = head;
    c.m_turret = c.m_turretHead = c.m_head;
    if ( !m_track ) return c;   // (a parade)
    TrackPos tp = m_track->locate( c.m_pos, -1 );
    c.m_hint = tp.m_i;
    c.m_s = tp.m_s;
    c.m_dist = m_track->delta( 0.0f, tp.m_s );
    c.m_ai.m_lane = c.m_ai.m_laneGoal = tp.m_lat - m_track->m_s[tp.m_i].m_line;
    c.m_ai.m_think = m_rng.range( 0.5f, 2.0f );
    return c;
}

void World::event( EvE type, int car, Vector2 pos, float power, int kind, int other, const std::string &text )
{
    Event e;
    e.m_type = type;
    e.m_car = car;
    e.m_other = other;
    e.m_pos = pos;
    e.m_power = power;
    e.m_kind = kind;
    e.m_text = text;
    m_events.push_back( e );
}

void World::step( const std::vector<CarInput> &inputs )
{
    m_events.clear();
    if ( m_phase == PhaseE::COUNTDOWN )
    {
        int before = (int)std::ceil( m_countdown - 0.5f );
        m_countdown -= Dt;
        int after = (int)std::ceil( m_countdown - 0.5f );
        if ( after != before && after >= 1 && after <= 3 ) event( EvE::COUNTDOWN, -1, { 0, 0 }, 1, after );
        for ( size_t i = 0; i < m_cars.size(); ++i )
        {
            // Revving on the grid.
            Car  &c = m_cars[i];
            float t = c.m_setup.m_human && i < inputs.size() ? inputs[i].m_throttle : m_rng.range( 0.2f, 0.7f );
            c.m_rpm += ( 0.15f + 0.7f * t - c.m_rpm ) * 0.1f;
            c.m_load = t;
        }
        if ( m_countdown <= 0.5f )
        {
            m_phase = PhaseE::RACE;
            event( EvE::GO, -1, { 0, 0 } );
        }
        return;
    }
    m_time += Dt;
    if ( m_phase == PhaseE::DONE ) m_doneTime += Dt;
    if ( m_rules.m_nitro > 0 && std::floor( m_time / m_rules.m_nitro ) > std::floor( ( m_time - Dt ) / m_rules.m_nitro ) )
        for ( Car &c : m_cars ) c.m_nitro = std::max( c.m_nitro, std::min( c.m_nitro + 1, 6 ) );
    for ( size_t i = 0; i < m_cars.size(); ++i )
    {
        Car     &c = m_cars[i];
        CarInput in = c.m_collected                                                  ? CarInput()
                      : c.m_setup.m_human && !c.m_finished && i < inputs.size() ? inputs[i]
                                                                                 : ai( (int)i );
        if ( !c.m_collected && !c.m_setup.m_human && c.m_setup.m_hands > 0 && !c.m_finished ) in = hands( (int)i, in );
        if ( m_noAi && !c.m_setup.m_human ) in = CarInput();
        else if ( c.m_stage >= 0 && c.racing() ) bossDrive( (int)i, in );
        if ( c.m_setup.m_gunner > 0 && c.racing() ) gunner( (int)i, in );
        if ( c.m_collected )
        {
            // Out: it rolls to a stop and waits for the hook.
            in.m_handbrake = true;
            c.m_vel = mul( c.m_vel, 0.975f );
            if ( c.m_tow < 0 && ( len( c.m_vel ) < 1.5f || m_time - c.m_outTime > 3.0f ) )
            {
                c.m_tow = 0.0f;
                c.m_towAt = c.m_pos;
            }
        }
        if ( c.m_setup.m_assist >= 2 && !c.m_finished && !c.m_wrecked ) in = brakeHelp( (int)i, in );
        stepCar( (int)i, in );
    }
    // Graves & Sons collect the wrecks (not in a derby, where they are the arena's furniture): the hook from their
    // airship comes down on it, holds it still, and lifts it away; then it is gone from the track.
    if ( m_mode != ModeE::DERBY )
        for ( size_t i = 0; i < m_cars.size(); ++i )
        {
            Car &c = m_cars[i];
            if ( !c.m_wrecked && !c.m_collected ) continue;
            if ( c.m_gone )
            {
                c.m_tow += Dt;
                continue;
            }
            if ( c.m_tow < 0 && c.m_wrecked && c.m_wreckTime > ( m_mode == ModeE::CORTEGE && (int)i != m_truck ? 1.2f : TowAfter ) )
            {
                c.m_tow = 0.0f;
                c.m_towAt = c.m_pos;
            }
            if ( c.m_tow < 0 ) continue;
            c.m_tow += Dt;
            c.m_pos = c.m_towAt;
            c.m_vel = { 0, 0 };
            c.m_yaw = 0;
            if ( c.m_tow >= TowLift )
            {
                c.m_gone = true;
                c.m_pos = { 1.0e6f + 100.0f * i, 1.0e6f };
            }
        }
    for ( size_t a = 0; a < m_cars.size(); ++a )
        for ( size_t b = a + 1; b < m_cars.size(); ++b ) collide( (int)a, (int)b );
    ropes();
    for ( size_t i = 0; i < m_cars.size(); ++i ) bomb( (int)i );
    bullets();
    rockets();
    hazards();
    lostThings();
    pickups();
    movers();
    venueThings();
    pieces();
    looseThings();
    for ( size_t i = 0; i < m_cars.size(); ++i ) style( (int)i );
    for ( size_t i = 0; i < m_cars.size(); ++i ) progress( (int)i );
    if ( m_phase == PhaseE::RACE ) rules();
    places();
    if ( m_phase == PhaseE::RACE )
    {
        int alive = 0, running = 0;
        for ( const Car &c : m_cars )
        {
            if ( !c.m_wrecked ) ++alive;
            if ( c.racing() && &c != ( m_truck >= 0 ? &m_cars[m_truck] : nullptr ) ) ++running;
        }
        bool done = m_mode == ModeE::DERBY ? alive <= 1 || m_time > 240.0f : m_mode == ModeE::CORTEGE ? m_teamWon > 0 : running == 0;
        if ( done )
        {
            m_phase = PhaseE::DONE;
            m_doneTime = 0;
        }
    }
}

bool World::humansDone() const
{
    if ( m_phase == PhaseE::DONE ) return true;
    if ( m_mode == ModeE::CORTEGE ) return false;   // a wreck comes back
    bool any = false;
    for ( const Car &c : m_cars )
        if ( c.m_setup.m_human )
        {
            any = true;
            if ( m_mode == ModeE::DERBY ? !c.m_wrecked : c.racing() ) return false;
        }
    return any;
}

void World::drive( int i, const CarInput &in )
{
    Car &c = m_cars[i];
    c.m_in = in;
    physics( c, in, Dt * 0.5f );
    physics( c, in, Dt * 0.5f );
}

void World::stepCar( int i, const CarInput &inRaw )
{
    Car     &c = m_cars[i];
    CarInput in = inRaw;
    bool     hornBefore = c.m_in.m_horn;
    c.m_in = in;
    if ( in.m_horn && !hornBefore ) event( EvE::HORN, i, c.m_pos );
    c.m_hitFlash = std::max( 0.0f, c.m_hitFlash - Dt * 4 );   // (a wreck's too: it stayed white)
    if ( !c.m_wrecked && ( c.m_gone || c.m_tow >= 0 ) ) return;   // collected: on the hook, or away
    if ( c.m_wrecked )
    {
        c.m_wreckTime += Dt;
        if ( c.m_gone || c.m_tow >= 0 ) return;   // on the hook, or away
        c.m_vel = mul( c.m_vel, c.m_tip && c.m_air ? 0.988f : 0.94f );   // (rolling over it goes on a good way)
        c.m_yaw *= c.m_tip && c.m_air ? 0.98f : 0.9f;
        c.m_pos = add( c.m_pos, mul( c.m_vel, Dt ) );
        c.m_head = wrapRad( c.m_head + c.m_yaw * Dt );
        walls( c, i );
        tumbleOn( i );
        vertical( i );
        c.m_rpm *= 0.95f;
        c.m_load = 0;
        c.m_skid = 0;
        c.m_firing = false;
        return;
    }
    if ( c.m_def->m_regen > 0 ) c.m_hp = std::min( c.m_maxHp, c.m_hp + c.m_def->m_regen * Dt );
    for ( float *t : { &c.m_oilSlip, &c.m_spiked, &c.m_smoked, &c.m_nitroTime, &c.m_dropTimer, &c.m_rocketTimer } )
        *t = std::max( 0.0f, *t - Dt );
    c.m_scrape = std::max( 0.0f, c.m_scrape - Dt * 6 );
    c.m_surface = spilled( c.m_pos, m_track->surfaceAt( c.m_pos, c.m_hint ) );
    {
        TrackPos           tp = m_track->locate( c.m_pos, c.m_hint );
        const TrackSample &t = m_track->m_s[tp.m_i];
        c.m_offRoad = tp.m_cut < 0 && std::fabs( tp.m_lat ) > t.m_half + 0.3f;
        c.m_cut = tp.m_cut;
    }
    draft( i );
    for ( int k = 0; k < 2; ++k )
    {
        physics( c, in, Dt * 0.5f );
        walls( c, i );
        obstacles( c, i );
        breakThrough( c, i );
    }
    tumbleOn( i );
    vertical( i );
    if ( c.m_tip )
    {
        // Nobody aims upside down.
        c.m_firing = false;
        return;
    }
    weapons( i, in );
}

float World::groundAt( Vector2 p, Vector2 &way ) const
{
    float g = m_track->rampAt( p, way );
    if ( g > 0 ) return g;
    for ( const MoverSpot &m : m_track->m_movers )
    {
        // A drawbridge on its way up or down: its leaves are ramps that meet in the middle.
        if ( m.m_kind != "drawbridge" ) continue;
        Vector2 d = sub( p, m.m_pos );
        float   half = m.m_len * 0.5f, u = dot( d, m.m_dir ), v = dot( d, m.m_right );
        if ( std::fabs( u ) >= half || std::fabs( v ) > m.m_half + 1.0f ) continue;
        float amount;
        if ( moverState( m, amount ) != 2 || amount <= 0 ) continue;
        float slope = std::tan( std::min( amount * 70.0f, 48.0f ) * Deg );
        way = mul( m.m_dir, u < 0 ? slope : -slope );
        return ( half - std::fabs( u ) ) * slope;
    }
    return 0.0f;
}

void World::vertical( int i )
{
    Car    &c = m_cars[i];
    Vector2 way = { 0, 0 };
    float   g = s_without & NO_RAMPS ? 0.0f : groundAt( c.m_pos, way );
    if ( !c.m_air )
    {
        float climb = g - c.m_y, v = len( c.m_vel );
        if ( climb > 0.6f && v > 4.0f )
        {
            // The side of a ramp or its high end: a wall. (A slow car shoved into it is heaved up instead: it must never
            // be held fast in there.)
            c.m_pos = sub( c.m_pos, mul( c.m_vel, Dt * 1.6f ) );
            c.m_vel = mul( c.m_vel, -0.25f );
            if ( v > 7.0f && !c.m_wrecked )
            {
                m_source = 3;
                damage( i, ( v - 7.0f ) * 0.5f, -1, c.m_pos );
                event( EvE::WALL, i, c.m_pos, v );
            }
            return;
        }
        if ( climb < -0.3f && c.m_vy > 1.0f )
        {
            // Over the edge.
            c.m_air = true;
            c.m_airTime = 0.0f;
            event( EvE::JUMP, i, c.m_pos, c.m_vy, 0 );
        }
        else
        {
            c.m_y = g;
            c.m_vy = dot( c.m_vel, way );
            c.m_vel = sub( c.m_vel, mul( way, 9.8f * Dt ) );   // uphill costs speed
            return;
        }
    }
    c.m_airTime += Dt;
    c.m_vy -= LeapFall * m_rules.m_fall * Dt;
    c.m_y += c.m_vy * Dt;
    // Down on another car's roof: bad for the roof.
    if ( c.m_vy < 0 && c.m_y > 0.4f && c.m_y < 1.7f && !c.m_tip )
        for ( size_t k = 0; k < m_cars.size(); ++k )
        {
            Car &o = m_cars[k];
            if ( (int)k == i || o.m_gone || o.m_y > c.m_y - 0.3f || dist2( o.m_pos, c.m_pos ) > 25.0f ) continue;
            Vector2 q = local( o, c.m_pos );
            if ( std::fabs( q.x ) > ( o.m_wid + c.m_wid ) * 0.5f || std::fabs( q.y ) > ( o.m_len + c.m_len ) * 0.42f ) continue;
            float hard = -c.m_vy;
            c.m_vy = 4.2f;
            if ( !o.m_wrecked )
            {
                m_source = 2;
                damage( (int)k, 22.0f + hard * 2.5f, i, c.m_pos );
                o.m_vel = mul( o.m_vel, 0.75f );
                if ( !c.m_wrecked ) applaud( i, StyleE::LANDED, 180.0f );
            }
            event( EvE::CRASH, i, c.m_pos, 12.0f + hard, 0, (int)k );
            return;
        }
    if ( c.m_y > g ) return;
    if ( c.m_tip )
    {
        tumbleLand( i, g );
        return;
    }
    // Down again: the springs take it, a heavy landing costs a little armour and some speed.
    float drop = -c.m_vy + dot( c.m_vel, way );
    c.m_y = g;
    c.m_vy = 0.0f;
    c.m_air = false;
    c.m_vel = mul( c.m_vel, 0.97f );
    c.m_yaw *= 0.5f;
    event( EvE::JUMP, i, c.m_pos, std::max( 0.0f, drop ), 1 );
    if ( !c.m_wrecked )
    {
        if ( drop > 7.5f )
        {
            m_source = 3;
            damage( i, ( drop - 7.5f ) * 1.5f, -1, c.m_pos );
        }
        if ( c.m_airTime > 0.45f ) applaud( i, StyleE::JUMP, 110.0f * std::min( c.m_airTime, 2.0f ) );
        // Landed across: the wheels bite, the car goes over them.
        float v = len( c.m_vel ), across = dot( c.m_vel, c.right() );
        if ( v > TripSpeed && drop > 3.0f && std::fabs( across ) > TripAcross * v ) tumble( i, mul( c.right(), across > 0 ? 1.0f : -1.0f ), 4.6f, -1 );
    }
}

void World::draft( int i )
{
    // The tow: close behind a car going the same way at speed, in its tracks. It builds up in about half a second and
    // tears off quicker; pulling out to pass keeps it for a moment.
    Car  &c = m_cars[i];
    float want = 0.0f;
    if ( m_mode != ModeE::DERBY && c.speed() > 14.0f && !c.m_offRoad )
        for ( size_t k = 0; k < m_cars.size(); ++k )
        {
            const Car &o = m_cars[k];
            if ( (int)k == i || o.m_wrecked || o.m_gone || o.speed() < 14.0f || dist2( o.m_pos, c.m_pos ) > 1000.0f ) continue;
            if ( dot( c.fwd(), o.fwd() ) < 0.85f ) continue;
            Vector2 q = local( o, c.m_pos );
            float   gap = -q.y - ( c.m_len + o.m_len ) * 0.5f;
            if ( gap < -0.5f || gap > DraftReach ) continue;
            float wide = 1.4f + gap * 0.06f, side = clampf( std::fabs( q.x ) / wide, 0, 1 );
            want = std::max( want, ( 1.0f - side * side ) * ( 1.0f - 0.7f * clampf( ( gap - 6.0f ) / ( DraftReach - 6.0f ), 0, 1 ) ) );
        }
    if ( !c.m_setup.m_human && !c.m_setup.m_player ) want *= DraftRivals;
    if ( s_without & NO_DRAFT ) want = 0;
    c.m_draft += ( want - c.m_draft ) * std::min( 1.0f, Dt * ( want > c.m_draft ? 2.2f : 1.6f ) );
}

void World::applaud( int i, StyleE what, float points, const std::string &thing )
{
    Car &c = m_cars[i];
    if ( !( c.m_setup.m_human || c.m_setup.m_player ) || m_mode == ModeE::TRIAL || c.m_wrecked || c.m_finished ) return;
    // Tricks close together make a chain, each one worth more; the same trick again is old hat.
    bool again = c.m_chainTime > 0 && c.m_lastTrick == (int)what;
    if ( c.m_chainTime <= 0 ) c.m_chain = 1.0f;
    else if ( !again ) c.m_chain = std::min( 5.0f, c.m_chain + 0.5f );
    c.m_chainTime = ChainHold;
    c.m_lastTrick = (int)what;
    points *= c.m_chain * ( again ? 0.5f : 1.0f );
    c.m_pot += points;
    event( EvE::STYLE, i, c.m_pos, points, (int)what, -1, thing );
}

void World::style( int i )
{
    Car &c = m_cars[i];
    if ( !( c.m_setup.m_human || c.m_setup.m_player ) || m_mode == ModeE::TRIAL || c.m_wrecked || c.m_finished ) return;
    c.m_chainTime = std::max( 0.0f, c.m_chainTime - Dt );
    // A slide: the longer and the faster the better, paid when the tyres have held again for a moment.
    float sp = len( c.m_vel ), across = std::fabs( dot( c.m_vel, c.right() ) );
    if ( sp > 12.0f && across > 3.5f && c.m_oilSlip <= 0 && m_time - c.m_lastHitTime > 0.6f )
    {
        c.m_driftPts += Dt * 60.0f * clampf( sp / 25.0f, 0.5f, 1.4f ) * clampf( across / 6.0f, 0.4f, 1.3f );
        c.m_driftGap = 0.0f;
    }
    else if ( c.m_driftPts > 0 )
    {
        c.m_driftGap += Dt;
        if ( c.m_driftGap > 0.35f )
        {
            if ( c.m_driftPts >= 25.0f ) applaud( i, StyleE::DRIFT, std::min( c.m_driftPts, 150.0f ) );
            c.m_driftPts = c.m_driftGap = 0.0f;
        }
    }
    // A near miss: past another car (a wreck, too) with a hand's breadth between the doors and no touch.
    for ( size_t k = 0; k < m_cars.size() && k < c.m_passed.size(); ++k )
    {
        const Car &o = m_cars[k];
        if ( (int)k == i ) continue;
        float ahead = 1e9f;
        if ( !o.m_gone && dist2( o.m_pos, c.m_pos ) < 400.0f )
        {
            Vector2 q = local( c, o.m_pos );
            ahead = q.y;
            float before = c.m_passed[k], rel = len( sub( c.m_vel, o.m_vel ) );
            float side = std::fabs( q.x ) - ( c.m_wid + o.m_wid ) * 0.5f;
            if ( before > 0.0f && before < 1e8f && ahead <= 0.0f && rel > 8.0f && sp > 12.0f && side > -0.2f && side < 1.1f &&
                 m_time - c.m_touched[k] > 1.0f )
                applaud( i, StyleE::NEAR_MISS, 30.0f + 2.5f * std::min( rel, 30.0f ) );
        }
        c.m_passed[k] = ahead;
    }
}

void World::physics( Car &c, const CarInput &in, float dt )
{
    if ( c.m_air )
    {
        // In the air nothing holds: the car flies on as it left, the driver only turns the nose a little.
        c.m_yaw += ( clampf( in.m_steer, -1, 1 ) * 0.8f - c.m_yaw ) * std::min( 1.0f, dt * 1.5f );
        c.m_head = wrapRad( c.m_head + c.m_yaw * dt );
        c.m_pos = add( c.m_pos, mul( c.m_vel, dt ) );
        c.m_skid = c.m_gripUse = 0.0f;
        c.m_brakeLight = c.m_reverseLight = 0.0f;
        c.m_rpm += ( ( in.m_throttle > 0.1f ? 1.0f : 0.5f ) - c.m_rpm ) * std::min( 1.0f, dt * 8 );
        c.m_load = in.m_throttle;
        c.m_lean *= std::max( 0.0f, 1.0f - dt * 2.0f );
        c.m_wheelTurn += ( in.m_throttle > 0.1f ? 40.0f : 15.0f ) * dt / 0.33f;
        return;
    }
    Vector2 f = c.fwd(), r = c.right();
    float   vl = dot( c.m_vel, f ), vlat = dot( c.m_vel, r );
    float   gS = surfaceGrip( c.m_surface );
    float firm = 0.0f;
    if ( surfaceLoose( c.m_surface ) )
    {
        firm = c.m_cut < 0 && c.m_hint >= 0 ? rut( c.m_hint, c.m_lat ) : 0.0f;
        gS = std::min( 1.05f, gS * c.m_offroad * ( 1.0f + RutGrip * firm ) );
    }
    else gS *= 1.0f - WetGrip * ( c.m_cut < 0 ? wetAt( c.m_hint, c.m_lat ) : m_wetness );   // rain that came during the race
    if ( c.m_oilSlip > 0 ) gS *= 0.18f;
    if ( c.m_spiked > 0 ) gS *= 0.55f;
    float drag = surfaceDrag( c.m_surface ) * ( 1.0f - 0.3f * firm ) + ( c.m_spiked > 0 ? 0.12f : 0.0f );
    bool  nitro = c.m_nitroTime > 0;
    float top = c.m_top * c.m_hunt * ( nitro ? 1.18f : 1.0f ) * ( c.m_spiked > 0 ? 0.8f : 1.0f ) * ( 1.0f + DraftTop * c.m_draft );
    float a = 0;
    float thr = clampf( in.m_throttle, 0, 1 ), brk = clampf( in.m_brake, 0, 1 );
    float sp = std::fabs( vl );
    int   row = tyreRow( c );
    // The tyres: the most they hold sideways (a tuned engine on full throttle pushes the rear out; lift off and it
    // bites again) and how quickly they swing the path round to the nose. The handbrake lets the rear go.
    if ( c.m_wheelOff >= 0 ) gS *= WheelGrip, top *= WheelTop;
    float hold = LatAccel * TyreHold[row] * c.m_grip * ( 0.4f + 0.6f * std::max( 1.0f, c.m_hunt ) ) * gS * ( in.m_handbrake ? 0.35f : 1.0f );
    float bite = TyreBite[row] * std::min( gS, 1.0f ) * ( in.m_handbrake ? 0.35f : 1.0f );
    if ( c.m_slip > 0 )
    {
        float lost = 1.0f - c.m_slip * thr * clampf( sp / std::max( 1.0f, c.m_top ), 0.3f, 1.0f );
        hold *= lost;
        bite *= lost;
    }
    // Full lock: the nose turns at nearly the same rate at any speed (below), and steering held for more turn than the
    // tyres carry at this speed scrubs, as a real car ploughs: the car slows (and the drive slips) until the turn fits,
    // instead of drawing wide circles or asking for the brake long before the bend. A turn the grip carries costs
    // nothing, and short taps barely count (m_lock follows the steering over a quarter of a second: measured on the
    // wheels of a tenth of a second ago, a person's tapping hands lost the final against Graves for ever). The tyres
    // scrub no harder than they grip: on ice the car slides on instead.
    float scrub = 0, lockUse = 0;
    if ( !in.m_handbrake && sp > 4 )
    {
        float asked = c.m_lock * fullLock( c, sp );
        float carry = hold / sp;
        lockUse = asked / std::max( carry, 1e-3f );
        if ( asked > carry )
        {
            scrub = ( asked - carry ) / asked;
            a -= ( vl > 0 ? 1.0f : -1.0f ) * std::min( { sp / dt, Scrub * ( asked - carry ) * sp, ScrubMost * hold } );
        }
    }
    if ( thr > 0 )
    {
        if ( vl < -0.5f )
            a += c.m_brakeF * BrakeAccel * thr;
        else
            a += c.m_power * c.m_hunt * thr * std::max( 0.0f, 1.0f - ( vl / top ) * ( vl / top ) ) *
                 ( 0.55f + 0.45f * std::min( gS, 1.0f ) ) * ( 1.0f - ScrubDrive * scrub );
    }
    if ( nitro )
    {
        float boost = gearVal( GearE::NITRO, []( const GearDef &g ) { return g.m_boost; }, 12.0f );
        a += boost * std::max( 0.0f, 1.0f - std::pow( std::max( vl, 0.0f ) / top, 4.0f ) );
    }
    if ( brk > 0 )
    {
        if ( vl > 0.5f )
            a -= c.m_brakeF * BrakeAccel * brk * ( 0.45f + 0.55f * std::min( gS, 1.0f ) );
        else
        {
            float rtop = top * 0.35f;
            a -= c.m_power * 0.6f * brk * std::max( 0.0f, 1.0f - ( vl / rtop ) * ( vl / rtop ) );
        }
    }
    a -= vl * ( 0.035f + drag );
    if ( thr <= 0 && brk <= 0 ) a -= ( vl > 0 ? 1.0f : -1.0f ) * std::min( std::fabs( vl ) / dt, 1.4f );
    if ( in.m_handbrake ) a -= ( vl > 0 ? 1.0f : -1.0f ) * std::min( std::fabs( vl ) / dt, 3.5f );
    vl += a * dt;
    // The path follows the nose as quickly as the tyres bite, at most as hard as they hold: a turn within the grip
    // leaves a small slip that settles at once; beyond it the car slides, and the slide scrubs speed too.
    float pull = std::fabs( vlat ) * ( 1.0f - std::exp( -bite * dt ) );
    float used = bite * std::fabs( vlat ) / std::max( hold, 0.1f );   // the share of the grip the slip asks for
    // How close the tyres are to their limit (the warning before they slide): the slip's share (it squeals from 0.9)
    // or the turn the steering asks against what they carry (it scrubs from 1).
    float gripUse = std::max( used / 0.9f, lockUse );
    c.m_gripUse += ( gripUse - c.m_gripUse ) * std::min( 1.0f, dt * 10 );
    float dl = std::min( pull, hold * dt );
    vlat -= vlat > 0 ? dl : -dl;
    sp = std::fabs( vl );
    float spin = ( thr > 0.9f && vl < 12.0f && vl > -1 && gS < 0.95f ) ? 0.5f : 0.0f;
    float skid = clampf( ( used - 0.9f ) * 2.0f, 0, 1 ) + clampf( scrub * 1.5f, 0, 1 ) * clampf( sp / 15.0f, 0, 1 ) +
                 spin + ( in.m_handbrake && sp > 6 ? 0.6f : 0.0f );
    if ( brk > 0.6f && vl > 18 && gS < 0.9f ) skid += 0.3f;
    c.m_skid += ( clampf( skid, 0, 1 ) - c.m_skid ) * std::min( 1.0f, dt * 12 );
    c.m_vel = add( mul( f, vl ), mul( r, vlat ) );
    // Steering: full lock turns the nose at nearly the same rate at any speed (a little calmer at full speed); the
    // tyres decide how the path follows (above). The nose swings back to the path by itself while the slide is not
    // held, as a real car's front wheels straighten it: with the assist firmly, so a slide settles as soon as the key
    // is let go. The handbrake lets the rear swing out.
    float dir = vl >= -0.3f ? 1.0f : -1.0f;
    float target = clampf( in.m_steer, -1, 1 ) * fullLock( c, sp ) * dir * ( in.m_handbrake ? 1.5f : 1.0f );
    // On three wheels it pulls to the side that scrapes, the harder the faster.
    if ( c.m_wheelOff >= 0 ) target += ( c.m_wheelOff & 1 ? 1.0f : -1.0f ) * WheelPull * clampf( vl / 18.0f, 0, 1.2f );
    if ( !in.m_handbrake && vl > 2 ) target += TyreAlign[row] * std::min( gS, 1.0f ) * std::atan2( vlat, vl );
    float resp = clampf( dt * 9.0f * ( 0.35f + 0.65f * std::min( gS, 1.0f ) ), 0, 1 );
    c.m_yaw += ( target - c.m_yaw ) * resp;
    c.m_head = wrapRad( c.m_head + c.m_yaw * dt );
    c.m_pos = add( c.m_pos, mul( c.m_vel, dt ) );
    // What it feels like.
    c.m_steerVis += ( in.m_steer - c.m_steerVis ) * std::min( 1.0f, dt * 10 );
    c.m_lock += ( std::fabs( clampf( in.m_steer, -1, 1 ) ) - c.m_lock ) * std::min( 1.0f, dt * LockRate );
    c.m_wheelTurn += vl * dt / 0.33f;
    c.m_lean += ( clampf( vl * c.m_yaw / 18.0f, -1, 1 ) - c.m_lean ) * std::min( 1.0f, dt * 6 );
    c.m_pitch += ( clampf( -a / 20.0f, -1, 1 ) - c.m_pitch ) * std::min( 1.0f, dt * 6 );
    c.m_throttle = thr;
    c.m_brakeLight = brk > 0.1f && vl > 0.5f ? 1.0f : 0.0f;
    c.m_reverseLight = brk > 0.1f && vl < -0.3f ? 1.0f : 0.0f;
    // The engine: five gears over the top speed, the revs falling at each change.
    float share = clampf( std::fabs( vl ) / std::max( 1.0f, c.m_top ), 0, 1.2f );
    int   gear = std::clamp( 1 + (int)( share * 5.0f ), 1, 5 );
    float inGear = share * 5.0f - ( gear - 1 );
    float rpm = gear == 1 ? 0.15f + 0.8f * clampf( inGear, 0, 1 ) : 0.45f + 0.5f * clampf( inGear, 0, 1 );
    if ( spin > 0 || ( c.m_skid > 0.5f && thr > 0.5f ) ) rpm = std::min( 1.0f, rpm + 0.25f );
    if ( thr > 0.1f && sp < 1.0f ) rpm = std::max( rpm, 0.2f + 0.3f * thr );
    c.m_gear = gear;
    c.m_rpm += ( rpm - c.m_rpm ) * std::min( 1.0f, dt * 14 );
    c.m_load += ( std::max( thr, nitro ? 1.0f : 0.0f ) - c.m_load ) * std::min( 1.0f, dt * 10 );
}

CarInput World::hands( int i, const CarInput &want )
{
    // A person at a keyboard (the career's test driver, docs/DESIGN.md "Balance"): the hands follow the eyes late (a
    // practised driver sees the corners coming, so less than a reaction time; a beginner the whole of it), the keys
    // know only full lock or nothing (tapped out in tenths of a second, a little too much), the pedals only all or
    // nothing.
    Car     &c = m_cars[i];
    AiState &a = c.m_ai;
    float    h = clampf( c.m_setup.m_hands, 0, 1 );
    int      lag = 4 + (int)std::lround( h * 8 );   // 0.07 .. 0.2 s
    a.m_late[a.m_lateAt % 32] = want;
    ++a.m_lateAt;
    CarInput in = a.m_lateAt > lag ? a.m_late[( a.m_lateAt - 1 - lag ) % 32] : CarInput();
    if ( a.m_tapLeft <= 0 )
    {
        a.m_tapOwed = a.m_tapOwed * 0.7f + clampf( in.m_steer * ( 1.0f + 0.35f * h ), -1, 1 );
        a.m_tapOut = a.m_tapOwed >= 0.5f ? 1.0f : a.m_tapOwed <= -0.5f ? -1.0f : 0.0f;
        a.m_tapOwed -= a.m_tapOut;
        a.m_tapLeft = 6;
    }
    --a.m_tapLeft;
    in.m_steer = a.m_tapOut;
    in.m_throttle = in.m_throttle >= 0.5f ? 1.0f : 0.0f;
    in.m_brake = in.m_brake > 0.15f ? 1.0f : 0.0f;
    return in;
}

void World::walls( Car &c, int i )
{
    Vector2 f = c.fwd(), r = c.right();
    float   hl = c.m_len * 0.5f * 0.94f, hw = c.m_wid * 0.5f * 0.95f;
    const Vector2 pts[8] = { { hw, hl }, { -hw, hl }, { hw, -hl }, { -hw, -hl }, { hw, 0 }, { -hw, 0 }, { 0, hl }, { 0, -hl } };
    float invM = 1.0f / ( c.m_mass * ( c.m_wrecked ? 2.5f : 1.0f ) ), invI = 1.0f / ( c.m_inertia * ( c.m_wrecked ? 2.5f : 1.0f ) );
    for ( const Vector2 &q : pts )
    {
        Vector2 rc = add( mul( r, q.x ), mul( f, q.y ) );
        Vector2 p = add( c.m_pos, rc );
        Vector2 push;
        float   ex = m_track->outside( p, push );
        if ( ex <= 0 ) continue;
        c.m_pos = add( c.m_pos, mul( push, ex ) );
        Vector2 vc = add( c.m_vel, mul( perp( rc ), c.m_yaw ) );
        float   vn = dot( vc, push );
        if ( vn >= 0 ) continue;
        float rn = cross( rc, push );
        float j = -( 1.0f + 0.15f ) * vn / ( invM + rn * rn * invI );
        c.m_vel = add( c.m_vel, mul( push, j * invM ) );
        c.m_yaw += rn * j * invI;
        Vector2 t = perp( push );
        float   vt = dot( vc, t );
        float   rt = cross( rc, t );
        float   jt = clampf( -vt / ( invM + rt * rt * invI ), -0.3f * j, 0.3f * j );
        c.m_vel = add( c.m_vel, mul( t, jt * invM ) );
        c.m_yaw += rt * jt * invI;
        if ( std::fabs( vt ) > 3 ) c.m_scrape = 1.0f;
        float impact = -vn;
        if ( impact > ( c.m_tip ? 12.0f : 7.0f ) && !c.m_wrecked )
        {
            m_source = 3;
            damage( i, ( impact - 7.0f ) * 0.8f, -1, p );
            event( EvE::WALL, i, p, impact );
        }
        else if ( std::fabs( vt ) > 6 && m_rng.chance( 0.2f ) )
            event( EvE::SCRAPE, i, p, std::fabs( vt ) );
    }
}

void World::obstacles( Car &c, int i )
{
    if ( c.m_y > 1.1f ) return;   // over it
    Vector2 f = c.fwd(), r = c.right();
    float   hl = c.m_len * 0.5f, hw = c.m_wid * 0.5f;
    auto resolve = [&]( Vector2 o, float rad ) {
        if ( dist2( o, c.m_pos ) > ( rad + hl + 1 ) * ( rad + hl + 1 ) ) return false;
        // The point of the car's box nearest the obstacle (not only its corners and the middles of its sides: a post
        // between them went into the car and held it fast, the computer drivers backing out and in for ever).
        Vector2 q = local( c, o );
        Vector2 k = { clampf( q.x, -hw, hw ), clampf( q.y, -hl, hl ) };
        Vector2 out;   // from the obstacle towards the car, in the car's frame
        float   d;
        if ( std::fabs( q.x ) < hw && std::fabs( q.y ) < hl )
        {
            // Its centre inside the box: out across the nearest side.
            float ex = hw - std::fabs( q.x ), ey = hl - std::fabs( q.y );
            if ( ex < ey )
            {
                k = { q.x > 0 ? hw : -hw, q.y };
                out = { q.x > 0 ? -1.0f : 1.0f, 0 };
                d = -( ex + rad );
            }
            else
            {
                k = { q.x, q.y > 0 ? hl : -hl };
                out = { 0, q.y > 0 ? -1.0f : 1.0f };
                d = -( ey + rad );
            }
        }
        else
        {
            Vector2 dk = sub( k, q );
            float   dl = len( dk );
            d = dl - rad;
            if ( d >= 0 ) return false;
            out = mul( dk, 1.0f / std::max( dl, 1e-4f ) );
        }
        Vector2 rc = add( mul( r, k.x ), mul( f, k.y ) );
        Vector2 push = add( mul( r, out.x ), mul( f, out.y ) );
        c.m_pos = add( c.m_pos, mul( push, -d ) );
        Vector2 p = add( c.m_pos, rc );
        Vector2 vc = add( c.m_vel, mul( perp( rc ), c.m_yaw ) );
        float   vn = dot( vc, push );
        if ( vn >= 0 ) return true;
        float invM = 1.0f / c.m_mass, invI = 1.0f / c.m_inertia, rn = cross( rc, push );
        float j = -1.2f * vn / ( invM + rn * rn * invI );
        c.m_vel = add( c.m_vel, mul( push, j * invM ) );
        c.m_yaw += rn * j * invI;
        if ( -vn > 7.0f && !c.m_wrecked )
        {
            m_source = 3;
            damage( i, ( -vn - 7.0f ) * 0.8f, -1, p );
            event( EvE::WALL, i, p, -vn );
        }
        return true;
    };
    for ( const ObstacleSpot &o : m_track->m_obstacles ) resolve( o.m_pos, o.m_r );
    for ( const Rock &rock : m_rocks )
        if ( rock.m_age >= 0 ) resolve( rock.m_pos, rock.m_r );
    for ( Barrel &b : m_barrels )
        if ( !b.m_gone && resolve( b.m_pos, 0.6f ) && !c.m_wrecked )
        {
            b.m_gone = true;
            event( EvE::BARREL, i, b.m_pos );
            explode( b.m_pos, 7.0f, 35.0f, i );
        }
    // The shoulders' small things: knocked flying, the car hardly slowed.
    for ( Loose &l : m_loose )
    {
        if ( l.m_gone ) continue;
        const LooseSpot &sp = m_track->m_loose[l.m_spot];
        float            reach = sp.m_r + hl + 0.3f;
        if ( dist2( l.m_pos, c.m_pos ) > reach * reach ) continue;
        Vector2 q = local( c, l.m_pos );
        if ( std::fabs( q.x ) > hw + sp.m_r * 0.7f || std::fabs( q.y ) > hl + sp.m_r * 0.7f ) continue;
        Vector2 rel = sub( c.m_vel, l.m_vel );
        if ( len( rel ) < 1.2f && l.m_hit ) continue;
        const bool first = !l.m_hit;
        knock( l, c.m_vel, norm( sub( l.m_pos, c.m_pos ) ), i );
        c.m_vel = mul( c.m_vel, sp.m_smash && first ? sp.m_smash->m_slow : 0.985f );
        if ( first && sp.m_smash && sp.m_smash->m_points > 0 ) applaud( i, StyleE::SMASHED, sp.m_smash->m_points, sp.m_model );
    }
}

void World::knock( Loose &l, Vector2 vel, Vector2 away, int by )
{
    const LooseSpot &sp = m_track->m_loose[l.m_spot];
    float            v = len( vel );
    l.m_vel = add( mul( vel, m_rng.range( 1.0f, 1.3f ) ), mul( away, 1.5f + v * 0.25f ) );
    l.m_spin = m_rng.range( -9.0f, 9.0f );
    l.m_vy = std::max( l.m_vy, std::min( 6.0f, v * 0.2f ) * ( sp.m_kind == 1 ? 0.4f : 1.0f ) );
    if ( !l.m_hit )
    {
        l.m_hit = true;
        l.m_fallDir = len( l.m_vel ) > 0.1f ? norm( l.m_vel ) : away;
        if ( sp.m_kind == 1 && sp.m_smash ) l.m_rot = headingOf( l.m_fallDir ), l.m_spin = 0.0f;   // a round bale runs straight
        // A snowman: a cloud of snow; a market stall: planks and melons.
        if ( sp.m_kind == 2 || ( sp.m_kind == 4 && ( !sp.m_smash || sp.m_smash->m_left.empty() ) ) ) l.m_gone = true;
        event( EvE::LOOSE, by, l.m_pos, v, sp.m_kind, l.m_spot, sp.m_model );
    }
}

void World::looseThings()
{
    for ( Loose &l : m_loose )
    {
        if ( !l.m_hit || l.m_gone ) continue;
        const LooseSpot &sp = m_track->m_loose[l.m_spot];
        if ( sp.m_kind == 5 && !l.m_tip )
        {
            // On its wheels: it turns the way it runs, and falls over when a wall stops it.
            float want = headingOf( l.m_vel ), off = std::remainder( want - l.m_rot, 2 * Pi );
            if ( dot( l.m_vel, l.m_vel ) > 1.0f ) l.m_rot += off * std::min( 1.0f, Dt * 4.0f );
        }
        else if ( sp.m_kind != 1 )
            l.m_fall = std::min( 1.0f, l.m_fall + Dt * 5.0f );
        if ( l.m_y > 0 || l.m_vy > 0 )
        {
            l.m_vy -= 9.81f * Dt;
            l.m_y += l.m_vy * Dt;
            if ( l.m_y <= 0 )
            {
                l.m_y = 0;
                l.m_vy = l.m_vy < -2.0f ? -l.m_vy * 0.3f : 0.0f;   // a bounce
            }
        }
        float sp2 = dot( l.m_vel, l.m_vel );
        if ( sp2 < 0.0025f && l.m_y <= 0 )
        {
            l.m_vel = { 0, 0 };
            continue;
        }
        l.m_pos = add( l.m_pos, mul( l.m_vel, Dt ) );
        if ( sp.m_kind == 5 ) rollThrough( l );
        l.m_rot += l.m_spin * Dt;
        l.m_roll += std::sqrt( sp2 ) * Dt / std::max( 0.2f, sp.m_r );
        if ( l.m_y <= 0 )
        {
            // Rolling things roll on, the rest scrape to a stop.
            float drag = sp.m_kind == 1 ? 0.6f : sp.m_kind == 5 && !l.m_tip ? 0.45f : 2.6f;
            l.m_vel = mul( l.m_vel, std::max( 0.0f, 1.0f - Dt * drag ) );
            l.m_spin *= std::max( 0.0f, 1.0f - Dt * 2.5f );
        }
        // The walls send them back.
        Vector2 push;
        float   ex = m_track->outside( l.m_pos, push );
        if ( ex > -0.2f )
        {
            l.m_pos = add( l.m_pos, mul( push, ex + 0.2f ) );
            float vn = dot( l.m_vel, push );
            if ( vn < 0 ) l.m_vel = sub( l.m_vel, mul( push, vn * 1.5f ) );
            if ( vn < -3.0f ) l.m_tip = true;
        }
    }
}

void World::collide( int ia, int ib )
{
    Car &A = m_cars[ia], &B = m_cars[ib];
    if ( dist2( A.m_pos, B.m_pos ) > 64.0f || m_time < A.m_ghostUntil || m_time < B.m_ghostUntil ) return;
    if ( std::fabs( A.m_y - B.m_y ) > 0.9f ) return;   // one flies over the other
    Vector2 fa = A.fwd(), ra = A.right(), fb = B.fwd(), rb = B.right();
    Vector2 d = sub( B.m_pos, A.m_pos );
    float   ha = A.m_len * 0.5f, wa = A.m_wid * 0.5f, hb = B.m_len * 0.5f, wb = B.m_wid * 0.5f;
    Vector2 axes[4] = { fa, ra, fb, rb };
    float   best = 1e9f;
    Vector2 n = { 1, 0 };
    for ( Vector2 ax : axes )
    {
        float pa = ha * std::fabs( dot( fa, ax ) ) + wa * std::fabs( dot( ra, ax ) );
        float pb = hb * std::fabs( dot( fb, ax ) ) + wb * std::fabs( dot( rb, ax ) );
        float dd = dot( d, ax );
        float ov = pa + pb - std::fabs( dd );
        if ( ov <= 0 ) return;
        if ( ov < best )
        {
            best = ov;
            n = dd >= 0 ? ax : mul( ax, -1.0f );
        }
    }
    if ( ib < (int)A.m_touched.size() ) A.m_touched[ib] = m_time;
    if ( ia < (int)B.m_touched.size() ) B.m_touched[ia] = m_time;
    // A wreath with a burning fuse goes over to whoever is touched.
    if ( ( A.m_bomb > 0 ) != ( B.m_bomb > 0 ) )
    {
        int  from = A.m_bomb > 0 ? ia : ib, to = A.m_bomb > 0 ? ib : ia;
        Car &f = m_cars[from];
        if ( !m_cars[to].m_wrecked && m_time - f.m_bombPass > 0.7f && f.m_bombHops < 3 )
        {
            // Whoever hands it on takes the credit; at least a second and a half is left to the next one.
            stick( to, from, std::max( 1.5f, f.m_bomb ) );
            m_cars[to].m_bombHops = f.m_bombHops + 1;
            f.m_bomb = 0;
            f.m_bombPass = m_time;
            event( EvE::WREATH, to, m_cars[to].m_pos, 1, 3, from );
            applaud( from, StyleE::PASSED_ON, 120.0f );
        }
    }
    // The contact: between B's corner deepest in A and A's corner deepest in B.
    auto corner = [&]( const Car &c, Vector2 f, Vector2 r, float h, float w, float sign ) {
        Vector2 bestC = c.m_pos;
        float   bestD = 1e9f;
        for ( float sx : { -1.0f, 1.0f } )
            for ( float sy : { -1.0f, 1.0f } )
            {
                Vector2 p = add( c.m_pos, add( mul( f, sy * h ), mul( r, sx * w ) ) );
                float   v = dot( p, n ) * sign;
                if ( v < bestD )
                {
                    bestD = v;
                    bestC = p;
                }
            }
        return bestC;
    };
    Vector2 cp = mul( add( corner( B, fb, rb, hb, wb, 1.0f ), corner( A, fa, ra, ha, wa, -1.0f ) ), 0.5f );
    float   mA = A.m_mass * ( A.m_wrecked ? 2.5f : 1.0f ), mB = B.m_mass * ( B.m_wrecked ? 2.5f : 1.0f );
    float   imA = 1.0f / mA, imB = 1.0f / mB, iiA = 1.0f / ( A.m_inertia * mA / A.m_mass ), iiB = 1.0f / ( B.m_inertia * mB / B.m_mass );
    A.m_pos = sub( A.m_pos, mul( n, best * imA / ( imA + imB ) ) );
    B.m_pos = add( B.m_pos, mul( n, best * imB / ( imA + imB ) ) );
    Vector2 rA = sub( cp, A.m_pos ), rB = sub( cp, B.m_pos );
    Vector2 vA = add( A.m_vel, mul( perp( rA ), A.m_yaw ) ), vB = add( B.m_vel, mul( perp( rB ), B.m_yaw ) );
    float   vrel = dot( sub( vB, vA ), n );
    if ( vrel >= 0 ) return;
    float cnA = cross( rA, n ), cnB = cross( rB, n );
    float k = imA + imB + cnA * cnA * iiA + cnB * cnB * iiB;
    float j = -( 1.0f + 0.25f ) * vrel / k;
    A.m_vel = sub( A.m_vel, mul( n, j * imA ) );
    A.m_yaw -= cnA * j * iiA;
    B.m_vel = add( B.m_vel, mul( n, j * imB ) );
    B.m_yaw += cnB * j * iiB;
    Vector2 t = perp( n );
    float   vt = dot( sub( vB, vA ), t );
    float   ctA = cross( rA, t ), ctB = cross( rB, t );
    float   jt = clampf( -vt / ( imA + imB + ctA * ctA * iiA + ctB * ctB * iiB ), -0.3f * j, 0.3f * j );
    A.m_vel = sub( A.m_vel, mul( t, jt * imA ) );
    A.m_yaw -= ctA * jt * iiA;
    B.m_vel = add( B.m_vel, mul( t, jt * imB ) );
    B.m_yaw += ctB * jt * iiB;
    float impact = -vrel;
    if ( impact < m_rules.m_soft ) return;
    float base = ( impact - m_rules.m_soft ) * 0.8f * m_rules.m_bump;
    bool  frontA = dot( fa, n ) > 0.6f, frontB = dot( fb, mul( n, -1.0f ) ) > 0.6f;
    float ramMult = gearVal( GearE::RAM, []( const GearDef &g ) { return g.m_mult; }, 2.0f );
    float ramSelf = gearVal( GearE::RAM, []( const GearDef &g ) { return g.m_self; }, 0.5f );
    float toB = base * 2.0f * A.m_mass / ( A.m_mass + B.m_mass ) * ( frontA && A.m_setup.m_ram ? ramMult : 1.0f ) *
                ( frontB ? ( B.m_setup.m_ram ? ramSelf : 0.7f ) : 1.0f ) * B.m_def->m_ramproof;
    float toA = base * 2.0f * B.m_mass / ( A.m_mass + B.m_mass ) * ( frontB && B.m_setup.m_ram ? ramMult : 1.0f ) *
                ( frontA ? ( A.m_setup.m_ram ? ramSelf : 0.7f ) : 1.0f ) * A.m_def->m_ramproof;
    m_source = 2;
    if ( !A.m_wrecked ) damage( ia, toA, B.m_wrecked ? -1 : ib, cp );
    m_source = 2;
    if ( !B.m_wrecked ) damage( ib, toB, A.m_wrecked ? -1 : ia, cp );
    // A wreck still burning: the fire jumps over.
    m_source = 5;
    if ( A.m_wrecked && A.m_wreckTime < 25.0f && !B.m_wrecked ) damage( ib, 4.0f, -1, cp );
    if ( B.m_wrecked && B.m_wreckTime < 25.0f && !A.m_wrecked ) damage( ia, 4.0f, -1, cp );
    event( EvE::CRASH, ia, cp, impact, 0, ib );
    // Rammed hard into the side: over its far wheels.
    if ( impact > TipRam )
    {
        if ( !B.m_wrecked && frontA && std::fabs( dot( rb, n ) ) > 0.75f && m_rng.chance( 0.65f ) ) tumble( ib, n, 3.6f + 0.09f * impact, ia );
        if ( !A.m_wrecked && frontB && std::fabs( dot( ra, n ) ) > 0.75f && m_rng.chance( 0.65f ) ) tumble( ia, mul( n, -1.0f ), 3.6f + 0.09f * impact, ib );
    }
    if ( impact > 9.0f )
    {
        if ( frontA && !frontB && !B.m_wrecked ) applaud( ia, StyleE::RAM, std::min( 120.0f, impact * 5.0f ) );
        if ( frontB && !frontA && !A.m_wrecked ) applaud( ib, StyleE::RAM, std::min( 120.0f, impact * 5.0f ) );
    }
}

void World::weapons( int i, const CarInput &in )
{
    Car &c = m_cars[i];
    const GunDef &g = *c.m_gun;
    c.m_firing = false;
    bool flame = g.m_heat > 0;
    if ( flame ) c.m_heat = std::max( 0.0f, c.m_heat - Dt * 0.35f );
    float t = c.m_def->m_upGun > 0 ? clampf( c.m_setup.m_gunLv / (float)c.m_def->m_upGun, 0, 1 ) : 0.0f;
    c.m_fireTimer = std::max( -0.05f, c.m_fireTimer - Dt );
    bool canFire = m_rules.m_unarmed ? false : flame ? c.m_heat < 1.0f && !( c.m_heat > 0.7f && !c.m_in.m_fire ) : c.m_ammo >= 1.0f;
    if ( in.m_fire && canFire && m_phase != PhaseE::COUNTDOWN )
    {
        c.m_firing = true;
        float rate = g.m_rate.at( t );
        int   guard = 0;
        while ( c.m_fireTimer <= 0 && guard++ < 4 )
        {
            c.m_fireTimer += 1.0f / std::max( 1.0f, rate );
            Bullet b;
            b.m_owner = i;
            b.m_kind = g.m_kind == "flame" ? 1 : g.m_kind == "shell" ? 2 : 0;
            float side = ( g.m_name.find( "twin" ) != std::string::npos ) ? ( ( c.m_shots % 2 ) ? 0.5f : -0.5f ) : 0.0f;
            Vector2 muzzle = add( add( c.m_pos, mul( c.fwd(), c.m_len * 0.5f + 0.3f ) ), mul( c.right(), side ) );
            bool    turret = c.turret();
            if ( turret ) muzzle = add( add( sub( c.m_pos, mul( c.fwd(), c.roof().z ) ), mul( headingDir( c.m_turret ), c.m_stage >= 0 ? 1.9f : 1.5f ) ), mul( perp( headingDir( c.m_turret ) ), side * 0.5f ) );
            // Computer drivers aim worse the less skilled they are.
            float aimErr = c.m_gunOrder ? 0.0f : c.m_setup.m_gunner == 2 || ( c.m_setup.m_gunner && !c.m_setup.m_human ) ? 1.0f + 5.0f * ( 1.0f - c.m_setup.m_gunnerSkill ) : c.m_setup.m_human ? 0.0f : ( 1.0f - c.m_setup.m_skill ) * 4.0f + 1.0f + c.m_setup.m_novice * 6.0f;
            float ang = ( turret ? c.m_turret : c.m_head ) + ( m_rng.range( -g.m_spread, g.m_spread ) + m_rng.range( -aimErr, aimErr ) ) * Deg;
            float   speed = g.m_speed * ( b.m_kind == 1 ? m_rng.range( 0.8f, 1.1f ) : 1.0f );
            b.m_pos = muzzle;
            b.m_vel = add( mul( headingDir( ang ), speed ), c.m_vel );
            b.m_life = g.m_range / std::max( 1.0f, speed );
            b.m_damage = g.m_damage.at( t ) * c.m_dmgDealt;
            b.m_color = g.m_color;
            m_bullets.push_back( b );
            ++c.m_shots;
            if ( flame )
                c.m_heat += 1.0f / std::max( 1.0f, g.m_heat * rate );
            else
                c.m_ammo -= 1.0f;
            if ( !flame || c.m_shots % 6 == 0 ) event( flame ? EvE::FLAME : EvE::SHOT, i, muzzle, 1, b.m_kind );
        }
    }
    // The rear gear.
    auto nextRear = [&]( int from ) {
        for ( int k = 1; k <= (int)RearE::COUNT; ++k )
        {
            int s = ( from + k ) % (int)RearE::COUNT;
            if ( c.m_rear[s] > 0 ) return s;
        }
        return from;
    };
    if ( in.m_cycle ) c.m_rearSel = nextRear( c.m_rearSel );
    if ( c.m_rear[c.m_rearSel] <= 0 ) c.m_rearSel = nextRear( c.m_rearSel );
    if ( in.m_drop && c.m_dropTimer <= 0 && c.m_rear[c.m_rearSel] > 0 )
    {
        c.m_dropTimer = 0.35f;
        --c.m_rear[c.m_rearSel];
        Hazard z;
        z.m_owner = i;
        z.m_pos = sub( c.m_pos, mul( c.fwd(), c.m_len * 0.5f + 1.3f ) );
        z.m_dir = c.right();
        switch ( (RearE)c.m_rearSel )
        {
        case RearE::MINE:
        {
            const GearDef *gd = gearOf( GearE::MINE );
            z.m_kind = Hazard::MINE;
            z.m_r = 0.6f;
            z.m_arm = gd ? gd->m_arm : 0.6f;
            z.m_life = gd ? gd->m_life : 90.0f;
            z.m_damage = gd ? gd->m_damage : 40.0f;
            z.m_radius = gd ? gd->m_radius : 4.0f;
            event( EvE::MINE_DROP, i, z.m_pos );
            break;
        }
        case RearE::SPIKES:
        {
            const GearDef *gd = gearOf( GearE::SPIKES );
            z.m_kind = Hazard::SPIKES;
            z.m_r = 3.2f;
            z.m_life = gd ? gd->m_life : 40.0f;
            z.m_damage = gd ? gd->m_damage : 10.0f;
            z.m_slow = gd ? gd->m_slow : 3.0f;
            z.m_arm = 0.3f;
            event( EvE::SPIKES, i, z.m_pos );
            break;
        }
        case RearE::OIL:
        {
            const GearDef *gd = gearOf( GearE::OIL );
            z.m_kind = Hazard::OIL;
            z.m_r = 3.4f;
            z.m_life = ( gd ? gd->m_life : 25.0f ) * ( c.m_def->m_slick ? 2.0f : 1.0f );
            z.m_arm = 0.4f;
            event( EvE::OIL, i, z.m_pos );
            break;
        }
        case RearE::COFFIN:
        {
            const GearDef *gd = gearOf( GearE::COFFIN );
            z.m_kind = Hazard::COFFIN;
            z.m_r = 0.9f;
            z.m_life = gd ? gd->m_life : 10.0f;
            z.m_damage = gd ? gd->m_damage : 20.0f;
            z.m_arm = 0.1f;
            z.m_dir = mul( c.fwd(), -1.0f );
            z.m_pos = sub( c.m_pos, mul( c.fwd(), c.m_len * 0.5f + 1.6f ) );
            // Out of the hatch: backwards over the ground, whatever the car does.
            z.m_vel = add( mul( c.fwd(), -( gd ? gd->m_speed : 14.0f ) ), mul( c.right(), m_rng.range( -1.2f, 1.2f ) ) );
            if ( c.m_stage >= 0 ) z.m_look = c.m_st->m_look;
            event( EvE::COFFIN, i, z.m_pos, 1, 0, -1, z.m_look );
            break;
        }
        default:
        {
            const GearDef *gd = gearOf( GearE::SMOKE );
            z.m_kind = Hazard::SMOKE;
            z.m_r = 7.0f;
            z.m_life = gd ? gd->m_life : 8.0f;
            z.m_arm = 0.0f;
            event( EvE::SMOKE, i, z.m_pos );
            break;
        }
        }
        m_hazards.push_back( z );
    }
    // The front gear.
    auto nextFront = [&]( int from ) {
        for ( int k = 1; k <= (int)FrontE::COUNT; ++k )
        {
            int s = ( from + k ) % (int)FrontE::COUNT;
            if ( c.m_front[s] > 0 ) return s;
        }
        return from;
    };
    if ( in.m_cycleFront ) c.m_frontSel = nextFront( c.m_frontSel );
    if ( c.m_front[c.m_frontSel] <= 0 ) c.m_frontSel = nextFront( c.m_frontSel );
    if ( in.m_rocket && c.m_front[c.m_frontSel] > 0 && c.m_rocketTimer <= 0 ) fire( i );
    if ( in.m_nitro && c.m_nitro > 0 && c.m_nitroTime <= 0 )
    {
        --c.m_nitro;
        c.m_nitroTime = gearVal( GearE::NITRO, []( const GearDef &g ) { return g.m_dur; }, 2.2f );
        event( EvE::NITRO, i, c.m_pos );
    }
}

void World::gunner( int i, CarInput &in )
{
    Car &c = m_cars[(size_t)i];
    // Left alone the gun turns with the car.
    c.m_turret = wrapRad( c.m_turret + wrapRad( c.m_head - c.m_turretHead ) );
    c.m_turretHead = c.m_head;
    bool    computer = c.m_setup.m_gunner == 2 || !c.m_setup.m_human;
    Vector2 from = sub( c.m_pos, mul( c.fwd(), c.roof().z ) );
    float   reach = c.m_gun->m_range * ( computer ? 0.8f : 1.05f );
    // Where a car has to be shot at from here so that the bullet meets it.
    auto lead = [&]( const Car &o ) {
        Vector2 d = sub( o.m_pos, from );
        return add( d, mul( sub( o.m_vel, c.m_vel ), len( d ) / std::max( 30.0f, c.m_gun->m_speed ) ) );
    };
    // The driver's own trigger with a hired gunner: the gun comes round to the front and fires straight ahead.
    c.m_gunOrder = c.m_setup.m_gunner == 2 && c.m_setup.m_human && in.m_fire;
    if ( c.m_gunOrder )
    {
        float off = wrapRad( c.m_head - c.m_turret ), most = 9.0f * Dt;
        c.m_turret = wrapRad( c.m_turret + clampf( off, -most, most ) );
        c.m_gunLock = -1;
        in.m_aimed = true;
        in.m_fire = std::fabs( off ) < 0.2f;
        return;
    }
    int   best = -1;
    float score = 1e9f, want = in.m_aim;
    for ( size_t k = 0; k < m_cars.size(); ++k )
    {
        const Car &o = m_cars[k];
        if ( (int)k == i || o.m_wrecked || o.m_gone || o.m_collected || mates( i, (int)k ) ) continue;
        Vector2 d = lead( o );
        float   dl = len( d );
        if ( dl > reach ) continue;
        float off = std::fabs( wrapRad( headingOf( d ) - ( computer ? c.m_turret : in.m_aim ) ) );
        if ( !computer && ( !in.m_aimed || off > 0.2f ) ) continue;
        float s = computer ? dl * ( 1.0f + 0.5f * off ) * ( (int)k == c.m_gunLock ? 0.7f : 1.0f ) * ( o.m_setup.m_player ? 1.3f : 1.0f ) : off;
        if ( s >= score ) continue;
        score = s;
        best = (int)k;
    }
    c.m_gunLock = best;
    if ( computer )
    {
        in.m_aimed = best >= 0;
        in.m_fire = false;
    }
    if ( best >= 0 )
    {
        // A person points at it roughly, the gun does the sums; close to it the help is whole, farther off it fades.
        float to = headingOf( lead( m_cars[(size_t)best] ) );
        want = computer ? to : in.m_aim + wrapRad( to - in.m_aim ) * clampf( ( 0.2f - score ) / 0.08f, 0.0f, 1.0f );
    }
    if ( in.m_aimed )
    {
        float off = wrapRad( want - c.m_turret ), most = ( computer ? 3.5f : 9.0f ) * Dt;
        c.m_turret = wrapRad( c.m_turret + clampf( off, -most, most ) );
        if ( computer )
        {
            c.m_gunBurst -= Dt;
            if ( c.m_gunBurst < -0.5f - 0.7f * ( 1.0f - c.m_setup.m_gunnerSkill ) && std::fabs( off ) < 0.12f ) c.m_gunBurst = 0.9f;
            in.m_fire = c.m_gunBurst > 0;
        }
    }
}

void World::fire( int i )
{
    // The front gear flies like a rocket: the rocket finds its target and blows up, the harpoon's hook goes nearly
    // straight and holds on to the car it hits, the wreath is thrown in an arc and sticks.
    Car           &c = m_cars[i];
    FrontE         kind = (FrontE)c.m_frontSel;
    const GearDef *gd = gearOf( kind == FrontE::ROCKET ? GearE::ROCKET : kind == FrontE::HARPOON ? GearE::HARPOON : GearE::WREATH );
    GearDef        def;
    if ( gd ) def = *gd;
    c.m_rocketTimer = 0.6f;
    --c.m_front[c.m_frontSel];
    Rocket rk;
    rk.m_kind = kind;
    rk.m_owner = i;
    // The second person throws it from the roof, whichever way the gun points.
    float   head = c.m_setup.m_gunner == 1 ? c.m_turret : c.m_head;
    Vector2 way = headingDir( head );
    rk.m_head = head;
    rk.m_pos = add( c.m_pos, mul( way, c.m_len * 0.5f + 0.5f ) );
    rk.m_damage = def.m_damage * c.m_dmgDealt;
    rk.m_radius = def.m_radius;
    rk.m_speed = def.m_speed;
    rk.m_turn = def.m_turn * Deg;
    rk.m_vel = add( mul( way, 25.0f ), c.m_vel );
    float reach = 140.0f;
    if ( kind != FrontE::ROCKET )
    {
        // Thrown, not driven: its speed comes on top of the car's.
        rk.m_speed += std::max( 0.0f, c.speed() );
        rk.m_vel = mul( way, rk.m_speed );
        rk.m_life = def.m_life;
        reach = 45.0f;
    }
    float cone = def.m_cone * Deg, bestScore = 1e9f;
    for ( size_t k = 0; k < m_cars.size(); ++k )
    {
        const Car &o = m_cars[k];
        if ( (int)k == i || o.m_wrecked || mates( i, (int)k ) ) continue;
        Vector2 d = sub( o.m_pos, c.m_pos );
        float   dl = len( d );
        if ( dl > reach ) continue;
        float ang = std::fabs( wrapRad( headingOf( d ) - head ) );
        if ( ang > cone ) continue;
        float score = dl * ( 1.0f + ang * 3.0f );
        if ( score < bestScore )
        {
            bestScore = score;
            rk.m_target = (int)k;
        }
    }
    m_rockets.push_back( rk );
    event( kind == FrontE::ROCKET ? EvE::ROCKET : kind == FrontE::HARPOON ? EvE::HARPOON : EvE::WREATH, i, rk.m_pos, 1, 0, rk.m_target );
}

void World::ropes()
{
    for ( Rope &r : m_ropes )
    {
        Car  &a = m_cars[r.m_from], &b = m_cars[r.m_to];
        r.m_life -= Dt;
        Vector2 d = sub( b.m_pos, a.m_pos );
        float   l = len( d );
        bool    gone = a.m_wrecked || b.m_gone || b.m_tow >= 0 || a.m_finished || m_time < a.m_ghostUntil || m_time < b.m_ghostUntil;
        if ( r.m_life <= 0 || gone || l > 55.0f )
        {
            event( EvE::HARPOON, r.m_from, mul( add( a.m_pos, b.m_pos ), 0.5f ), 1, 2, r.m_to );
            r.m_life = -1;
            continue;
        }
        // The winch takes the slack in; a taut rope pulls both, the lighter one more.
        r.m_rest = std::max( 6.0f, std::min( r.m_rest, l ) - 4.0f * Dt );
        if ( l <= r.m_rest + 0.1f || l < 0.5f ) continue;
        Vector2 n = mul( d, 1.0f / l );
        float   apart = dot( sub( b.m_vel, a.m_vel ), n ), want = -std::min( 9.0f, ( l - r.m_rest ) * 3.0f );
        if ( apart <= want ) continue;
        float ma = a.m_mass, mb = b.m_mass * ( b.m_wrecked ? 1.6f : 1.0f );
        float j = std::min( ( apart - want ) / ( 1.0f / ma + 1.0f / mb ), r.m_pull * Dt );
        a.m_vel = add( a.m_vel, mul( n, j / ma ) );
        b.m_vel = sub( b.m_vel, mul( n, j / mb ) );
    }
    m_ropes.erase( std::remove_if( m_ropes.begin(), m_ropes.end(), []( const Rope &r ) { return r.m_life <= 0; } ), m_ropes.end() );
}

void World::stick( int i, int by, float fuse )
{
    Car &c = m_cars[i];
    c.m_bomb = fuse;
    c.m_bombBy = by;
    c.m_bombPass = m_time;
    c.m_bombHops = 0;
}

void World::bomb( int i )
{
    // The wreath's fuse: it ticks faster towards the end; touching another car hands it on (World::collide).
    Car &c = m_cars[i];
    if ( c.m_bomb <= 0 ) return;
    float before = c.m_bomb;
    c.m_bomb -= Dt;
    float beat = before > 2.0f ? 0.5f : before > 1.0f ? 0.25f : 0.125f;
    if ( std::floor( before / beat ) != std::floor( c.m_bomb / beat ) ) event( EvE::WREATH, i, c.m_pos, c.m_bomb, 2, c.m_bombBy );
    if ( c.m_bomb > 0 && !c.m_gone ) return;
    c.m_bomb = 0;
    if ( c.m_gone ) return;
    const GearDef *gd = gearOf( GearE::WREATH );
    explode( c.m_pos, gd ? gd->m_radius : 5.0f, ( gd ? gd->m_damage : 38.0f ) * ( c.m_bombBy >= 0 ? m_cars[c.m_bombBy].m_dmgDealt : 1.0f ), c.m_bombBy );
}

void World::coffin( Hazard &h )
{
    // It rolls on its bier's wheels the way it was sent, along the road, bounces off the walls and slows down.
    TrackPos           tp = m_track->locate( h.m_pos, h.m_hint );
    const TrackSample &t = m_track->m_s[(size_t)tp.m_i];
    h.m_hint = tp.m_i;
    float sp = len( h.m_vel );
    if ( sp > 0.2f )
    {
        Vector2 way = dot( h.m_vel, t.m_dir ) >= 0 ? t.m_dir : mul( t.m_dir, -1.0f );
        Vector2 dir = norm( add( mul( h.m_vel, 1.0f / sp ), mul( way, 1.8f * Dt ) ) );
        sp = std::max( 0.0f, sp - ( sp > 6.0f ? 1.2f : 0.5f ) * Dt );
        h.m_vel = mul( dir, sp );
        h.m_dir = dir;
    }
    h.m_pos = add( h.m_pos, mul( h.m_vel, Dt ) );
    Vector2 push;
    float   out = m_track->outside( h.m_pos, push );
    if ( out > -0.9f )
    {
        h.m_pos = add( h.m_pos, mul( push, out + 0.9f ) );
        float vn = dot( h.m_vel, push );
        if ( vn < 0 ) h.m_vel = sub( h.m_vel, mul( push, 1.6f * vn ) );
    }
}

void World::bullets()
{
    for ( Bullet &b : m_bullets )
    {
        b.m_age += Dt;
        Vector2 from = b.m_pos, to = add( b.m_pos, mul( b.m_vel, Dt ) );
        b.m_pos = to;
        if ( b.m_kind == 1 ) b.m_vel = mul( b.m_vel, 0.93f );
        bool gone = b.m_age >= b.m_life;
        for ( size_t k = 0; k < m_cars.size() && !gone; ++k )
        {
            Car &c = m_cars[k];
            if ( (int)k == b.m_owner || c.m_y > 1.5f || mates( b.m_owner, (int)k ) ) continue;
            if ( dist2( c.m_pos, to ) > 60.0f && dist2( c.m_pos, from ) > 60.0f ) continue;
            float t = segBox( local( c, from ), local( c, to ), c.m_wid * 0.5f, c.m_len * 0.5f );
            if ( t < 0 ) continue;
            Vector2 at = add( from, mul( sub( to, from ), t ) );
            if ( !c.m_wrecked )
            {
                // Bullets lose their bite towards the end of their range.
                float bite = b.m_kind == 2 ? 1.0f : clampf( 1.3f - b.m_age / std::max( 0.01f, b.m_life ), 0.45f, 1.0f );
                m_source = 0;
                damage( (int)k, b.m_damage * bite, b.m_owner, at );
                if ( b.m_owner >= 0 ) ++m_cars[b.m_owner].m_hits;
                c.m_vel = add( c.m_vel, mul( norm( b.m_vel ), b.m_kind == 2 ? 1.5f : 0.08f ) );
            }
            event( EvE::HIT, (int)k, at, b.m_damage, b.m_kind, b.m_owner );
            gone = true;
            if ( b.m_kind == 2 ) explode( at, 2.5f, b.m_damage * 0.3f, b.m_owner );
        }
        if ( !gone )
            for ( Barrel &br : m_barrels )
                if ( !br.m_gone && dist2( br.m_pos, to ) < 0.6f )
                {
                    br.m_hp -= b.m_damage;
                    gone = true;
                    if ( br.m_hp <= 0 )
                    {
                        br.m_gone = true;
                        event( EvE::BARREL, b.m_owner, br.m_pos );
                        explode( br.m_pos, 7.0f, 35.0f, b.m_owner );
                    }
                }
        if ( !gone && b.m_kind != 1 )
            for ( Loose &l : m_loose )
            {
                if ( l.m_gone ) continue;
                float r = m_track->m_loose[l.m_spot].m_r * 0.8f;
                if ( dist2( l.m_pos, to ) > r * r ) continue;
                knock( l, mul( norm( b.m_vel ), b.m_kind == 2 ? 9.0f : 4.0f ), norm( b.m_vel ), b.m_owner );
                gone = true;
                break;
            }
        if ( !gone )
            for ( Hazard &h : m_hazards )
                if ( !h.m_gone && h.m_kind == Hazard::MINE && dist2( h.m_pos, to ) < 0.5f )
                {
                    h.m_gone = true;
                    gone = true;
                    explode( h.m_pos, h.m_radius, h.m_damage, b.m_owner );
                }
        if ( !gone && !m_breaks.empty() && hitPanel( to, b.m_damage, b.m_owner, b.m_vel ) )
        {
            gone = true;
            if ( b.m_kind != 1 ) event( EvE::RICOCHET, b.m_owner, to );
            if ( b.m_kind == 2 ) explode( to, 2.5f, b.m_damage * 0.3f, b.m_owner );
        }
        if ( !gone )
        {
            Vector2 push;
            if ( m_track->outside( to, push ) > 0.4f )
            {
                gone = true;
                if ( b.m_kind != 1 ) event( EvE::RICOCHET, b.m_owner, to );
                if ( b.m_kind == 2 ) explode( to, 2.5f, b.m_damage * 0.3f, b.m_owner );
            }
            for ( const ObstacleSpot &o : m_track->m_obstacles )
                if ( !gone && dist2( o.m_pos, to ) < o.m_r * o.m_r )
                {
                    gone = true;
                    event( EvE::RICOCHET, b.m_owner, to );
                }
        }
        if ( gone ) b.m_life = -1;
    }
    m_bullets.erase( std::remove_if( m_bullets.begin(), m_bullets.end(), []( const Bullet &b ) { return b.m_life < 0; } ),
                     m_bullets.end() );
}

void World::rockets()
{
    for ( Rocket &r : m_rockets )
    {
        r.m_life -= Dt;
        if ( r.m_target >= 0 && !m_cars[r.m_target].m_wrecked )
        {
            float want = headingOf( sub( m_cars[r.m_target].m_pos, r.m_pos ) );
            float d = wrapRad( want - r.m_head );
            r.m_head = wrapRad( r.m_head + clampf( d, -r.m_turn * Dt, r.m_turn * Dt ) );
        }
        float sp = std::min( r.m_speed, len( r.m_vel ) + 90.0f * Dt );
        r.m_vel = mul( headingDir( r.m_head ), sp );
        r.m_pos = add( r.m_pos, mul( r.m_vel, Dt ) );
        bool boom = r.m_life <= 0;
        int  hit = -1;
        for ( size_t k = 0; k < m_cars.size() && !boom; ++k )
        {
            if ( ( (int)k == r.m_owner && ( r.m_kind != FrontE::ROCKET || r.m_life > 3.6f ) ) || mates( r.m_owner, (int)k ) ) continue;
            Vector2 q = local( m_cars[k], r.m_pos );
            float   wide = r.m_kind == FrontE::ROCKET ? 0.4f : 0.7f;
            if ( std::fabs( q.x ) < m_cars[k].m_wid * 0.5f + wide && std::fabs( q.y ) < m_cars[k].m_len * 0.5f + wide )
            {
                boom = true;
                hit = (int)k;
            }
        }
        Vector2 push;
        if ( !boom && m_track->outside( r.m_pos, push ) > 0.3f ) boom = true;
        for ( const ObstacleSpot &o : m_track->m_obstacles )
            if ( !boom && dist2( o.m_pos, r.m_pos ) < o.m_r * o.m_r ) boom = true;
        if ( !boom && !m_breaks.empty() ) boom = hitPanel( r.m_pos, 20.0f, r.m_owner, r.m_vel );
        if ( !boom ) continue;
        r.m_life = -100;
        if ( r.m_kind == FrontE::ROCKET ) explode( r.m_pos, r.m_radius, r.m_damage, r.m_owner );
        else if ( r.m_kind == FrontE::HARPOON )
        {
            if ( hit < 0 || m_cars[hit].m_wrecked )
            {
                event( EvE::HARPOON, r.m_owner, r.m_pos, 1, 2 );
                continue;
            }
            const GearDef *gd = gearOf( GearE::HARPOON );
            Rope           rope;
            rope.m_from = r.m_owner;
            rope.m_to = hit;
            rope.m_life = gd ? gd->m_dur : 3.0f;
            rope.m_pull = gd ? gd->m_pull : 9000.0f;
            rope.m_rest = std::max( 6.0f, len( sub( m_cars[hit].m_pos, m_cars[r.m_owner].m_pos ) ) );
            m_ropes.push_back( rope );
            m_source = 5;
            damage( hit, r.m_damage, r.m_owner, r.m_pos );
            event( EvE::HARPOON, r.m_owner, r.m_pos, 1, 1, hit );
            applaud( r.m_owner, StyleE::HOOKED, 60.0f );
        }
        else if ( hit >= 0 && !m_cars[hit].m_wrecked )
        {
            const GearDef *gd = gearOf( GearE::WREATH );
            stick( hit, r.m_owner, gd ? gd->m_dur : 4.0f );
            event( EvE::WREATH, hit, r.m_pos, 1, 1, r.m_owner );
        }
        else if ( m_track->outside( r.m_pos, push ) < 0.0f )
        {
            // Nobody caught it: it lies there and waits for the next one.
            Hazard z;
            z.m_wreath = true;
            z.m_owner = r.m_owner;
            z.m_pos = r.m_pos;
            z.m_r = 0.8f;
            z.m_arm = 0.3f;
            z.m_life = 25.0f;
            z.m_damage = r.m_damage / std::max( 0.01f, m_cars[r.m_owner].m_dmgDealt );
            z.m_radius = r.m_radius;
            m_hazards.push_back( z );
            event( EvE::MINE_DROP, r.m_owner, z.m_pos );
        }
    }
    m_rockets.erase( std::remove_if( m_rockets.begin(), m_rockets.end(), []( const Rocket &r ) { return r.m_life <= -100; } ),
                     m_rockets.end() );
}

void World::hazards()
{
    std::vector<Hazard> blasts;
    for ( size_t hi = 0; hi < m_hazards.size(); ++hi )
    {
        Hazard &h = m_hazards[hi];
        if ( h.m_gone ) continue;
        h.m_age += Dt;
        if ( h.m_age > h.m_life )
        {
            h.m_gone = true;
            if ( h.m_kind == Hazard::COFFIN ) event( EvE::COFFIN, -1, h.m_pos, 0.5f, 1, h.m_owner, h.m_look );
            continue;
        }
        if ( h.m_kind == Hazard::COFFIN )
        {
            coffin( h );
            h.m_roll += len( h.m_vel ) * Dt;
        }
        bool armed = h.m_age >= h.m_arm;
        if ( h.m_kind == Hazard::MINE && armed && h.m_owner >= 0 && h.m_age - Dt < h.m_arm )
            event( EvE::MINE_ARM, h.m_owner, h.m_pos );
        for ( size_t k = 0; k < m_cars.size() && !h.m_gone; ++k )
        {
            Car &c = m_cars[k];
            if ( ( c.m_wrecked && h.m_kind != Hazard::MINE && h.m_kind != Hazard::COFFIN ) || c.m_y > 0.5f || mates( h.m_owner, (int)k ) ) continue;
            float d = len( sub( c.m_pos, h.m_pos ) );
            switch ( h.m_kind )
            {
            case Hazard::MINE:
                if ( armed && d < c.m_wid * 0.5f + 1.0f && ( (int)k != h.m_owner || h.m_age > 2.5f ) )
                {
                    h.m_gone = true;
                    blasts.push_back( h );
                }
                break;
            case Hazard::OIL:
                if ( armed && d < h.m_r )
                {
                    if ( c.m_oilSlip <= 0 ) event( EvE::OIL, (int)k, c.m_pos, 1, 1, h.m_owner );
                    c.m_oilSlip = 0.7f;
                }
                break;
            case Hazard::SPIKES:
            {
                Vector2 a = sub( h.m_pos, mul( h.m_dir, h.m_r ) ), b = add( h.m_pos, mul( h.m_dir, h.m_r ) );
                Vector2 ab = sub( b, a );
                float   t = clampf( dot( sub( c.m_pos, a ), ab ) / std::max( 1e-6f, dot( ab, ab ) ), 0, 1 );
                float   dd = len( sub( c.m_pos, add( a, mul( ab, t ) ) ) );
                if ( armed && dd < 1.4f && c.m_spiked <= 0.0f )
                {
                    c.m_spiked = h.m_slow;
                    m_source = 4;
                    damage( (int)k, h.m_damage, h.m_owner, c.m_pos );
                    event( EvE::TIRE_BURST, (int)k, c.m_pos, 1, 0, h.m_owner );
                    h.m_life = std::min( h.m_life, h.m_age + 6.0f );
                }
                break;
            }
            case Hazard::COFFIN:
            {
                if ( ( (int)k == h.m_owner && h.m_age < 1.5f ) || d > c.m_len * 0.5f + h.m_r ) break;
                Vector2 q = local( c, h.m_pos );
                if ( std::fabs( q.x ) > c.m_wid * 0.5f + h.m_r || std::fabs( q.y ) > c.m_len * 0.5f + h.m_r ) break;
                // Oak at speed: the harder they meet, the more it hurts; the car is thrown off its way.
                Vector2 rel = sub( h.m_vel, c.m_vel );
                float   hard = len( rel );
                h.m_gone = true;
                event( EvE::COFFIN, (int)k, h.m_pos, hard, 1, h.m_owner, h.m_look );
                c.m_vel = add( c.m_vel, mul( rel, 0.2f * 1200.0f / std::max( 600.0f, c.m_mass ) ) );
                c.m_yaw += clampf( -q.x, -1.0f, 1.0f ) * std::min( 2.2f, hard * 0.05f );
                if ( c.m_wrecked ) break;
                m_source = 2;
                damage( (int)k, h.m_damage * clampf( hard / 30.0f, 0.3f, 1.4f ), h.m_owner, h.m_pos );
                break;
            }
            case Hazard::FIRE:
                // Burning fuel on the road: it hurts as long as one stands in it.
                if ( !armed || (int)k == h.m_owner || d > h.m_r + 0.6f || c.m_burnt > m_time ) break;
                c.m_burnt = m_time + 0.25f;
                m_source = 5;
                damage( (int)k, h.m_damage * 0.25f, h.m_owner, c.m_pos );
                break;
            case Hazard::SMOKE:
                if ( d < h.m_r * std::min( 1.0f, 0.4f + h.m_age ) ) c.m_smoked = 0.6f;
                break;
            }
        }
    }
    for ( const Hazard &h : blasts ) explode( h.m_pos, h.m_radius, h.m_damage, h.m_owner );
    m_hazards.erase( std::remove_if( m_hazards.begin(), m_hazards.end(), []( const Hazard &h ) { return h.m_gone; } ),
                     m_hazards.end() );
}

void World::pickups()
{
    for ( Pickup &p : m_pickups )
    {
        p.m_spin += Dt;
        if ( p.m_respawn > 0 )
        {
            p.m_respawn -= Dt;
            continue;
        }
        bool loot = p.m_kind == "loot";
        for ( size_t k = 0; k < m_cars.size() && !p.m_gone; ++k )
        {
            Car &c = m_cars[k];
            if ( c.m_stage >= 0 ) continue;   // a champion's monster leaves the crates to the other
            if ( c.m_wrecked || dist2( c.m_pos, p.m_pos ) > ( loot ? 3.2f * 3.2f : 2.8f * 2.8f ) ) continue;
            if ( p.m_air ? c.m_y < 0.6f : c.m_y > 1.6f ) continue;
            if ( loot )
            {
                if ( (int)k == m_truck || !c.racing() ) continue;
                p.m_gone = true;
                ++c.m_loot;
                event( EvE::LOOT, (int)k, p.m_pos, 1, 1 );
                break;
            }
            p.m_respawn = 20.0f;
            p.m_gone = p.m_once;
            std::string kind = p.m_kind;
            if ( kind == "mystery" )
            {
                static const char *luck[] = { "cash3", "nitro2", "mine3", "rocket2", "repair", "oil2", "smoke",
                                              "spikes", "curse", "ammo", "harpoon2", "sympathy2", "coffin2" };
                kind = luck[m_rng.below( 13 )];
            }
            if ( kind == "wreath" )
            {
                ++c.m_wreaths;
                p.m_respawn = 15.0f;
            }
            else if ( kind == "cash" ) c.m_cash += 1;
            else if ( kind == "cash3" ) c.m_cash += 3;
            else if ( kind == "wrench" ) c.m_hp = std::min( c.m_maxHp, c.m_hp + c.m_maxHp * 0.3f );
            else if ( kind == "repair" ) c.m_hp = c.m_maxHp;
            if ( ( kind == "wrench" || kind == "repair" ) && c.m_wheelOff >= 0 )
            {
                c.m_wheelOff = -1;
                event( EvE::WHEEL, (int)k, c.m_pos, 0, -1 );
            }
            else if ( kind == "ammo" )
            {
                c.m_ammo = std::min( c.m_maxAmmo, c.m_ammo + c.m_maxAmmo * 0.4f );
                c.m_heat = 0;
            }
            else if ( kind == "nitro" ) c.m_nitro += 1;
            else if ( kind == "nitro2" ) c.m_nitro += 2;
            else if ( kind == "mine" ) c.m_rear[(int)RearE::MINE] += 2;
            else if ( kind == "mine3" ) c.m_rear[(int)RearE::MINE] += 3;
            else if ( kind == "rocket" ) c.m_front[(int)FrontE::ROCKET] += 1;
            else if ( kind == "rocket2" ) c.m_front[(int)FrontE::ROCKET] += 2;
            else if ( kind == "harpoon2" ) c.m_front[(int)FrontE::HARPOON] += 2;
            else if ( kind == "sympathy2" ) c.m_front[(int)FrontE::WREATH] += 2;
            else if ( kind == "coffin2" ) c.m_rear[(int)RearE::COFFIN] += 2;
            else if ( kind == "oil2" ) c.m_rear[(int)RearE::OIL] += 2;
            else if ( kind == "smoke" ) c.m_rear[(int)RearE::SMOKE] += 1;
            else if ( kind == "spikes" ) c.m_rear[(int)RearE::SPIKES] += 1;
            else if ( kind == "curse" )
            {
                // A gift from the other side: the car's own oil, right under it.
                Hazard z;
                z.m_kind = Hazard::OIL;
                z.m_pos = c.m_pos;
                z.m_r = 3.4f;
                z.m_life = 12.0f;
                m_hazards.push_back( z );
            }
            event( EvE::PICKUP, (int)k, p.m_pos, 1, 0, -1, kind );
            break;
        }
    }
    if ( m_mode == ModeE::HEIST || m_boss >= 0 )
        m_pickups.erase( std::remove_if( m_pickups.begin(), m_pickups.end(), []( const Pickup &p ) { return p.m_gone; } ), m_pickups.end() );
}

int World::lootLeft() const
{
    int n = 0;
    for ( const Pickup &p : m_pickups ) n += p.m_kind == "loot" ? 1 : 0;
    return n;
}

void World::dropLoot( Vector2 at, int hint, int n )
{
    for ( int k = 0; k < n; ++k )
    {
        Pickup p;
        p.m_kind = "loot";
        p.m_respawn = 0.25f + 0.05f * k;   // flying: nobody catches it in the air
        p.m_spin = m_rng.range( 0, 6 );
        TrackPos tp = m_track->locate( at, hint );
        p.m_pos = add( at, { m_rng.range( -2.5f, 2.5f ), m_rng.range( -2.5f, 2.5f ) } );
        if ( tp.m_cut < 0 )
        {
            float s = m_track->wrap( tp.m_s + m_rng.range( -9.0f, 6.0f ) ), room = std::max( 0.5f, m_track->sampleAt( s ).m_half - 1.5f );
            p.m_pos = m_track->pointAt( s, clampf( tp.m_lat + m_rng.range( -6.0f, 6.0f ), -room, room ) );
        }
        m_pickups.push_back( p );
    }
}

void World::rules()
{
    if ( m_mode == ModeE::LAST )
    {
        // The last one of the lap goes: as soon as all the others are across the line. A wreck shortens the race.
        int running = 0, across = 0, last = -1, winner = -1;
        for ( size_t i = 0; i < m_cars.size(); ++i )
        {
            const Car &c = m_cars[i];
            if ( !c.racing() ) continue;
            ++running;
            winner = (int)i;
            if ( c.m_lap >= m_round ) ++across;
            if ( last < 0 || c.m_dist < m_cars[last].m_dist ) last = (int)i;
        }
        m_laps = m_round - 1 + std::max( 1, running - 1 );
        if ( running > 1 && across >= running - 1 )
        {
            Car &c = m_cars[last];
            c.m_collected = true;
            c.m_outTime = m_time;
            c.m_bomb = 0;
            c.m_firing = false;
            if ( c.m_pot > 0 )
            {
                event( EvE::STYLE, last, c.m_pos, c.m_pot, (int)StyleE::LOST );
                c.m_pot = 0.0f;
            }
            --running;
            ++m_round;
            event( EvE::COLLECTED, last, c.m_pos, 1, running );
            m_laps = m_round - 1 + std::max( 1, running - 1 );
            for ( size_t i = 0; i < m_cars.size(); ++i )
            {
                if ( !m_cars[i].racing() ) continue;
                winner = (int)i;
                if ( running == 2 ) event( EvE::FINAL_LAP, (int)i, m_cars[i].m_pos );
            }
        }
        if ( running == 1 && winner >= 0 && m_cars.size() > 1 )
        {
            Car &c = m_cars[winner];
            c.m_finished = true;
            c.m_finishTime = m_time;
            m_finishOrder.push_back( winner );
            event( EvE::FINISH, winner, c.m_pos, 1, 1 );
        }
        return;
    }
    if ( m_mode == ModeE::CORTEGE )
    {
        cortege();
        return;
    }
    if ( m_mode != ModeE::HEIST || m_truck < 0 ) return;
    Car &t = m_cars[m_truck];
    if ( !t.m_wrecked )
    {
        // Every twelfth of its armour lets a sack fall.
        while ( t.m_loot < Sacks && t.m_hp < t.m_maxHp * ( 1.0f - (float)( t.m_loot + 1 ) / ( Sacks + 1 ) ) )
        {
            ++t.m_loot;
            Vector2 at = sub( t.m_pos, mul( t.fwd(), t.m_len * 0.5f + 2.5f ) );
            dropLoot( at, t.m_hint, 1 );
            event( EvE::LOOT, m_truck, at, 1, 0, t.m_lastHitBy );
        }
    }
    else if ( m_crackTime < 0 )
    {
        m_crackTime = m_time;
        dropLoot( t.m_pos, t.m_hint, Sacks - t.m_loot + SacksBurst );
        t.m_loot = Sacks + SacksBurst;
        event( EvE::LOOT, m_truck, t.m_pos, 1, 2, t.m_wreckedBy );
    }
    bool safe = t.m_finished, empty = m_crackTime >= 0 && ( lootLeft() == 0 || m_time - m_crackTime > 45.0f );
    if ( !safe && !empty ) return;
    if ( safe ) event( EvE::LOOT, m_truck, t.m_pos, 1, 3 );
    std::vector<int> o = order();
    for ( size_t p = 0; p < o.size(); ++p )
    {
        Car &c = m_cars[o[p]];
        if ( o[p] == m_truck || !c.racing() ) continue;
        c.m_finished = true;
        c.m_finishTime = m_time;
        c.m_place = (int)p + 1;
        m_finishOrder.push_back( o[p] );
        event( EvE::FINISH, o[p], c.m_pos, 1, (int)p + 1 );
    }
}

float World::rut( int sample, float lat ) const
{
    if ( m_ruts.empty() || sample < 0 || sample >= (int)m_track->m_s.size() ) return 0.0f;
    const TrackSample &s = m_track->m_s[(size_t)sample];
    float              wide = s.m_half + s.m_shoulder;
    int                lane = (int)( ( lat / wide * 0.5f + 0.5f ) * RutLanes );
    if ( lane < 0 || lane >= RutLanes ) return 0.0f;
    return m_ruts[(size_t)sample * RutLanes + (size_t)lane] / 255.0f;
}

float World::wetAt( int sample, float lat ) const
{
    if ( m_wetness <= 0.0f || m_dried.empty() || sample < 0 || sample >= (int)m_track->m_s.size() ) return m_wetness;
    const TrackSample &s = m_track->m_s[(size_t)sample];
    int                lane = std::clamp( (int)( ( lat / ( s.m_half + s.m_shoulder ) * 0.5f + 0.5f ) * RutLanes ), 0, RutLanes - 1 );
    return m_wetness * ( 1.0f - 0.92f * m_dried[(size_t)sample * RutLanes + (size_t)lane] / 255.0f );
}

void World::press( Car &c, const TrackPos &tp )
{
    // On a road that dries every wheel carries water away: some eight passes and the line is dry.
    if ( m_rainEnd >= 0 && m_wetness > 0 && !m_track->m_s.empty() && tp.m_cut < 0 && !c.m_air && !surfaceLoose( c.m_surface ) )
    {
        if ( m_dried.empty() ) m_dried.assign( m_track->m_s.size() * RutLanes, 0 );
        const TrackSample &s = m_track->m_s[(size_t)tp.m_i];
        int                lane = (int)( ( tp.m_lat / ( s.m_half + s.m_shoulder ) * 0.5f + 0.5f ) * RutLanes ), cell = tp.m_i * RutLanes + lane;
        if ( lane >= 0 && lane < RutLanes && cell != c.m_rutAt )
        {
            // A fast car passes over several samples in a step: all of them.
            int n = (int)m_track->m_s.size(), from = c.m_rutAt >= 0 ? c.m_rutAt / RutLanes : tp.m_i, gap = ( tp.m_i - from + n ) % n;
            c.m_rutAt = cell;
            if ( gap > 4 ) gap = 1;
            for ( int k = 0; k < std::max( 1, gap ); ++k )
            {
                int  row = ( tp.m_i - k + n ) % n * RutLanes;
                auto more = [&]( int l, int by ) {
                    if ( l >= 0 && l < RutLanes ) m_dried[(size_t)( row + l )] = (uint8_t)std::min( 255, m_dried[(size_t)( row + l )] + by );
                };
                more( lane, 32 );
                more( lane - 1, 13 );
                more( lane + 1, 13 );
            }
        }
    }
    // Each car that drives over a cell presses it a little firmer, its neighbours less: after a lap of the field the
    // line shows, after two or three it holds as well as it ever will.
    if ( m_track->m_s.empty() || tp.m_cut >= 0 || c.m_air || !surfaceLoose( c.m_surface ) ) return;
    if ( m_ruts.empty() ) m_ruts.assign( m_track->m_s.size() * RutLanes, 0 );
    const TrackSample &s = m_track->m_s[(size_t)tp.m_i];
    int                lane = (int)( ( tp.m_lat / ( s.m_half + s.m_shoulder ) * 0.5f + 0.5f ) * RutLanes );
    if ( lane < 0 || lane >= RutLanes ) return;
    int cell = tp.m_i * RutLanes + lane;
    if ( cell == c.m_rutAt ) return;
    c.m_rutAt = cell;
    auto more = [&]( int at, int by ) { m_ruts[(size_t)at] = (uint8_t)std::min( 255, m_ruts[(size_t)at] + by ); };
    more( cell, 26 );
    if ( lane > 0 ) more( cell - 1, 9 );
    if ( lane + 1 < RutLanes ) more( cell + 1, 9 );
}

void World::progress( int i )
{
    Car     &c = m_cars[i];
    TrackPos tp = m_track->locate( c.m_pos, c.m_hint );
    c.m_hint = tp.m_i;
    float ds = m_track->delta( c.m_s, tp.m_s );
    c.m_s = tp.m_s;
    c.m_lat = tp.m_lat;
    if ( !c.m_wrecked ) press( c, tp );
    if ( c.m_wrecked || c.m_finished || m_mode == ModeE::DERBY ) return;
    c.m_dist += ds;
    float L = m_track->m_length;
    int   lap = (int)std::floor( c.m_dist / L );
    if ( lap > c.m_lap && c.m_dist > 0 )
    {
        c.m_lap = lap;
        c.m_lastLap = m_time - c.m_lapStart;
        c.m_lapStart = m_time;
        if ( lap >= 2 || m_mode == ModeE::TRIAL )
        {
            if ( c.m_bestLap <= 0 || c.m_lastLap < c.m_bestLap ) c.m_bestLap = c.m_lastLap;
            if ( m_bestLap <= 0 || c.m_lastLap < m_bestLap )
            {
                m_bestLap = c.m_lastLap;
                m_bestLapCar = i;
            }
        }
        bool decides = m_mode == ModeE::RACE || m_mode == ModeE::TRIAL || ( ( m_mode == ModeE::HEIST || m_mode == ModeE::CORTEGE ) && i == m_truck );
        if ( decides && c.m_lap >= m_laps )
        {
            c.m_finished = true;
            c.m_finishTime = m_time;
            m_finishOrder.push_back( i );
            event( EvE::FINISH, i, c.m_pos, 1, (int)m_finishOrder.size() );
        }
        else
        {
            event( EvE::LAP, i, c.m_pos, 1, c.m_lap );
            if ( decides && c.m_lap == m_laps - 1 ) event( EvE::FINAL_LAP, i, c.m_pos );
        }
    }
    // Driving the wrong way round.
    Vector2 dir = m_track->wayAt( tp );
    if ( dot( c.m_vel, dir ) < -3.0f )
    {
        c.m_wrongWay += Dt;
        if ( c.m_wrongWay > 1.5f && c.m_wrongWay - Dt <= 1.5f ) event( EvE::WRONG_WAY, i, c.m_pos );
    }
    else
        c.m_wrongWay = 0;
}

std::vector<int> World::order() const
{
    std::vector<int> o( m_cars.size() );
    for ( size_t i = 0; i < o.size(); ++i ) o[i] = (int)i;
    std::stable_sort( o.begin(), o.end(), [&]( int a, int b ) {
        const Car &A = m_cars[a], &B = m_cars[b];
        // Given up: behind everybody.
        if ( ( A.m_dist < -1e8f ) != ( B.m_dist < -1e8f ) ) return B.m_dist < -1e8f;
        if ( m_mode == ModeE::HEIST )
        {
            // By the sacks; the truck is none of them.
            if ( ( a == m_truck ) != ( b == m_truck ) ) return b == m_truck;
            if ( A.m_loot != B.m_loot ) return A.m_loot > B.m_loot;
            if ( A.m_wrecked != B.m_wrecked ) return !A.m_wrecked;
            return A.m_dist > B.m_dist;
        }
        if ( m_mode == ModeE::CORTEGE )
        {
            // The winners first, then by what they did to the others; the hearse is none of them.
            if ( ( a == m_truck ) != ( b == m_truck ) ) return b == m_truck;
            if ( m_teamWon && A.m_setup.m_team != B.m_setup.m_team ) return A.m_setup.m_team == m_teamWon;
            return A.m_dealt > B.m_dealt;
        }
        if ( m_mode == ModeE::LAST )
        {
            // Who still drives, by the way; then the ones who are out, the later the better.
            bool oa = A.m_wrecked || A.m_collected, ob = B.m_wrecked || B.m_collected;
            if ( oa != ob ) return !oa;
            return oa ? A.m_outTime > B.m_outTime : A.m_dist > B.m_dist;
        }
        if ( m_mode == ModeE::DERBY )
        {
            if ( A.m_wrecked != B.m_wrecked ) return !A.m_wrecked;
            if ( A.m_wrecked ) return A.m_wreckTime < B.m_wreckTime;   // the later wreck ranks higher
            return A.m_hp / A.m_maxHp > B.m_hp / B.m_maxHp;
        }
        if ( A.m_finished != B.m_finished ) return A.m_finished;
        if ( A.m_finished ) return A.m_finishTime < B.m_finishTime;
        if ( A.m_wrecked != B.m_wrecked ) return !A.m_wrecked;
        if ( A.m_wrecked ) return A.m_dist > B.m_dist;
        return A.m_dist > B.m_dist;
    } );
    return o;
}

void World::places()
{
    std::vector<int> o = order();
    for ( size_t p = 0; p < o.size(); ++p )
    {
        Car &c = m_cars[o[p]];
        int  place = (int)p + 1;
        if ( ( c.m_setup.m_human || c.m_setup.m_player ) && c.m_place > 0 && place < c.m_place && m_phase == PhaseE::RACE &&
             !c.m_wrecked && p + 1 < o.size() && m_mode != ModeE::HEIST && m_mode != ModeE::CORTEGE )
        {
            if ( c.m_setup.m_human ) event( EvE::OVERTAKE, o[p], c.m_pos, 1, 0, o[p + 1] );
            if ( m_time > 6.0f && !m_cars[o[p + 1]].m_wrecked ) applaud( o[p], StyleE::OVERTAKE, 40.0f );
        }
        c.m_place = place;
    }
    if ( !o.empty() ) m_leader = o[0];
}

void World::damage( int victim, float amount, int by, Vector2 at )
{
    Car &c = m_cars[victim];
    if ( c.m_wrecked || amount <= 0 || mates( by, victim ) || m_breakTime >= 0 ) return;
    amount *= c.m_dmgTaken;
    if ( by >= 0 && by != victim ) amount *= m_cars[by].m_dmgDealt;
    if ( c.m_stage >= 0 ) amount *= bossArmor( c, at );
    c.m_hp -= amount;
    c.m_damage += amount;
    if ( by >= 0 && by != victim ) m_cars[by].m_dealt += amount;
    m_dmgBy[std::clamp( m_source, 0, 5 )] += amount;
    c.m_lastSource = std::clamp( m_source, 0, 5 );
    // The panel nearest to the hit flies off when the armour falls below the next of these shares.
    float share = c.m_maxHp > 0 ? c.m_hp / c.m_maxHp : 1.0f;
    if ( c.m_stage >= 0 && c.m_st->m_until > 0 && share <= c.m_st->m_until ) bossFalls( victim, by >= 0 && by != victim ? by : m_time - c.m_lastHitTime < 6.0f ? c.m_lastHitBy : -1 );
    if ( c.m_stage < 0 ) while ( c.m_partsLost < PanelCount && share < PanelOff[c.m_partsLost] ) losePanel( victim, at );
    // A heavy blow on a car already battered tears off the wheel nearest to it (guns never do; docs/DESIGN.md "A wheel
    // off"). It drives on, on three.
    if ( c.m_hp > 0 && share < WheelAt && c.m_wheelOff < 0 && c.m_lastSource >= 1 && c.m_lastSource <= 3 && amount > c.m_maxHp * 0.07f &&
         victim != m_truck && c.m_stage < 0 && !( s_without & NO_WHEELS ) )
    {
        Vector2 q = local( c, at );
        c.m_wheelOff = ( q.y >= 0 ? 0 : 2 ) + ( q.x >= 0 ? 1 : 0 );
        event( EvE::WHEEL, victim, c.m_pos, 1, c.m_wheelOff, by );
    }
    c.m_hitFlash = 1.0f;
    if ( by >= 0 && by != victim )
    {
        c.m_lastHitBy = by;
        c.m_lastHitTime = m_time;
    }
    if ( c.m_hp <= 0 )
    {
        int killer = by >= 0 && by != victim ? by : ( m_time - c.m_lastHitTime < 6.0f ? c.m_lastHitBy : -1 );
        wreck( victim, killer );
    }
}

float World::progress() const
{
    if ( m_mode == ModeE::DERBY || !m_track || m_track->m_arena ) return clampf( m_time / 150.0f, 0, 1 );
    float far = 0.0f;
    for ( const Car &c : m_cars ) far = std::max( far, c.m_finished ? 1e9f : c.m_dist );
    return clampf( far / std::max( 1.0f, m_track->m_length * std::max( 1, m_laps ) ), 0, 1 );
}

void World::losePanel( int i, Vector2 at )
{
    // Where each panel sits, in shares of the half length forwards and the half width to the right.
    static const Vector2 where[PanelCount] = { { 0, 1.0f }, { 0, -1.0f }, { 0, 0.55f }, { -1.0f, 0.05f }, { 1.0f, 0.05f }, { 0, -0.75f } };
    Car    &c = m_cars[i];
    Vector2 q = local( c, at );
    q = { q.x / std::max( 0.5f, c.m_wid * 0.5f ), q.y / std::max( 0.5f, c.m_len * 0.5f ) };
    int   pick = -1;
    float best = 1e9f;
    for ( int k = 0; k < PanelCount; ++k )
    {
        if ( c.m_panels & ( 1 << k ) ) continue;
        float d = dist2( q, where[k] );
        if ( d < best )
        {
            best = d;
            pick = k;
        }
    }
    ++c.m_partsLost;
    if ( pick < 0 ) return;
    c.m_panels |= 1 << pick;
    event( EvE::PART, i, c.m_pos, 1, pick, -1 );
}

void World::explode( Vector2 at, float radius, float dmg, int by )
{
    for ( size_t k = 0; k < m_ice.size(); ++k )
        if ( float d = len( sub( m_track->m_ice[k].m_pos, at ) ) - m_track->m_ice[k].m_r; d < radius && !m_ice[k].m_open )
            m_ice[k].m_load += 0.65f * std::min( 1.0f, dmg / 40.0f );
    event( EvE::EXPLODE, by, at, radius );
    if ( !m_breaks.empty() ) blastPanels( at, radius * 0.8f, by );
    for ( size_t k = 0; k < m_cars.size(); ++k )
    {
        Car  &c = m_cars[k];
        float d = std::max( 0.0f, len( sub( c.m_pos, at ) ) - 1.0f );
        if ( d >= radius ) continue;
        float f = 1.0f - d / radius;
        m_source = 1;
        damage( (int)k, dmg * ( 0.35f + 0.65f * f ), by, at );
        c.m_vel = add( c.m_vel, mul( norm( sub( c.m_pos, at ) ), 11.0f * f * 1400.0f / c.m_mass ) );
        c.m_yaw += m_rng.range( -2.5f, 2.5f ) * f;
        // Right under it: over it goes.
        if ( !c.m_wrecked && !mates( by, (int)k ) && (int)k != m_truck && dmg * ( 0.35f + 0.65f * f ) > TipBlast && f > 0.55f && m_rng.chance( 0.17f ) ) tumble( (int)k, sub( c.m_pos, at ), 4.2f + 2.6f * f, by );
    }
    for ( Barrel &b : m_barrels )
        if ( !b.m_gone && len( sub( b.m_pos, at ) ) < radius * 0.8f )
        {
            b.m_gone = true;
            event( EvE::BARREL, by, b.m_pos );
            explode( b.m_pos, 7.0f, 35.0f, by );
        }
    for ( Loose &l : m_loose )
    {
        if ( l.m_gone ) continue;
        float d = len( sub( l.m_pos, at ) );
        if ( d >= radius * 1.3f ) continue;
        Vector2 away = d > 0.01f ? mul( sub( l.m_pos, at ), 1.0f / d ) : Vector2{ 1, 0 };
        knock( l, mul( away, 14.0f * ( 1.0f - d / ( radius * 1.3f ) ) + 2.0f ), away, by );
        l.m_vy = std::max( l.m_vy, 5.0f );
    }
}

void World::wreck( int i, int by )
{
    Car &c = m_cars[i];
    if ( c.m_wrecked ) return;
    c.m_wrecked = true;
    c.m_hp = 0;
    c.m_wreckTime = 0;
    c.m_outTime = m_time;
    c.m_wreckedBy = by;
    if ( m_mode == ModeE::HEIST && i != m_truck && c.m_loot > 0 )
    {
        // Its sacks lie on the road again.
        dropLoot( c.m_pos, c.m_hint, c.m_loot );
        event( EvE::LOOT, i, c.m_pos, 1, 0, by );
        c.m_loot = 0;
    }
    c.m_firing = false;
    c.m_bomb = 0;
    if ( by >= 0 && by != i ) ++m_cars[by].m_wrecks;
    event( EvE::WRECK, i, c.m_pos, 1, 0, by );
    if ( by >= 0 && by != i ) applaud( by, StyleE::WRECK, 200.0f );
    if ( c.m_pot > 0 )
    {
        event( EvE::STYLE, i, c.m_pos, c.m_pot, (int)StyleE::LOST );
        c.m_pot = 0.0f;
    }
    explode( c.m_pos, 5.0f, 8.0f, by );
    // At speed, or blown up, it does not just stop.
    float v = len( c.m_vel );
    if ( ( v > 11.0f || c.m_lastSource == 1 ) && m_rng.chance( 0.75f ) )
    {
        float   s = dot( c.m_vel, c.right() );
        Vector2 push = add( mul( c.right(), std::fabs( s ) > 2.0f ? s : m_rng.chance( 0.5f ) ? 6.0f : -6.0f ), mul( c.fwd(), c.m_lastSource == 1 && m_rng.chance( 0.4f ) ? 20.0f : 0.0f ) );
        tumble( i, push, clampf( 3.4f + v * 0.09f + ( c.m_lastSource == 1 ? 1.4f : 0.0f ), 3.4f, 7.2f ), by );
    }
}

bool World::resetCar( int i )
{
    // Back on the track (docs/DESIGN.md "Seeing the road"): for a car stuck against a wall, turned round or lost.
    // Its price is the way back and the standstill; the wait between two keeps it from being a brake or a weapon.
    if ( i < 0 || i >= (int)m_cars.size() || m_phase != PhaseE::RACE ) return false;
    Car &c = m_cars[i];
    if ( !c.racing() || m_time - c.m_resetAt < ResetWait ) return false;
    const Track &T = *m_track;
    // The room at a spot: metres to the nearest thing it would stand in (a car or a wreck, an obstacle, a rock, a
    // barrel, something dropped), none near a wall.
    auto room = [&]( Vector2 p, float most ) {
        Vector2 push;
        if ( T.outside( p, push ) > -2.5f ) return 0.0f;
        float r = most;
        for ( size_t k = 0; k < m_cars.size(); ++k )
            if ( (int)k != i ) r = std::min( r, len( sub( m_cars[k].m_pos, p ) ) - 2.5f );
        for ( const ObstacleSpot &o : T.m_obstacles ) r = std::min( r, len( sub( o.m_pos, p ) ) - o.m_r );
        for ( const Rock &k : m_rocks ) r = std::min( r, len( sub( k.m_pos, p ) ) - k.m_r );
        for ( const Barrel &b : m_barrels )
            if ( !b.m_gone ) r = std::min( r, len( sub( b.m_pos, p ) ) - 0.6f );
        for ( const Hazard &h : m_hazards )
            if ( !h.m_gone ) r = std::min( r, len( sub( h.m_pos, p ) ) - h.m_r );
        for ( size_t k = 0; k < m_ice.size(); ++k )
            if ( m_ice[k].m_open || m_ice[k].m_load > 0.6f ) r = std::min( r, len( sub( T.m_ice[k].m_pos, p ) ) - T.m_ice[k].m_r - 1.5f );
        return std::max( 0.0f, r );
    };
    float bestRoom = -1.0f, bestS = T.wrap( c.m_s - 8.0f ), bestLat = 0.0f;
    if ( m_mode == ModeE::DERBY || T.m_arena )
    {
        // An arena has no behind: the spot farthest from the others.
        for ( size_t k = 0; k < T.m_s.size(); k += 3 )
            for ( float lat : { T.m_s[k].m_line, 0.0f } )
            {
                float r = room( T.pointAt( T.m_s[k].m_s, lat ), 500.0f );
                if ( r > bestRoom )
                {
                    bestRoom = r;
                    bestS = T.m_s[k].m_s;
                    bestLat = lat;
                }
            }
    }
    else
    {
        // On the racing line 8 m behind; when something stands there, beside it or further back. Never on a level
        // crossing or a drawbridge.
        for ( float back = 8.0f; back <= 62.0f && bestRoom < 4.0f; back += 6.0f )
        {
            float s = T.wrap( c.m_s - back );
            bool  mover = false;
            for ( const MoverSpot &m : T.m_movers )
                if ( m.m_kind != "rockfall" && m.m_kind != "blackout" && std::fabs( T.delta( m.m_s, s ) ) < m.m_len * 0.5f + 8.0f ) mover = true;
            if ( mover ) continue;
            const TrackSample &t = T.sampleAt( s );
            for ( float lat : { t.m_line, t.m_line * 0.5f, t.m_line - 3.5f, t.m_line + 3.5f } )
            {
                lat = clampf( lat, -t.m_half + 2.0f, t.m_half - 2.0f );
                float r = room( T.pointAt( s, lat ), 30.0f );
                if ( r > bestRoom + 0.5f )
                {
                    bestRoom = r;
                    bestS = s;
                    bestLat = lat;
                }
            }
        }
    }
    Vector2  p = T.pointAt( bestS, bestLat );
    TrackPos tp = T.locate( p, T.indexAt( bestS ) );
    if ( m_mode != ModeE::DERBY ) c.m_dist += T.delta( c.m_s, tp.m_s );   // the way back is raced again
    c.m_hint = tp.m_i;
    c.m_s = tp.m_s;
    c.m_pos = p;
    c.m_vel = { 0, 0 };
    c.m_yaw = 0;
    c.m_head = headingOf( T.sampleAt( bestS ).m_dir );
    c.m_steerVis = c.m_skid = c.m_lean = c.m_pitch = 0;
    c.m_y = c.m_vy = 0;
    c.m_air = false;
    c.m_tip = 0;
    c.m_tipAngle = 0;
    c.m_ai.m_cut = -1;
    c.m_oilSlip = 0;
    c.m_wrongWay = 0;
    c.m_ai.m_stuck = c.m_ai.m_reverse = 0;
    c.m_resetAt = m_time;
    c.m_ghostUntil = m_time + ResetGhost;
    return true;
}

}   // namespace grave
