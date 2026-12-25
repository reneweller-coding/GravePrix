/**
 * @file Shortcuts.cpp
 * @brief The ways off the usual line (docs/DESIGN.md "Jumps and shortcuts"): narrow side ways that cut a bend, found
 *        by the track itself where there is room for one, and the ramps on its straights with something hanging in the
 *        air behind them.
 * @author Rene Weller
 */
#include "Track.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

constexpr float CutHalf = 4.2f;     ///< a side way's half width
constexpr float CutStep = 2.0f;     ///< metres between its points
constexpr float GainLeast = 8.0f, GainMost = 60.0f;      ///< metres a side way may save
constexpr float WorthLeast = 0.45f, WorthMost = 1.8f;   ///< seconds it must save, and may at most (Pass)
constexpr float WorthBest = 0.85f;  ///< what it best saves the reference car that gains least

/** @brief A car driven through a stretch, to weigh a side way against the road: the physics' drive, brakes and drag
 *         (Sim.cpp) without the rest. */
struct Pass
{
    struct Bit
    {
        float m_len, m_radius, m_grip, m_drag;
    };
    std::vector<Bit> m_bits;

    /** @return seconds for the stretch, for a car of this drive, top speed and side grip */
    float time( float power, float top, float side ) const
    {
        std::vector<float> v( m_bits.size() + 1, top * 0.8f );
        for ( size_t i = 0; i < m_bits.size(); ++i )
            v[i] = std::min( top * 0.95f, std::sqrt( side * m_bits[i].m_grip * m_bits[i].m_radius ) );
        for ( size_t i = m_bits.size(); i-- > 0; )
            v[i] = std::min( v[i], std::sqrt( v[i + 1] * v[i + 1] + 2.0f * 10.0f * ( 0.45f + 0.55f * m_bits[i].m_grip ) * m_bits[i].m_len ) );
        float sum = 0, now = std::min( v[0], top * 0.8f );
        for ( size_t i = 0; i < m_bits.size(); ++i )
        {
            const Bit &b = m_bits[i];
            float      a = power * ( 1.0f - now / top * now / top ) * ( 0.55f + 0.45f * b.m_grip ) - now * ( 0.035f + b.m_drag );
            float      next = std::min( v[i + 1], std::sqrt( std::max( 9.0f, now * now + 2.0f * a * b.m_len ) ) );
            sum += 2.0f * b.m_len / std::max( 1.0f, now + next );
            now = next;
        }
        return sum;
    }
};

/** @return the nearest point on a polyline: its distance, how far along, how far to the right */
float along( const Shortcut &c, Vector2 p, float &u, float &lat, Vector2 &at )
{
    float best = 1e9f;
    for ( size_t i = 0; i + 1 < c.m_p.size(); ++i )
    {
        Vector2 a = c.m_p[i], ab = sub( c.m_p[i + 1], a );
        float   l2 = std::max( 1e-6f, dot( ab, ab ) ), t = clampf( dot( sub( p, a ), ab ) / l2, 0, 1 );
        Vector2 q = add( a, mul( ab, t ) );
        float   d = len( sub( p, q ) );
        if ( d < best )
        {
            best = d;
            u = c.m_u[i] + std::sqrt( l2 ) * t;
            lat = dot( sub( p, q ), perp( norm( ab ) ) );
            at = q;
        }
    }
    return best;
}

bool near( const Rectangle &r, Vector2 p, float m )
{
    return p.x > r.x - m && p.y > r.y - m && p.x < r.x + r.width + m && p.y < r.y + r.height + m;
}

}   // namespace

float Track::outsideCuts( Vector2 p, Vector2 &nearest ) const
{
    float best = 1e9f;
    for ( const Shortcut &c : m_cuts )
    {
        if ( !near( c.m_box, p, 24.0f ) ) continue;
        float   u, lat;
        Vector2 at;
        float   d = along( c, p, u, lat, at ) - c.m_half;
        if ( d < best )
        {
            best = d;
            nearest = at;
        }
    }
    return best;
}

int Track::cutAt( Vector2 p, float &u, float &lat ) const
{
    for ( size_t k = 0; k < m_cuts.size(); ++k )
    {
        const Shortcut &c = m_cuts[k];
        if ( !near( c.m_box, p, 4.0f ) ) continue;
        Vector2 at;
        float   d = along( c, p, u, lat, at );
        if ( d < c.m_half + 0.9f && u > c.m_from && u < c.m_to ) return (int)k;
    }
    return -1;
}

Vector2 Track::cutPoint( int k, float u ) const
{
    const Shortcut &c = m_cuts[(size_t)k];
    u = clampf( u, 0, c.m_len );
    size_t i = 0;
    while ( i + 2 < c.m_u.size() && c.m_u[i + 1] < u ) ++i;
    float t = ( u - c.m_u[i] ) / std::max( 1e-4f, c.m_u[i + 1] - c.m_u[i] );
    return add( c.m_p[i], mul( sub( c.m_p[i + 1], c.m_p[i] ), clampf( t, 0, 1 ) ) );
}

Vector2 Track::wayAt( const TrackPos &tp ) const
{
    if ( tp.m_cut < 0 ) return m_s[(size_t)tp.m_i].m_dir;
    return norm( sub( cutPoint( tp.m_cut, tp.m_u + 2.0f ), cutPoint( tp.m_cut, tp.m_u - 2.0f ) ) );
}

void Track::findShortcuts()
{
    m_cuts.clear();
    if ( m_arena || !m_def || !m_def->m_shortcuts ) return;
    int  n = (int)m_s.size();
    auto clear = [&]( float s0, float s1 ) {
        // Nothing with clockwork or a bridge between the mouths, nor right at them.
        for ( const TrackItem &it : m_def->m_items )
            if ( it.m_type == "train" || it.m_type == "plane" || it.m_type == "blast" || it.m_type == "drawbridge" || it.m_type == "bridge" || it.m_type == "gate" )
            {
                float s = it.m_line.num( "at", 0 ), e = s + ( it.m_type == "bridge" ? it.m_line.num( "len", 40 ) : 0.0f );
                if ( m_reverse )
                {
                    float x = wrap( m_length - e );
                    e = wrap( m_length - s );
                    s = x;
                }
                if ( e > s0 - 32.0f && s < s1 + 32.0f ) return false;
            }
        return true;
    };
    Shortcut best;
    float    bestScore = -1e9f;
    int      first = (int)( 34.0f / m_step ), last = n - (int)( 46.0f / m_step );
    for ( int i = first; i < last; i += 3 )
        for ( int j = i + (int)( 46.0f / m_step ); j < std::min( last, i + (int)( 240.0f / m_step ) ); j += 3 )
        {
            const TrackSample &a = m_s[(size_t)i], &b = m_s[(size_t)j];
            float              main = b.m_s - a.m_s;
            Vector2            d = sub( b.m_pos, a.m_pos );
            float              chord = len( d );
            if ( chord < 34.0f || main - chord < GainLeast + 2.0f || main - chord > GainMost + 26.0f ) continue;
            Vector2 dn = mul( d, 1.0f / chord );
            if ( dot( dn, a.m_dir ) < 0.62f || dot( dn, b.m_dir ) < 0.62f ) continue;   // it must leave and join gently
            float side0 = dot( d, a.m_right ) >= 0 ? 1.0f : -1.0f, side1 = dot( d, b.m_right ) >= 0 ? -1.0f : 1.0f;
            Vector2 p0 = add( a.m_pos, mul( a.m_right, side0 * a.m_half * 0.5f ) );
            Vector2 p1 = add( b.m_pos, mul( b.m_right, side1 * b.m_half * 0.5f ) );
            float   gap = len( sub( p1, p0 ) );
            Vector2 t0 = mul( a.m_dir, gap * 0.95f ), t1 = mul( b.m_dir, gap * 0.95f );
            // The way, a point every two metres.
            Shortcut c;
            Vector2  prev = p0;
            float    acc = 0, total = 0;
            c.m_p.push_back( p0 );
            c.m_u.push_back( 0 );
            for ( int k = 1; k <= 200; ++k )
            {
                float   u = k / 200.0f, u2 = u * u, u3 = u2 * u;
                Vector2 q = add( add( mul( p0, 2 * u3 - 3 * u2 + 1 ), mul( t0, u3 - 2 * u2 + u ) ),
                                 add( mul( p1, -2 * u3 + 3 * u2 ), mul( t1, u3 - u2 ) ) );
                float   st = len( sub( q, prev ) );
                acc += st;
                total += st;
                prev = q;
                if ( acc >= CutStep || k == 200 )
                {
                    c.m_p.push_back( q );
                    c.m_u.push_back( total );
                    acc = 0;
                }
            }
            c.m_len = total;
            float gain = main - total;
            if ( gain < GainLeast || gain > GainMost ) continue;
            // Its bends: no tighter than seventeen metres.
            float  tight = 1e9f;
            size_t m = c.m_p.size();
            if ( m < 8 ) continue;
            c.m_radius.assign( m, 400.0f );
            for ( size_t k = 3; k + 3 < m; ++k )
            {
                float turn = std::fabs( wrapRad( headingOf( sub( c.m_p[k + 3], c.m_p[k] ) ) - headingOf( sub( c.m_p[k], c.m_p[k - 3] ) ) ) );
                if ( turn > 1e-3f ) c.m_radius[k] = std::min( 400.0f, ( c.m_u[k + 3] - c.m_u[k - 3] ) * 0.5f / turn );
                tight = std::min( tight, c.m_radius[k] );
            }
            for ( size_t k = 0; k < 3; ++k )
            {
                c.m_radius[k] = c.m_radius[3];
                c.m_radius[m - 1 - k] = c.m_radius[m - 4];
            }
            if ( tight < 17.0f ) continue;
            // It leaves the road once, stays clear of every part of the track, and comes back once.
            int  in = -1, out = -1;
            bool ok = true;
            std::vector<float> off( m );
            Vector2            push;
            for ( size_t k = 0; k < m; ++k ) off[k] = outside( c.m_p[k], push );
            for ( size_t k = 0; k < m; ++k )
                if ( off[k] > 0.2f )
                {
                    if ( in < 0 ) in = (int)k;
                    out = (int)k;
                }
            if ( in < 1 || ( out - in ) * CutStep < 18.0f ) continue;
            for ( int k = in; k <= out && ok; ++k )
            {
                float edge = std::min( k - in, out - k ) * CutStep;
                ok = off[(size_t)k] > std::min( CutHalf + 1.6f, edge * 0.22f );
            }
            if ( !ok || !clear( a.m_s, b.m_s ) ) continue;
            // Worth it? A slow car and a fast one, by the road's own line and by the way, from sixty metres before the
            // mouth to eighty behind: a short cut that costs time is a trap.
            Pass road, way;
            auto lay = [&]( Pass &p, int from, int to ) {
                for ( int k = from; k < to; ++k )
                {
                    const TrackSample &q = m_s[(size_t)std::clamp( k, 0, n - 1 )];
                    p.m_bits.push_back( { m_step, 1.0f / std::max( q.m_lineCurv, 2.5e-3f ), std::min( surfaceGrip( q.m_surface ), 1.0f ), surfaceDrag( q.m_surface ) } );
                }
            };
            int before = i - (int)( 60.0f / m_step ), after = j + (int)( 80.0f / m_step );
            lay( road, before, after );
            lay( way, before, i );
            for ( size_t k = 0; k + 1 < m; ++k )
            {
                bool loose = (int)k >= in && (int)k <= out;
                way.m_bits.push_back( { c.m_u[k + 1] - c.m_u[k], c.m_radius[k] * 0.85f, loose ? surfaceGrip( SurfaceE::DIRT ) : 1.0f,
                                        loose ? surfaceDrag( SurfaceE::DIRT ) : 0.0f } );
            }
            lay( way, j, after );
            float slow = road.time( 11.5f, 36.0f, 20.0f ) - way.time( 11.5f, 36.0f, 20.0f );
            float fast = road.time( 19.0f, 53.0f, 25.0f ) - way.time( 19.0f, 53.0f, 25.0f );
            c.m_gain = std::min( slow, fast );
            if ( c.m_gain < WorthLeast || std::max( slow, fast ) > WorthMost ) continue;
            float score = -std::fabs( c.m_gain - WorthBest ) * 20.0f + std::min( tight, 60.0f ) * 0.08f + ( out - in ) * 0.04f;
            if ( score <= bestScore ) continue;
            bestScore = score;
            c.m_s0 = a.m_s;
            c.m_s1 = b.m_s;
            c.m_half = CutHalf;
            c.m_from = c.m_u[(size_t)in];
            c.m_to = c.m_u[(size_t)out];
            c.m_tight = tight;
            c.m_side = side0;
            best = c;
        }
    if ( bestScore < -1e8f ) return;
    // The ground of the shoulders, or a dirt track.
    SurfaceE sh = m_venue ? m_venue->m_shoulder : SurfaceE::GRAVEL;
    // On the airport's concrete a strip of lawn, in the tunnels ballast: earth would look carted there.
    best.m_look = surfaceLoose( sh ) ? sh : m_venue && m_venue->m_name == "airport" ? SurfaceE::GRASS : SurfaceE::DIRT;
    Vector2 lo = best.m_p[0], hi = lo;
    for ( Vector2 p : best.m_p )
    {
        lo = { std::min( lo.x, p.x ), std::min( lo.y, p.y ) };
        hi = { std::max( hi.x, p.x ), std::max( hi.y, p.y ) };
    }
    best.m_box = { lo.x - CutHalf, lo.y - CutHalf, hi.x - lo.x + 2 * CutHalf, hi.y - lo.y + 2 * CutHalf };
    m_cuts.push_back( best );
}

void Track::findRamps()
{
    m_ramps.clear();
    if ( m_arena || !m_def || !m_def->m_ramps ) return;
    int   n = (int)m_s.size();
    float last = -1e9f;
    for ( int i = (int)( 60.0f / m_step ); i < n - (int)( 80.0f / m_step ) && m_ramps.size() < 2; ++i )
    {
        const TrackSample &a = m_s[(size_t)i];
        if ( a.m_s - last < 320.0f || a.m_half < 5.2f || a.m_bridge ) continue;
        // A straight: from a little before it to where a fast car comes down, and room to brake after that.
        bool ok = true;
        for ( int k = -(int)( 16.0f / m_step ); k <= (int)( 64.0f / m_step ) && ok; k += 2 )
        {
            const TrackSample &q = m_s[(size_t)( i + k )];
            ok = std::fabs( q.m_curv ) < 0.0022f && !q.m_bridge && q.m_half > 5.0f;
        }
        if ( !ok ) continue;
        const TrackSample &at = m_s[(size_t)( i + (int)( 4.0f / m_step ) )];
        float              side = at.m_line > 0.3f ? -1.0f : at.m_line < -0.3f ? 1.0f : i % 2 ? 1.0f : -1.0f;
        RampSpot           r;
        r.m_s = a.m_s;
        r.m_lat = side * ( a.m_half - 2.9f );
        r.m_pos = pointAt( r.m_s, r.m_lat );
        r.m_dir = a.m_dir;
        r.m_right = a.m_right;
        for ( const MoverSpot &m : m_movers )
            ok = ok && ( m.m_kind == "blackout" || delta( r.m_s, m.m_s ) < -( m.m_len * 0.5f + 20.0f ) || delta( r.m_s, m.m_s ) > m.m_len * 0.5f + 70.0f );
        for ( const Shortcut &c : m_cuts )
            ok = ok && std::fabs( delta( r.m_s, c.m_s0 ) ) > 40.0f && std::fabs( delta( r.m_s, c.m_s1 ) ) > 40.0f;
        // What lies on its way or where the car comes down.
        auto inWay = [&]( Vector2 p, float rad ) {
            Vector2 d = sub( p, r.m_pos );
            float   u = dot( d, r.m_dir ), v = std::fabs( dot( d, r.m_right ) );
            return u > -14.0f && u < 48.0f && v < r.m_w * 0.5f + rad + 0.8f;
        };
        // No solid thing beside its run-up either: the drivers who go round the ramp need the room.
        for ( const ObstacleSpot &o : m_obstacles )
        {
            float u = dot( sub( o.m_pos, r.m_pos ), r.m_dir ), v = std::fabs( dot( sub( o.m_pos, r.m_pos ), r.m_right ) );
            ok = ok && !inWay( o.m_pos, o.m_r ) && !( u > -45.0f && u < 22.0f && v < 2.0f * a.m_half );
        }
        for ( const HazardSpot &h : m_hazards ) ok = ok && !inWay( h.m_pos, h.m_r );
        for ( const PatchSpot &p : m_patches )
            if ( p.m_surface == SurfaceE::OIL || p.m_surface == SurfaceE::ICE ) ok = ok && std::fabs( delta( r.m_s, p.m_s0 ) ) > 70.0f;
        for ( const GateSpot &g : m_gates ) ok = ok && std::fabs( delta( r.m_s, g.m_s ) ) > 60.0f;
        if ( !ok ) continue;
        m_pickups.erase( std::remove_if( m_pickups.begin(), m_pickups.end(),
                                         [&]( const PickupSpot &p ) { return !p.m_air && inWay( p.m_pos, 1.0f ); } ),
                         m_pickups.end() );
        m_ramps.push_back( r );
        last = a.m_s;
        // Something worth the leap: a coffin on the wire, out of reach from the road.
        PickupSpot p;
        p.m_kind = m_ramps.size() % 2 ? "mystery" : "cash3";
        p.m_s = wrap( r.m_s + r.m_len + 9.0f );
        p.m_pos = add( r.m_pos, mul( r.m_dir, r.m_len + 9.0f ) );
        p.m_air = true;
        m_pickups.push_back( p );
    }
}

float Track::rampAt( Vector2 p, Vector2 &way ) const
{
    for ( const RampSpot &r : m_ramps )
    {
        Vector2 d = sub( p, r.m_pos );
        if ( dot( d, d ) > 200.0f ) continue;
        float u = dot( d, r.m_dir ), v = dot( d, r.m_right );
        if ( u < 0.0f || u > r.m_len || std::fabs( v ) > r.m_w * 0.5f + 0.35f ) continue;
        way = mul( r.m_dir, r.m_h / r.m_len );
        return u * r.m_h / r.m_len;
    }
    way = { 0, 0 };
    return 0.0f;
}

}   // namespace grave
