/**
 * @file Boss.cpp
 * @brief The champions' monsters in the showdown (docs/DESIGN.md "Monsters in stages", data/cars/bosses.txt): three stages,
 *        each with its own armour, weapons and place beside the player. When a stage's armour is gone the monster loses what
 *        carried it, drops a crate of ammunition and a wrench, and fights on in another way, a little slower in the sprint.
 * @author Rene Weller
 */
#include "Sim.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{
constexpr float Grace = 1.3f;        ///< seconds after a stage's fall in which hits count a quarter
constexpr float SprintFrom = 0.55f;  ///< the last lap's share from which the monster only wants to win
}   // namespace

void World::bossInit( int i )
{
    Car &c = m_cars[(size_t)i];
    auto it = g_data.m_stages.find( c.m_setup.m_car );
    if ( it == g_data.m_stages.end() || it->second.empty() || !m_track || m_track->m_arena ) return;
    m_boss = i;
    c.m_maxHp *= it->second[0].m_armor;
    c.m_hp = c.m_maxHp;
    bossStage( c, 0 );
    c.m_stageAt = -100.0f;
    c.m_ammo = c.m_maxAmmo = 1.0e6f;
}

void World::bossMatch()
{
    // A duel wants two of a kind: the monster's engine, top speed and tyres are its own, but never far from the player's
    // (a well tuned car keeps a small edge, a poor one is not run over).
    Car &c = m_cars[(size_t)m_boss];
    for ( const Car &p : m_cars )
        if ( p.m_setup.m_player )
        {
            float edge = 0.02f * ( g_data.difficulty( m_difficulty ).m_aiSpeed - 0.9f ) / 0.1f;   // the harder, the closer
            c.m_power = clampf( c.m_power, ( 0.94f + edge ) * p.m_power, 1.02f * p.m_power );
            c.m_top = clampf( c.m_top, ( 0.96f + edge ) * p.m_top, 1.02f * p.m_top );
            // What the tyres hold, not only their number: the steering help's hold more (TyreHold).
            float hold = sideGrip( p ) / std::max( 0.1f, sideGrip( c ) );
            c.m_grip *= clampf( 1.0f, 0.98f * hold, 1.04f * hold );
            c.m_brakeF = clampf( c.m_brakeF, 0.97f * p.m_brakeF, 1.1f * p.m_brakeF );
            c.m_steerF = std::max( c.m_steerF, 0.95f * p.m_steerF );
        }
}

void World::bossStage( Car &c, int k )
{
    const std::vector<StageDef> &all = g_data.m_stages.at( c.m_setup.m_car );
    c.m_stage = std::clamp( k, 0, (int)all.size() - 1 );
    c.m_st = &all[(size_t)c.m_stage];
    c.m_stageAt = m_time;
    const StageDef &st = *c.m_st;
    const GunDef   *gun = st.m_gun.empty() || st.m_gun == "-" ? g_data.gun( c.m_def->m_gun ) : g_data.gun( st.m_gun );
    if ( gun ) c.m_gun = gun;
    if ( st.m_mass > 0 ) c.m_mass = st.m_mass;
    if ( st.m_length > 0 ) c.m_len = st.m_length;
    if ( st.m_mass > 0 || st.m_length > 0 ) c.m_inertia = c.m_mass * ( c.m_len * c.m_len + c.m_wid * c.m_wid ) / 12.0f;
    if ( st.m_temper >= 0 ) c.m_setup.m_aggression = st.m_temper;
    c.m_setup.m_ram = st.m_ram;
    c.m_dmgDealt = std::sqrt( st.m_deal );   // it counts twice: on the bullet and on the hit
    c.m_turret = c.m_head;
    c.m_dropIn = std::min( 2.0f, st.m_dropEvery );
    c.m_throwIn = std::min( 2.5f, st.m_throwEvery );
    c.m_nitroIn = st.m_nitroEvery * 0.5f;
    for ( int &n : c.m_rear ) n = 0;
    for ( int &n : c.m_front ) n = 0;
    c.m_nitro = 0;
}

float World::bossArmor( const Car &c, Vector2 at ) const
{
    const StageDef &st = *c.m_st;
    float           k = m_time - c.m_stageAt < Grace ? 0.25f : 1.0f;
    if ( m_source > 1 ) return k;   // plates stop bullets and blasts, not walls
    Vector2 d = sub( at, c.m_pos );
    float   x = std::fabs( dot( d, c.right() ) ) / std::max( 0.5f, c.m_wid ), y = dot( d, c.fwd() ) / std::max( 0.5f, c.m_len );
    return k * ( std::fabs( y ) < x ? st.m_side : y > 0 ? st.m_front : st.m_rear );
}

void World::bossFalls( int i, int by )
{
    Car                         &c = m_cars[(size_t)i];
    const std::vector<StageDef> &all = g_data.m_stages.at( c.m_setup.m_car );
    if ( c.m_stage + 1 >= (int)all.size() ) return;
    c.m_hp = c.m_st->m_until * c.m_maxHp;   // one stage at a time
    bossStage( c, c.m_stage + 1 );
    c.m_vel = mul( c.m_vel, 0.8f );
    c.m_yaw += m_rng.range( 0.0f, 1.0f ) < 0.5f ? -1.1f : 1.1f;
    event( EvE::STAGE, i, c.m_pos, 1, c.m_stage, by );
    if ( by >= 0 ) applaud( by, StyleE::STAGE, 250.0f );
    for ( const StageDef::Loss &q : c.m_st->m_losses )
    {
        if ( !q.m_burst ) continue;
        Lost l;
        l.m_model = q.m_model;
        l.m_pos = add( c.m_pos, sub( mul( c.right(), q.m_at.x ), mul( c.fwd(), q.m_at.z ) ) );
        l.m_vel = add( mul( c.m_vel, 0.75f ), mul( c.right(), m_rng.range( -3.0f, 3.0f ) ) );
        l.m_y = q.m_at.y;
        l.m_vy = 3.0f;
        l.m_head = c.m_head;
        l.m_spin = m_rng.range( -2.2f, 2.2f );
        l.m_car = i;
        l.m_by = by;
        l.m_hint = c.m_hint;
        m_lost.push_back( l );
    }
    // What it carried lies on the road behind it: ammunition on one side, a wrench on the other.
    TrackPos           tp = m_track->locate( c.m_pos, c.m_hint );
    const TrackSample &t = m_track->sampleAt( tp.m_s - 14.0f );
    float              side = m_rng.chance( 0.5f ) ? 1.0f : -1.0f;
    for ( int k = 0; k < 2; ++k )
    {
        Pickup p;
        p.m_kind = k ? "wrench" : "ammo";
        p.m_pos = add( t.m_pos, mul( t.m_right, side * ( k ? -0.45f : 0.45f ) * t.m_half ) );
        p.m_once = true;
        m_pickups.push_back( p );
    }
}

void World::bossDrive( int i, CarInput &in )
{
    Car            &c = m_cars[(size_t)i];
    const StageDef &st = *c.m_st;
    // Whom it hunts: the player (in tests the car that drives for them).
    int prey = -1;
    for ( size_t k = 0; k < m_cars.size(); ++k )
        if ( (int)k != i && m_cars[k].racing() && ( prey < 0 || m_cars[k].m_setup.m_player ) ) prey = (int)k;
    if ( st.m_regen > 0 && m_time - c.m_lastHitTime > 1.5f )
    {
        const std::vector<StageDef> &all = g_data.m_stages.at( c.m_setup.m_car );
        float                        most = c.m_stage > 0 ? all[(size_t)c.m_stage - 1].m_until * c.m_maxHp : c.m_maxHp;
        c.m_hp = std::max( c.m_hp, std::min( most, c.m_hp + st.m_regen * Dt ) );
    }
    in.m_drop = in.m_rocket = in.m_nitro = false;
    if ( st.m_gun == "-" ) in.m_fire = false;
    if ( prey < 0 )
    {
        c.m_hunt = 1.0f;
        return;
    }
    const Car &p = m_cars[(size_t)prey];
    Vector2    to = sub( p.m_pos, c.m_pos );
    float      dl = len( to ), ahead = c.m_dist - p.m_dist;   // metres in front of the player
    // Where it wants to be; in the last lap's second half in front, whatever it costs.
    float total = m_track->m_length * std::max( 1, m_laps );
    bool  sprint = p.m_dist > total - m_track->m_length * ( 1.0f - SprintFrom );
    bool  turn = st.m_pass != 0 && std::fmod( m_time - std::max( 0.0f, c.m_stageAt ), 22.0f ) > 11.0f;
    float want = sprint ? 25.0f : turn ? st.m_pass : st.m_near;
    float goal = clampf( 1.0f + ( want - ahead ) / 70.0f, 0.75f, st.m_chase );
    // Left behind and out of sight it is no fun at all: then it makes up ground, but not in the sprint.
    if ( want - ahead > 50.0f && !sprint ) goal = std::max( goal, std::min( 1.7f, 1.0f + ( want - ahead - 20.0f ) / 120.0f ) );
    if ( sprint ) goal = std::min( goal, st.m_chase );
    c.m_hunt += clampf( goal - c.m_hunt, -0.7f * Dt, 0.35f * Dt );
    if ( m_time < 3.0f ) return;
    if ( !st.m_turret.empty() )
    {
        // The turret follows by itself, no faster than it can turn, and fires in bursts.
        Vector2 at = add( to, mul( sub( p.m_vel, c.m_vel ), dl / std::max( 40.0f, c.m_gun->m_speed ) ) );
        float   off = wrapRad( headingOf( at ) - c.m_turret );
        c.m_turret = wrapRad( c.m_turret + clampf( off, -1.9f * Dt, 1.9f * Dt ) );
        c.m_burst -= Dt;
        if ( c.m_burst < -1.4f && std::fabs( off ) < 0.15f && dl < c.m_gun->m_range * 0.8f ) c.m_burst = 1.1f;
        in.m_fire = c.m_burst > 0;
    }
    c.m_dropIn -= Dt;
    c.m_throwIn -= Dt;
    c.m_nitroIn -= Dt;
    if ( st.m_drop >= 0 && c.m_dropIn <= 0 && ahead > 5.0f && ahead < 60.0f )
    {
        // Only for somebody behind it.
        for ( int &n : c.m_rear ) n = 0;
        c.m_rear[st.m_drop] = 1;
        c.m_rearSel = st.m_drop;
        in.m_drop = true;
        c.m_dropTimer = 0;
        c.m_dropIn = st.m_dropEvery * m_rng.range( 0.8f, 1.3f );
    }
    if ( st.m_throw >= 0 && c.m_throwIn <= 0 && dl > 9.0f && dl < ( st.m_throw == (int)FrontE::ROCKET ? 90.0f : 30.0f ) &&
         std::fabs( wrapRad( headingOf( to ) - c.m_head ) ) < ( st.m_throw == (int)FrontE::ROCKET ? 0.3f : 0.12f ) )
    {
        for ( int &n : c.m_front ) n = 0;
        c.m_front[st.m_throw] = 1;
        c.m_frontSel = st.m_throw;
        in.m_rocket = true;
        c.m_rocketTimer = 0;
        c.m_throwIn = st.m_throwEvery * m_rng.range( 0.8f, 1.3f );
    }
    if ( st.m_nitroEvery > 0 && c.m_nitroIn <= 0 && ahead < want - 6.0f && std::fabs( m_track->sampleAt( c.m_s + 25.0f ).m_curv ) < 0.006f && c.speed() > 12.0f )
    {
        c.m_nitro = 1;
        in.m_nitro = true;
        c.m_nitroIn = st.m_nitroEvery;
    }
    if ( st.m_scythe > 0 )
    {
        // Blades on the hubs: whoever drives beside it.
        c.m_scytheIn -= Dt;
        if ( c.m_scytheIn <= 0 )
            for ( size_t k = 0; k < m_cars.size(); ++k )
            {
                Car &o = m_cars[k];
                if ( (int)k == i || o.m_wrecked || o.m_gone ) continue;
                Vector2 d = sub( o.m_pos, c.m_pos );
                float   x = std::fabs( dot( d, c.right() ) ) - ( c.m_wid + o.m_wid ) * 0.5f, y = std::fabs( dot( d, c.fwd() ) );
                if ( x > 0.95f || x < -0.5f || y > ( c.m_len + o.m_len ) * 0.42f ) continue;
                c.m_scytheIn = 0.25f;
                Vector2 at = add( c.m_pos, mul( d, 0.55f ) );
                m_source = 2;
                damage( (int)k, st.m_scythe * 0.25f, i, at );
                event( EvE::CRASH, i, at, 7.0f, 1, (int)k );
            }
    }
    if ( st.m_trail && std::fmod( m_time - c.m_stageAt, 4.2f ) < 1.7f && c.speed() > 6.0f && std::fabs( c.m_dist - c.m_trailAt ) > 2.3f && !c.m_air )
    {
        // Fuel on the road, alight: a line to steer out of, with gaps.
        c.m_trailAt = c.m_dist;
        Hazard z;
        z.m_kind = Hazard::FIRE;
        z.m_owner = i;
        z.m_pos = sub( c.m_pos, mul( c.fwd(), c.m_len * 0.5f + 0.6f ) );
        z.m_r = 1.35f;
        z.m_arm = 0.15f;
        z.m_life = 5.0f + m_rng.range( 0.0f, 1.0f );
        z.m_damage = 20.0f;
        m_hazards.push_back( z );
    }
}

void World::lostThings()
{
    if ( m_boss >= 0 && !m_bossDone && m_cars[(size_t)m_boss].m_wrecked )
    {
        // Nobody left to race: the lap the other is on is the last one.
        m_bossDone = true;
        for ( const Car &p : m_cars )
            if ( p.racing() && std::min( m_laps, p.m_lap + 1 ) < m_laps )
            {
                m_laps = std::max( 1, p.m_lap + 1 );
                event( EvE::FINAL_LAP, (int)( &p - m_cars.data() ), p.m_pos, 1, 1 );
            }
    }
    for ( size_t k = 0; k < m_lost.size(); ++k )
    {
        Lost &l = m_lost[k];
        l.m_fuse -= Dt;
        l.m_vy -= 18.0f * Dt;
        l.m_y += l.m_vy * Dt;
        if ( l.m_y <= 0 )
        {
            l.m_y = 0;
            l.m_vy = l.m_vy < -3.0f ? -0.25f * l.m_vy : 0.0f;
        }
        float slow = std::max( 0.0f, 1.0f - ( l.m_y > 0 ? 0.3f : 1.7f ) * Dt );
        l.m_vel = mul( l.m_vel, slow );
        l.m_spin *= slow;
        l.m_head = wrapRad( l.m_head + l.m_spin * Dt );
        l.m_pos = add( l.m_pos, mul( l.m_vel, Dt ) );
        Vector2 push;
        float   out = m_track->outside( l.m_pos, push );
        if ( out > -1.2f )
        {
            l.m_pos = add( l.m_pos, mul( push, out + 1.2f ) );
            float vn = dot( l.m_vel, push );
            if ( vn < 0 ) l.m_vel = sub( l.m_vel, mul( push, 1.3f * vn ) );
        }
    }
    for ( size_t k = 0; k < m_lost.size(); )
    {
        if ( m_lost[k].m_fuse > 0 )
        {
            ++k;
            continue;
        }
        Lost l = m_lost[k];
        m_lost.erase( m_lost.begin() + (long long)k );
        explode( l.m_pos, 7.5f, 24.0f, l.m_by );
    }
}

}   // namespace grave
