/**
 * @file Breaks.cpp
 * @brief What cars drive through (docs/DESIGN.md "Walls to drive through"): gates across side ways, sheds and tents over
 *        them, a hoarding across the road. Everything is made of panels as wide as a car; a car fast enough bursts those
 *        it meets, the hole stays for the race, and whoever makes it opens the way for everybody.
 * @author Rene Weller
 */
#include "Sim.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

/** @brief What a panel is made of: how fast a middling car (1200 kg) must be, what it costs, what bullets do. */
struct Stuff
{
    float m_need;     ///< m/s
    float m_loss;     ///< the share of its speed that a car loses
    float m_damage;   ///< damage at 25 m/s
    float m_hp;       ///< bullets' damage until it falls (bullets fly through canvas)
};

const Stuff Stuffs[] = {
    { 5.0f, 0.045f, 1.0f, 45.0f },    // WOOD
    { 12.0f, 0.15f, 7.0f, 170.0f },   // BRICK
    { 1.5f, 0.015f, 0.0f, 0.0f },     // CLOTH
    { 8.0f, 0.08f, 3.0f, 90.0f },     // METAL
    { 3.0f, 0.025f, 1.5f, 10.0f },    // GLASS
    { 9.0f, 0.10f, 4.0f, 90.0f },     // ICE
    { 3.5f, 0.05f, 0.0f, 35.0f },     // HEDGE
};

/** @brief A panel's look. */
struct Look
{
    const char     *m_model;
    BreakSpot::MatE m_mat;
};

constexpr Look Planks = { "brk_planks", BreakSpot::WOOD }, Fair = { "brk_fair", BreakSpot::WOOD }, Brick = { "brk_brick", BreakSpot::BRICK },
               Stone = { "brk_stone", BreakSpot::BRICK }, Tile = { "brk_tile", BreakSpot::BRICK }, Sheet = { "brk_sheet", BreakSpot::METAL },
               Wire = { "brk_wire", BreakSpot::METAL }, Cloth = { "brk_cloth", BreakSpot::CLOTH }, Mourn = { "brk_cloth_dark", BreakSpot::CLOTH },
               Glass = { "brk_glass", BreakSpot::GLASS }, Ice = { "brk_ice", BreakSpot::ICE }, Hedge = { "brk_hedge", BreakSpot::HEDGE },
               Crypt = { "brk_crypt", BreakSpot::BRICK }, CryptDoor = { "brk_crypt_door", BreakSpot::WOOD };

/** @brief What a venue shuts its side ways with, what stands over them, what is put across its road. */
struct Kind
{
    const char *m_venue;
    Look        m_gate[2], m_house[2];
    const char *m_roof[2];
    Look        m_across;
};

const Kind Kinds[] = {
    { "junkyard", { Sheet, Planks }, { Sheet, Planks }, { "brk_roof_sheet", "brk_roof_barn" }, Sheet },
    { "cemetery", { Stone, Planks }, { Mourn, Crypt }, { "brk_roof_mourn", "brk_roof_crypt" }, Mourn },
    { "docks", { Wire, Planks }, { Sheet, Brick }, { "brk_roof_sheet", "brk_roof_sheet" }, Planks },
    { "desert", { Planks, Brick }, { Planks, Cloth }, { "brk_roof_barn", "brk_roof_tent" }, Planks },
    { "refinery", { Wire, Brick }, { Sheet, Brick }, { "brk_roof_sheet", "brk_roof_sheet" }, Wire },
    { "swamp", { Planks, Planks }, { Planks, Planks }, { "brk_roof_barn", "brk_roof_barn" }, Planks },
    { "downtown", { Planks, Brick }, { Glass, Brick }, { "brk_roof_glass", "brk_roof_slate" }, Planks },
    { "pass", { Ice, Planks }, { Planks, Planks }, { "brk_roof_ice", "brk_roof_ice" }, Ice },
    { "fairground", { Fair, Cloth }, { Cloth, Cloth }, { "brk_roof_tent", "brk_roof_tent" }, Fair },
    { "proving", { Wire, Brick }, { Sheet, Planks }, { "brk_roof_sheet", "brk_roof_barn" }, Brick },
    { "estate", { Hedge, Stone }, { Glass, Mourn }, { "brk_roof_glass", "brk_roof_mourn" }, Hedge },
    { "metro", { Tile, Planks }, { Tile, Sheet }, { "", "" }, Planks },
    { "lake", { Ice, Planks }, { Planks, Ice }, { "brk_roof_ice", "brk_roof_ice" }, Ice },
    { "airport", { Wire, Planks }, { Sheet, Cloth }, { "brk_roof_sheet", "brk_roof_tent" }, Cloth },
};

constexpr float PanelW = 2.6f, HouseD = 8.0f;

}   // namespace

void Track::findBreaks( const Catalog &cat )
{
    m_breaks.clear();
    if ( m_arena || !m_venue || !m_def || m_def->m_medals[0] > 0 || !m_def->m_shortcuts ) return;
    const Kind *kind = nullptr;
    for ( const Kind &k : Kinds )
        if ( m_venue->m_name == k.m_venue ) kind = &k;
    if ( !kind ) return;
    Rng      rng;
    uint32_t h = 2166136261u;
    for ( char c : m_name ) h = ( h ^ (unsigned char)c ) * 16777619u;
    rng.seed( h ^ 0xb4ea2024u );
    int wall = 0;
    // A row of panels across a way: 'half' to either side of its middle.
    auto row = [&]( Vector2 mid, Vector2 dir, float half, const Look &look, int cut, float s, int house ) {
        int     n = std::max( 1, (int)std::lround( half * 2.0f / PanelW ) );
        float   w = half * 2.0f / n;
        Vector2 across = perp( dir );
        for ( int k = 0; k < n; ++k )
        {
            BreakSpot b;
            b.m_mat = look.m_mat;
            b.m_model = look.m_model;
            b.m_rest = b.m_model + "_rest";
            b.m_lat = -half + ( k + 0.5f ) * w;
            b.m_pos = add( mid, mul( across, b.m_lat ) );
            b.m_dir = dir;
            b.m_w = w;
            b.m_cut = cut;
            b.m_s = s;
            b.m_wall = wall;
            b.m_house = house;
            m_breaks.push_back( b );
        }
        ++wall;
    };
    auto roadGap = [&]( Vector2 p ) {
        // How far a place lies outside the road's own walls (a side way does not count).
        float best = 1e9f;
        for ( const TrackSample &t : m_s )
            if ( dist2( t.m_pos, p ) < 40.0f * 40.0f )
                best = std::min( best, std::max( std::fabs( dot( sub( p, t.m_pos ), t.m_right ) ) - t.m_half - t.m_shoulder, std::fabs( dot( sub( p, t.m_pos ), t.m_dir ) ) - 2.0f ) );
        return best;
    };
    int houses = 0;
    for ( size_t c = 0; c < m_cuts.size(); ++c )
    {
        const Shortcut &cut = m_cuts[c];
        if ( !rng.chance( 0.75f ) ) continue;   // some stand open
        auto dirAt = [&]( float u ) { return norm( sub( cutPoint( (int)c, u + 1.5f ), cutPoint( (int)c, u - 1.5f ) ) ); };
        const float half = cut.m_half + 1.2f;
        // The first place where the whole gate stands beside the road; the same from the other end.
        auto stands = [&]( float u ) {
            Vector2 p = cutPoint( (int)c, u ), a = perp( dirAt( u ) );
            for ( float k = -1.0f; k <= 1.0f; k += 0.5f )
                if ( roadGap( add( p, mul( a, k * ( half - 0.2f ) ) ) ) < 0.4f ) return false;
            return true;
        };
        float in = cut.m_from + 1.0f, out = cut.m_to - 1.0f;
        while ( in < out && !stands( in ) ) in += 1.0f;
        while ( out > in && !stands( out ) ) out -= 1.0f;
        if ( out - in < 6.0f ) continue;
        const Look &gate = kind->m_gate[rng.chance( 0.5f ) ? 1 : 0];
        row( cutPoint( (int)c, in ), dirAt( in ), half, gate, (int)c, cut.m_s0, -1 );
        // A building over the way where it runs straight enough.
        float best = 0, at = -1;
        for ( float u = in + HouseD * 0.5f + 7.0f; u < out - HouseD * 0.5f - 5.0f; u += 1.0f )
        {
            float bend = std::fabs( wrapRad( headingOf( dirAt( u + HouseD * 0.5f ) ) - headingOf( dirAt( u - HouseD * 0.5f ) ) ) );
            float score = 0.3f - bend;
            Vector2 p = cutPoint( (int)c, u ), a = perp( dirAt( u ) );
            for ( float k : { -1.0f, 1.0f } )
                for ( float q : { -HouseD * 0.5f, HouseD * 0.5f } )
                    if ( roadGap( add( add( p, mul( a, k * ( half + 0.4f ) ) ), mul( dirAt( u ), q ) ) ) < 0.8f ) score = -1;
            if ( score > best ) best = score, at = u;
        }
        if ( at > 0 && rng.chance( 0.85f ) )
        {
            int         pick = rng.chance( 0.5f ) ? 1 : 0;
            const bool  crypt = m_def->m_house == "crypt" || kind->m_house[pick].m_model == Crypt.m_model;
            const Look &look = crypt ? Crypt : kind->m_house[pick];
            const char *roof = crypt ? "brk_roof_crypt" : kind->m_roof[pick];
            Vector2     p = cutPoint( (int)c, at ), d = dirAt( at ), a = perp( d );
            const size_t first = m_breaks.size();
            // (A crypt's walls have an outside, -z of their model.)
            row( add( p, mul( d, -HouseD * 0.5f ) ), mul( d, crypt ? -1.0f : 1.0f ), half, look, (int)c, cut.m_s0, houses );
            row( add( p, mul( d, HouseD * 0.5f ) ), d, half, look, (int)c, cut.m_s0, houses );
            // Its door is in the middle, in front and behind: who aims well drives through rotten oak, who does not through stone.
            for ( size_t k = first; k < m_breaks.size() && crypt; ++k )
                if ( BreakSpot &b = m_breaks[k]; std::fabs( b.m_lat ) < b.m_w * 0.75f )
                {
                    b.m_mat = CryptDoor.m_mat;
                    b.m_model = CryptDoor.m_model;
                    b.m_rest = b.m_model + "_rest";
                }
            for ( float side : { -1.0f, 1.0f } ) row( add( p, mul( a, side * ( half + 0.1f ) ) ), mul( a, crypt ? side : 1.0f ), HouseD * 0.5f, look, -1, cut.m_s0, houses );
            if ( roof[0] )
            {
                BreakSpot b;
                b.m_mat = look.m_mat;
                b.m_model = roof;
                b.m_pos = p;
                b.m_dir = d;
                b.m_roof = true;
                b.m_house = houses;
                b.m_wall = -1;
                b.m_s = cut.m_s0;
                m_breaks.push_back( b );
            }
            // Nothing else stands in there.
            auto inside = [&]( Vector2 q, float r ) {
                Vector2 e = sub( q, p );
                return std::fabs( dot( e, a ) ) < half + 1.0f + r && std::fabs( dot( e, d ) ) < HouseD * 0.5f + 1.0f + r;
            };
            m_props.erase( std::remove_if( m_props.begin(), m_props.end(), [&]( const PropSpot &q ) { return inside( q.m_pos, 1.2f ); } ), m_props.end() );
            m_loose.erase( std::remove_if( m_loose.begin(), m_loose.end(), [&]( const LooseSpot &q ) { return inside( q.m_pos, 0.3f ); } ), m_loose.end() );
            if ( crypt )
            {
                // Who lies in there: stone coffins along the walls, candles, and one on wheels between the doors.
                auto put = [&]( const char *model, float x, float z, float turn, float r, float h ) {
                    const ModelDef *md = cat.model( model );
                    if ( !md ) return;
                    LooseSpot l;
                    l.m_model = model;
                    l.m_pos = add( p, add( mul( a, x ), mul( d, z ) ) );
                    l.m_rot = headingOf( d ) / Deg + turn;
                    l.m_r = r;
                    l.m_h = h;
                    if ( md->m_smash.m_on )
                    {
                        l.m_smash = &md->m_smash;
                        l.m_kind = md->m_smash.m_kind;
                        l.m_r = md->m_smash.m_r;
                        l.m_h = md->m_smash.m_h;
                    }
                    m_loose.push_back( l );
                };
                for ( float x : { -1.0f, 1.0f } )
                {
                    for ( float z : { -1.0f, 1.0f } ) put( "crypt_sarcophagus", x * 4.1f, z * 1.75f, z < 0 ? 180.0f : 0.0f, 0, 0 );
                    put( "crypt_candles", x * 3.0f, 0.0f, 90.0f, 0.4f, 1.6f );
                }
                put( "crypt_bier", 0.0f, 0.6f, 0.0f, 0, 0 );
            }
            ++houses;
        }
        if ( out - in > 16.0f ) row( cutPoint( (int)c, out ), dirAt( out ), half, gate, (int)c, cut.m_s1, -1 );
    }
    // On some tracks a hoarding right across the road: the first round's leader opens it, or is shown how.
    if ( !rng.chance( 0.55f ) ) return;
    float bestS = -1, best = 0;
    for ( float s = m_length * 0.22f; s < m_length * 0.8f; s += 6.0f )
    {
        bool ok = true;
        for ( float d = -30.0f; d <= 24.0f; d += 6.0f )
        {
            const TrackSample &t = sampleAt( s + d );
            ok = ok && std::fabs( t.m_curv ) < 0.006f && !t.m_bridge;
        }
        const TrackSample &t = sampleAt( s );
        float              reach = t.m_half + t.m_shoulder;
        auto               clear = [&]( float at, float before, float after ) { return delta( s, at ) < -before || delta( s, at ) > after; };
        for ( const MoverSpot &m : m_movers ) ok = ok && ( m.m_kind == "blackout" || clear( m.m_s, m.m_len * 0.5f + 40.0f, m.m_len * 0.5f + 40.0f ) );
        for ( const RampSpot &r : m_ramps ) ok = ok && clear( r.m_s, 50.0f, 24.0f );
        for ( const PieceSpot &p : m_pieces ) ok = ok && clear( p.m_s, 42.0f, 42.0f );
        for ( const IceSpot &i : m_ice ) ok = ok && clear( i.m_s, 24.0f, 24.0f );
        for ( const Shortcut &c : m_cuts ) ok = ok && clear( c.m_s0, 34.0f, 34.0f ) && clear( c.m_s1, 34.0f, 34.0f );
        for ( const ObstacleSpot &o : m_obstacles ) ok = ok && dist2( o.m_pos, t.m_pos ) > 20.0f * 20.0f;
        for ( const HazardSpot &z : m_hazards ) ok = ok && dist2( z.m_pos, t.m_pos ) > 13.0f * 13.0f;
        for ( const PickupSpot &q : m_pickups ) ok = ok && dist2( q.m_pos, t.m_pos ) > 12.0f * 12.0f;
        if ( ok )
            for ( size_t k = 0; k < m_s.size(); k += 2 )
                if ( std::fabs( delta( m_s[k].m_s, s ) ) > 40.0f && dist2( m_s[k].m_pos, t.m_pos ) < ( m_reach + reach ) * ( m_reach + reach ) ) ok = false;
        if ( !ok ) continue;
        if ( float r = rng.range( 0.2f, 1.0f ); r > best ) best = r, bestS = s;
    }
    if ( bestS < 0 ) return;
    const TrackSample &t = sampleAt( bestS );
    size_t             first = m_breaks.size();
    row( t.m_pos, t.m_dir, t.m_half + t.m_shoulder - 0.15f, kind->m_across, -1, bestS, -1 );
    for ( size_t k = first; k < m_breaks.size(); ++k ) m_breaks[k].m_across = true;
    m_loose.erase( std::remove_if( m_loose.begin(), m_loose.end(), [&]( const LooseSpot &q ) { return std::fabs( dot( sub( q.m_pos, t.m_pos ), t.m_dir ) ) < 1.2f && dist2( q.m_pos, t.m_pos ) < 400.0f; } ),
                   m_loose.end() );
}

bool World::cutShut( int cut ) const
{
    // A gate in the way's middle that still stands.
    for ( size_t k = 0; k < m_breaks.size(); ++k )
    {
        const BreakSpot &b = m_track->m_breaks[k];
        if ( b.m_cut == cut && !b.m_roof && !m_breaks[k].m_gone && std::fabs( b.m_lat ) < b.m_w * 0.6f ) return true;
    }
    return false;
}

void World::burst( int k, int by, Vector2 vel )
{
    Break &b = m_breaks[(size_t)k];
    if ( b.m_gone ) return;
    const BreakSpot &p = m_track->m_breaks[(size_t)k];
    bool             first = true;
    for ( size_t q = 0; q < m_breaks.size(); ++q )
        if ( (int)q != k && m_track->m_breaks[q].m_wall == p.m_wall && !m_track->m_breaks[q].m_roof && m_breaks[q].m_gone ) first = false;
    b.m_gone = true;
    b.m_at = m_time;
    b.m_vel = vel;
    event( EvE::BREAK, by, p.m_pos, first ? 1.0f : 0.0f, (int)p.m_mat, k );
    if ( p.m_house >= 0 )
        for ( size_t q = 0; q < m_breaks.size(); ++q )
            if ( m_track->m_breaks[q].m_roof && m_track->m_breaks[q].m_house == p.m_house && !m_breaks[q].m_gone )
            {
                // The roof comes down with the first wall.
                m_breaks[q].m_gone = true;
                m_breaks[q].m_at = m_time;
                m_breaks[q].m_vel = vel;
                event( EvE::BREAK, by, m_track->m_breaks[q].m_pos, 2.0f, (int)m_track->m_breaks[q].m_mat, (int)q );
                // A crypt opened: the stands have a word for it.
                if ( const ModelDef *md = g_data.model( m_track->m_breaks[q].m_model ); md && md->m_smash.m_points > 0 && by >= 0 )
                    applaud( by, StyleE::SMASHED, md->m_smash.m_points, md->m_name );
            }
    if ( first && by >= 0 && p.m_house < 0 ) applaud( by, StyleE::THROUGH, p.m_mat == BreakSpot::BRICK ? 160.0f : 100.0f );
}

void World::rollThrough( const Loose &l )
{
    // What rolls on wheels does not stop at a door.
    if ( m_breaks.empty() || dot( l.m_vel, l.m_vel ) < 36.0f ) return;
    for ( size_t k = 0; k < m_breaks.size(); ++k )
    {
        const BreakSpot &p = m_track->m_breaks[k];
        if ( m_breaks[k].m_gone || p.m_roof ) continue;
        Vector2 e = sub( l.m_pos, p.m_pos );
        if ( std::fabs( dot( e, p.m_dir ) ) < 1.3f && std::fabs( dot( e, perp( p.m_dir ) ) ) < p.m_w * 0.5f + 0.4f ) burst( (int)k, -1, l.m_vel );
    }
}

void World::breakThrough( Car &c, int i )
{
    // Called for every car after its obstacles: a panel it meets bursts, or holds it.
    if ( m_breaks.empty() || c.m_y > 1.6f ) return;
    Vector2 f = c.fwd(), r = c.right();
    float   hl = c.m_len * 0.5f + 0.12f, hw = c.m_wid * 0.5f + 0.1f, v = len( c.m_vel ), heavy = c.m_mass / 1200.0f;
    bool    paid = false;
    for ( size_t k = 0; k < m_breaks.size(); ++k )
    {
        Break           &b = m_breaks[k];
        const BreakSpot &p = m_track->m_breaks[k];
        if ( b.m_gone || p.m_roof || dist2( p.m_pos, c.m_pos ) > ( hl + p.m_w ) * ( hl + p.m_w ) ) continue;
        // Where along the panel the car's box touches it.
        Vector2 across = perp( p.m_dir );
        for ( int q = -3; q <= 3; ++q )
        {
            Vector2 at = add( p.m_pos, mul( across, q * p.m_w / 6.6f ) ), e = sub( at, c.m_pos );
            float   x = dot( e, r ), y = dot( e, f );
            if ( std::fabs( x ) >= hw || std::fabs( y ) >= hl ) continue;
            const Stuff &st = Stuffs[(int)p.m_mat];
            float        into = std::fabs( dot( c.m_vel, p.m_dir ) );
            if ( into * std::sqrt( heavy ) >= st.m_need )
            {
                burst( (int)k, i, c.m_vel );
                if ( !paid )
                {
                    paid = true;
                    c.m_vel = mul( c.m_vel, 1.0f - std::min( 0.3f, st.m_loss / heavy ) );
                    if ( st.m_damage > 0 && !c.m_wrecked && m_time - c.m_brokeAt > 0.5f )
                    {
                        m_source = 3;
                        damage( i, st.m_damage * std::min( 1.6f, v / 25.0f ) * ( c.m_setup.m_ram ? 0.35f : 1.0f ), -1, at );
                    }
                    c.m_brokeAt = m_time;
                }
            }
            else
            {
                // Too slow: it holds, and suffers.
                float side = dot( sub( c.m_pos, p.m_pos ), p.m_dir ) >= 0 ? 1.0f : -1.0f, vn = dot( c.m_vel, p.m_dir ) * side;
                float deep = std::fabs( x ) < hw && std::fabs( y ) < hl ? std::min( hw - std::fabs( x ), hl - std::fabs( y ) ) : 0.0f;
                c.m_pos = add( c.m_pos, mul( p.m_dir, side * std::min( deep, 0.35f ) ) );
                if ( vn < 0 )
                {
                    c.m_vel = sub( c.m_vel, mul( p.m_dir, side * vn * 1.15f ) );
                    c.m_yaw *= 0.7f;
                    b.m_hp += -vn * 14.0f;
                    if ( b.m_hp >= std::max( 30.0f, st.m_hp ) ) burst( (int)k, i, mul( p.m_dir, -side * 4.0f ) );
                }
            }
            break;
        }
    }
}

bool World::hitPanel( Vector2 at, float dmg, int by, Vector2 way )
{
    // A bullet or a rocket at this place: does a panel stop it?
    for ( size_t k = 0; k < m_breaks.size(); ++k )
    {
        Break           &b = m_breaks[k];
        const BreakSpot &p = m_track->m_breaks[k];
        if ( b.m_gone || p.m_roof || p.m_mat == BreakSpot::CLOTH ) continue;
        Vector2 e = sub( at, p.m_pos );
        if ( std::fabs( dot( e, p.m_dir ) ) > 0.75f || std::fabs( dot( e, perp( p.m_dir ) ) ) > p.m_w * 0.5f ) continue;
        b.m_hp += dmg;
        if ( b.m_hp >= Stuffs[(int)p.m_mat].m_hp ) burst( (int)k, by, mul( norm( way ), 9.0f ) );
        return true;
    }
    return false;
}

void World::blastPanels( Vector2 at, float radius, int by )
{
    for ( size_t k = 0; k < m_breaks.size(); ++k )
    {
        const BreakSpot &p = m_track->m_breaks[k];
        if ( m_breaks[k].m_gone || p.m_roof || dist2( p.m_pos, at ) > ( radius + 0.8f ) * ( radius + 0.8f ) ) continue;
        burst( (int)k, by, mul( norm( sub( p.m_pos, at ) ), 10.0f ) );
    }
}

}   // namespace grave
