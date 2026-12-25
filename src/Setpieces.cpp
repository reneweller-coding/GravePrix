/**
 * @file Setpieces.cpp
 * @brief What breaks during a race (docs/DESIGN.md "Tracks that break"): the desert's water tower tips over the road, the
 *        junkyard's crane loses its load, the fairground's wheel tears loose and rolls away. Each track finds a place for
 *        its venue's piece by itself; once a race it falls in plain view of the player, seconds ahead of them, and the
 *        road stays narrow there until the end.
 * @author Rene Weller
 */
#include "Sim.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

/** @brief A venue's piece. */
struct Kind
{
    const char     *m_venue;
    PieceSpot::HowE m_how;
    const char     *m_stand, *m_model, *m_rest;   ///< what stays, what falls, what is left of it ("" the same)
    float           m_scale;
    float           m_edge;     ///< TOPPLE: how far before its middle it tips over its foot
    float           m_tall;     ///< TOPPLE: its height, DROP: how high it hangs, ROLL: its radius (all at that scale)
    float           m_thick;    ///< the radius of what then lies there
    SurfaceE        m_spill;    ///< what runs over the road (COUNT: nothing)
    float           m_spillR;
    bool            m_fire;
    const char     *m_call;     ///< what is shouted (German key)
};

const Kind Kinds[] = {
    { "junkyard", PieceSpot::DROP, "piece_crane", "wreck_stack", "", 1.5f, 0, 7.0f, 1.7f, SurfaceE::COUNT, 0, false, "Der Kran verliert seine Last!" },
    { "docks", PieceSpot::DROP, "piece_crane", "container", "", 1.0f, 0, 7.5f, 1.5f, SurfaceE::COUNT, 0, false, "Der Container fällt!" },
    { "desert", PieceSpot::TOPPLE, "", "water_tower", "", 0.92f, 2.5f, 12.6f, 1.9f, SurfaceE::MUD, 9.0f, false, "Der Wasserturm kippt!" },
    { "cemetery", PieceSpot::TOPPLE, "", "statue_reaper", "", 2.7f, 2.2f, 12.6f, 1.5f, SurfaceE::COUNT, 0, false, "Der Sensenmann fällt!" },
    { "estate", PieceSpot::TOPPLE, "", "tree_dead_big", "", 0.85f, 0.7f, 13.0f, 1.2f, SurfaceE::COUNT, 0, true, "Der Blitz fällt den alten Baum!" },
    { "swamp", PieceSpot::TOPPLE, "", "tree_swamp", "", 1.35f, 0.9f, 12.0f, 1.6f, SurfaceE::WATER, 7.0f, false, "Der Mangrovenbaum stürzt um!" },
    { "refinery", PieceSpot::TOPPLE, "", "piece_flare", "", 1.0f, 1.7f, 13.0f, 1.3f, SurfaceE::OIL, 6.0f, true, "Die Fackel kippt!" },
    { "proving", PieceSpot::ROLL, "piece_tyre_stand", "piece_tyre", "", 1.0f, 0, 3.2f, 3.0f, SurfaceE::COUNT, 0, false, "Der Prüfreifen reißt sich los!" },
    { "pass", PieceSpot::ROLL, "", "piece_snowball", "piece_snowheap", 1.0f, 0, 3.0f, 3.1f, SurfaceE::SNOW, 8.0f, false, "Lawine!" },
    { "downtown", PieceSpot::ROLL, "piece_donut_stand", "piece_donut", "", 1.0f, 0, 3.4f, 3.1f, SurfaceE::COUNT, 0, false, "Der Riesendonut rollt!" },
    { "fairground", PieceSpot::ROLL, "piece_ferris_stand", "piece_ferris_wheel", "", 0.62f, 0, 6.9f, 1.2f, SurfaceE::COUNT, 0, false, "Das Riesenrad reißt ab!" },
    { "metro", PieceSpot::TOPPLE, "", "piece_pillar", "", 1.0f, 1.1f, 12.4f, 1.5f, SurfaceE::WATER, 8.0f, false, "Der Pfeiler gibt nach!" },
    { "lake", PieceSpot::TOPPLE, "piece_ship", "piece_mast", "", 1.0f, 0.5f, 12.8f, 1.2f, SurfaceE::COUNT, 0, false, "Der Mast des Geisterschiffs kippt!" },
    { "airport", PieceSpot::ROLL, "piece_engine_stand", "piece_engine", "", 0.95f, 0, 2.8f, 2.9f, SurfaceE::OIL, 5.0f, true, "Das Triebwerk reißt ab!" },
};

/** @return how far a model reaches on the ground (from its part lines) */
float reachOf( const Catalog &cat, const std::string &name )
{
    const ModelDef *m = cat.model( name );
    if ( !m ) return 1.0f;
    float r = 0.3f;
    for ( const Line &p : m->m_parts )
    {
        float x = p.num( "x", 0 ), z = p.num( "z", 0 );
        r = std::max( r, std::sqrt( x * x + z * z ) + std::max( { p.num( "w", 0 ) * 0.5f, p.num( "d", 0 ) * 0.5f, p.num( "r", 0 ) } ) );
    }
    return r * m->m_scale;
}

}   // namespace

float PieceSpot::fallTime() const
{
    if ( m_how == TOPPLE ) return 1.7f;
    if ( m_how == DROP ) return std::sqrt( m_tall / 4.9f );
    return std::sqrt( 2.0f * m_way / RollAccel );
}

void Track::findPiece( const Catalog &cat )
{
    m_pieces.clear();
    if ( m_arena || !m_def || !m_def->m_piece || !m_venue || m_s.empty() || m_length < 420.0f ) return;
    const Kind *kind = nullptr;
    for ( const Kind &k : Kinds )
        if ( m_venue->m_name == k.m_venue ) kind = &k;
    if ( !kind || !cat.model( kind->m_model ) ) return;
    uint32_t h = 2166136261u;
    for ( char c : m_name ) h = ( h ^ (unsigned char)c ) * 16777619u;
    Rng rng;
    rng.seed( h ^ 0x9e3779b9u );
    // The large props it must not stand in.
    std::vector<std::pair<Vector2, float>> big;
    for ( const PropSpot &p : m_props )
    {
        float r = p.m_car ? 2.6f : reachOf( cat, p.m_model ) * p.m_scale;
        big.push_back( { p.m_pos, std::min( r, 16.0f ) } );
    }
    auto  farFrom = [&]( float s, float at, float before, float behind ) {
        float d = delta( s, at );   // > 0: it lies further on
        return d < -behind || d > before;
    };
    // What stands or lies on the road before it: the field changes sides there.
    std::vector<float> lies;
    for ( const ObstacleSpot &o : m_obstacles ) lies.push_back( locate( o.m_pos, -1 ).m_s );
    for ( const HazardSpot &z : m_hazards )
        if ( z.m_kind == "oil" ) lies.push_back( locate( z.m_pos, -1 ).m_s );
    PieceSpot best;
    float     bestScore = -1e9f;
    for ( float s = 110.0f; s < m_length - 110.0f; s += 4.0f )
    {
        const TrackSample &t = sampleAt( s );
        bool               ok = t.m_half >= 4.6f && t.m_half + t.m_shoulder >= 7.0f;
        float              bend = 0;
        for ( float d = -44.0f; d <= 36.0f && ok; d += 4.0f )
        {
            const TrackSample &q = sampleAt( wrap( s + d ) );
            bend = std::max( bend, std::fabs( q.m_curv ) );
            ok = !q.m_bridge && ( std::fabs( d ) > 14.0f || ( q.m_wallL && q.m_wallR ) );
        }
        if ( !ok || bend > 0.03f ) continue;
        for ( const MoverSpot &m : m_movers ) ok = ok && ( m.m_kind == "blackout" || farFrom( s, m.m_s, m.m_len * 0.5f + 60.0f, m.m_len * 0.5f + 40.0f ) );
        for ( const RampSpot &r : m_ramps ) ok = ok && farFrom( s, r.m_s, 30.0f, 80.0f );
        for ( const GateSpot &g : m_gates ) ok = ok && farFrom( s, g.m_s, 60.0f, 60.0f );
        for ( const Shortcut &c : m_cuts ) ok = ok && farFrom( s, c.m_s0, 26.0f, 14.0f ) && farFrom( s, c.m_s1, 14.0f, 26.0f );
        for ( float at : lies ) ok = ok && farFrom( s, at, 28.0f, 85.0f );
        for ( const PatchSpot &p : m_patches )
            if ( p.m_surface == SurfaceE::OIL || p.m_surface == SurfaceE::ICE ) ok = ok && farFrom( s, p.m_s0, 50.0f, 50.0f );
        if ( !ok ) continue;
        // Straight out of a hairpin there is no time to change sides.
        float before = 0;
        for ( float d = -72.0f; d < -44.0f; d += 4.0f ) before = std::max( before, std::fabs( sampleAt( wrap( s + d ) ).m_curv ) );
        for ( float side : { -1.0f, 1.0f } )
        {
            PieceSpot p;
            p.m_how = kind->m_how;
            p.m_stand = kind->m_stand;
            p.m_model = kind->m_model;
            p.m_rest = kind->m_rest;
            p.m_call = kind->m_call;
            p.m_scale = kind->m_scale;
            p.m_edge = kind->m_edge;
            p.m_tall = kind->m_tall;
            p.m_fire = kind->m_fire;
            p.m_spill = kind->m_spill;
            p.m_spillR = kind->m_spillR;
            p.m_s = s;
            p.m_side = side;
            p.m_dir = mul( t.m_right, -side );
            p.m_along = t.m_dir;
            float edge = t.m_half + t.m_shoulder, foot = 0, need = 0, tip = 0;   // metres from the centre, towards its side
            auto  block = [&]( float lat, float along, float r ) {
                p.m_blocks.push_back( { add( add( t.m_pos, mul( t.m_right, lat * side ) ), mul( t.m_dir, along ) ), r } );
            };
            if ( p.m_how == PieceSpot::TOPPLE )
            {
                // It lies from the wall to about the middle of the road.
                tip = 0.6f;
                foot = std::max( edge + 1.0f + p.m_edge, tip + p.m_tall + p.m_edge );
                need = p.m_edge + 0.8f;
                for ( float lat = tip + kind->m_thick * 0.8f; lat < edge + 0.5f; lat += kind->m_thick * 1.25f ) block( lat, 0, kind->m_thick );
            }
            else if ( p.m_how == PieceSpot::DROP )
            {
                // The crane's boom reaches 7.8 m from its middle.
                foot = edge + 1.2f;
                float at = foot - 7.8f, half = p.m_model == "container" ? 3.0f : 2.9f;
                need = 0.4f;
                tip = at - half;
                for ( float u : { -half * 0.62f, 0.0f, half * 0.62f } ) block( at + u, 0, kind->m_thick );
                p.m_land = add( t.m_pos, mul( t.m_right, at * side ) );
            }
            else
            {
                foot = edge + p.m_tall * 0.55f + 3.0f;
                need = std::min( p.m_tall, 4.0f );
                float end = p.m_model == "piece_ferris_wheel" ? -( edge + p.m_tall + 2.0f ) : p.m_rest.empty() ? -( t.m_half - 2.2f ) : 2.8f;
                p.m_way = foot - end;
                p.m_land = add( t.m_pos, mul( t.m_right, end * side ) );
                if ( p.m_model == "piece_ferris_wheel" )
                {
                    // Gondolas it lost on its way.
                    tip = 1.6f;
                    block( 2.8f, 1.5f, 1.2f );
                    block( 5.4f, -2.0f, 1.2f );
                    Vector2 push;
                    if ( outside( p.m_land, push ) < p.m_tall - 1.0f || outsideCuts( p.m_land, push ) < p.m_tall ) continue;
                    bool free = true;
                    for ( auto &[at, r] : big ) free = free && ( r < 5.0f || dist2( at, p.m_land ) > ( r * 0.6f + p.m_tall ) * ( r * 0.6f + p.m_tall ) );
                    if ( !free ) continue;
                }
                else
                {
                    tip = p.m_rest.empty() ? end : end - kind->m_thick;
                    block( end, 0, kind->m_thick );
                }
            }
            p.m_foot = add( t.m_pos, mul( t.m_right, foot * side ) );
            if ( p.m_how == PieceSpot::TOPPLE ) p.m_land = add( t.m_pos, mul( t.m_right, ( foot - p.m_edge - p.m_tall * 0.75f ) * side ) );
            Vector2 push;
            if ( outside( p.m_foot, push ) < need || outsideCuts( p.m_foot, push ) < need + 1.0f ) continue;
            // What of the road is taken, and the lane that stays open.
            bool crossed = p.m_how == PieceSpot::ROLL && tip < -1.0f;   // it came to rest on the far half
            if ( crossed )
            {
                p.m_lat0 = std::min( ( tip - kind->m_thick ) * side, ( tip + kind->m_thick ) * side );
                p.m_lat1 = std::max( ( tip - kind->m_thick ) * side, ( tip + kind->m_thick ) * side );
                p.m_free = side * ( tip + kind->m_thick + edge ) * 0.5f;
            }
            else
            {
                p.m_lat0 = std::min( tip * side, edge * side );
                p.m_lat1 = std::max( tip * side, edge * side );
                p.m_free = -side * std::max( 2.4f - tip, ( edge - tip ) * 0.45f );
            }
            float open = crossed ? tip + kind->m_thick + edge : edge + tip;
            if ( open < 6.4f ) continue;
            // A long view, room beside the wall, few things in the way.
            float score = -bend * 420.0f - before * 160.0f + open * 0.6f + rng.range( 0.0f, 5.0f ) - std::fabs( s / m_length - 0.55f ) * 4.0f;
            for ( auto &[at, r] : big )
            {
                float d = std::sqrt( dist2( at, p.m_foot ) ) - r * 0.7f;
                if ( d < need + 2.0f ) score -= r > 4.5f ? 40.0f : 1.2f;
            }
            if ( score <= bestScore ) continue;
            bestScore = score;
            best = p;
        }
    }
    if ( bestScore < -30.0f ) return;
    m_pieces.push_back( best );
    // It needs its place: what stood there goes.
    float clear = best.m_how == PieceSpot::TOPPLE ? 4.2f : best.m_how == PieceSpot::DROP ? 5.0f : best.m_tall + 1.0f;
    auto  inWay = [&]( Vector2 q, float r ) {
        Vector2 d = sub( q, best.m_foot );
        float   u = dot( d, best.m_dir ), v = std::fabs( dot( d, best.m_along ) );
        float   from = best.m_how == PieceSpot::DROP ? -9.0f : -clear;
        if ( v < clear + r && u > from - r && u < clear + r ) return true;
        if ( best.m_how == PieceSpot::ROLL && best.m_model == "piece_ferris_wheel" )
            return dist2( q, best.m_land ) < ( best.m_tall + r ) * ( best.m_tall + r );
        return false;
    };
    size_t k = 0;
    m_props.erase( std::remove_if( m_props.begin(), m_props.end(), [&]( const PropSpot &p ) { return inWay( p.m_pos, std::min( big[k++].second, 3.0f ) ); } ), m_props.end() );
    m_loose.erase( std::remove_if( m_loose.begin(), m_loose.end(), [&]( const LooseSpot &l ) { return dist2( l.m_pos, best.m_land ) < 25.0f; } ), m_loose.end() );
    m_pickups.erase( std::remove_if( m_pickups.begin(), m_pickups.end(),
                                     [&]( const PickupSpot &p ) {
                                         for ( auto &[at, r] : best.m_blocks )
                                             if ( dist2( p.m_pos, at ) < ( r + 2.0f ) * ( r + 2.0f ) ) return true;
                                         return false;
                                     } ),
                     m_pickups.end() );
}

float World::pieceLane( float s, float lat ) const
{
    for ( size_t k = 0; k < m_pieces.size(); ++k )
    {
        const PieceSpot &p = m_track->m_pieces[k];
        if ( m_pieces[k].m_phase == Piece::IDLE ) continue;
        float ds = m_track->delta( s, p.m_s );   // > 0: it lies ahead
        if ( ds < -45.0f || ds > 80.0f || lat < p.m_lat0 - 2.4f || lat > p.m_lat1 + 2.4f ) continue;
        float t = ds > 0 ? clampf( ( 80.0f - ds ) / 55.0f, 0, 1 ) : clampf( ( ds + 45.0f ) / 35.0f, 0, 1 );
        t = t * t * ( 3 - 2 * t );
        return lat + ( p.m_free - lat ) * t;
    }
    return lat;
}

SurfaceE World::spilled( Vector2 p, SurfaceE under ) const
{
    for ( size_t k = 0; k < m_pieces.size(); ++k )
    {
        const PieceSpot &spot = m_track->m_pieces[k];
        if ( m_pieces[k].m_phase != Piece::DOWN || spot.m_spill == SurfaceE::COUNT ) continue;
        float r = spot.m_spillR * spillShare( m_pieces[k].m_t ) - 0.8f;
        if ( r > 0 && dist2( p, spot.m_land ) < r * r ) return spot.m_spill;
    }
    return under;
}

void World::pieces()
{
    const Track &T = *m_track;
    if ( T.m_pieces.empty() || m_mode == ModeE::TRIAL || m_mode == ModeE::DERBY || ( s_without & NO_PIECES ) || m_noPieces ) return;
    if ( m_pieces.size() != T.m_pieces.size() ) m_pieces.assign( T.m_pieces.size(), Piece() );
    // Whose race it is: the human in front, else whoever leads.
    int who = -1;
    for ( size_t i = 0; i < m_cars.size(); ++i )
        if ( m_cars[i].m_setup.m_player && m_cars[i].racing() && ( who < 0 || m_cars[i].m_dist > m_cars[(size_t)who].m_dist ) ) who = (int)i;
    if ( who < 0 ) who = m_leader;
    for ( size_t k = 0; k < m_pieces.size(); ++k )
    {
        const PieceSpot &p = T.m_pieces[k];
        Piece           &q = m_pieces[k];
        float            was = q.m_t, fall = p.fallTime();
        if ( q.m_phase == Piece::IDLE )
        {
            if ( m_cars.empty() || m_phase != PhaseE::RACE ) continue;
            // Not in the first lap nor so late that nobody drives round it: in a race of four laps in the second or third.
            const Car &c = m_cars[(size_t)who];
            int        lap = 1 + (int)( m_seed % (uint32_t)std::max( 1, m_laps - 2 ) );
            float      ds = T.delta( c.m_s, p.m_s ), need = std::max( 60.0f, c.speed() * ( Piece::Warn + fall + 0.9f ) + 14.0f );
            if ( c.m_lap < lap || m_laps < 2 || ds > need || ds < need - 14.0f || !c.racing() || c.m_wrongWay > 0 ) continue;
            q.m_phase = Piece::WARN;
            q.m_t = 0;
            event( EvE::PIECE, -1, p.m_foot, 1.0f, 0, -1, p.m_call );
            continue;
        }
        q.m_t += Dt;
        if ( q.m_phase == Piece::WARN && q.m_t >= Piece::Warn )
        {
            q.m_phase = Piece::FALL;
            q.m_t = 0;
            event( EvE::PIECE, -1, p.m_foot, 1.0f, 1 );
        }
        else if ( q.m_phase == Piece::FALL )
        {
            if ( p.m_how == PieceSpot::ROLL )
            {
                // Whoever is in its way is thrown along.
                float   x = 0.5f * PieceSpot::RollAccel * q.m_t * q.m_t, v = PieceSpot::RollAccel * q.m_t;
                Vector2 at = add( p.m_foot, mul( p.m_dir, x ) );
                for ( size_t i = 0; i < m_cars.size(); ++i )
                {
                    Car    &c = m_cars[i];
                    Vector2 d = sub( c.m_pos, at );
                    if ( std::fabs( dot( d, p.m_along ) ) > 1.0f + c.m_len * 0.5f || std::fabs( dot( d, p.m_dir ) ) > p.m_tall * 0.45f + c.m_wid ) continue;
                    if ( m_time - c.m_moverHit < 2.0f || c.m_gone ) continue;
                    c.m_moverHit = m_time;
                    c.m_vel = add( mul( c.m_vel, 0.35f ), mul( p.m_dir, v * 0.9f + 4.0f ) );
                    c.m_yaw += m_rng.range( -2.5f, 2.5f );
                    m_source = 5;
                    event( EvE::CRASH, (int)i, c.m_pos, 24.0f );
                    damage( (int)i, 45.0f, -1, c.m_pos );
                    tumble( (int)i, p.m_dir, 5.2f, -1 );
                }
            }
            if ( was < fall && q.m_t >= fall )
            {
                q.m_phase = Piece::DOWN;
                q.m_t = 0;
                event( EvE::PIECE, -1, p.m_land, 1.0f, 2 );
                for ( auto &[at, r] : p.m_blocks )
                {
                    Rock rock;
                    rock.m_pos = at;
                    rock.m_r = r;
                    rock.m_piece = true;
                    m_rocks.push_back( rock );
                    for ( size_t i = 0; i < m_cars.size(); ++i )
                    {
                        Car &c = m_cars[i];
                        if ( c.m_gone || len( sub( c.m_pos, at ) ) > r + 1.5f || m_time - c.m_moverHit < 2.0f ) continue;
                        c.m_moverHit = m_time;
                        m_source = 5;
                        event( EvE::CRASH, (int)i, c.m_pos, 24.0f );
                        damage( (int)i, 55.0f, -1, at );
                        c.m_vel = mul( c.m_vel, 0.3f );
                    }
                }
                if ( p.m_fire && p.m_spill == SurfaceE::OIL ) explode( p.m_land, 7.0f, 35.0f, -1 );
            }
        }
    }
}

}   // namespace grave
