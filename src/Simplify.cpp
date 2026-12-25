/**
 * @file Simplify.cpp
 * @brief Edge collapses by quadric error (Garland and Heckbert), a vertex onto a neighbour.
 * @author Rene Weller
 */
#include "Simplify.h"

#include <raymath.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <queue>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace grave
{

namespace
{

/** @brief A symmetric 4x4 quadric: the summed squared distances to planes. */
struct Quadric
{
    double m[10] = {};   ///< aa ab ac ad bb bc bd cc cd dd

    /**
     * @brief Adds a plane.
     * @param[in] n  its normal (unit)
     * @param[in] d  its offset (n.p + d = 0 on it)
     * @param[in] w  its weight
     */
    void add( Vector3 n, double d, double w )
    {
        const double a = n.x, b = n.y, c = n.z;
        m[0] += w * a * a, m[1] += w * a * b, m[2] += w * a * c, m[3] += w * a * d;
        m[4] += w * b * b, m[5] += w * b * c, m[6] += w * b * d;
        m[7] += w * c * c, m[8] += w * c * d, m[9] += w * d * d;
    }

    /**
     * @param[in] p  a point
     * @return the error there
     */
    double at( Vector3 p ) const
    {
        const double x = p.x, y = p.y, z = p.z;
        return m[0] * x * x + 2 * m[1] * x * y + 2 * m[2] * x * z + 2 * m[3] * x + m[4] * y * y + 2 * m[5] * y * z +
               2 * m[6] * y + m[7] * z * z + 2 * m[8] * z + m[9];
    }

    /**
     * @brief Adds another.
     * @param[in] o  the other
     */
    void operator+=( const Quadric &o )
    {
        for ( int i = 0; i < 10; ++i ) m[i] += o.m[i];
    }
};

/** @brief A collapse waiting in the queue. */
struct Collapse
{
    double   m_cost;                   ///< its error
    int      m_from;                   ///< the vertex that goes
    int      m_to;                     ///< onto this one
    unsigned m_stampFrom, m_stampTo;   ///< their versions when it was weighed

    /** @return the cheaper first */
    bool operator>( const Collapse &o ) const { return m_cost > o.m_cost; }
};

/**
 * @param[in] a  a vertex
 * @param[in] b  another
 * @return the key of the edge between them (either way round)
 */
uint64_t edgeKey( int a, int b )
{
    if ( a > b ) std::swap( a, b );
    return ( static_cast<uint64_t>( a ) << 32 ) | static_cast<uint32_t>( b );
}

/**
 * @param[in] a  corner
 * @param[in] b  corner
 * @param[in] c  corner
 * @return the triangle's normal times twice its area
 */
Vector3 areaNormal( Vector3 a, Vector3 b, Vector3 c )
{
    return Vector3CrossProduct( Vector3Subtract( b, a ), Vector3Subtract( c, a ) );
}

}   // namespace

std::vector<unsigned> simplifyMesh( const std::vector<Vector3> &pos, const std::vector<unsigned> &tris, size_t target )
{
    // The vertices welded by position: the topology the collapses work on (a seam splits a vertex in the file).
    std::map<std::tuple<float, float, float>, int> weldOf;
    std::vector<int>                               weld( pos.size() );
    std::vector<Vector3>                           P;
    for ( size_t i = 0; i < pos.size(); ++i )
    {
        const auto key = std::make_tuple( pos[i].x, pos[i].y, pos[i].z );
        auto       it = weldOf.find( key );
        if ( it == weldOf.end() )
        {
            it = weldOf.emplace( key, static_cast<int>( P.size() ) ).first;
            P.push_back( pos[i] );
        }
        weld[i] = it->second;
    }
    const int nv = static_cast<int>( P.size() );

    // Triangles by their corners: the file's vertex (texture coordinates, weights) and the welded one.
    std::vector<unsigned>         corner;   // three a triangle, the file's vertices
    std::vector<int>              wc;       // ... welded
    std::vector<bool>             alive;
    std::vector<std::vector<int>> around( nv );
    for ( size_t t = 0; t + 2 < tris.size(); t += 3 )
    {
        const int a = weld[tris[t]], b = weld[tris[t + 1]], c = weld[tris[t + 2]];
        if ( a == b || b == c || a == c ) continue;
        const int id = static_cast<int>( alive.size() );
        for ( int k = 0; k < 3; ++k )
        {
            corner.push_back( tris[t + k] );
            wc.push_back( weld[tris[t + k]] );
            around[weld[tris[t + k]]].push_back( id );
        }
        alive.push_back( true );
    }
    size_t live = alive.size();

    // The quadrics of the faces round each vertex, weighted by their area.
    std::vector<Quadric> Q( nv );
    for ( size_t t = 0; t < alive.size(); ++t )
    {
        const Vector3 a = P[wc[t * 3]], b = P[wc[t * 3 + 1]], c = P[wc[t * 3 + 2]];
        const Vector3 n2 = areaNormal( a, b, c );
        const float   len = Vector3Length( n2 );
        if ( len < 1e-12f ) continue;
        const Vector3 n = Vector3Scale( n2, 1.0f / len );
        for ( int k = 0; k < 3; ++k ) Q[wc[t * 3 + k]].add( n, -Vector3DotProduct( n, a ), 0.5 * len );
    }

    // The edges on a border (one triangle) or a seam (the triangles on either side use different vertices of the
    // file): they keep their line, held by planes standing on them, and a vertex on one only moves along it.
    std::unordered_map<uint64_t, std::vector<int>> edgeTris;
    for ( size_t t = 0; t < alive.size(); ++t )
        for ( int k = 0; k < 3; ++k )
            edgeTris[edgeKey( wc[t * 3 + k], wc[t * 3 + ( k + 1 ) % 3] )].push_back( static_cast<int>( t ) );
    std::unordered_set<uint64_t> special;
    std::vector<bool>            onLine( nv, false );
    for ( const auto &e : edgeTris )
    {
        const int a = static_cast<int>( e.first >> 32 ), b = static_cast<int>( e.first & 0xffffffffu );
        bool      line = e.second.size() != 2;
        if ( !line )
        {
            // The same file vertices on both sides?
            auto fileOf = [&]( int t, int w )
            {
                for ( int k = 0; k < 3; ++k )
                    if ( wc[t * 3 + k] == w ) return corner[t * 3 + k];
                return 0u;
            };
            line = fileOf( e.second[0], a ) != fileOf( e.second[1], a ) ||
                   fileOf( e.second[0], b ) != fileOf( e.second[1], b );
        }
        if ( !line ) continue;
        special.insert( e.first );
        onLine[a] = onLine[b] = true;
        const int     t = e.second[0];
        const Vector3 fn = Vector3Normalize( areaNormal( P[wc[t * 3]], P[wc[t * 3 + 1]], P[wc[t * 3 + 2]] ) );
        const Vector3 along = Vector3Subtract( P[b], P[a] );
        const Vector3 side = Vector3Normalize( Vector3CrossProduct( along, fn ) );
        const double  w = 4.0 * Vector3LengthSqr( along );
        Q[a].add( side, -Vector3DotProduct( side, P[a] ), w );
        Q[b].add( side, -Vector3DotProduct( side, P[a] ), w );
    }

    std::vector<unsigned>                                                           stamp( nv, 0 );
    std::vector<bool>                                                               gone( nv, false );
    std::priority_queue<Collapse, std::vector<Collapse>, std::greater<Collapse>> heap;
    auto                                                                            weigh = [&]( int u, int v )
    {
        Quadric q = Q[u];
        q += Q[v];
        heap.push( { q.at( P[v] ), u, v, stamp[u], stamp[v] } );
    };
    auto neighbours = [&]( int u, std::vector<int> &out )
    {
        out.clear();
        for ( int t : around[u] )
            for ( int k = 0; k < 3; ++k )
                if ( wc[t * 3 + k] != u ) out.push_back( wc[t * 3 + k] );
        std::sort( out.begin(), out.end() );
        out.erase( std::unique( out.begin(), out.end() ), out.end() );
    };
    std::vector<int> nu, nvv;
    for ( int u = 0; u < nv; ++u )
    {
        neighbours( u, nu );
        for ( int v : nu ) weigh( u, v );
    }

    std::unordered_map<unsigned, unsigned> remap;
    while ( live > target && !heap.empty() )
    {
        const Collapse c = heap.top();
        heap.pop();
        const int u = c.m_from, v = c.m_to;
        if ( gone[u] || gone[v] || c.m_stampFrom != stamp[u] || c.m_stampTo != stamp[v] ) continue;
        // A vertex on a seam or a border only along it.
        if ( onLine[u] && !special.count( edgeKey( u, v ) ) ) continue;
        // The triangles on the edge, and which of v's file vertices each of u's becomes.
        int shared = 0;
        remap.clear();
        bool ok = true;
        for ( int t : around[u] )
        {
            int ku = -1, kv = -1;
            for ( int k = 0; k < 3; ++k )
            {
                if ( wc[t * 3 + k] == u ) ku = k;
                if ( wc[t * 3 + k] == v ) kv = k;
            }
            if ( kv < 0 ) continue;
            ++shared;
            auto it = remap.find( corner[t * 3 + ku] );
            if ( it == remap.end() )
                remap.emplace( corner[t * 3 + ku], corner[t * 3 + kv] );
            else if ( it->second != corner[t * 3 + kv] )
                ok = false;
        }
        if ( !ok || shared == 0 ) continue;
        for ( int t : around[u] )
            for ( int k = 0; k < 3; ++k )
                if ( wc[t * 3 + k] == u && !remap.count( corner[t * 3 + k] ) ) ok = false;
        if ( !ok ) continue;
        // No new non-manifold edge: u and v share only the neighbours of the triangles on the edge.
        neighbours( u, nu );
        neighbours( v, nvv );
        int common = 0;
        for ( size_t i = 0, j = 0; i < nu.size() && j < nvv.size(); )
        {
            if ( nu[i] == nvv[j] )
                ++common, ++i, ++j;
            else if ( nu[i] < nvv[j] )
                ++i;
            else
                ++j;
        }
        if ( common > shared ) continue;
        // No triangle may turn over or shrink to a sliver.
        for ( int t : around[u] )
        {
            Vector3 q[3];
            bool    hasV = false;
            for ( int k = 0; k < 3; ++k )
            {
                q[k] = P[wc[t * 3 + k]];
                hasV = hasV || wc[t * 3 + k] == v;
            }
            if ( hasV ) continue;
            const Vector3 before = areaNormal( q[0], q[1], q[2] );
            for ( int k = 0; k < 3; ++k )
                if ( wc[t * 3 + k] == u ) q[k] = P[v];
            const Vector3 after = areaNormal( q[0], q[1], q[2] );
            const float   la = Vector3Length( after ), lb = Vector3Length( before );
            if ( la < 1e-9f || Vector3DotProduct( before, after ) < 0.3f * la * lb ) ok = false;
        }
        if ( !ok ) continue;

        // The collapse: the triangles on the edge go, the others take v instead of u.
        for ( int t : around[u] )
        {
            bool hasV = false;
            for ( int k = 0; k < 3; ++k ) hasV = hasV || wc[t * 3 + k] == v;
            if ( hasV )
            {
                alive[t] = false;
                --live;
                for ( int k = 0; k < 3; ++k )
                {
                    std::vector<int> &l = around[wc[t * 3 + k]];
                    if ( wc[t * 3 + k] != u ) l.erase( std::remove( l.begin(), l.end(), t ), l.end() );
                }
                continue;
            }
            for ( int k = 0; k < 3; ++k )
                if ( wc[t * 3 + k] == u )
                {
                    wc[t * 3 + k] = v;
                    corner[t * 3 + k] = remap[corner[t * 3 + k]];
                }
            around[v].push_back( t );
        }
        for ( int n : nu )
            if ( special.count( edgeKey( u, n ) ) && n != v ) special.insert( edgeKey( v, n ) );
        onLine[v] = onLine[v] || onLine[u];
        around[u].clear();
        gone[u] = true;
        Q[v] += Q[u];
        ++stamp[v];
        neighbours( v, nvv );
        for ( int n : nvv )
        {
            ++stamp[n];
            weigh( n, v );
            weigh( v, n );
        }
        // The neighbours' other edges were weighed with their old stamps: weigh them again.
        for ( int n : nvv )
        {
            neighbours( n, nu );
            for ( int m : nu )
                if ( m != v ) weigh( n, m ), weigh( m, n );
        }
    }

    std::vector<unsigned> out;
    out.reserve( live * 3 );
    for ( size_t t = 0; t < alive.size(); ++t )
        if ( alive[t] )
            for ( int k = 0; k < 3; ++k ) out.push_back( corner[t * 3 + k] );
    return out;
}

}   // namespace grave
