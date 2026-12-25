/**
 * @file Marks.cpp
 * @brief Landmarks and moving scenes (docs/DESIGN.md "Landmarks"): each track has one large thing no other has and a
 *        small one that comes again all round the lap, each arena one in its middle, each venue a few that move. They are
 *        placed last, after everything the race knows of, where they are seen best.
 * @author Rene Weller
 */
#include "Forge.h"
#include "Track.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace grave
{

namespace
{

/** @return how far a model reaches on the ground */
float footOf( const Catalog &cat, const std::string &name )
{
    static std::map<std::string, float> cache;
    auto                                it = cache.find( name );
    if ( it != cache.end() ) return it->second;
    const ModelDef *d = cat.model( name );
    float           r = 0.5f;
    for ( size_t k = 0; d && k < d->m_parts.size(); ++k )
    {
        const Line &p = d->m_parts[k];
        r = std::max( r, std::hypot( p.num( "x" ), p.num( "z" ) ) + 0.5f * std::min( p.num( "w", 2.0f * p.num( "r", 0.4f ) ), p.num( "d", 2.0f * p.num( "r", 0.4f ) ) ) );
    }
    return cache[name] = r * ( d ? d->m_scale : 1.0f );
}

/** @return the half width and depth of a model's ground, its middle in m_x/m_y of the second (its parts' boxes) */
std::pair<Vector2, Vector2> boxOf( const Catalog &cat, const std::string &name )
{
    static std::map<std::string, std::pair<Vector2, Vector2>> cache;
    auto                                                      it = cache.find( name );
    if ( it != cache.end() ) return it->second;
    const ModelDef *d = cat.model( name );
    Vector2         lo = { -0.5f, -0.5f }, hi = { 0.5f, 0.5f };
    for ( size_t k = 0; d && k < d->m_parts.size(); ++k )
    {
        const Line &p = d->m_parts[k];
        float       w = 0.5f * p.num( "w", 2.0f * p.num( "r", 0.4f ) ), l = 0.5f * p.num( "d", 2.0f * p.num( "r", 0.4f ) );
        lo = { std::min( lo.x, p.num( "x" ) - w ), std::min( lo.y, p.num( "z" ) - l ) };
        hi = { std::max( hi.x, p.num( "x" ) + w ), std::max( hi.y, p.num( "z" ) + l ) };
    }
    const float s = d ? d->m_scale : 1.0f;
    return cache[name] = { { ( hi.x - lo.x ) * 0.5f * s, ( hi.y - lo.y ) * 0.5f * s }, { ( hi.x + lo.x ) * 0.5f * s, ( hi.y + lo.y ) * 0.5f * s } };
}

/** @return whether it is the arch over a start line @param[in] model the prop's model */
bool isGantry( const std::string &model ) { return model == "start_gantry" || model.rfind( "gantry_", 0 ) == 0; }

/** @brief A box on the ground: its middle, which way its front looks, half its width and depth. */
struct Lot
{
    Vector2 m_mid = { 0, 0 }, m_nose = { 0, 1 };
    float   m_w = 5.0f, m_d = 5.0f;

    /** @return a point in it: x to the right of the front (seen from behind it), z away from the front, in metres */
    Vector2 at( float x, float z ) const { return add( add( m_mid, mul( { -m_nose.y, m_nose.x }, x ) ), mul( m_nose, -z ) ); }
    /** @return whether a point is in it @param[in] p the point @param[in] rim metres round it */
    bool has( Vector2 p, float rim ) const
    {
        Vector2 q = sub( p, m_mid );
        return std::fabs( dot( q, { -m_nose.y, m_nose.x } ) ) < m_w + rim && std::fabs( dot( q, m_nose ) ) < m_d + rim;
    }
};

}   // namespace

void Track::marks( const Catalog &cat )
{
    m_marks.clear();
    if ( !m_venue || !m_def || m_def->m_medals[0] > 0 || m_s.empty() ) return;
    // What it gets: its own landmarks (a random or built track one of the venue's), then what moves in the venue.
    uint32_t h = 2166136261u;
    for ( char c : m_name ) h = ( h ^ (unsigned char)c ) * 16777619u;
    std::vector<const SceneDef *> want, any;
    for ( const auto &[n, s] : cat.m_scenes )
        if ( s.m_mark && s.m_venue == m_venue->m_name && s.m_centre == m_arena ) any.push_back( &s );
    for ( const std::string &n : m_def->m_marks )
        if ( auto it = cat.m_scenes.find( n ); it != cat.m_scenes.end() ) want.push_back( &it->second );
    if ( want.empty() && !any.empty() && m_name.rfind( "test_", 0 ) != 0 ) want.push_back( any[h % any.size()] );
    const size_t named = want.size();
    // The arch's feet stand free.
    for ( size_t k = 0; k < m_props.size(); ++k )
    {
        if ( !isGantry( m_props[k].m_model ) ) continue;
        const Vector2 at = m_props[k].m_pos, along = { std::cos( m_props[k].m_rot * Deg ), std::sin( m_props[k].m_rot * Deg ) };
        m_props.erase( std::remove_if( m_props.begin(), m_props.end(),
                                       [&]( const PropSpot &p ) {
                                           if ( isGantry( p.m_model ) || p.m_model == "grandstand" ) return false;
                                           const float foot = 2.0f + 0.85f * footOf( cat, p.m_model ) * p.m_scale;
                                           return dist2( p.m_pos, add( at, mul( along, 14.4f ) ) ) < foot * foot || dist2( p.m_pos, sub( at, mul( along, 14.4f ) ) ) < foot * foot;
                                       } ),
                       m_props.end() );
        break;
    }
    for ( const auto &[n, s] : cat.m_scenes )
        if ( s.m_extra > 0 && s.m_venue == m_venue->m_name && m_name.rfind( "test_", 0 ) != 0 )
            for ( int k = 0; k < s.m_extra; ++k ) want.push_back( &s );
    // The track's own small thing (a random or built track borrows one of the venue's), every hundred metres or so.
    SceneDef    motif;
    std::string own = m_def->m_motif;
    if ( own.empty() && !m_arena && m_name.rfind( "test_", 0 ) != 0 )
    {
        std::vector<std::string> all;
        for ( const auto &[n, t] : cat.m_tracks )
            if ( t.m_venue == m_venue->m_name && !t.m_motif.empty() ) all.push_back( t.m_motif );
        if ( !all.empty() ) own = all[( h >> 7 ) % all.size()];
    }
    if ( cat.model( own ) )
    {
        auto [half, mid] = boxOf( cat, own );
        // Larger than life, or nobody sees it from the race's height; behind a wall of containers more so.
        const bool  high = m_venue->m_wall == "containers";
        const float s = high ? 2.0f : 1.6f;
        motif.m_name = own;
        motif.m_wide = 2.0f * half.x * s + 1.0f;
        motif.m_deep = 2.0f * half.y * s + 1.0f;
        motif.m_near = high ? 3.0f : 1.4f;
        motif.m_tall = 4.0f * s;
        ScenePiece pc;
        pc.m_what = own;
        pc.m_x = -mid.x * s;
        pc.m_z = ( half.y + mid.y ) * s + 0.5f;
        pc.m_scale = s;
        motif.m_pieces.push_back( pc );
        for ( int k = std::clamp( (int)( m_length / 105.0f ), 5, 14 ); k > 0; --k ) want.push_back( &motif );
    }
    Rng rng;
    rng.seed( h ^ 0x6d2b79f5u );
    std::vector<std::pair<Vector2, float>> done;
    for ( size_t w = 0; w < want.size(); ++w )
    {
        const SceneDef &sc = *want[w];
        Lot             best;
        float           bestScore = w < named ? -1e8f : -2.0f, bestS = -1;
        if ( sc.m_centre )
        {
            // Inside the lap with some air round it, its front to the camera; in a large field at the southern road, where
            // those who drive there have it before their eyes and nothing is hidden behind it.
            Lot lot;
            lot.m_w = sc.m_wide * 0.5f;
            lot.m_d = sc.m_deep * 0.5f;
            for ( float x = m_bounds.x; x < m_bounds.x + m_bounds.width; x += 2.0f )
                for ( float y = m_bounds.y; y < m_bounds.y + m_bounds.height; y += 2.0f )
                {
                    lot.m_mid = { x, y };
                    Vector2 push;
                    if ( outside( lot.m_mid, push ) < std::min( lot.m_w, lot.m_d ) ) continue;
                    float turns = 0;
                    for ( size_t k = 0; k < m_s.size(); k += 8 )
                    {
                        Vector2 a = sub( m_s[k].m_pos, lot.m_mid ), b = sub( m_s[( k + 8 ) % m_s.size()].m_pos, lot.m_mid );
                        turns += std::atan2( cross( a, b ), dot( a, b ) );
                    }
                    if ( std::fabs( turns ) < 3.0f ) continue;
                    float air = 5.0f;
                    for ( int a = -4; a <= 4; ++a )
                        for ( int b = -4; b <= 4; ++b )
                            if ( std::abs( a ) == 4 || std::abs( b ) == 4 ) air = std::min( air, outside( lot.at( lot.m_w * a / 4.0f, lot.m_d * b / 4.0f ), push ) );
                    const float score = air + 0.03f * ( y - m_bounds.y ) - 0.01f * std::fabs( x - m_bounds.x - 0.5f * m_bounds.width );
                    if ( air < 0.5f || score <= bestScore ) continue;
                    bestScore = score;
                    best = lot;
                    bestS = locate( lot.m_mid, -1 ).m_s;
                }
        }
        for ( float s = 0; s < m_length && !sc.m_centre; s += 4.0f )
        {
            const TrackSample &ts = sampleAt( s );
            const float        edge = ts.m_half + ts.m_shoulder, jitter = rng.range( 0.0f, 0.5f );
            for ( float side : { -1.0f, 1.0f } )
            {
                Vector2 away = mul( ts.m_right, side );
                Lot     lot;
                float   score = jitter;
                if ( sc.m_over )
                {
                    // Across the road: its front to the south when it can.
                    if ( away.y > 0.01f || std::fabs( ts.m_curv ) > 0.012f || ts.m_bridge ) continue;
                    lot.m_mid = ts.m_pos;
                    lot.m_nose = mul( away, -1.0f );
                    lot.m_w = sc.m_wide * 0.5f;
                    lot.m_d = sc.m_deep * 0.5f;
                    if ( edge > sc.m_near ) continue;   // its feet would stand on the shoulder
                }
                else
                {
                    // Of the four ways it can stand by the road the one whose front looks south, at the camera.
                    Vector2 nose = mul( away, -1.0f );
                    int     turned = 0;
                    for ( int q = 1; q < 4; ++q )
                    {
                        Vector2 n = q == 1 ? Vector2{ -away.y, away.x } : q == 2 ? away : Vector2{ away.y, -away.x };
                        if ( n.y > nose.y + 0.15f ) nose = n, turned = q;
                    }
                    lot.m_nose = nose;
                    lot.m_w = sc.m_wide * 0.5f;
                    lot.m_d = sc.m_deep * 0.5f;
                    float deep = turned % 2 ? lot.m_w : lot.m_d;
                    lot.m_mid = add( ts.m_pos, mul( away, edge + sc.m_near + deep ) );
                    // North of the road it stands before the driver's eyes; south of it a tall one hides the road.
                    score += -away.y * 1.2f;
                    if ( away.y > 0.25f ) score -= away.y * std::max( 0.0f, sc.m_tall - 5.0f ) * 0.7f;
                }
                if ( !m_arena && ( s < 70.0f || s > m_length - 50.0f ) ) score -= 1.5f;   // the start has its own stands
                if ( score + 0.1f < bestScore ) continue;
                // Room for all of it, off every part of the road and the side ways.
                bool free = true;
                int  nx = std::max( 2, (int)std::ceil( sc.m_wide / 5.0f ) ), nz = std::max( 2, (int)std::ceil( sc.m_deep / 5.0f ) );
                for ( int a = 0; a <= nx && free; ++a )
                    for ( int b = 0; b <= nz && free; ++b )
                    {
                        float z = lot.m_d * ( 2.0f * b / nz - 1.0f );
                        if ( sc.m_over && std::fabs( z ) < edge + 1.0f ) continue;
                        Vector2 p = lot.at( lot.m_w * ( 2.0f * a / nx - 1.0f ), z ), push;
                        free = outside( p, push ) > ( sc.m_over ? 0.4f : std::min( 1.5f, sc.m_near * 0.7f ) );
                        for ( const MoverSpot &m : m_movers )
                        {
                            // Not on a railway, a plane's way, in a river, before an engine on its test stand.
                            Vector2 q = sub( p, m.m_pos );
                            float   along = std::fabs( dot( q, m.m_dir ) ), across = std::fabs( dot( q, m.m_right ) );
                            float   half = m.m_kind == "train" ? 4.5f : m.m_kind == "plane" ? 21.0f : m.m_kind == "drawbridge" ? m.m_len * 0.5f + 8.0f : m.m_kind == "blast" ? 10.0f : 0.0f;
                            float   far = m.m_kind == "train" ? 90.0f : m.m_kind == "plane" ? m.m_reach + 24.0f : m.m_kind == "drawbridge" ? 60.0f : m.m_half + 34.0f;
                            free = free && !( along < half && across < far );
                        }
                    }
                if ( !free ) continue;
                if ( sc.m_over )
                {
                    for ( const MoverSpot &m : m_movers ) free = free && ( m.m_kind == "blackout" || m.m_kind == "rockfall" || std::fabs( delta( s, m.m_s ) ) > 45.0f );
                    for ( const RampSpot &r : m_ramps ) free = free && std::fabs( delta( s, r.m_s ) ) > 45.0f;
                    if ( !free ) continue;
                }
                for ( const PieceSpot &p : m_pieces ) free = free && !lot.has( p.m_foot, 11.0f ) && !lot.has( p.m_land, 6.0f );
                for ( const BreakSpot &b : m_breaks ) free = free && !lot.has( b.m_pos, 3.0f );
                for ( const auto &[p, r] : done )
                {
                    float d = len( sub( p, lot.m_mid ) );
                    if ( d < r + std::hypot( lot.m_w, lot.m_d ) + 2.0f ) free = false;
                    else if ( d < 130.0f ) score -= ( 130.0f - d ) / 40.0f;
                }
                if ( !free ) continue;
                // What stands there already goes; the stands and what was put there on purpose rather not.
                for ( const PropSpot &p : m_props )
                {
                    if ( !lot.has( p.m_pos, 2.0f ) ) continue;
                    bool stand = p.m_model == "grandstand" || isGantry( p.m_model ) || p.m_model.rfind( "crowd_block", 0 ) == 0;
                    if ( stand ) score -= 5.0f;
                    else if ( footOf( cat, p.m_model ) > 4.0f ) score -= 0.8f;
                }
                if ( score > bestScore ) bestScore = score, best = lot, bestS = s;
            }
        }
        if ( bestS < 0 ) continue;
        const float head = std::atan2( best.m_nose.x, -best.m_nose.y ) / Deg;
        // Whether a prop reaches into the lot: a small one by its size, a building by its own box as it stands.
        auto inWay = [&]( const PropSpot &p ) {
            float foot = footOf( cat, p.m_model ) * p.m_scale;
            if ( foot < 6.0f || best.has( p.m_pos, 0.4f ) ) return best.has( p.m_pos, 0.4f + 0.8f * foot );
            auto [half, mid] = boxOf( cat, p.m_model );
            float c = std::cos( p.m_rot * Deg ), s = std::sin( p.m_rot * Deg );
            for ( int a = -4; a <= 4; ++a )
                for ( int b = -4; b <= 4; ++b )
                {
                    float x = ( mid.x + half.x * a / 4.0f ) * p.m_scale, z = ( mid.y + half.y * b / 4.0f ) * p.m_scale;
                    if ( best.has( { p.m_pos.x + x * c - z * s, p.m_pos.y + x * s + z * c }, 0.6f ) ) return true;
                }
            return false;
        };
        m_props.erase( std::remove_if( m_props.begin(), m_props.end(),
                                       [&]( const PropSpot &p ) {
                                           if ( !inWay( p ) ) return false;
                                           if ( !sc.m_over ) return true;
                                           // Over the road only what stands under it: near its line, or in its feet's way.
                                           return !p.m_model.empty() && !isGantry( p.m_model );
                                       } ),
                       m_props.end() );
        for ( const ScenePiece &pc : sc.m_pieces )
        {
            if ( pc.m_kind == ScenePiece::MODEL && !cat.model( pc.m_what ) ) continue;
            PropSpot p;
            p.m_model = pc.m_what;
            p.m_pos = best.at( pc.m_x, sc.m_over ? pc.m_z : pc.m_z - best.m_d );
            p.m_rot = head + pc.m_rot;
            p.m_scale = pc.m_scale;
            p.m_tilt = pc.m_tilt;
            p.m_seed = (uint32_t)rng.below( 1 << 30 );
            if ( pc.m_kind != ScenePiece::MODEL )
            {
                p.m_car = pc.m_kind == ScenePiece::CAR ? 1 : 2;
                if ( pc.m_what == "any" ) p.m_model = cat.m_carOrder.empty() ? "" : cat.m_carOrder[0];
                if ( !cat.car( p.m_model ) ) continue;
            }
            m_props.push_back( p );
        }
        done.push_back( { best.m_mid, std::hypot( best.m_w, best.m_d ) } );
        m_marks.push_back( { sc.m_name, best.m_mid, bestS, sc.m_mark, std::hypot( best.m_w, best.m_d ) } );
    }
}

void Track::mourners( const Catalog &cat )
{
    // Along the wall one way and back a few metres further out: fifty metres of quiet verge, north of the road if there
    // is any, clear of buildings, landmarks, rails and whatever breaks. The small graves on the way go.
    m_walk.clear();
    if ( !m_venue || !m_venue->m_mourners || !m_def || m_def->m_medals[0] > 0 || m_s.empty() || m_name.rfind( "test_", 0 ) == 0 ) return;
    const float Long = 48.0f, Near = 2.9f, Wide = 4.4f;
    float       bestScore = -1e9f, bestS = -1.0f, bestSide = 1.0f;
    for ( float s = m_arena ? 0.0f : 30.0f; s < m_length - ( m_arena ? 0.0f : Long + 30.0f ); s += 6.0f )
        for ( float side : { -1.0f, 1.0f } )
        {
            bool  free = true;
            float score = 0.0f;
            for ( float d = -2.0f; d <= Long + 2.0f && free; d += 3.0f )
            {
                const TrackSample &ts = sampleAt( wrap( s + d ) );
                const float        edge = ts.m_half + ts.m_shoulder;
                Vector2            mid = pointAt( wrap( s + d ), side * ( edge + Near + Wide * 0.5f ) ), push;
                for ( float o : { Near, Near + Wide } )
                    free = free && outside( pointAt( wrap( s + d ), side * ( edge + o ) ), push ) > 1.6f;
                score -= side * ts.m_right.y * 0.1f;               // north of the road: seen best
                if ( side * ts.m_curv > 0.012f ) free = false;     // not on the inside of a bend: the two ways would cross
                for ( const MarkSpot &m : m_marks ) free = free && dist2( m.m_pos, mid ) > ( m.m_r + 4.0f ) * ( m.m_r + 4.0f );
                for ( const PieceSpot &p : m_pieces ) free = free && dist2( p.m_foot, mid ) > 196.0f && dist2( p.m_land, mid ) > 100.0f;
                for ( const BreakSpot &b : m_breaks ) free = free && dist2( b.m_pos, mid ) > 36.0f;
                for ( const Pond &p : m_ponds ) free = free && dist2( p.m_pos, mid ) > ( std::hypot( p.m_w, p.m_d ) + 3.0f ) * ( std::hypot( p.m_w, p.m_d ) + 3.0f );
                for ( const MoverSpot &m : m_movers )
                    if ( m.m_kind != "blackout" && std::fabs( delta( wrap( s + d ), m.m_s ) ) < m.m_len * 0.5f + 12.0f ) free = false;
                for ( const PropSpot &p : m_props )
                {
                    if ( !free || dist2( p.m_pos, mid ) > 400.0f ) continue;
                    float foot = footOf( cat, p.m_model ) * p.m_scale;
                    if ( foot < 1.8f || dist2( p.m_pos, mid ) > ( foot + Wide * 0.5f + 0.8f ) * ( foot + Wide * 0.5f + 0.8f ) ) continue;
                    if ( foot > 3.2f || p.m_car ) free = false;
                    score -= 0.15f;
                }
            }
            if ( free && score > bestScore ) bestScore = score, bestS = s, bestSide = side;
        }
    if ( bestS < 0 ) return;
    auto lane = [&]( float d, float o ) {
        const TrackSample &ts = sampleAt( wrap( bestS + d ) );
        return pointAt( wrap( bestS + d ), bestSide * ( ts.m_half + ts.m_shoulder + o ) );
    };
    for ( float d = 0; d <= Long; d += 2.0f ) m_walk.push_back( lane( d, Near ) );
    const float r = Wide * 0.5f;
    for ( int k = 1; k < 6; ++k ) m_walk.push_back( lane( Long + r * std::sin( k * Pi / 6 ), Near + r - r * std::cos( k * Pi / 6 ) ) );
    for ( float d = Long; d >= 0; d -= 2.0f ) m_walk.push_back( lane( d, Near + Wide ) );
    for ( int k = 1; k < 6; ++k ) m_walk.push_back( lane( -r * std::sin( k * Pi / 6 ), Near + r + r * std::cos( k * Pi / 6 ) ) );
    m_props.erase( std::remove_if( m_props.begin(), m_props.end(),
                                   [&]( const PropSpot &p ) {
                                       float foot = std::min( 3.2f, footOf( cat, p.m_model ) * p.m_scale ) + 0.75f;
                                       for ( Vector2 q : m_walk )
                                           if ( dist2( q, p.m_pos ) < foot * foot ) return true;
                                       return false;
                                   } ),
                   m_props.end() );
}

}   // namespace grave
