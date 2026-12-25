/**
 * @file Builder.cpp
 * @brief Tracks of one's own: the code, the road from the drawing, and what the game puts beside and on it.
 * @author Rene Weller
 */
#include "Builder.h"

#include "Data.h"
#include "Parse.h"
#include "Util.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace grave
{

namespace
{

/**
 * @brief What a place offers a track of one's own: lists of "model every off" (rows), "model off" (single things),
 *        surfaces, "model radius" (things on the road), and what moves there.
 *        The code holds a place's number: new ones go to the end, none is ever taken out.
 */
struct Dress
{
    const char *m_venue, *m_lamp;
    float       m_width;
    const char *m_rows, *m_props, *m_patches, *m_things, *m_movers;
};

const Dress Dresses[] = {
    { "junkyard", "", 15, "tire_pile 14 2|wreck_stack 8 0|scrap_pile 16 4|tire_stack 6 0", "shack_tin 3|car_crusher 1|oil_tank_small 3|billboard 2|crate_stack 2",
      "mud|oil|gravel", "wreck_car 2.2|pillar_concrete 1.4", "train" },
    { "cemetery", "lamp_old", 15, "cypress 14 1|gravestone 5 2|gravestone_cross 5 2|wreath 10 1", "crypt 5|gravestone_angel 4|tree_dead 3|chapel 8",
      "water|gravel", "gravestone 0.8|gravestone_angel 1.0", "" },
    { "docks", "lamp_harbor", 13, "container_stack 25 3|bollard 12 0|warehouse 45 4|crate_stack 15 1|barrel_oil 12 1", "crate_stack 2|forklift 3|container_stack 4",
      "water|oil|metal", "forklift 1.8", "drawbridge" },
    { "desert", "", 13, "cactus 22 4|rock_red 30 3|tumbleweed 40 3|cactus_tall 35 5|wreck_rust 40 4", "motel_sign 2|skull_cow 1|billboard 4|gas_pump 2|motel 6",
      "sand", "wreck_rust 2.2|rock_red 2.0", "train" },
    { "refinery", "lamp_sodium", 14, "pipe_rack 16 3|barrel_stack 38 2|valve 20 2|barrel_oil 10 1|flare_stack 80 8", "billboard 3|wreck_car 1|tank_oil 10",
      "oil|metal", "pillar_concrete 1.2", "train" },
    { "swamp", "lantern", 13, "tree_swamp 24 4|reeds 12 1", "dock_wood 1|gator 2|billboard 3|stilt_hut 6|boat_wreck 4", "mud|water", "wreck_car 2.0", "" },
    { "downtown", "lamp_city", 16, "building_a 26 6|building_b 24 6|building_tall 32 8|parked_car 14 0", "traffic_light 0|neon_sign 2|bus_stop 1|newsstand 1|billboard 3",
      "water|cobble", "pillar_concrete 1.2", "train" },
    { "pass", "lamp_street", 12, "fir_snow 20 5|fir_tree 22 5|avalanche_fence 18 3|rock_snow 14 2|snow_bank 30 1", "sign_curve 1|cabin_wood 6|lift_pylon 6",
      "ice|gravel", "rock_snow 1.8", "rockfall" },
    { "fairground", "lamp_street", 16, "flag_pole 15 1|bulb_arch 40 1|tire_stack 6 0|tent_striped 24 3|balloon_stand 36 2|ticket_booth 60 4",
      "clown_head 3|ghost_train 2|billboard 6", "oil|sand|dirt", "tire_stack 1.6|crate_stack 1.2|clown_head 2.0", "" },
    { "proving", "", 17, "flag_pole 10 1|tank_trap 15 1|barbed_post 10 1|target_board 40 8|sandbag_wall 16 1", "watchtower 6|tank_wreck 5|crater 3|bunker 4|radar_dish 8",
      "sand|gravel", "tank_trap 1.2|tank_wreck 2.5", "" },
    { "estate", "lamp_gothic", 17, "gargoyle 18 1|manor_wall 12 10|tree_dead_big 30 6", "iron_gate 0|mausoleum_large 5|fountain_skull 6", "water|mud",
      "gargoyle 1.3|fountain_skull 2.5", "" },
    { "metro", "lamp_metro", 13, "metro_pillar 16 2|metro_bench 9 2|metro_waiting 8 2", "metro_kiosk 3|metro_dead 4|metro_stairs 5|metro_gates 3|ticket_machine 2|vending 2|metro_fan 2",
      "water|metal|cobble", "metro_pillar 0.9|metro_rubble 1.9", "train" },
    { "lake", "lamp_lake", 15, "reeds_snow 8 2|ice_hut 20 5|ice_fishing 13 2|ice_floe_big 24 3", "pier_frozen 5|boat_frozen 4|ice_yacht 5|snowmobile 2|warn_ice 1", "ice|water", "", "" },
    { "airport", "lamp_apron", 16, "baggage_cart 26 3|stairs_truck 30 5", "taxi_sign 1|hangar 14|windsock 3|fuel_truck 4|tower_control 8", "metal|asphalt|cobble", "cargo_pod 1.8",
      "plane|blast" },
};
constexpr int DressCount = (int)( sizeof Dresses / sizeof *Dresses );

const Dress &dressOf( const std::string &venue )
{
    for ( const Dress &d : Dresses )
        if ( venue == d.m_venue ) return d;
    return Dresses[1];
}

/** @return a list's entries, each split at the blanks */
std::vector<std::vector<std::string>> listOf( const char *text )
{
    std::vector<std::vector<std::string>> out;
    std::vector<std::string>              words = { "" };
    for ( const char *c = text; *text; ++c )
    {
        if ( *c == ' ' ) words.push_back( "" );
        else if ( *c == '|' || !*c )
        {
            out.push_back( words );
            words = { "" };
            if ( !*c ) break;
        }
        else words.back() += *c;
    }
    return out;
}

const char *Letters = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";   // no I, L, O, U: nothing to mistake

uint32_t hashOf( const std::string &s )
{
    uint32_t h = 2166136261u;
    for ( char c : s ) h = ( h ^ (uint8_t)c ) * 16777619u;
    return h ^ ( h >> 15 );
}

/** @brief Bits into letters and back. */
struct Bits
{
    std::vector<bool> m_b;
    size_t            m_at = 0;
    void put( int v, int n )
    {
        for ( int i = n - 1; i >= 0; --i ) m_b.push_back( ( v >> i ) & 1 );
    }
    int get( int n )
    {
        int v = 0;
        while ( n-- > 0 ) v = v * 2 + ( m_at < m_b.size() && m_b[m_at] ), ++m_at;
        return v;
    }
};

/** @return the code without its dashes */
std::string plainCode( const OwnTrack &o )
{
    int span = 1;   // the furthest step between two corners decides the bits for all of them
    for ( size_t i = 1; i < o.m_p.size(); ++i )
        span = std::max( { span, std::abs( o.m_p[i].m_x - o.m_p[i - 1].m_x ), std::abs( o.m_p[i].m_y - o.m_p[i - 1].m_y ) } );
    int wide = span < 8 ? 0 : span < 16 ? 1 : span < 32 ? 2 : 3, venue = (int)( &dressOf( o.m_venue ) - Dresses );
    Bits b;
    b.put( 1, 2 );   // the version: the first letter is never the prefix's G
    b.put( venue, 5 );
    b.put( std::clamp( o.m_laps, 1, 9 ), 4 );
    b.put( o.m_width & 3, 2 );
    b.put( o.m_danger & 3, 2 );
    b.put( o.m_weather & 3, 2 );
    b.put( o.m_ramps, 1 );
    b.put( o.m_cuts, 1 );
    b.put( o.m_dice & 63, 6 );
    b.put( wide, 2 );
    b.put( std::min( (int)o.m_p.size(), OwnMax ), 5 );
    int n = wide + 4, half = 1 << ( n - 1 );
    for ( size_t i = 1; i < o.m_p.size() && i < (size_t)OwnMax; ++i )
    {
        b.put( o.m_p[i].m_x - o.m_p[i - 1].m_x + half, n );
        b.put( o.m_p[i].m_y - o.m_p[i - 1].m_y + half, n );
    }
    while ( b.m_b.size() % 5 ) b.put( 0, 1 );
    std::string s;
    while ( b.m_at < b.m_b.size() ) s += Letters[b.get( 5 )];
    uint32_t h = hashOf( s );
    s += Letters[h & 31];
    s += Letters[( h >> 5 ) & 31];
    return s;
}

/** @brief The road from the corners: rounded as wide as there is room, the start in the longest straight. */
struct Road
{
    struct Bend
    {
        float m_deg, m_r, m_after;   ///< how far it turns (right positive), its radius, the straight after it
    };
    Vector2                              m_start = { 0, 0 };
    float                                m_heading = 0, m_first = 0;   ///< degrees; the straight from the start line on
    std::vector<Bend>                    m_bends;
    std::vector<std::pair<float, float>> m_straights;   ///< from, to along the lap (the start's first)
    float                                m_length = 0;
};

Road roadOf( const std::vector<OwnTrack::Cell> &cells )
{
    // Corners that are none (on a line with their neighbours, twice the same) go.
    std::vector<Vector2> p;
    for ( const OwnTrack::Cell &c : cells )
        if ( Vector2 q = { c.m_x * OwnCell, c.m_y * OwnCell }; p.empty() || len( sub( q, p.back() ) ) > 0.1f ) p.push_back( q );
    while ( p.size() > 1 && len( sub( p.front(), p.back() ) ) < 0.1f ) p.pop_back();
    auto turn = [&]( size_t i ) {
        Vector2 a = p[( i + p.size() - 1 ) % p.size()], b = p[i], c = p[( i + 1 ) % p.size()];
        return wrapRad( headingOf( sub( c, b ) ) - headingOf( sub( b, a ) ) );
    };
    for ( size_t i = 0; i < p.size() && p.size() > 2; )
        if ( std::fabs( turn( i ) ) < 0.03f ) p.erase( p.begin() + (long long)i );
        else ++i;
    size_t n = p.size();
    Road   r;
    if ( n < 3 ) return r;
    std::vector<float> edge( n ), t( n ), want( n ), tang( n, 0.0f );
    for ( size_t i = 0; i < n; ++i ) edge[i] = len( sub( p[( i + 1 ) % n], p[i] ) );
    for ( size_t i = 0; i < n; ++i )
    {
        t[i] = turn( i );
        float a = std::fabs( t[i] );
        want[i] = ( a > 2.1f ? 24.0f : a > 1.1f ? 34.0f : a > 0.6f ? 48.0f : 70.0f ) * std::tan( std::min( a, 3.0f ) * 0.5f );
        tang[i] = std::min( { want[i], edge[i] * 0.5f, edge[( i + n - 1 ) % n] * 0.5f } );
    }
    for ( int pass = 0; pass < 3; ++pass )   // what a neighbour does not need
        for ( size_t i = 0; i < n; ++i )
            tang[i] = std::max( 1.0f, std::min( { want[i], edge[i] - tang[( i + 1 ) % n], edge[( i + n - 1 ) % n] - tang[( i + n - 1 ) % n] } ) );
    size_t best = 0;
    auto   rest = [&]( size_t i ) { return std::max( 0.0f, edge[i] - tang[i] - tang[( i + 1 ) % n] ); };
    for ( size_t i = 1; i < n; ++i )
        if ( rest( i ) > rest( best ) + 0.01f ) best = i;
    Vector2 way = norm( sub( p[( best + 1 ) % n], p[best] ) );
    float   before = rest( best ) * 0.6f;   // the grid stands behind the line
    r.m_start = add( p[best], mul( way, tang[best] + before ) );
    r.m_heading = headingOf( way ) / Deg;
    r.m_first = rest( best ) - before;
    float s = r.m_first;
    r.m_straights.push_back( { 0.0f, s } );
    for ( size_t k = 1; k <= n; ++k )
    {
        size_t i = ( best + k ) % n;
        float  a = std::fabs( t[i] ), radius = tang[i] / std::tan( std::min( a, 3.1f ) * 0.5f ), after = k == n ? before : rest( i );
        r.m_bends.push_back( { t[i] / Deg, radius, after } );
        s += radius * a;
        r.m_straights.push_back( { s, s + after } );
        s += after;
    }
    r.m_length = s;
    return r;
}

/** @brief What stands beside the road: the gantry over the line, stands, lamps, rows of things with gaps between them. */
void beside( std::vector<Line> &out, const Dress &d, Rng &r, float L, float first, Vector2 start, float heading, bool lamps )
{
    char buf[200];
    auto line = [&]( const char *f, auto... a ) {
        snprintf( buf, sizeof buf, f, a... );
        out.push_back( parseLine( buf ) );
    };
    auto pick = [&]( const auto &list ) { return list[(size_t)r.below( (int)list.size() )]; };
    line( "place start_gantry x=%.2f z=%.2f rot=%.1f", start.x, start.y, heading );
    line( "prop grandstand at=18 side=%s off=4", r.chance( 0.5f ) ? "left" : "right" );
    if ( first > 70 ) line( "prop grandstand at=58 side=%s off=4", r.chance( 0.5f ) ? "left" : "right" );
    std::string venue = d.m_venue;
    bool        few = venue == "metro" || venue == "airport" || venue == "lake";
    if ( lamps && *d.m_lamp ) line( "lamps %s every=%d side=%s", d.m_lamp, few ? 70 : 45, few ? "left" : "both" );
    // Rows in stretches, each side with its own; a single thing between them.
    auto rows = listOf( d.m_rows ), props = listOf( d.m_props );
    for ( const char *side : { "left", "right" } )
        for ( float s = r.range( 70.0f, 110.0f ); s < L - 50; )
        {
            float len = std::min( r.range( 45.0f, 120.0f ), L - 40 - s );
            auto  w = pick( rows );
            line( "row %s at=%.0f len=%.0f side=%s every=%s off=%s", w[0].c_str(), s, len, side, w[1].c_str(), w[2].c_str() );
            s += len + r.range( 14.0f, 30.0f );
            if ( r.chance( 0.6f ) )
            {
                auto q = pick( props );
                line( "prop %s at=%.0f side=%s off=%s", q[0].c_str(), s, side, q[1].c_str() );
                s += r.range( 16.0f, 30.0f );
            }
        }
}

/** @brief What stands beside the road and on it, thrown with the track's dice. */
void dress( Block &b, const OwnTrack &o, const Road &road, const Dress &d )
{
    Rng r;
    r.seed( (uint32_t)o.m_dice * 7919u + hashOf( o.m_venue ) );
    char buf[200];
    auto line = [&]( const char *f, auto... a ) {
        snprintf( buf, sizeof buf, f, a... );
        b.m_lines.push_back( parseLine( buf ) );
    };
    auto  pick = [&]( const auto &list ) { return list[(size_t)r.below( (int)list.size() )]; };
    float L = road.m_length;
    beside( b.m_lines, d, r, L, road.m_first, road.m_start, road.m_heading, true );
    static const char *kinds[] = { "cash", "wrench", "ammo", "mystery", "nitro", "rocket", "cash", "mine" };
    int                n = r.below( 8 );
    for ( float s = 90; s < L - 60; s += r.range( 130.0f, 200.0f ), ++n ) line( "pickup %s at=%.0f lat=%.1f", kinds[n % 8], s, r.range( -0.4f, 0.4f ) );
    if ( !o.m_danger ) return;
    for ( int k = 0; k < o.m_danger * 3; ++k ) line( "hazard barrel at=%.0f lat=%.2f", r.range( 120.0f, L - 70 ), r.chance( 0.5f ) ? 0.86f : -0.86f );
    for ( int k = 0; k < o.m_danger; ++k ) line( "hazard oil at=%.0f lat=%.2f", r.range( 150.0f, L - 80 ), r.range( -0.5f, 0.5f ) );
    auto patches = listOf( d.m_patches ), things = listOf( d.m_things ), movers = listOf( d.m_movers );
    for ( int k = 0; k < o.m_danger * 2; ++k )
        line( "patch %s at=%.0f len=%.0f lat=%.2f w=%.0f", pick( patches )[0].c_str(), r.range( 110.0f, L - 80 ), r.range( 8.0f, 22.0f ), r.range( -0.5f, 0.5f ), r.range( 4.0f, 7.0f ) );
    // On the straights, never in a bend: things on the road, and what moves over it.
    std::vector<std::pair<float, float>> free;
    for ( size_t i = 1; i + 1 < road.m_straights.size(); ++i )
        if ( road.m_straights[i].second - road.m_straights[i].first > 45 ) free.push_back( road.m_straights[i] );
    std::sort( free.begin(), free.end(), []( const auto &x, const auto &y ) { return x.second - x.first > y.second - y.first; } );
    if ( o.m_danger >= 2 && !movers.empty() && !free.empty() )
    {
        for ( int k = 0; k < o.m_danger - 1 && !free.empty(); ++k )
        {
            auto [s0, s1] = free.front();
            if ( s1 - s0 < 60 ) break;
            free.erase( free.begin() );
            std::string kind = movers[(size_t)k % movers.size()][0];
            float       at = ( s0 + s1 ) * 0.5f;
            if ( kind == "rockfall" ) line( "rockfall at=%.0f len=%.0f period=11", s0 + 5, std::min( 120.0f, s1 - s0 - 10 ) );
            else if ( kind == "blast" ) line( "blast at=%.0f side=%s period=13 offset=%.0f", at, r.chance( 0.5f ) ? "left" : "right", r.range( 0.0f, 8.0f ) );
            else line( "%s at=%.0f period=%.0f offset=%.0f", kind.c_str(), at, r.range( 40.0f, 52.0f ), r.range( 8.0f, 32.0f ) );
        }
    }
    for ( int k = 0; k < ( o.m_danger - 1 ) * 2 && !things.empty() && k < (int)free.size(); ++k )
    {
        auto w = pick( things );
        line( "obstacle thing at=%.0f lat=%.2f r=%s model=%s rot=%.0f", ( free[(size_t)k].first + free[(size_t)k].second ) * 0.5f,
              r.chance( 0.5f ) ? 0.5f : -0.5f, w[1].c_str(), w[0].c_str(), r.range( 0.0f, 90.0f ) );
    }
}

}   // namespace

void ownDecor( TrackDef &t, uint32_t seed, float length, float first )
{
    Rng r;
    r.seed( seed );
    std::vector<Line> lines;
    beside( lines, dressOf( t.m_venue ), r, length, first, t.m_start, t.m_startHeading, false );
    for ( const Line &l : lines ) t.m_items.push_back( { l.m_key, l.arg( 0 ), l } );
}

std::string ownCode( const OwnTrack &o )
{
    std::string s = plainCode( o ), out = "GP";
    for ( size_t i = 0; i < s.size(); ++i )
    {
        if ( i % 4 == 0 ) out += '-';
        out += s[i];
    }
    return out;
}

bool ownRead( const std::string &code, OwnTrack &o )
{
    std::string s;
    for ( char c : code )
    {
        c = (char)toupper( (unsigned char)c );
        if ( c == 'O' ) c = '0';
        if ( c == 'I' || c == 'L' ) c = '1';
        if ( c == 'U' ) c = 'V';
        if ( isalnum( (unsigned char)c ) ) s += c;
    }
    if ( s.rfind( "GP", 0 ) == 0 ) s.erase( 0, 2 );
    if ( s.size() < 10 ) return false;
    uint32_t h = hashOf( s.substr( 0, s.size() - 2 ) );
    if ( s[s.size() - 2] != Letters[h & 31] || s.back() != Letters[( h >> 5 ) & 31] ) return false;
    Bits b;
    for ( size_t i = 0; i + 2 < s.size(); ++i ) b.put( (int)( std::string( Letters ).find( s[i] ) ), 5 );
    if ( b.get( 2 ) != 1 ) return false;
    int venue = b.get( 5 );
    if ( venue >= DressCount ) return false;
    OwnTrack t;
    t.m_venue = Dresses[venue].m_venue;
    t.m_laps = std::clamp( b.get( 4 ), 1, 9 );
    t.m_width = b.get( 2 );
    t.m_danger = b.get( 2 );
    t.m_weather = b.get( 2 );
    t.m_ramps = b.get( 1 ) != 0;
    t.m_cuts = b.get( 1 ) != 0;
    t.m_dice = b.get( 6 );
    int bits = b.get( 2 ) + 4, count = b.get( 5 ), x = 0, y = 0, x0 = 0, x1 = 0, y0 = 0, y1 = 0;
    if ( (size_t)( b.m_at + ( std::max( count, 1 ) - 1 ) * 2 * bits ) > b.m_b.size() ) return false;
    for ( int i = 0; i < count; ++i )
    {
        if ( i )
        {
            x += b.get( bits ) - ( 1 << ( bits - 1 ) );
            y += b.get( bits ) - ( 1 << ( bits - 1 ) );
        }
        t.m_p.push_back( { x, y } );
        x0 = std::min( x0, x );
        x1 = std::max( x1, x );
        y0 = std::min( y0, y );
        y1 = std::max( y1, y );
    }
    if ( x1 - x0 > OwnCols || y1 - y0 > OwnRows ) return false;
    for ( OwnTrack::Cell &c : t.m_p )
    {
        c.m_x += ( OwnCols - x0 - x1 ) / 2;
        c.m_y += ( OwnRows - y0 - y1 ) / 2;
    }
    o = t;
    return true;
}

Text ownTitle( const OwnTrack &o )
{
    static const char *first[][2] = { { "Witwen", "Widow's" }, { "Sarg", "Coffin" }, { "Knochen", "Bone" }, { "Henkers", "Hangman's" }, { "Raben", "Raven" },
                                      { "Urnen", "Urn" }, { "Grab", "Grave" }, { "Geister", "Ghost" }, { "Pech", "Bad Luck" }, { "Toten", "Dead Man's" },
                                      { "Kranz", "Wreath" }, { "Erben", "Heir's" }, { "Schädel", "Skull" }, { "Schrott", "Scrap" }, { "Trauer", "Mourning" },
                                      { "Mitternachts", "Midnight" } };
    static const char *second[][2] = { { "schleife", "Loop" }, { "ring", "Ring" }, { "runde", "Round" }, { "knoten", "Knot" }, { "kringel", "Curl" }, { "bogen", "Bend" },
                                       { "schlinge", "Noose" }, { "brezel", "Pretzel" }, { "schlängel", "Wriggle" }, { "umweg", "Detour" }, { "allee", "Alley" }, { "kurs", "Circuit" } };
    // From the line alone: another place or other dangers do not change the name.
    std::string key;
    for ( const OwnTrack::Cell &c : o.m_p ) key += std::to_string( c.m_x - o.m_p[0].m_x ) + "," + std::to_string( c.m_y - o.m_p[0].m_y ) + ";";
    uint32_t h = hashOf( key );
    auto     a = first[h % 16], b = second[( h >> 8 ) % 12];
    Text     t;
    t.m_de = std::string( a[0] ) + b[0];
    t.m_en = std::string( a[1] ) + " " + b[1];
    return t;
}

std::string ownTrack( const OwnTrack &o, bool draft )
{
    if ( (int)o.m_p.size() < OwnMin ) return "";
    std::string name = draft ? "own_draft" : "own_" + plainCode( o );
    if ( !draft && g_data.track( name ) ) return name;
    Road road = roadOf( o.m_p );
    if ( road.m_bends.empty() ) return "";
    const Dress &d = dressOf( o.m_venue );
    Block        b;
    b.m_type = "track";
    b.m_name = name;
    b.m_head = parseLine( "track " + name );
    char buf[200];
    auto line = [&]( const char *f, auto... a ) {
        snprintf( buf, sizeof buf, f, a... );
        b.m_lines.push_back( parseLine( buf ) );
    };
    Text title = ownTitle( o );
    line( "title \"%s\" title_en \"%s\"", title.m_de.c_str(), title.m_en.c_str() );
    line( "venue %s", d.m_venue );
    line( "laps %d", o.m_laps );
    line( "width %.1f", d.m_width * ( o.m_width == 0 ? 0.85f : o.m_width == 1 ? 1.0f : o.m_width == 2 ? 1.2f : 1.45f ) );
    line( "shoulder 3" );
    line( "reverse 1" );
    line( "start %.3f %.3f %.4f", road.m_start.x, road.m_start.y, road.m_heading );
    if ( road.m_first > 0.05f ) line( "straight %.3f", road.m_first );
    for ( const Road::Bend &e : road.m_bends )
    {
        line( "%s %.4f r=%.4f", e.m_deg > 0 ? "right" : "left", std::fabs( e.m_deg ), e.m_r );
        if ( e.m_after > 0.05f ) line( "straight %.3f", e.m_after );
    }
    line( "close" );
    if ( draft || !o.m_ramps ) line( "ramps 0" );
    if ( draft || !o.m_cuts ) line( "shortcuts 0" );
    if ( draft ) line( "piece 0" );
    if ( draft ) line( "density 0" );
    else
    {
        const VenueDef *v = g_data.venue( o.m_venue );
        if ( o.m_weather && !( v && v->m_indoor ) ) line( o.m_weather == 1 ? "weather rain lap=2 dry=4" : o.m_weather == 2 ? "weather fog lap=2" : "weather rain lap=2 dry=0" );
        dress( b, o, road, d );
    }
    std::vector<std::string> errors;
    g_data.m_tracks.erase( name );
    TrackDef *def = g_data.addTrack( b, errors );
    if ( !def ) return "";
    def->m_where = "own";
    return name;
}

void ownDice( OwnTrack &o, uint32_t seed )
{
    Rng r;
    r.seed( seed );
    for ( int attempt = 0; attempt < 200; ++attempt )
    {
        // Corners round the middle of the board, now far out, now near.
        int   n = 7 + r.below( 7 );
        float a = r.range( 0.0f, 2 * Pi ), wide = r.range( 0.75f, 1.0f );
        std::vector<OwnTrack::Cell> p;
        for ( int i = 0; i < n; ++i )
        {
            float w = a + ( i + r.range( -0.3f, 0.3f ) ) * 2 * Pi / n, far = r.chance( 0.3f ) ? r.range( 0.35f, 0.6f ) : r.range( 0.75f, 1.0f );
            p.push_back( { (int)std::lround( OwnCols * 0.5f + std::cos( w ) * far * wide * OwnCols * 0.46f ), (int)std::lround( OwnRows * 0.5f + std::sin( w ) * far * OwnRows * 0.45f ) } );
        }
        o.m_p = p;
        std::string name = ownTrack( o, true );
        const TrackDef *def = name.empty() ? nullptr : g_data.track( name );
        if ( !def ) continue;
        Track                    t;
        std::vector<std::string> errors, warnings;
        if ( t.build( *def, g_data.venue( def->m_venue ), false, false, errors, warnings ) && !t.m_faults ) return;
    }
}

}   // namespace grave
