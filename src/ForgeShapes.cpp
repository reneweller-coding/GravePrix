/**
 * @file ForgeShapes.cpp
 * @brief The Forge's round and grown parts.
 * @author Rene Weller
 */
#include "ForgeShapes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

namespace grave
{

namespace
{

using MeshB = MeshBuilder;

Color shaded( Color c, float k )
{
    return { (unsigned char)clampf( c.r * k, 0, 255 ), (unsigned char)clampf( c.g * k, 0, 255 ), (unsigned char)clampf( c.b * k, 0, 255 ), c.a };
}

Color mixed( Color a, Color b, float t )
{
    t = clampf( t, 0.0f, 1.0f );
    return { (unsigned char)( a.r + ( b.r - a.r ) * t ), (unsigned char)( a.g + ( b.g - a.g ) * t ), (unsigned char)( a.b + ( b.b - a.b ) * t ), a.a };
}

/** @brief A point of a surface: where, which way it faces, its colour. */
struct Pt
{
    Vector3 m_p, m_n;
    Color   m_c;
};

/** @brief Places a part's points and lays triangles between them (a mirrored part keeps its outsides). */
struct Skin
{
    MeshB    &m_mb;
    const Xf &m_xf;

    Pt at( Vector3 p, Vector3 n, Color c ) const { return { m_xf( p ), Vector3Normalize( m_xf.turn( n ) ), c }; }
    void tri( const Pt &a, const Pt &b, const Pt &c ) const
    {
        Vector3 n = Vector3CrossProduct( Vector3Subtract( b.m_p, a.m_p ), Vector3Subtract( c.m_p, a.m_p ) );
        if ( Vector3LengthSqr( n ) < 1e-14f ) return;
        bool turned = Vector3DotProduct( n, Vector3Add( Vector3Add( a.m_n, b.m_n ), c.m_n ) ) < 0;
        for ( const Pt *q : { &a, turned ? &c : &b, turned ? &b : &c } ) m_mb.vert( q->m_p, q->m_n, q->m_c, m_mb.m_mark, m_mb.m_mark2 );
    }
    void quad( const Pt &a, const Pt &b, const Pt &c, const Pt &d ) const
    {
        tri( a, b, c );
        tri( a, c, d );
    }
};

/** @brief Reads "a,b;a,b;..." (two or three numbers a point). */
std::vector<Vector3> points( const std::string &s, bool three )
{
    std::vector<Vector3> out;
    for ( size_t a = 0; a < s.size(); )
    {
        size_t  b = s.find( ';', a );
        std::string one = s.substr( a, b == std::string::npos ? std::string::npos : b - a );
        Vector3 v = { 0, 0, 0 };
        int     n = three ? sscanf( one.c_str(), "%f,%f,%f", &v.x, &v.y, &v.z ) : sscanf( one.c_str(), "%f,%f", &v.x, &v.y );
        if ( n == ( three ? 3 : 2 ) ) out.push_back( v );
        if ( b == std::string::npos ) break;
        a = b + 1;
    }
    return out;
}

/**
 * @brief Turns a profile round the y axis.
 * @param[in] s       where to
 * @param[in] prof    (radius, height) from bottom to top or the other way; the outside is to the right going up
 * @param[in] seg     sides
 * @param[in] c       colour
 * @param[in] crease  bends sharper than this keep their edge (degrees)
 * @param[in] ribs    ribs round it (0 none), rib their depth against the radius
 * @param[in] sx      width along x against z
 */
void lathe( const Skin &s, const std::vector<Vector2> &prof, int seg, Color c, float crease, int ribs = 0, float rib = 0, float sx = 1.0f )
{
    size_t n = prof.size();
    if ( n < 2 ) return;
    std::vector<Vector2> nor( n - 1 );
    for ( size_t k = 0; k + 1 < n; ++k )
    {
        Vector2 d = { prof[k + 1].x - prof[k].x, prof[k + 1].y - prof[k].y };
        float   l = std::max( 1e-6f, std::hypot( d.x, d.y ) );
        nor[k] = { d.y / l, -d.x / l };
    }
    const float edge = std::cos( crease * Deg );
    auto        soft = [&]( size_t a, size_t b ) {
        // The normal of band a at its corner with band b.
        if ( nor[a].x * nor[b].x + nor[a].y * nor[b].y < edge ) return nor[a];
        Vector2 q = { nor[a].x + nor[b].x, nor[a].y + nor[b].y };
        float   l = std::max( 1e-6f, std::hypot( q.x, q.y ) );
        return Vector2{ q.x / l, q.y / l };
    };
    auto P = [&]( Vector2 q, Vector2 m, int j ) {
        float a = 2 * Pi * j / seg, ca = std::cos( a ), sa = std::sin( a ), r = q.x, lean = 0;
        Color k = c;
        if ( ribs > 0 )
        {
            r *= 1.0f + rib * std::cos( ribs * a );
            lean = rib * ribs * std::sin( ribs * a );
            k = shaded( c, 1.0f + 0.28f * std::cos( ribs * a ) );   // the hollows lie in their own shade
        }
        return s.at( { ca * r * sx, q.y, sa * r }, { ( ca * m.x + -sa * -lean * m.x ) / sx, m.y, sa * m.x + ca * -lean * m.x * -1.0f }, k );
    };
    for ( size_t k = 0; k + 1 < n; ++k )
    {
        Vector2 n0 = k > 0 ? soft( k, k - 1 ) : nor[k], n1 = k + 2 < n ? soft( k, k + 1 ) : nor[k];
        for ( int j = 0; j < seg; ++j )
        {
            Pt a = P( prof[k], n0, j ), b = P( prof[k], n0, j + 1 ), d = P( prof[k + 1], n1, j ), e = P( prof[k + 1], n1, j + 1 );
            if ( prof[k].x > 1e-5f && prof[k + 1].x > 1e-5f ) s.quad( a, b, e, d );
            else if ( prof[k].x > 1e-5f ) s.tri( a, b, d );
            else s.tri( a, e, d );
        }
    }
}

/** @brief A smooth value noise, 0..1. */
float noise3( Vector3 p, uint32_t seed )
{
    auto h = [&]( int x, int y, int z ) {
        uint32_t v = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u + seed * 1274126177u;
        v = ( v ^ ( v >> 13 ) ) * 1274126177u;
        return ( ( v ^ ( v >> 16 ) ) & 0xffff ) / 65535.0f;
    };
    int   x = (int)std::floor( p.x ), y = (int)std::floor( p.y ), z = (int)std::floor( p.z );
    float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    fx = fx * fx * ( 3 - 2 * fx ), fy = fy * fy * ( 3 - 2 * fy ), fz = fz * fz * ( 3 - 2 * fz );
    auto mix = []( float a, float b, float t ) { return a + ( b - a ) * t; };
    return mix( mix( mix( h( x, y, z ), h( x + 1, y, z ), fx ), mix( h( x, y + 1, z ), h( x + 1, y + 1, z ), fx ), fy ),
                mix( mix( h( x, y, z + 1 ), h( x + 1, y, z + 1 ), fx ), mix( h( x, y + 1, z + 1 ), h( x + 1, y + 1, z + 1 ), fx ), fy ), fz );
}

/** @brief A ball of nearly equal triangles (an icosahedron, split a few times). */
void icoSphere( int split, std::vector<Vector3> &pos, std::vector<int> &idx )
{
    const float t = ( 1.0f + std::sqrt( 5.0f ) ) * 0.5f;
    pos = { { -1, t, 0 }, { 1, t, 0 }, { -1, -t, 0 }, { 1, -t, 0 }, { 0, -1, t }, { 0, 1, t }, { 0, -1, -t }, { 0, 1, -t }, { t, 0, -1 }, { t, 0, 1 }, { -t, 0, -1 }, { -t, 0, 1 } };
    for ( Vector3 &p : pos ) p = Vector3Normalize( p );
    idx = { 0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8,
            3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1 };
    for ( int k = 0; k < split; ++k )
    {
        std::map<std::pair<int, int>, int> mid;
        auto half = [&]( int a, int b ) {
            auto key = std::make_pair( std::min( a, b ), std::max( a, b ) );
            auto it = mid.find( key );
            if ( it != mid.end() ) return it->second;
            pos.push_back( Vector3Normalize( Vector3Add( pos[(size_t)a], pos[(size_t)b] ) ) );
            return mid[key] = (int)pos.size() - 1;
        };
        std::vector<int> next;
        for ( size_t i = 0; i < idx.size(); i += 3 )
        {
            int a = idx[i], b = idx[i + 1], c = idx[i + 2], ab = half( a, b ), bc = half( b, c ), ca = half( c, a );
            next.insert( next.end(), { a, ab, ca, b, bc, ab, c, ca, bc, ab, bc, ca } );
        }
        idx = next;
    }
}

/**
 * @brief A boulder: a ball cut flat by a few planes, worn and roughened by noise; its top may carry snow or moss.
 *        r (rx, ry, rz) its half sizes, cuts, rough, seed, split 1..3 (how fine), top= the colour on it, cover= from
 *        which slope on (0.6), sink= how much of it is under the ground (its lower part is left out).
 */
void rock( const Skin &s, const Line &p, Color col )
{
    float    r = p.num( "r", 1.0f ), rough = p.num( "rough", 0.16f );
    Vector3  half = { p.num( "rx", r ), p.num( "ry", r * 0.8f ), p.num( "rz", r ) };
    uint32_t seed = (uint32_t)p.integer( "seed", 3 );
    Rng      rng;
    rng.seed( seed * 9781u + 5u );
    std::vector<Vector3> pos;
    std::vector<int>     idx;
    icoSphere( std::clamp( p.integer( "split", 3 ), 1, 4 ), pos, idx );
    struct Cut
    {
        Vector3 m_n;
        float   m_d;
    };
    std::vector<Cut> cuts;
    for ( int k = 0, n = p.integer( "cuts", 9 ); k < n; ++k )
        cuts.push_back( { Vector3Normalize( { rng.range( -1, 1 ), rng.range( -0.5f, 1 ), rng.range( -1, 1 ) } ), rng.range( 0.62f, 0.90f ) } );
    float freq = p.num( "freq", 2.3f );
    for ( Vector3 &q : pos )
    {
        for ( const Cut &c : cuts )
        {
            float over = Vector3DotProduct( q, c.m_n ) - c.m_d;
            if ( over > 0 ) q = Vector3Subtract( q, Vector3Scale( c.m_n, over * 0.92f ) );
        }
        Vector3 at = Vector3Add( Vector3Scale( q, freq ), { 7.0f, 3.0f, 11.0f } );
        float   k = 1.0f + rough * ( ( noise3( at, seed ) - 0.5f ) * 1.2f + ( noise3( Vector3Scale( at, 2.7f ), seed + 1 ) - 0.5f ) * 0.6f );
        q = { q.x * k * half.x, q.y * k * half.y, q.z * k * half.z };
    }
    // The normals: each corner's faces averaged as far as they lie within 38 degrees of one another.
    std::vector<Vector3>          face( idx.size() / 3 );
    std::vector<std::vector<int>> on( pos.size() );
    for ( size_t f = 0; f < face.size(); ++f )
    {
        Vector3 a = pos[(size_t)idx[f * 3]], b = pos[(size_t)idx[f * 3 + 1]], c = pos[(size_t)idx[f * 3 + 2]];
        face[f] = Vector3CrossProduct( Vector3Subtract( b, a ), Vector3Subtract( c, a ) );
        for ( int k = 0; k < 3; ++k ) on[(size_t)idx[f * 3 + (size_t)k]].push_back( (int)f );
    }
    bool  topped = p.has( "top" );
    float strata = p.num( "strata", 0.0f );   // bands of col2 a metre
    Color band = p.color( "col2", shaded( col, 1.3f ) );
    band.a = col.a;
    Color top = p.color( "top", WHITE );
    top.a = col.a;
    float cover = p.num( "cover", 0.62f ), low = p.num( "sink", 0.0f ), foot = 1e9f;
    for ( const Vector3 &q : pos ) foot = std::min( foot, q.y );
    foot += low;
    for ( size_t f = 0; f < face.size(); ++f )
    {
        if ( std::max( { pos[(size_t)idx[f * 3]].y, pos[(size_t)idx[f * 3 + 1]].y, pos[(size_t)idx[f * 3 + 2]].y } ) < foot ) continue;   // under the ground
        Vector3 fn = Vector3Normalize( face[f] );
        float   blotch = 0.90f + 0.2f * noise3( Vector3Scale( pos[(size_t)idx[f * 3]], 1.7f / std::max( 0.2f, r ) ), seed + 5 );
        Pt      q[3];
        for ( int k = 0; k < 3; ++k )
        {
            int     v = idx[f * 3 + (size_t)k];
            Vector3 n = { 0, 0, 0 };
            for ( int g : on[(size_t)v] )
                if ( Vector3DotProduct( Vector3Normalize( face[(size_t)g] ), fn ) > 0.79f ) n = Vector3Add( n, face[(size_t)g] );
            n = Vector3Normalize( n );
            Color c = shaded( col, blotch * ( 0.80f + 0.26f * clampf( ( pos[(size_t)v].y - foot ) / ( half.y * 1.2f ), 0, 1 ) ) );
            if ( strata > 0 )
            {
                // Sediment: bands of a second colour, a little wavy.
                float y = ( pos[(size_t)v].y + p.num( "lift", 0.0f ) ) * strata + 0.9f * noise3( Vector3Scale( pos[(size_t)v], 0.5f ), seed + 13 );
                c = mixed( c, shaded( band, blotch ), clampf( ( std::sin( y * 2 * Pi ) - 0.15f ) * 2.2f, 0, 1 ) );
            }
            if ( topped )
            {
                float at = noise3( Vector3Scale( pos[(size_t)v], 5.0f / std::max( 0.2f, r ) ), seed + 9 );
                c = mixed( c, top, ( n.y - cover + ( at - 0.5f ) * 0.35f ) * 6.0f );
            }
            q[k] = s.at( pos[(size_t)v], n, c );
        }
        s.tri( q[0], q[1], q[2] );
    }
}

/** @brief A smooth curve through points (Catmull-Rom), n steps between each two. */
std::vector<Vector3> curve( const std::vector<Vector3> &p, int n )
{
    if ( p.size() < 3 || n < 2 ) return p;
    std::vector<Vector3> out;
    for ( size_t k = 0; k + 1 < p.size(); ++k )
    {
        Vector3 a = p[k > 0 ? k - 1 : k], b = p[k], c = p[k + 1], d = p[k + 2 < p.size() ? k + 2 : k + 1];
        for ( int i = 0; i < n; ++i )
        {
            float t = (float)i / n, t2 = t * t, t3 = t2 * t;
            auto  f = [&]( float x0, float x1, float x2, float x3 ) {
                return 0.5f * ( 2 * x1 + ( x2 - x0 ) * t + ( 2 * x0 - 5 * x1 + 4 * x2 - x3 ) * t2 + ( 3 * x1 - x0 - 3 * x2 + x3 ) * t3 );
            };
            out.push_back( { f( a.x, b.x, c.x, d.x ), f( a.y, b.y, c.y, d.y ), f( a.z, b.z, c.z, d.z ) } );
        }
    }
    out.push_back( p.back() );
    return out;
}

/**
 * @brief A tent's or a carousel's roof: gores= lengths of cloth from the rim (r) up to the middle (r2) over h metres,
 *        every other one in col2=, each hanging between its two seams and a little hollow towards the middle (sag=, metres);
 *        a hem all round (hem=, metres).
 */
void canvas( const Skin &s, const Line &p, Color col )
{
    const float r = p.num( "r", 5.0f ), r2 = p.num( "r2", 0.3f ), h = p.num( "h", 2.5f ), sag = p.num( "sag", 0.10f ), hem = p.num( "hem", 0.0f );
    const int   gores = std::clamp( p.integer( "gores", 16 ), 4, 48 ), across = 4, up = 7;
    Color       other = p.color( "col2", col );
    other.a = col.a;   // (alpha is how much it glows)
    auto        at = [&]( int g, int i, int j ) {
        // t from the rim to the middle, u across the cloth from seam to seam.
        float   t = (float)i / up, u = (float)j / across, a = 2 * Pi * ( g + u ) / gores, q = r + ( r2 - r ) * t;
        float   low = sag * std::sin( Pi * t ) * 1.4f + sag * std::sin( Pi * u ) * ( 1.0f - 0.8f * t );
        return Vector3{ std::cos( a ) * q, -h * 0.5f + h * t - low, std::sin( a ) * q };
    };
    for ( int g = 0; g < gores; ++g )
    {
        const Color c = g % 2 ? other : col;
        auto        P = [&]( int i, int j ) {
            Vector3 x = Vector3Subtract( at( g, i, std::min( j + 1, across ) ), at( g, i, std::max( j - 1, 0 ) ) );
            Vector3 y = Vector3Subtract( at( g, std::min( i + 1, up ), j ), at( g, std::max( i - 1, 0 ), j ) );
            Vector3 n = Vector3Normalize( Vector3CrossProduct( x, y ) );
            if ( n.y < 0 ) n = Vector3Negate( n );
            // The seams lie in their own shade.
            return s.at( at( g, i, j ), n, shaded( c, j == 0 || j == across ? 0.86f : 1.0f ) );
        };
        for ( int i = 0; i < up; ++i )
            for ( int j = 0; j < across; ++j ) s.quad( P( i, j ), P( i, j + 1 ), P( i + 1, j + 1 ), P( i + 1, j ) );
        if ( hem <= 0 ) continue;
        for ( int j = 0; j < across; ++j )
        {
            auto H = [&]( int q, bool low ) {
                Vector3 v = at( g, 0, q );
                if ( low ) v.y -= hem * ( 0.55f + 0.45f * std::sin( Pi * q / across ) );   // scalloped
                return s.at( v, { v.x, 0, v.z }, c );
            };
            s.quad( H( j, false ), H( j + 1, false ), H( j + 1, true ), H( j, true ) );
        }
    }
}

/** @brief A tube along points: r its radius at the start, r2 at the end; ribs= rib= as the lathe's; ends rounded. */
void tube( const Skin &s, const Line &p, const std::vector<Vector3> &way, float r0, float r1, int seg, Color col )
{
    size_t n = way.size();
    if ( n < 2 ) return;
    int   ribs = p.integer( "ribs", 0 );
    float rib = p.num( "rib", 0.10f );
    if ( ribs > 0 ) seg = std::max( seg, ribs * 2 );
    Vector3 dir = Vector3Normalize( Vector3Subtract( way[1], way[0] ) );
    Vector3 u = Vector3Normalize( Vector3CrossProduct( dir, std::fabs( dir.y ) > 0.9f ? Vector3{ 1, 0, 0 } : Vector3{ 0, 1, 0 } ) );
    struct Ring
    {
        Vector3 m_at, m_u, m_w, m_d;
        float   m_r, m_lean;
    };
    std::vector<Ring> rings;
    float             far = 0, whole = 0;
    for ( size_t k = 0; k + 1 < n; ++k ) whole += Vector3Distance( way[k], way[k + 1] );
    for ( size_t k = 0; k < n; ++k )
    {
        Vector3 d = Vector3Normalize( Vector3Subtract( way[std::min( k + 1, n - 1 )], way[k > 0 ? k - 1 : 0] ) );
        // Carried along, never twisting; round a corner that turns it into the way itself (an N lying down) its neighbour.
        Vector3 v = Vector3Subtract( u, Vector3Scale( d, Vector3DotProduct( u, d ) ) );
        if ( Vector3Length( v ) < 0.05f && !rings.empty() ) v = Vector3Subtract( rings.back().m_w, Vector3Scale( d, Vector3DotProduct( rings.back().m_w, d ) ) );
        u = Vector3Normalize( v );
        if ( k > 0 ) far += Vector3Distance( way[k - 1], way[k] );
        rings.push_back( { way[k], u, Vector3CrossProduct( d, u ), d, r0 + ( r1 - r0 ) * far / std::max( 1e-4f, whole ), 0.0f } );
    }
    if ( p.integer( "round", 1 ) )
    {
        // Round ends: two more rings each.
        for ( int end = 0; end < 2; ++end )
        {
            Ring e = end ? rings.back() : rings.front();
            for ( float a : { 40.0f, 72.0f } )
            {
                Ring q = e;
                q.m_r = e.m_r * std::cos( a * Deg );
                q.m_lean = ( end ? 1.0f : -1.0f ) * std::sin( a * Deg );
                q.m_at = Vector3Add( e.m_at, Vector3Scale( e.m_d, e.m_r * q.m_lean ) );
                if ( end ) rings.push_back( q );
                else rings.insert( rings.begin(), q );
            }
        }
    }
    auto P = [&]( const Ring &q, int j ) {
        float   a = 2 * Pi * j / seg, r = q.m_r;
        Color   c = col;
        if ( ribs > 0 )
        {
            r *= 1.0f + rib * std::cos( ribs * a );
            c = shaded( c, 1.0f + 0.28f * std::cos( ribs * a ) );
        }
        Vector3 o = Vector3Add( Vector3Scale( q.m_u, std::cos( a ) ), Vector3Scale( q.m_w, std::sin( a ) ) );
        Vector3 m = Vector3Add( Vector3Scale( o, std::sqrt( std::max( 0.0f, 1.0f - q.m_lean * q.m_lean ) ) ), Vector3Scale( q.m_d, q.m_lean ) );
        if ( ribs > 0 )
        {
            Vector3 side = Vector3Add( Vector3Scale( q.m_u, -std::sin( a ) ), Vector3Scale( q.m_w, std::cos( a ) ) );
            m = Vector3Add( m, Vector3Scale( side, rib * ribs * std::sin( ribs * a ) ) );
        }
        return s.at( Vector3Add( q.m_at, Vector3Scale( o, r ) ), m, c );
    };
    for ( size_t k = 0; k + 1 < rings.size(); ++k )
        for ( int j = 0; j < seg; ++j ) s.quad( P( rings[k], j ), P( rings[k], j + 1 ), P( rings[k + 1], j + 1 ), P( rings[k + 1], j ) );
    for ( int end = 0; end < 2; ++end )
    {
        const Ring &e = end ? rings.back() : rings.front();
        Vector3     d = Vector3Scale( e.m_d, end ? 1.0f : -1.0f );
        for ( int j = 0; j < seg; ++j )
        {
            Pt a = P( e, j ), b = P( e, j + 1 ), m = s.at( e.m_at, d, col );
            a.m_n = b.m_n = m.m_n;
            s.tri( m, a, b );
        }
    }
}

/**
 * @brief A tyre lying on its side about y: r its radius, w its width, hole= the rim's opening (0.58 r), tread blocks
 *        and grooves; wear= how far they are down (0 new .. 1 bald); tread=0 for one seen from afar (a third of the
 *        triangles), under=0 without its lower wall (it lies on something). Its colour is the rubber's.
 */
void tyre( const Skin &s, const Line &p, Color col, float scale )
{
    float r = p.num( "r", 0.44f ), w = p.num( "w", 0.26f ), h = p.num( "hole", 0.58f ) * r, wear = clampf( p.num( "wear", 0.3f ), 0, 1 );
    bool  plain = !p.integer( "tread", 1 ), under = p.integer( "under", 1 ) != 0;
    int   seg = plain ? p.integer( "seg", 14 ) : std::max( 20, roundSegs( p, r, scale ) );
    float y = w * 0.5f, deep = 0.028f * ( 1.0f - 0.7f * wear ), g = r - h;
    Color dark = shaded( col, 0.62f );
    if ( plain )
    {
        // From the hole over the wall and the tread; the tread's blocks are only shades.
        std::vector<Vector2> up = { { r - g * 0.02f, y * 0.62f }, { h + 0.62f * g, y * 1.02f }, { h + 0.15f * g, y * 0.94f }, { h, y * 0.55f }, { h, -y } }, lo = { { h, -y * 0.55f }, { h + 0.15f * g, -y * 0.94f }, { h + 0.62f * g, -y * 1.02f }, { r - g * 0.02f, -y * 0.62f } };
        lathe( s, up, seg, col, 75.0f );
        if ( under ) lathe( s, lo, seg, col, 75.0f );
        lathe( s, { { r - g * 0.02f, -y * 0.62f }, { r, 0 }, { r - g * 0.02f, y * 0.62f } }, seg, shaded( col, 0.85f ), 75.0f, seg / 2, 0.012f );
        return;
    }
    // Bead, bulging wall, shoulder: once for each side; between them the tread.
    std::vector<Vector2> wall = { { h * 0.96f, 0.0f }, { h, y * 0.80f }, { h + 0.12f * g, y * 0.96f }, { h + 0.5f * g, y * 1.04f }, { h + 0.82f * g, y * 0.96f }, { r - deep * 0.6f, y * 0.74f } };
    lathe( s, { wall.rbegin(), wall.rend() }, seg, col, 60.0f );
    if ( under )
    {
        for ( Vector2 &v : wall ) v.y = -v.y;
        lathe( s, wall, seg, col, 60.0f );
    }
    // The tread: blocks round about, a groove along the middle, notches between them.
    const float rows[4] = { -0.72f, -0.06f, 0.06f, 0.72f };
    for ( int j = 0; j < seg; ++j )
    {
        float gap = 0.20f, a0 = 2 * Pi * ( j + gap * 0.5f ) / seg, a1 = 2 * Pi * ( j + 1 - gap * 0.5f ) / seg, b1 = 2 * Pi * ( j + 1 + gap * 0.5f ) / seg;
        auto  P = [&]( float a, float rr, float yy, Color c ) { return s.at( { std::cos( a ) * rr, yy * y, std::sin( a ) * rr }, { std::cos( a ), yy * 0.35f, std::sin( a ) }, c ); };
        for ( int side = 0; side < 2; ++side )
        {
            float y0 = rows[side * 2], y1 = rows[side * 2 + 1], twist = 0.35f * Pi / seg * ( side ? 1.0f : -1.0f );
            float l = side ? y0 : y1, o = side ? y1 : y0;   // the middle's edge, the shoulder's
            s.quad( P( a0 + twist, r, l, col ), P( a1 + twist, r, l, col ), P( a1, r - deep * 0.4f, o, col ), P( a0, r - deep * 0.4f, o, col ) );
            s.quad( P( a1 + twist, r - deep, l, dark ), P( b1 + twist, r - deep, l, dark ), P( b1, r - deep * 1.1f, o, dark ), P( a1, r - deep * 1.1f, o, dark ) );
            Pt e0 = P( a1 + twist, r, l, col ), e1 = P( a1, r - deep * 0.4f, o, col ), e2 = P( a1, r - deep * 1.1f, o, dark ), e3 = P( a1 + twist, r - deep, l, dark );
            s.quad( e0, e1, e2, e3 );
            Pt f0 = P( b1 + twist, r, l, col ), f1 = P( b1, r - deep * 0.4f, o, col ), f2 = P( b1, r - deep * 1.1f, o, dark ), f3 = P( b1 + twist, r - deep, l, dark );
            s.quad( f0, f1, f2, f3 );
            // The step from the block down to the shoulder.
            s.quad( P( a0, r - deep * 0.4f, o, col ), P( a1, r - deep * 0.4f, o, col ), P( a1, r - deep * 0.6f, o * 1.03f, col ), P( a0, r - deep * 0.6f, o * 1.03f, col ) );
        }
        s.quad( P( a0, r - deep, -0.06f, dark ), P( b1, r - deep, -0.06f, dark ), P( b1, r - deep, 0.06f, dark ), P( a0, r - deep, 0.06f, dark ) );
    }
}

/**
 * @brief Foliage: n leaves on the skin of an egg (r, ry, rz), of a box (w, h, d) or of a wreath (ring= its radius, r its
 *        thickness, lying about y), each a small bent blade of size=;
 *        core=0 leaves out the dark body inside; flat= how much they lie along the skin (0..1); col2= a second colour.
 */
void leaves( const Skin &s, const Line &p, Color col )
{
    bool     box = p.has( "w" );
    float    r = p.num( "r", 1.0f ), ring = p.num( "ring", 0.0f );
    Vector3  h = box ? Vector3{ p.num( "w", 1 ) * 0.5f, p.num( "h", 1 ) * 0.5f, p.num( "d", 1 ) * 0.5f } : Vector3{ p.num( "rx", r ), p.num( "ry", r ), p.num( "rz", r ) };
    uint32_t seed = (uint32_t)p.integer( "seed", 5 );
    int      n = std::clamp( p.integer( "n", 160 ), 1, 3000 );
    float    size = p.num( "size", 0.18f ), flat = p.num( "flat", 0.55f ), slim = p.num( "slim", 0.42f );
    Color    col2 = p.color( "col2", shaded( col, 1.25f ) );
    col2.a = col.a;
    Rng rng;
    rng.seed( seed * 7331u + 3u );
    if ( p.integer( "core", 1 ) )
    {
        Color dark = shaded( col, 0.42f );
        if ( ring > 0 )
        {
            auto P = [&]( int i, int j ) {
                float a = 2 * Pi * i / 14, b = 2 * Pi * j / 5, q = r * 0.84f;
                return s.at( { std::cos( a ) * ( ring + std::cos( b ) * q ), std::sin( b ) * q, std::sin( a ) * ( ring + std::cos( b ) * q ) }, { std::cos( a ) * std::cos( b ), std::sin( b ), std::sin( a ) * std::cos( b ) }, dark );
            };
            for ( int i = 0; i < 14; ++i )
                for ( int j = 0; j < 5; ++j ) s.quad( P( i, j ), P( i + 1, j ), P( i + 1, j + 1 ), P( i, j + 1 ) );
        }
        else
        {
            // The dark inside is a lump itself, light and dark in turn: between the leaves it reads as more of them.
            auto skin = [&]( Vector3 v, Vector3 m ) {
                Vector3 q = { v.x * h.x, v.y * h.y, v.z * h.z }, at = Vector3Add( Vector3Scale( q, 1.1f / std::max( 0.05f, size ) ), { 5, 9, 2 } );
                float   a = noise3( at, seed + 21 ), b = noise3( Vector3Scale( at, 0.35f ), seed + 22 );
                float   sink = std::min( { size * 0.8f, h.x * 0.3f, h.y * 0.3f, h.z * 0.3f } );
                q = Vector3Subtract( q, Vector3Scale( m, sink * ( 0.25f + 0.9f * b ) ) );
                return s.at( q, m, shaded( col, ( 0.30f + 0.65f * a ) * ( 0.72f + 0.3f * clampf( v.y * 0.5f + 0.5f, 0, 1 ) ) ) );
            };
            if ( box )
            {
                for ( int a = 0; a < 3; ++a )
                    for ( float d : { -1.0f, 1.0f } )
                    {
                        Vector3 m = a == 0 ? Vector3{ d, 0, 0 } : a == 1 ? Vector3{ 0, d, 0 } : Vector3{ 0, 0, d };
                        if ( a == 1 && d < 0 ) continue;
                        Vector3 u = a == 0 ? Vector3{ 0, 1, 0 } : Vector3{ 1, 0, 0 }, w = a == 2 ? Vector3{ 0, 1, 0 } : Vector3{ 0, 0, 1 };
                        float   lu = a == 0 ? h.y : h.x, lw = a == 2 ? h.y : h.z;
                        int     nu = std::clamp( (int)std::lround( 2 * lu / ( size * 1.7f ) ), 1, 14 ), nw = std::clamp( (int)std::lround( 2 * lw / ( size * 1.7f ) ), 1, 14 );
                        auto    P = [&]( int i, int j ) { return skin( Vector3Add( m, Vector3Add( Vector3Scale( u, -1 + 2.0f * i / nu ), Vector3Scale( w, -1 + 2.0f * j / nw ) ) ), m ); };
                        for ( int i = 0; i < nu; ++i )
                            for ( int j = 0; j < nw; ++j ) s.quad( P( i, j ), P( i + 1, j ), P( i + 1, j + 1 ), P( i, j + 1 ) );
                    }
            }
            else
            {
                std::vector<Vector3> pos;
                std::vector<int>     idx;
                icoSphere( std::max( { h.x, h.y, h.z } ) > size * 2.2f ? 2 : 1, pos, idx );
                for ( size_t f = 0; f < idx.size(); f += 3 )
                    s.tri( skin( pos[(size_t)idx[f]], pos[(size_t)idx[f]] ), skin( pos[(size_t)idx[f + 1]], pos[(size_t)idx[f + 1]] ), skin( pos[(size_t)idx[f + 2]], pos[(size_t)idx[f + 2]] ) );
            }
        }
    }
    for ( int k = 0; k < n; ++k )
    {
        Vector3 at, out;
        if ( box )
        {
            // A side by its area, then anywhere on it.
            float ax = h.y * h.z, ay = h.x * h.z, az = h.x * h.y, u = rng.range( 0, ax + ay + az ), d = rng.chance( 0.5f ) ? 1.0f : -1.0f;
            float a = rng.range( -1, 1 ), b = rng.range( -1, 1 );
            if ( u < ax ) at = { d, a, b }, out = { d, 0, 0 };
            else if ( u < ax + ay ) at = { a, 1.0f, b }, out = { 0, 1, 0 };
            else at = { a, b, d }, out = { 0, 0, d };
        }
        else
        {
            float y = rng.range( -1, 1 ), a = rng.range( 0, 2 * Pi ), q = std::sqrt( 1 - y * y );
            at = out = { std::cos( a ) * q, y, std::sin( a ) * q };
        }
        float   deep = 1.0f - 0.12f * rng.unit() * rng.unit();
        Vector3 pos = { at.x * h.x * deep, at.y * h.y * deep, at.z * h.z * deep };
        if ( ring > 0 )
        {
            float a = rng.range( 0, 2 * Pi ), b = rng.range( 0, 2 * Pi );
            at = out = { std::cos( a ) * std::cos( b ), std::sin( b ), std::sin( a ) * std::cos( b ) };
            pos = { std::cos( a ) * ring + out.x * r * deep, out.y * r * deep, std::sin( a ) * ring + out.z * r * deep };
        }
        // The blade lies between along the skin and straight out of it, its tip a little down.
        Vector3 any = Vector3Normalize( { rng.range( -1, 1 ), rng.range( -1, 0.6f ), rng.range( -1, 1 ) } );
        Vector3 along = Vector3Normalize( Vector3Subtract( any, Vector3Scale( out, Vector3DotProduct( any, out ) ) ) );
        Vector3 dir = Vector3Normalize( Vector3Add( Vector3Scale( along, flat ), Vector3Scale( out, 1.0f - flat * 0.7f ) ) );
        Vector3 side = Vector3Normalize( Vector3CrossProduct( dir, out ) );
        float   l = size * rng.range( 0.7f, 1.3f ), wd = l * slim;
        Vector3 nor = Vector3Normalize( Vector3Add( out, Vector3Scale( Vector3CrossProduct( side, dir ), 0.6f ) ) );
        float   lum = ( 0.62f + 0.45f * clampf( at.y * 0.5f + 0.5f, 0, 1 ) ) * rng.range( 0.85f, 1.12f );   // lighter towards the top
        Color   c = shaded( mixed( col, col2, rng.unit() * rng.unit() ), lum ), root = shaded( c, 0.62f );
        Vector3 mid = Vector3Add( pos, Vector3Scale( dir, l * 0.5f ) ), tip = Vector3Add( pos, Vector3Add( Vector3Scale( dir, l * 0.95f ), Vector3{ 0, -l * 0.18f, 0 } ) );
        Pt      a = s.at( pos, nor, root ), b = s.at( Vector3Add( mid, Vector3Scale( side, wd * 0.5f ) ), nor, c ), e = s.at( Vector3Subtract( mid, Vector3Scale( side, wd * 0.5f ) ), nor, c ), t = s.at( tip, nor, c );
        s.tri( a, b, e );
        s.tri( e, b, t );
    }
}

/**
 * @brief A fir's crown: tiers of drooping boughs round the y axis from y = 0 up to h, r wide at its foot; boughs= in the
 *        lowest tier, snow= 0..1 how much lies on them, top= the snow's colour.
 */
void fir( const Skin &s, const Line &p, Color col )
{
    float    h = p.num( "h", 5.0f ), r = p.num( "r", 1.6f ), snow = clampf( p.num( "snow", 0.0f ), 0, 1 ), sag = p.num( "sag", 0.32f );
    int      tiers = std::clamp( p.integer( "tiers", 9 ), 2, 24 ), boughs = std::clamp( p.integer( "boughs", 13 ), 4, 32 );
    Color    top = p.color( "top", { 232, 238, 246, 255 } );
    uint32_t seed = (uint32_t)p.integer( "seed", 4 );
    top.a = col.a;
    Rng rng;
    rng.seed( seed * 5501u + 1u );
    // The dark inside.
    lathe( s, { { r * 0.62f, h * 0.02f }, { r * 0.30f, h * 0.45f }, { 0.0f, h * 0.93f } }, 9, shaded( col, 0.45f ), 60.0f );
    for ( int k = 0; k < tiers; ++k )
    {
        float t = (float)k / tiers, y = h * ( 0.10f + 0.86f * t ), reach = r * std::pow( 1.0f - t, 0.85f ) + 0.06f * r;
        int   n = std::max( 5, (int)std::lround( boughs * ( 1.0f - 0.62f * t ) ) );
        float turn = rng.range( 0, 2 * Pi );
        for ( int j = 0; j < n; ++j )
        {
            float   a = turn + 2 * Pi * ( j + rng.range( -0.22f, 0.22f ) ) / n, l = reach * rng.range( 0.82f, 1.10f ), up = y + h * rng.range( -0.012f, 0.012f );
            Vector3 d = { std::cos( a ), 0, std::sin( a ) }, w = { -d.z, 0, d.x };
            float   wide = std::min( l * 0.52f, 2.3f * reach * Pi / n * 0.62f ), lum = rng.range( 0.82f, 1.14f ) * ( 0.80f + 0.30f * t );
            auto    P = [&]( float along, float side, float lift, float bright ) {
                Vector3 q = Vector3Add( Vector3Scale( d, along * l ), Vector3Scale( w, side * wide ) );
                q.y = up - sag * l * ( 0.25f * along + 0.75f * along * along ) - std::fabs( side ) * wide * 0.32f + lift;
                Vector3 m = Vector3Add( Vector3Add( Vector3Scale( d, 0.55f ), Vector3Scale( w, side * 0.7f ) ), { 0, 0.85f, 0 } );
                float   load = snow * clampf( 1.35f - std::fabs( side ) * 1.1f - along * 0.35f, 0, 1 );
                return s.at( q, m, mixed( shaded( col, lum * bright ), top, load ) );
            };
            // A spine, three pairs of twigs, each a slim leaf shape: the outline comes out toothed.
            Pt root = P( 0.10f, 0, 0, 0.55f ), tip = P( 1.0f, 0, 0, 1.15f );
            Pt m1 = P( 0.42f, 0, 0.02f * l, 0.85f ), m2 = P( 0.72f, 0, 0.015f * l, 1.0f );
            for ( float sd : { -1.0f, 1.0f } )
            {
                Pt o1 = P( 0.58f, sd * 0.95f, 0, 1.05f ), i1 = P( 0.60f, sd * 0.42f, 0, 0.95f ), o2 = P( 0.86f, sd * 0.62f, 0, 1.12f ), i2 = P( 0.84f, sd * 0.22f, 0, 1.0f );
                s.tri( root, o1, m1 );
                s.tri( m1, o1, i1 );
                s.tri( m1, i1, m2 );
                s.tri( i1, o2, m2 );
                s.tri( m2, o2, i2 );
                s.tri( m2, i2, tip );
            }
        }
    }
    // The leader.
    lathe( s, { { r * 0.05f, h * 0.90f }, { r * 0.035f, h * 0.97f }, { 0.0f, h * 1.02f } }, 6, snow > 0.4f ? mixed( col, top, 0.7f ) : shaded( col, 1.1f ), 60.0f );
}

/** @brief A box or a wedge box with its edges broken: a narrow face along each, the light runs softly over them. */
void softBox( const Skin &s, const Vector3 v[8], Color col, float b )
{
    static const int f[6][4] = { { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 } };
    Vector3 mid = { 0, 0, 0 };
    for ( int k = 0; k < 8; ++k ) mid = Vector3Add( mid, Vector3Scale( v[k], 0.125f ) );
    Vector3 in[6][8], nor[6];   // each side's corners drawn in, by corner
    bool    has[6][8] = {};
    for ( int k = 0; k < 6; ++k )
    {
        nor[k] = Vector3Normalize( Vector3CrossProduct( Vector3Subtract( v[f[k][2]], v[f[k][0]] ), Vector3Subtract( v[f[k][3]], v[f[k][1]] ) ) );
        Vector3 c = Vector3Scale( Vector3Add( Vector3Add( v[f[k][0]], v[f[k][1]] ), Vector3Add( v[f[k][2]], v[f[k][3]] ) ), 0.25f );
        if ( Vector3DotProduct( nor[k], Vector3Subtract( c, mid ) ) < 0 ) nor[k] = Vector3Negate( nor[k] );
        for ( int i = 0; i < 4; ++i )
        {
            Vector3 q = v[f[k][i]], e0 = Vector3Subtract( v[f[k][( i + 1 ) % 4]], q ), e1 = Vector3Subtract( v[f[k][( i + 3 ) % 4]], q );
            auto    step = [&]( Vector3 e ) { return Vector3Scale( Vector3Normalize( e ), std::min( b, Vector3Length( e ) * 0.45f ) ); };
            in[k][f[k][i]] = Vector3Add( q, Vector3Add( step( e0 ), step( e1 ) ) );
            has[k][f[k][i]] = true;
        }
        s.quad( s.at( in[k][f[k][0]], nor[k], col ), s.at( in[k][f[k][1]], nor[k], col ), s.at( in[k][f[k][2]], nor[k], col ), s.at( in[k][f[k][3]], nor[k], col ) );
    }
    for ( int a = 0; a < 6; ++a )
        for ( int c = a + 1; c < 6; ++c )
        {
            int e[2], n = 0;
            for ( int k = 0; k < 8 && n < 2; ++k )
                if ( has[a][k] && has[c][k] ) e[n++] = k;
            if ( n == 2 ) s.quad( s.at( in[a][e[0]], nor[a], col ), s.at( in[a][e[1]], nor[a], col ), s.at( in[c][e[1]], nor[c], col ), s.at( in[c][e[0]], nor[c], col ) );
        }
    for ( int k = 0; k < 8; ++k )
    {
        Pt  q[3];
        int n = 0;
        for ( int a = 0; a < 6 && n < 3; ++a )
            if ( has[a][k] ) q[n++] = s.at( in[a][k], nor[a], col );
        if ( n == 3 ) s.tri( q[0], q[1], q[2] );
    }
}

/** @brief A blossom facing up: n petals of col round a heart of col2, r wide; cup= how far they stand up. */
void blossom( const Skin &s, const Line &p, Color col )
{
    float r = p.num( "r", 0.08f ), cup = p.num( "cup", 0.45f );
    int   n = std::clamp( p.integer( "n", 6 ), 3, 14 );
    Color heart = p.color( "col2", { 232, 190, 60, 255 } ), root = shaded( col, 0.70f );
    heart.a = col.a;
    for ( int k = 0; k < n; ++k )
    {
        float a = 2 * Pi * k / n, w = 0.92f * Pi / n;
        auto  P = [&]( float t, float d, float y, Color c ) { return s.at( { std::cos( a + d ) * r * t, r * y, std::sin( a + d ) * r * t }, { std::cos( a + d ) * -cup, 1.0f, std::sin( a + d ) * -cup }, c ); };
        Pt q0 = P( 0.10f, 0, 0, root ), q1 = P( 0.68f, -w, cup * 0.62f, col ), q2 = P( 1.0f, 0, cup * 0.80f, shaded( col, 1.08f ) ), q3 = P( 0.68f, w, cup * 0.62f, col );
        s.tri( q0, q1, q2 );
        s.tri( q0, q2, q3 );
    }
    lathe( s, { { r * 0.26f, r * 0.04f }, { r * 0.20f, r * 0.24f }, { 0.0f, r * 0.30f } }, 6, heart, 80.0f );
}

/**
 * @brief A filled bag: w, h, d its size, full= how square (0.3 slack .. 0.8 a brick), seam=1 a hem along its ends,
 *        creases= how crumpled it is; lying on y = -h / 2.
 */
void bag( const Skin &s, const Line &p, Color col, float scale )
{
    Vector3 h = { p.num( "w", 0.6f ) * 0.5f, p.num( "h", 0.28f ) * 0.5f, p.num( "d", 0.4f ) * 0.5f };
    float   e = 1.0f - clampf( p.num( "full", 0.5f ), 0, 0.9f ), creases = p.num( "creases", 0.10f );
    int     seg = p.has( "seg" ) ? std::clamp( p.integer( "seg" ), 6, 32 ) : std::clamp( roundSegs( p, std::max( h.x, h.z ), scale ), 10, 20 ), rings = std::max( 4, seg / 2 );
    uint32_t seed = (uint32_t)p.integer( "seed", 3 );
    auto     pw = []( float v, float k ) { return ( v < 0 ? -1.0f : 1.0f ) * std::pow( std::fabs( v ), k ); };
    auto     P = [&]( int i, int j ) {
        float   v = Pi * ( (float)i / rings - 0.5f ), u = 2 * Pi * ( j % seg ) / seg, cv = std::cos( v ), sv = std::sin( v ), cu = std::cos( u ), su = std::sin( u );
        Vector3 d = { pw( cv, e ) * pw( cu, e ), pw( sv, 0.75f ), pw( cv, e ) * pw( su, e ) };
        Vector3 n = { pw( cv, 2 - e ) * pw( cu, 2 - e ) / h.x, pw( sv, 1.25f ) / h.y, pw( cv, 2 - e ) * pw( su, 2 - e ) / h.z };
        if ( Vector3LengthSqr( n ) < 1e-6f ) n = d;
        float a = noise3( { d.x * 2.6f + 9.0f, d.y * 2.6f + 5.0f, d.z * 2.6f + 7.0f }, seed ) - 0.5f, b = noise3( { d.x * 6.0f + 3.0f, d.y * 5.0f + 8.0f, d.z * 6.0f + 4.0f }, seed + 7 ) - 0.5f;
        float k = 1.0f + creases * ( a * 1.6f + b * 0.8f );
        n = Vector3Add( Vector3Normalize( n ), Vector3Scale( { a * 1.4f + b, 0, b * 1.4f - a }, creases * 1.6f ) );
        return s.at( { d.x * h.x * k, d.y * h.y * ( d.y < 0 ? 1.0f : k ), d.z * h.z * k }, n, shaded( col, 0.90f + 0.14f * sv + 0.5f * creases * ( a + b ) ) );
    };
    for ( int i = 0; i < rings; ++i )
        for ( int j = 0; j < seg; ++j ) s.quad( P( i, j ), P( i, j + 1 ), P( i + 1, j + 1 ), P( i + 1, j ) );
    if ( p.integer( "seam", 0 ) )
        for ( float d : { -1.0f, 1.0f } )
        {
            Color c = shaded( col, 0.8f );
            Pt    q[4] = { s.at( { d * h.x * 0.94f, h.y * 0.14f, -h.z * 0.62f }, { 0, 1, 0 }, c ), s.at( { d * h.x * 0.94f, h.y * 0.14f, h.z * 0.62f }, { 0, 1, 0 }, c ), s.at( { d * h.x * 1.16f, -h.y * 0.12f, h.z * 0.70f }, { 0, 1, 0 }, c ), s.at( { d * h.x * 1.16f, -h.y * 0.12f, -h.z * 0.70f }, { 0, 1, 0 }, c ) };
            s.quad( q[0], q[1], q[2], q[3] );
        }
}

/** @brief A ribbon along a curve, w wide, lying across it (side= the way its width runs, level across the curve without). */
void band( const Skin &s, const Line &p, const std::vector<Vector3> &way, Color col )
{
    float   w = p.num( "w", 0.1f ) * 0.5f;
    Vector3 side = { 0, 0, 0 };
    bool    given = p.has( "side" ) && sscanf( p.str( "side" ).c_str(), "%f,%f,%f", &side.x, &side.y, &side.z ) == 3;
    std::vector<Pt> l, r;
    for ( size_t k = 0; k < way.size(); ++k )
    {
        Vector3 d = Vector3Normalize( Vector3Subtract( way[std::min( k + 1, way.size() - 1 )], way[k > 0 ? k - 1 : 0] ) );
        if ( !given )
        {
            Vector3 x = Vector3CrossProduct( d, { 0, 1, 0 } );
            if ( Vector3Length( x ) > 0.05f ) side = Vector3Normalize( x );
            else if ( k == 0 ) side = { 1, 0, 0 };
        }
        Vector3 q = Vector3Normalize( side ), n = Vector3CrossProduct( q, d );
        if ( n.y < 0 ) n = Vector3Negate( n );
        l.push_back( s.at( Vector3Subtract( way[k], Vector3Scale( q, w ) ), n, col ) );
        r.push_back( s.at( Vector3Add( way[k], Vector3Scale( q, w ) ), n, col ) );
    }
    for ( size_t k = 0; k + 1 < way.size(); ++k ) s.quad( l[k], r[k], r[k + 1], l[k + 1] );
}

/**
 * @brief A flat outline (x, z) carried up through levels, each (how far it is drawn out, height): coffins, tombstones,
 *        plinths, lids. Its sides keep their corners where they turn by more than 40 degrees, the levels by crease.
 * @param[in] corner  rounds the outline's corners off with this radius
 */
void loft( const Skin &s, std::vector<Vector2> o, const std::vector<Vector2> &lev, Color col, float crease, float corner )
{
    float area = 0;
    for ( size_t i = 0; i < o.size(); ++i )
    {
        Vector2 a = o[i], b = o[( i + 1 ) % o.size()];
        area += a.x * b.y - b.x * a.y;
    }
    if ( area < 0 ) std::reverse( o.begin(), o.end() );
    if ( corner > 0 )
    {
        std::vector<Vector2> q;
        for ( size_t i = 0; i < o.size(); ++i )
        {
            Vector2 a = o[( i + o.size() - 1 ) % o.size()], b = o[i], c = o[( i + 1 ) % o.size()];
            Vector2 u = sub( a, b ), v = sub( c, b );
            float   lu = std::max( 1e-5f, len( u ) ), lv = std::max( 1e-5f, len( v ) );
            u = mul( u, 1 / lu ), v = mul( v, 1 / lv );
            if ( u.x * v.x + u.y * v.y < -0.82f )   // hardly a corner
            {
                q.push_back( b );
                continue;
            }
            float r = std::min( { corner, lu * 0.48f, lv * 0.48f } );
            for ( int k = 0; k <= 4; ++k )
            {
                float   t = k / 4.0f;   // (a parabola through the two feet: near enough to an arc)
                Vector2 p0 = add( b, mul( u, r ) ), p1 = add( b, mul( v, r ) );
                q.push_back( add( add( mul( p0, ( 1 - t ) * ( 1 - t ) ), mul( b, 2 * t * ( 1 - t ) ) ), mul( p1, t * t ) ) );
            }
        }
        o = q;
    }
    const size_t n = o.size(), m = lev.size();
    if ( n < 3 || m < 2 ) return;
    std::vector<Vector2> side( n ), out( n );   // each edge's outside, each corner's way out
    for ( size_t i = 0; i < n; ++i )
    {
        Vector2 d = sub( o[( i + 1 ) % n], o[i] );
        float   l = std::max( 1e-6f, len( d ) );
        side[i] = { d.y / l, -d.x / l };
    }
    for ( size_t i = 0; i < n; ++i )
    {
        Vector2 a = side[( i + n - 1 ) % n], b = side[i], q = add( a, b );
        float   k = std::max( 0.35f, 1.0f + a.x * b.x + a.y * b.y );
        out[i] = mul( q, 1.0f / k );
    }
    std::vector<Vector2> slope( m - 1 );   // each level's normal: outwards, up
    for ( size_t k = 0; k + 1 < m; ++k )
    {
        Vector2 d = sub( lev[k + 1], lev[k] );
        float   l = std::max( 1e-6f, len( d ) );
        slope[k] = { d.y / l, -d.x / l };
    }
    const float edge = std::cos( crease * Deg );
    auto        soft = [&]( size_t a, size_t b ) {
        if ( slope[a].x * slope[b].x + slope[a].y * slope[b].y < edge ) return slope[a];
        Vector2 q = add( slope[a], slope[b] );
        return mul( q, 1.0f / std::max( 1e-6f, len( q ) ) );
    };
    auto flank = [&]( size_t i, size_t with ) {
        if ( side[i].x * side[with].x + side[i].y * side[with].y < 0.77f ) return side[i];
        Vector2 q = add( side[i], side[with] );
        return mul( q, 1.0f / std::max( 1e-6f, len( q ) ) );
    };
    auto P = [&]( size_t i, Vector2 l, Vector2 sl, Vector2 fl ) {
        Vector2 q = add( o[i], mul( out[i], l.x ) );
        return s.at( { q.x, l.y, q.y }, { fl.x * sl.x, sl.y, fl.y * sl.x }, col );
    };
    for ( size_t k = 0; k + 1 < m; ++k )
    {
        Vector2 n0 = k > 0 ? soft( k, k - 1 ) : slope[k], n1 = k + 2 < m ? soft( k, k + 1 ) : slope[k];
        for ( size_t i = 0; i < n; ++i )
        {
            size_t  j = ( i + 1 ) % n;
            Vector2 f0 = flank( i, ( i + n - 1 ) % n ), f1 = flank( i, j );
            s.quad( P( i, lev[k], n0, f0 ), P( j, lev[k], n0, f1 ), P( j, lev[k + 1], n1, f1 ), P( i, lev[k + 1], n1, f0 ) );
        }
    }
    for ( int end = 0; end < 2; ++end )
    {
        Vector2 l = end ? lev.back() : lev.front(), mid = { 0, 0 };
        float   up = end ? 1.0f : -1.0f;
        for ( const Vector2 &q : o ) mid = add( mid, mul( q, 1.0f / n ) );
        Pt c = s.at( { mid.x, l.y, mid.y }, { 0, up, 0 }, col );
        for ( size_t i = 0; i < n; ++i )
        {
            Vector2 a = add( o[i], mul( out[i], l.x ) ), b = add( o[( i + 1 ) % n], mul( out[( i + 1 ) % n], l.x ) );
            s.tri( c, s.at( { a.x, l.y, a.y }, { 0, up, 0 }, col ), s.at( { b.x, l.y, b.y }, { 0, up, 0 }, col ) );
        }
    }
}

}   // namespace

int roundSegs( const Line &p, float r, float scale )
{
    int given = p.integer( "seg", 0 );
    if ( ( given > 0 && given <= 5 ) || p.integer( "flat", 0 ) ) return std::clamp( given, 3, 48 );
    float a = std::acos( clampf( 1.0f - 0.006f / std::max( 0.01f, r * scale ), 0.0f, 0.999f ) );
    int   n = ( (int)std::ceil( Pi / a ) + 1 ) / 2 * 2;
    return std::clamp( n, 8, 36 );
}

float smoothNoise( Vector3 p, uint32_t seed ) { return noise3( p, seed ); }

bool buildShape( MeshBuilder &mb, const Line &p, const Xf &xf, Color col, float scale, bool bevel )
{
    const std::string &k = p.m_key;
    const Skin         s = { mb, xf };
    // One shade a part: they differ a little from one another, but not along their own curve.
    const float shade = mb.m_noise > 0 ? 1.0f + mb.m_rng.range( -mb.m_noise, mb.m_noise ) * 0.6f : 1.0f;
    const Color c = shaded( col, shade );
    if ( k == "disc" || k == "gun" || k == "cone" || k == "spike" )
    {
        bool  disc = k == "disc", cone = k == "cone" || k == "spike";
        float r = p.num( "r", k == "gun" ? 1.4f : k == "spike" ? 2.0f : 4.0f ), r2 = p.num( "r2", cone ? 0.0f : r );
        float l = p.num( disc ? "h" : "len", k == "gun" ? 12.0f : disc ? 3.0f : 14.0f ), y0 = -l * 0.5f, y1 = l * 0.5f;
        int   seg = roundSegs( p, std::max( r, r2 ), scale );
        if ( seg <= 5 || p.integer( "flat", 0 ) ) return false;
        // Along y; the others lie along z: their front (a cone's tip) at -l / 2.
        float lo = cone ? r2 : r, hi = cone ? r : r2;
        float b = p.num( "round", std::min( { 0.010f + 0.035f * std::max( r, r2 ), std::fabs( l ) * 0.25f, 0.035f } ) );
        if ( std::max( r, r2 ) * scale < 0.07f ) b = 0;
        std::vector<Vector2> q = { { 0, y0 } };
        if ( lo > 1e-4f )
        {
            float e = std::min( b, lo * 0.4f );
            q.push_back( { lo - e, y0 } );
            if ( e > 1e-4f ) q.push_back( { lo, y0 + e } );
        }
        if ( hi > 1e-4f )
        {
            float e = std::min( b, hi * 0.4f );
            if ( e > 1e-4f ) q.push_back( { hi, y1 - e } );
            q.push_back( { hi - e, y1 } );
        }
        q.push_back( { 0, y1 } );
        if ( disc )
        {
            lathe( s, q, seg, c, 50.0f );
            return true;
        }
        // Lay it along z: y becomes z.
        MeshB  tmp;
        Xf     lay;
        lay.m_pitch = 90.0f;
        tmp.m_withUv = false;
        lathe( { tmp, lay }, q, seg, c, 50.0f );
        for ( int i = 0; i < tmp.count(); i += 3 )
        {
            Pt t[3];
            for ( int j = 0; j < 3; ++j )
            {
                size_t v = (size_t)( i + j );
                t[j] = s.at( { tmp.m_pos[v * 3], tmp.m_pos[v * 3 + 1], tmp.m_pos[v * 3 + 2] }, { tmp.m_nrm[v * 3], tmp.m_nrm[v * 3 + 1], tmp.m_nrm[v * 3 + 2] }, c );
            }
            s.tri( t[0], t[1], t[2] );
        }
        return true;
    }
    if ( k == "sphere" || k == "ball" || k == "dome" || k == "light" )
    {
        bool  half = k == "dome";
        float r = p.num( "r", k == "light" ? 1.6f : 6.0f ), rx = p.num( "rx", r ), ry = p.num( "ry", half ? r * 0.7f : r ), rz = p.num( "rz", r );
        int   seg = roundSegs( p, std::max( { rx, ry, rz } ), scale ), rings = std::max( 3, half ? seg / 4 : seg / 2 );
        if ( seg <= 5 || p.integer( "flat", 0 ) ) return false;
        auto P = [&]( int i, int j ) {
            float th = ( half ? Pi * 0.5f : Pi ) * i / rings, ph = 2 * Pi * j / seg;
            Vector3 d = { std::sin( th ) * std::cos( ph ), std::cos( th ), std::sin( th ) * std::sin( ph ) };
            return s.at( { d.x * rx, d.y * ry, d.z * rz }, { d.x / rx, d.y / ry, d.z / rz }, c );
        };
        for ( int i = 0; i < rings; ++i )
            for ( int j = 0; j < seg; ++j ) s.quad( P( i, j ), P( i, j + 1 ), P( i + 1, j + 1 ), P( i + 1, j ) );
        return true;
    }
    if ( k == "ring" )
    {
        float R = p.num( "r", 14 ), t = p.num( "thick", 2.5f ), ty = p.num( "tall", t );
        int   seg = roundSegs( p, R + t, scale ), side = t * scale > 0.05f ? 10 : 7;
        if ( seg <= 5 || p.integer( "flat", 0 ) ) return false;
        auto P = [&]( int i, int j ) {
            float a = 2 * Pi * i / seg, b = 2 * Pi * j / side, ca = std::cos( b ), sa = std::sin( b );
            return s.at( { std::cos( a ) * ( R + ca * t ), sa * ty, std::sin( a ) * ( R + ca * t ) }, { std::cos( a ) * ca / t, sa / ty, std::sin( a ) * ca / t }, c );
        };
        for ( int i = 0; i < seg; ++i )
            for ( int j = 0; j < side; ++j ) s.quad( P( i, j ), P( i + 1, j ), P( i + 1, j + 1 ), P( i, j + 1 ) );
        return true;
    }
    if ( k == "box" )
    {
        float w = p.num( "w", 8 ) * 0.5f, h = p.num( "h", 4 ) * 0.5f, d = p.num( "d", 8 ) * 0.5f, thin = std::min( { w, h, d } ) * 2.0f;
        float b = p.num( "round", bevel && thin * scale >= 0.05f ? std::min( 0.024f, thin * 0.13f ) : 0.0f );
        if ( b <= 0 ) return false;
        float   k1 = 1.0f - clampf( p.num( "taper", 0.0f ), 0.0f, 0.95f );
        Vector3 v[8] = { { -w, -h, -d }, { w, -h, -d }, { w, -h, d }, { -w, -h, d }, { -w * k1, h, -d * k1 }, { w * k1, h, -d * k1 }, { w * k1, h, d * k1 }, { -w * k1, h, d * k1 } };
        softBox( s, v, c, b );
        return true;
    }
    if ( k == "lathe" )
    {
        std::vector<Vector2> q;
        float                far = 0.01f;
        for ( const Vector3 &v : points( p.str( "pts" ), false ) ) q.push_back( { v.x, v.y } ), far = std::max( far, v.x );
        int ribs = p.integer( "ribs", 0 ), seg = roundSegs( p, far, scale );
        if ( ribs > 0 ) seg = std::max( seg, ribs * 2 );
        lathe( s, q, seg, c, p.num( "crease", 40.0f ), ribs, p.num( "rib", 0.10f ), p.num( "sx", 1.0f ) );
        return true;
    }
    if ( k == "tube" )
    {
        float r = p.num( "r", 0.05f );
        tube( s, p, curve( points( p.str( "pts" ), true ), p.integer( "n", 4 ) ), r, p.num( "r2", r ), roundSegs( p, std::max( r, p.num( "r2", r ) ), scale ), c );
        return true;
    }
    if ( k == "plate" || k == "loft" )
    {
        std::vector<Vector2> o, lev;
        for ( const Vector3 &v : points( p.str( "pts" ), false ) ) o.push_back( { v.x, v.y } );
        if ( k == "loft" )
            for ( const Vector3 &v : points( p.str( "prof", "0,0;0,1" ), false ) ) lev.push_back( { v.x, v.y } );
        else
        {
            float t = p.num( "thick", 2.0f ), b = p.num( "round", bevel && t * scale >= 0.04f ? std::min( 0.020f, t * 0.2f ) : 0.0f );
            if ( b <= 0 && !p.has( "corner" ) ) return false;
            lev = { { -b, -t * 0.5f }, { 0, -t * 0.5f + b }, { 0, t * 0.5f - b }, { -b, t * 0.5f } };
        }
        loft( s, o, lev, c, p.num( "crease", 30.0f ), p.num( "corner", 0.0f ) );
        return true;
    }
    if ( k == "bag" )
    {
        bag( s, p, c, scale );
        return true;
    }
    if ( k == "blossom" )
    {
        blossom( s, p, c );
        return true;
    }
    if ( k == "band" )
    {
        band( s, p, curve( points( p.str( "pts" ), true ), p.integer( "n", 5 ) ), c );
        return true;
    }
    if ( k == "tyre" )
    {
        tyre( s, p, c, scale );
        return true;
    }
    if ( k == "rock" )
    {
        rock( s, p, c );
        return true;
    }
    if ( k == "canvas" )
    {
        canvas( s, p, c );
        return true;
    }
    if ( k == "leaves" )
    {
        leaves( s, p, c );
        return true;
    }
    if ( k == "fir" )
    {
        fir( s, p, c );
        return true;
    }
    return false;
}

}   // namespace grave
