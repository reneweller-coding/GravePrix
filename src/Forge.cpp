/**
 * @file Forge.cpp
 * @brief The model builder.
 * @author Rene Weller
 */
#include "Forge.h"

#include "ForgeShapes.h"
#include "Gpu.h"
#include "Simplify.h"

#include <external/cgltf.h>   // raylib's copy (its implementation is in raylib's rmodels.c)
#include <raymath.h>

#include <algorithm>
#include <array>
#include <unordered_map>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <numeric>

namespace grave
{

void MeshBuilder::tri( Vector3 a, Vector3 b, Vector3 c, Color col, Vector3 inside )
{
    Vector3 n = Vector3CrossProduct( Vector3Subtract( b, a ), Vector3Subtract( c, a ) );
    float   l = Vector3Length( n );
    if ( l < 1e-9f ) return;
    n = Vector3Scale( n, 1.0f / l );
    Vector3 mid = Vector3Scale( Vector3Add( Vector3Add( a, b ), c ), 1.0f / 3.0f );
    if ( Vector3DotProduct( n, Vector3Subtract( mid, inside ) ) < 0 )
    {
        std::swap( b, c );
        n = Vector3Negate( n );
    }
    float k = m_noise > 0 ? 1.0f + m_rng.range( -m_noise, m_noise ) : 1.0f;
    Color fc = { (unsigned char)clampf( col.r * k, 0, 255 ), (unsigned char)clampf( col.g * k, 0, 255 ),
                 (unsigned char)clampf( col.b * k, 0, 255 ), col.a };
    for ( const Vector3 &v : { a, b, c } ) vert( v, n, fc, m_mark, m_mark2 );
}

bool windowLit( bool shop, int number, Vector3 &light )
{
    // (The lit shader does the same sums: Render.cpp's roomBehind.)
    static const Vector3 tint[8] = { { 1.0f, 0.74f, 0.42f }, { 1.0f, 0.84f, 0.60f }, { 1.0f, 0.66f, 0.34f }, { 0.70f, 0.84f, 1.0f },
                                     { 1.0f, 0.80f, 0.52f }, { 1.0f, 0.45f, 0.62f }, { 0.62f, 1.0f, 0.78f }, { 1.0f, 0.90f, 0.72f } };
    light = tint[( number * 29 + 7 ) % 8];
    return ( number * 73 + 41 ) % 100 < ( shop ? 88 : 46 );
}

bool MeshBuilder::marked() const
{
    for ( size_t i = 0; i < m_uv.size(); i += 2 )
        if ( m_uv[i] >= 0.999f ) return true;
    return false;
}

void MeshBuilder::quad( Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, Vector3 inside )
{
    tri( a, b, c, col, inside );
    tri( a, c, d, col, inside );
}

void MeshBuilder::vert( Vector3 p, Vector3 n, Color c, Vector2 uv, Vector2 uv2 )
{
    m_pos.insert( m_pos.end(), { p.x, p.y, p.z } );
    m_nrm.insert( m_nrm.end(), { n.x, n.y, n.z } );
    m_col.insert( m_col.end(), { c.r, c.g, c.b, c.a } );
    if ( m_withUv )
    {
        m_uv.insert( m_uv.end(), { uv.x, uv.y } );
        m_uv2.insert( m_uv2.end(), { uv2.x, uv2.y } );
    }
}

void MeshBuilder::box( Vector3 center, Vector3 half, float yaw, Color col, float taper )
{
    Vector3 v[8];
    int     k = 0;
    for ( float y : { -1.0f, 1.0f } )
        for ( float z : { -1.0f, 1.0f } )
            for ( float x : { -1.0f, 1.0f } )
            {
                float   t = y > 0 ? 1.0f - taper : 1.0f;
                Vector3 p = { x * half.x * t, y * half.y, z * half.z * t };
                p = Vector3RotateByAxisAngle( p, { 0, 1, 0 }, -yaw );
                v[k++] = Vector3Add( p, center );
            }
    // 0..3 bottom (x-,z-)(x+,z-)(x-,z+)(x+,z+), 4..7 top
    quad( v[4], v[5], v[7], v[6], col, center );
    quad( v[0], v[1], v[5], v[4], col, center );
    quad( v[2], v[3], v[7], v[6], col, center );
    quad( v[0], v[2], v[6], v[4], col, center );
    quad( v[1], v[3], v[7], v[5], col, center );
}

void MeshBuilder::append( const Mesh &m, Matrix xf, Color tint )
{
    Matrix nm = MatrixTranspose( MatrixInvert( xf ) );
    // The marks (MarkE) move with the model: the anchors to where it stands, the lengths by its scale; the crowd's
    // place along its stand gets m_markShift, which tells the stands of a chunk apart (each its own wave).
    bool  marks = m_withUv && m.texcoords && m.texcoords2;
    float scale = Vector3Length( { xf.m0, xf.m1, xf.m2 } );
    // Another copy of the house has other windows lit.
    int other = (int)std::fabs( std::floor( xf.m12 * 7.0f ) * 31.0f + std::floor( xf.m14 * 7.0f ) * 17.0f ) & 255;
    for ( int v = 0, n0 = m.indices ? m.triangleCount * 3 : m.vertexCount; v < n0; ++v )
    {
        int     i = m.indices ? m.indices[v] : v;
        Vector3 p = Vector3Transform( { m.vertices[i * 3], m.vertices[i * 3 + 1], m.vertices[i * 3 + 2] }, xf );
        Vector3 n = { m.normals[i * 3], m.normals[i * 3 + 1], m.normals[i * 3 + 2] };
        n = Vector3Normalize( { nm.m0 * n.x + nm.m4 * n.y + nm.m8 * n.z, nm.m1 * n.x + nm.m5 * n.y + nm.m9 * n.z,
                                nm.m2 * n.x + nm.m6 * n.y + nm.m10 * n.z } );
        Color c = { (unsigned char)( m.colors[i * 4] * tint.r / 255 ), (unsigned char)( m.colors[i * 4 + 1] * tint.g / 255 ),
                    (unsigned char)( m.colors[i * 4 + 2] * tint.b / 255 ), m.colors[i * 4 + 3] };
        if ( int code = m.colors[i * 4 + 3]; code >= GLOW_ROOM && code < GLOW_CHASE )
            c = { m.colors[i * 4], m.colors[i * 4 + 1], (unsigned char)( ( m.colors[i * 4 + 2] + other ) & 255 ), (unsigned char)code };
        Vector2 uv = { 0, 0 }, uv2 = { 0, 0 };
        int     kind = marks ? (int)std::floor( m.texcoords[i * 2] + 1e-4f ) : 0;
        if ( kind > MARK_NONE )
        {
            float   share = m.texcoords[i * 2] - kind, len = m.texcoords[i * 2 + 1] * scale;
            Vector3 at = Vector3Transform( { m.texcoords2[i * 2], 0, m.texcoords2[i * 2 + 1] }, xf );
            uv = { kind + share, len };
            uv2 = { at.x, at.z };
        }
        vert( p, n, c, uv, uv2 );
    }
}

Mesh MeshBuilder::mesh( bool upload )
{
    Mesh m = {};
    m.vertexCount = (int)( m_pos.size() / 3 );
    m.triangleCount = m.vertexCount / 3;
    if ( m.vertexCount == 0 ) return m;
    m.vertices = (float *)MemAlloc( (unsigned)( m_pos.size() * sizeof( float ) ) );
    m.normals = (float *)MemAlloc( (unsigned)( m_nrm.size() * sizeof( float ) ) );
    m.colors = (unsigned char *)MemAlloc( (unsigned)m_col.size() );
    memcpy( m.vertices, m_pos.data(), m_pos.size() * sizeof( float ) );
    memcpy( m.normals, m_nrm.data(), m_nrm.size() * sizeof( float ) );
    memcpy( m.colors, m_col.data(), m_col.size() );
    if ( m_withUv && m_uv.size() == (size_t)m.vertexCount * 2 )
    {
        m.texcoords = (float *)MemAlloc( (unsigned)( m_uv.size() * sizeof( float ) ) );
        m.texcoords2 = (float *)MemAlloc( (unsigned)( m_uv2.size() * sizeof( float ) ) );
        memcpy( m.texcoords, m_uv.data(), m_uv.size() * sizeof( float ) );
        memcpy( m.texcoords2, m_uv2.data(), m_uv2.size() * sizeof( float ) );
    }
    if ( upload ) UploadMesh( &m, false );
    return m;
}

namespace
{
/** @brief What makes a vertex, word by word: place, normal, colour, marks. */
using Corner = std::array<uint32_t, 11>;
struct CornerHash
{
    size_t operator()( const Corner &c ) const
    {
        uint64_t h = 0x9E3779B97F4A7C15ull;
        for ( uint32_t w : c ) h = ( h ^ w ) * 0x100000001B3ull, h ^= h >> 29;
        return (size_t)h;
    }
};
using CornerTable = std::unordered_map<Corner, unsigned short, CornerHash>;
}   // namespace

std::vector<Mesh> MeshBuilder::welded()
{
    std::vector<Mesh> out;
    const bool        uv = m_withUv && m_uv.size() == (size_t)count() * 2;
    size_t            at = 0, total = (size_t)count();
    while ( at < total )
    {
        // What makes a vertex: place, normal, colour, marks. The table is cleared for each piece of 65535.
        CornerTable                 seen;
        std::vector<unsigned short> idx;
        std::vector<size_t>         from;
        Corner                      key = {};
        for ( ; at + 2 < total && from.size() + 3 <= 65535; at += 3 )
            for ( size_t i = at; i < at + 3; ++i )
            {
                char *k = (char *)key.data();
                memcpy( k, &m_pos[i * 3], 12 );
                memcpy( k + 12, &m_nrm[i * 3], 12 );
                memcpy( k + 24, &m_col[i * 4], 4 );
                if ( uv )
                {
                    memcpy( k + 28, &m_uv[i * 2], 8 );
                    memcpy( k + 36, &m_uv2[i * 2], 8 );
                }
                auto [it, fresh] = seen.emplace( key, (unsigned short)from.size() );
                if ( fresh ) from.push_back( i );
                idx.push_back( it->second );
            }
        if ( from.empty() ) break;
        Mesh m = {};
        m.vertexCount = (int)from.size();
        m.triangleCount = (int)idx.size() / 3;
        m.vertices = (float *)MemAlloc( (unsigned)( from.size() * 12 ) );
        m.normals = (float *)MemAlloc( (unsigned)( from.size() * 12 ) );
        m.colors = (unsigned char *)MemAlloc( (unsigned)( from.size() * 4 ) );
        m.indices = (unsigned short *)MemAlloc( (unsigned)( idx.size() * sizeof( unsigned short ) ) );
        memcpy( m.indices, idx.data(), idx.size() * sizeof( unsigned short ) );
        if ( uv )
        {
            m.texcoords = (float *)MemAlloc( (unsigned)( from.size() * 8 ) );
            m.texcoords2 = (float *)MemAlloc( (unsigned)( from.size() * 8 ) );
        }
        for ( size_t k = 0; k < from.size(); ++k )
        {
            memcpy( m.vertices + k * 3, &m_pos[from[k] * 3], 12 );
            memcpy( m.normals + k * 3, &m_nrm[from[k] * 3], 12 );
            memcpy( m.colors + k * 4, &m_col[from[k] * 4], 4 );
            if ( !uv ) continue;
            memcpy( m.texcoords + k * 2, &m_uv[from[k] * 2], 8 );
            memcpy( m.texcoords2 + k * 2, &m_uv2[from[k] * 2], 8 );
        }
        UploadMesh( &m, false );
        out.push_back( m );
    }
    return out;
}

void MeshBuilder::split( float cell, std::map<std::pair<int, int>, MeshBuilder> &parts ) const
{
    const bool uv = m_withUv && m_uv.size() == (size_t)count() * 2;
    for ( size_t v = 0; v + 2 < m_pos.size() / 3; v += 3 )
    {
        float x = ( m_pos[v * 3] + m_pos[v * 3 + 3] + m_pos[v * 3 + 6] ) / 3.0f;
        float z = ( m_pos[v * 3 + 2] + m_pos[v * 3 + 5] + m_pos[v * 3 + 8] ) / 3.0f;
        MeshBuilder &p = parts[{ (int)std::floor( x / cell ), (int)std::floor( z / cell ) }];
        p.m_withUv = uv;
        p.m_pos.insert( p.m_pos.end(), m_pos.begin() + (long)( v * 3 ), m_pos.begin() + (long)( v * 3 + 9 ) );
        p.m_nrm.insert( p.m_nrm.end(), m_nrm.begin() + (long)( v * 3 ), m_nrm.begin() + (long)( v * 3 + 9 ) );
        p.m_col.insert( p.m_col.end(), m_col.begin() + (long)( v * 4 ), m_col.begin() + (long)( v * 4 + 12 ) );
        if ( !uv ) continue;
        p.m_uv.insert( p.m_uv.end(), m_uv.begin() + (long)( v * 2 ), m_uv.begin() + (long)( v * 2 + 6 ) );
        p.m_uv2.insert( p.m_uv2.end(), m_uv2.begin() + (long)( v * 2 ), m_uv2.begin() + (long)( v * 2 + 6 ) );
    }
}

std::vector<std::pair<std::pair<int, int>, Mesh>> MeshBuilder::pieces( float cell )
{
    std::map<std::pair<int, int>, MeshBuilder> parts;
    split( cell, parts );
    std::vector<std::pair<std::pair<int, int>, Mesh>> out;
    for ( auto &[key, p] : parts )
        for ( const Mesh &m : p.welded() ) out.push_back( { key, m } );
    return out;
}

void MeshBuilder::clear()
{
    m_pos.clear();
    m_nrm.clear();
    m_col.clear();
    m_uv.clear();
    m_uv2.clear();
}

namespace
{

using MeshB = MeshBuilder;

/** @brief The width of a hull along its length (u = 0 nose .. 1 tail). */
float hullWidth( const std::string &shape, float u )
{
    u = clampf( u, 0.0f, 1.0f );
    if ( shape == "cigar" ) return std::pow( std::sin( Pi * u ), 0.5f );
    if ( shape == "wedge" ) return 0.18f + 0.82f * std::pow( u, 0.8f );
    if ( shape == "blob" ) return std::pow( std::sin( Pi * u ), 0.7f ) * ( 0.85f + 0.15f * std::sin( Pi * u ) );
    if ( shape == "box" ) return u < 0.08f ? 0.75f + u * 3.1f : u > 0.92f ? 0.75f + ( 1 - u ) * 3.1f : 1.0f;
    if ( shape == "needle" ) return std::pow( std::sin( Pi * u ), 1.4f );
    if ( shape == "tear" ) return u < 0.35f ? std::sin( u / 0.35f * Pi * 0.5f ) : std::pow( std::cos( ( u - 0.35f ) / 0.65f * Pi * 0.5f ), 0.7f );
    if ( shape == "hammer" ) return u < 0.28f ? 1.0f : 0.42f + 0.1f * ( 1 - u );
    if ( shape == "arrow" ) return u < 0.55f ? u / 0.55f : ( u < 0.72f ? 0.45f : 0.45f + ( u - 0.72f ) * 1.4f );
    if ( shape == "hex" ) return u < 0.25f ? 0.5f + u * 2.0f : u > 0.75f ? 0.5f + ( 1 - u ) * 2.0f : 1.0f;
    // dart: a sharp nose, widest at two thirds, a little narrower at the tail
    return u < 0.68f ? std::pow( u / 0.68f, 0.85f ) : 1.0f - ( u - 0.68f ) / 0.32f * 0.3f;
}

/** @brief The height of a hull along its length. */
float hullHeight( const std::string &shape, float u )
{
    if ( shape == "box" || shape == "hex" ) return hullWidth( shape, u );
    if ( shape == "wedge" ) return 0.35f + 0.65f * std::sin( Pi * clampf( u * 0.85f + 0.1f, 0, 1 ) );
    return std::pow( std::max( 0.05f, std::sin( Pi * clampf( u * 0.92f + 0.05f, 0, 1 ) ) ), 0.6f );
}

/** @brief A superellipse point: round 2 is an ellipse, larger is boxier. */
Vector2 superellipse( float a, float round )
{
    float c = std::cos( a ), s = std::sin( a );
    float e = 2.0f / std::max( 0.5f, round );
    return { ( c < 0 ? -1.0f : 1.0f ) * std::pow( std::fabs( c ), e ), ( s < 0 ? -1.0f : 1.0f ) * std::pow( std::fabs( s ), e ) };
}

std::string g_peopleDir;   ///< where the crowd's bodies are (Forge::setPeopleDir)

/** @brief Gives the vertices from 'from' on a mark (MarkE): uv.x = kind + share, uv.y, the anchor at. */
void markFrom( MeshB &mb, int from, int kind, float share, float len, Vector2 at )
{
    for ( int i = from; i < mb.count(); ++i )
    {
        mb.m_uv[i * 2] = kind + clampf( share, 0.0f, 0.99f );
        mb.m_uv[i * 2 + 1] = len;
        mb.m_uv2[i * 2] = at.x;
        mb.m_uv2[i * 2 + 1] = at.y;
    }
}

/**
 * @brief A row of spectators (part crowd, docs/DESIGN.md "The crowd"): only where each of them sits or stands and
 *        what they are like; the crowd (Crowd.h) dresses and draws them.
 *
 *        The row runs along x over w metres at the part's place, its people face -z; y = 0 is the floor they stand
 *        on (seated ones sit on a bench 0.42 m high behind it, as on a grandstand's step). n seats, fill of them
 *        taken, seated of the people sitting, mourners of them in black, umbrella and flags shares, team= colours.
 *        The part must not be pitched or rolled.
 */
void buildCrowd( const Line &p, const Xf &xf, ModelMesh &out )
{
    int   n = std::clamp( p.integer( "n", 40 ), 1, 400 );
    float w = p.num( "w", 20.0f ), depth = p.num( "d", 0.3f );
    float fill = clampf( p.num( "fill", 0.85f ), 0.0f, 1.0f ), seatedShare = clampf( p.num( "seated", 0.7f ), 0.0f, 1.0f );
    float mourners = clampf( p.num( "mourners", 0.25f ), 0.0f, 1.0f ), umbrellas = clampf( p.num( "umbrella", 0.06f ), 0.0f, 1.0f );
    float flags = clampf( p.num( "flags", 0.06f ), 0.0f, 1.0f ), turn = p.num( "turn", 0.3f );
    uint32_t seed = (uint32_t)p.integer( "seed", 7 );
    Rng      r;
    r.seed( seed * 7919u + 11u );
    CrowdSeatSpot one;
    std::string   s = p.str( "team", "#8a1818,#e6dcc2,#d8a830,#24345a" );
    for ( size_t a = 0; a < s.size() && one.m_teams < 4; )
    {
        size_t b = s.find( ',', a );
        Line   q = parseLine( "c color=" + s.substr( a, b == std::string::npos ? std::string::npos : b - a ) );
        one.m_team[one.m_teams++] = q.color( "color", { 138, 24, 24, 255 } );
        if ( b == std::string::npos ) break;
        a = b + 1;
    }
    for ( int seat = 0; seat < n; ++seat )
    {
        if ( !r.chance( fill ) ) continue;
        CrowdSeatSpot q = one;
        q.m_seated = r.chance( seatedShare );
        q.m_mourner = r.chance( mourners );
        q.m_umbrella = r.chance( q.m_mourner ? umbrellas * 2.5f : umbrellas );
        q.m_flag = !q.m_mourner && !q.m_umbrella && r.chance( flags );
        q.m_seed = seed * 977u + (uint32_t)seat * 13u + 1u;
        float   yaw = r.range( -turn, turn );
        Vector3 at = { -w * 0.5f + ( seat + 0.5f ) * w / n + r.range( -0.08f, 0.08f ), 0, r.range( -depth, depth ) * 0.5f };
        q.m_at = xf( at );
        Vector3 nose = Vector3Subtract( xf( Vector3Add( at, { std::sin( yaw ), 0, -std::cos( yaw ) } ) ), q.m_at );
        q.m_yaw = std::atan2( nose.x, -nose.z );
        out.m_crowd.push_back( q );
    }
}

/** @brief Builds one part into a builder. */
void buildPart( MeshB &mb, const Line &p, const Xf &xf, ModelMesh &out, float scale, bool bevel )
{
    const std::string &k = p.m_key;
    Color   col = p.color( "color", { 150, 160, 172, 255 } );
    float   emit = clampf( p.num( "emit", 0.0f ), 0.0f, 1.0f );
    col.a = emit > 0.0f ? (unsigned char)std::max( (float)GLOW_FIRST, emit * 255 ) : 0;
    if ( emit <= 0.0f && p.has( "mat" ) )
    {
        // What it is made of: it mirrors the sky as a car does (the lit shader's codes in the colour's alpha).
        std::string mat = p.str( "mat" );
        col.a = mat == "paint" ? 1 : mat == "glass" ? 2 : mat == "metal" ? 4 : mat == "chase" ? GLOW_CHASE : mat == "neon" ? GLOW_NEON : mat == "water" ? GLOW_WATER : 0;
    }
    if ( k == "window" )
    {
        // One pane that faces -z; the lit shader builds the room behind it from where on the pane one looks.
        static const float room[8] = { 0.5f, 0.8f, 1.2f, 1.8f, 2.6f, 4.0f, 6.0f, 9.0f }, shop[6] = { 2.0f, 3.0f, 4.5f, 6.5f, 9.0f, 13.0f };
        float   w = p.num( "w", 1.2f ), h = p.num( "h", 1.5f ), best = 1e9f;
        bool    goods = p.integer( "shop", 0 ) != 0;
        Vector3 mid = xf( { 0, 0, 0 } );
        int     code = 0;
        for ( int i = 0; i < ( goods ? 6 : 8 ); ++i )
            if ( float off = std::fabs( std::log( w / h / ( goods ? shop[i] : room[i] ) ) ); off < best ) best = off, code = ( goods ? GLOW_SHOP : GLOW_ROOM ) + i;
        Vector3       n = Vector3Normalize( Vector3Subtract( xf( { 0, 0, -1 } ), mid ) );
        unsigned char number = (unsigned char)( p.has( "number" ) ? p.integer( "number", 0 ) : (int)std::fabs( mid.x * 131.0f + mid.y * 57.0f + mid.z * 89.0f + n.x * 40.0f + n.z * 23.0f ) );
        for ( auto [u, v] : { std::pair( 0, 0 ), { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } } )
            mb.vert( xf( { w * ( 0.5f - u ), h * ( v - 0.5f ), 0 } ), n, { (unsigned char)( u * 255 ), (unsigned char)( v * 255 ), number, (unsigned char)code } );
        return;
    }
    mb.m_noise = p.num( "noise", 0.06f );
    Vector3 center = xf( { 0, 0, 0 } );
    if ( k == "wheel" )
    {
        // Wheels are drawn on their own (they spin and steer); the model keeps where they are.
        float   r = p.num( "r", 0.32f ), w = p.num( "w", 0.22f );
        Vector3 at = xf( { 0, p.has( "y" ) ? 0.0f : r, 0 } );
        out.m_wheels.push_back( { at, r, w, p.integer( "front", 0 ) != 0, p.color( "hub", { 170, 172, 178, 255 } ),
                                   p.str( "style" ) } );
        return;
    }
    if ( k == "crowd" )
    {
        buildCrowd( p, xf, out );
        return;
    }
    if ( buildShape( mb, p, xf, col, scale, bevel ) ) return;
    if ( k == "banner" )
    {
        // A board the renderer prints on, lying in the x-z plane (pitch it up): the text's top towards -z, its left
        // at -x as seen from above. No facets of its own: it lies on something.
        float      w = p.num( "w", 8.0f ) * 0.5f, h = p.num( "h", 1.0f ) * 0.5f;
        BannerSpot b;
        b.m_c[0] = xf( { -w, 0, h } );
        b.m_c[1] = xf( { w, 0, h } );
        b.m_c[2] = xf( { w, 0, -h } );
        b.m_c[3] = xf( { -w, 0, -h } );
        const std::string ad = p.str( "ad", "sponsor" );
        b.m_ad = ad == "slogan" ? 1 : ad == "title" ? 2 : ad == "say" ? 3 : 0;
        out.m_banners.push_back( b );
        return;
    }
    if ( k == "bar" )
    {
        // A tube between two points (roll bars, push bars, aerials, landau irons).
        Vector3 a = { 0, 0, 0 }, b = { 0, 1, 0 };
        sscanf( p.str( "from", "0,0,0" ).c_str(), "%f,%f,%f", &a.x, &a.y, &a.z );
        sscanf( p.str( "to", "0,1,0" ).c_str(), "%f,%f,%f", &b.x, &b.y, &b.z );
        Line tube = p;
        tube.m_key = "tube";
        char pts[96];
        snprintf( pts, sizeof pts, "%.4f,%.4f,%.4f;%.4f,%.4f,%.4f", a.x, a.y, a.z, b.x, b.y, b.z );
        tube.m_kv["pts"] = pts;
        if ( !p.has( "r" ) ) tube.m_kv["r"] = "0.04";
        tube.m_kv["round"] = "0";
        buildShape( mb, tube, xf, col, scale, bevel );
        return;
    }
    if ( k == "body" )
    {
        // A car body lofted along z: a rounded box whose top drops towards the nose and the tail.
        float len = p.num( "len", 4.4f ), wid = p.num( "wid", 1.8f ), hgt = p.num( "hgt", 0.7f );
        float round = p.num( "round", 4.0f ), nose = clampf( p.num( "nose", 0.2f ), 0.01f, 0.9f );
        float tail = clampf( p.num( "tail", 0.15f ), 0.01f, 0.9f ), drop = clampf( p.num( "drop", 0.35f ), 0.0f, 0.95f );
        float pinch = clampf( p.num( "pinch", 0.12f ), 0.0f, 0.9f );
        int   seg = std::clamp( p.integer( "seg", 12 ), 4, 32 );
        const int N = 18;
        std::vector<std::vector<Vector3>> rings;
        for ( int i = 0; i <= N; ++i )
        {
            float u = i / (float)N;
            float hf = 1.0f;
            if ( u < nose ) hf -= drop * ( 1.0f - std::sin( u / nose * Pi * 0.5f ) );
            if ( u > 1.0f - tail ) hf -= drop * ( 1.0f - std::sin( ( 1.0f - u ) / tail * Pi * 0.5f ) );
            float e = std::min( u, 1.0f - u ) / 0.12f;
            float wf = 1.0f - pinch * ( 1.0f - std::sin( std::min( e, 1.0f ) * Pi * 0.5f ) );
            float z = -len * 0.5f + len * u;
            float bottom = -hgt * 0.5f, top = bottom + hgt * std::max( hf, 0.05f );
            std::vector<Vector3> ring;
            for ( int sg = 0; sg < seg; ++sg )
            {
                float   a = 2 * Pi * sg / seg + Pi / seg;
                Vector2 q = superellipse( a, round );
                ring.push_back( xf( { q.x * wid * 0.5f * wf, bottom + ( q.y + 1.0f ) * 0.5f * ( top - bottom ), z } ) );
            }
            rings.push_back( ring );
        }
        for ( int i = 0; i < N; ++i )
            for ( int sg = 0; sg < seg; ++sg )
            {
                int     t = ( sg + 1 ) % seg;
                Vector3 in = xf( { 0, 0, -len * 0.5f + len * ( i + 0.5f ) / N } );
                mb.quad( rings[i][sg], rings[i][t], rings[i + 1][t], rings[i + 1][sg], col, in );
            }
        for ( int end = 0; end < 2; ++end )
        {
            const std::vector<Vector3> &r = rings[end == 0 ? 0 : N];
            Vector3 mid = { 0, 0, 0 };
            for ( const Vector3 &v : r ) mid = Vector3Add( mid, v );
            mid = Vector3Scale( mid, 1.0f / r.size() );
            Vector3 in = xf( { 0, 0, end == 0 ? len * 0.3f : -len * 0.3f } );
            for ( int sg = 0; sg < seg; ++sg ) mb.tri( mid, r[sg], r[( sg + 1 ) % seg], col, in );
        }
        return;
    }
    if ( k == "cabin" )
    {
        // The greenhouse: a prism with a shorter, narrower roof; the windows are glass, the roof the colour.
        float len = p.num( "len", 2.0f ), wid = p.num( "wid", 1.5f ), hgt = p.num( "hgt", 0.5f );
        float fr = clampf( p.num( "front", 0.35f ), 0.0f, 0.9f ), bk = clampf( p.num( "back", 0.3f ), 0.0f, 0.9f );
        float top = clampf( p.num( "top", 0.85f ), 0.2f, 1.0f );
        if ( fr + bk > 0.95f ) bk = 0.95f - fr;
        Color glass = p.color( "glass", { 26, 34, 40, 255 } );
        glass.a = col.a;
        float   y0 = -hgt * 0.5f, y1 = hgt * 0.5f, w0 = wid * 0.5f, w1 = wid * 0.5f * top;
        float   z0 = -len * 0.5f, z1 = len * 0.5f, t0 = z0 + fr * len, t1 = z1 - bk * len;
        Vector3 b[4] = { xf( { -w0, y0, z0 } ), xf( { w0, y0, z0 } ), xf( { w0, y0, z1 } ), xf( { -w0, y0, z1 } ) };
        Vector3 t[4] = { xf( { -w1, y1, t0 } ), xf( { w1, y1, t0 } ), xf( { w1, y1, t1 } ), xf( { -w1, y1, t1 } ) };
        mb.quad( t[0], t[1], t[2], t[3], col, center );     // roof
        mb.quad( b[0], b[1], t[1], t[0], glass, center );   // windscreen
        mb.quad( b[2], b[3], t[3], t[2], glass, center );   // rear window
        mb.quad( b[1], b[2], t[2], t[1], glass, center );   // right
        mb.quad( b[3], b[0], t[0], t[3], glass, center );   // left
        // The pillars in the body colour, a little proud of the glass.
        auto bar = [&]( Vector3 a, Vector3 c2 ) {
            Vector3 d = Vector3Subtract( c2, a );
            Vector3 side = Vector3CrossProduct( d, { 0, 1, 0 } );
            side = Vector3Length( side ) < 1e-4f ? Vector3{ 1, 0, 0 } : Vector3Normalize( side );
            Vector3 o = Vector3Scale( side, 0.05f ), up = { 0, 0.03f, 0 };
            mb.quad( Vector3Add( a, o ), Vector3Add( c2, o ), Vector3Add( Vector3Add( c2, o ), up ),
                     Vector3Add( Vector3Add( a, o ), up ), col, center );
            mb.quad( Vector3Subtract( a, o ), Vector3Subtract( c2, o ), Vector3Add( Vector3Subtract( c2, o ), up ),
                     Vector3Add( Vector3Subtract( a, o ), up ), col, center );
        };
        for ( int i = 0; i < 4; ++i ) bar( b[i], t[i] );
        return;
    }
    if ( k == "hull" )
    {
        float       len = p.num( "len", 40 ), wid = p.num( "wid", 14 ), hgt = p.num( "hgt", 8 );
        std::string shape = p.str( "shape", "dart" );
        int         seg = std::clamp( p.integer( "seg", 8 ), 3, 24 );
        float       round = p.num( "round", 2.0f );
        float       belly = p.num( "belly", 0.55f );
        float       nose = p.num( "nose", 0.0f ), tail = p.num( "tail", 0.0f );
        const int   N = 14;
        std::vector<std::vector<Vector3>> rings;
        for ( int i = 0; i <= N; ++i )
        {
            float u = i / (float)N;
            float w = hullWidth( shape, u ), h = hullHeight( shape, u );
            if ( nose > 0 && u < 0.3f ) w = std::max( w, nose * ( 1 - u / 0.3f ) + w * u / 0.3f );
            if ( tail > 0 && u > 0.7f ) w = std::max( w, tail );
            w = std::max( w, 0.02f );
            h = std::max( h * ( 0.4f + 0.6f * w ), 0.03f );
            float z = -len * 0.5f + len * u;
            std::vector<Vector3> ring;
            for ( int s = 0; s < seg; ++s )
            {
                float   a = 2 * Pi * s / seg + Pi / seg;
                Vector2 q = superellipse( a, round );
                float   y = q.y > 0 ? q.y * hgt * 0.5f * h : q.y * hgt * 0.5f * h * belly;
                ring.push_back( xf( { q.x * wid * 0.5f * w, y, z } ) );
            }
            rings.push_back( ring );
        }
        for ( int i = 0; i < N; ++i )
            for ( int s = 0; s < seg; ++s )
            {
                int     t = ( s + 1 ) % seg;
                Vector3 in = xf( { 0, 0, -len * 0.5f + len * ( i + 0.5f ) / N } );
                mb.quad( rings[i][s], rings[i][t], rings[i + 1][t], rings[i + 1][s], col, in );
            }
        // Caps.
        for ( int end = 0; end < 2; ++end )
        {
            const std::vector<Vector3> &r = rings[end == 0 ? 0 : N];
            Vector3 mid = { 0, 0, 0 };
            for ( const Vector3 &v : r ) mid = Vector3Add( mid, v );
            mid = Vector3Scale( mid, 1.0f / r.size() );
            Vector3 in = xf( { 0, 0, end == 0 ? -len * 0.3f : len * 0.3f } );
            for ( int s = 0; s < seg; ++s ) mb.tri( mid, r[s], r[( s + 1 ) % seg], col, in );
        }
    }
    else if ( k == "wing" || k == "fin" )
    {
        bool  fin = k == "fin";
        float span = p.num( fin ? "h" : "span", fin ? 10 : 24 ), root = p.num( "root", 16 ), tip = p.num( "tip", 6 );
        float sweep = p.num( "sweep", root * 0.5f ), thick = p.num( "thick", fin ? 1.2f : 1.6f );
        float dihedral = p.num( "dihedral", 0.0f );
        Color stripe = p.color( "stripe", col );
        stripe.a = col.a;
        // The root chord's leading edge is at z - root/2.
        float   rz = -root * 0.5f;
        Vector3 a, b, c, d;   // root lead, tip lead, tip trail, root trail (top face)
        if ( fin )
        {
            a = { 0, 0, rz };
            b = { 0, span, rz + sweep };
            c = { 0, span, rz + sweep + tip };
            d = { 0, 0, rz + root };
        }
        else
        {
            a = { 0, 0, rz };
            b = { span, dihedral, rz + sweep };
            c = { span, dihedral, rz + sweep + tip };
            d = { 0, 0, rz + root };
        }
        Vector3 off = fin ? Vector3{ thick * 0.5f, 0, 0 } : Vector3{ 0, thick * 0.5f, 0 };
        Vector3 offTip = fin ? off : Vector3{ 0, thick * 0.25f, 0 };
        Vector3 A = Vector3Add( a, off ), B = Vector3Add( b, offTip ), C = Vector3Add( c, offTip ), D = Vector3Add( d, off );
        Vector3 A2 = Vector3Subtract( a, off ), B2 = Vector3Subtract( b, offTip ), C2 = Vector3Subtract( c, offTip ),
                D2 = Vector3Subtract( d, off );
        Vector3 in = xf( Vector3Scale( Vector3Add( Vector3Add( a, b ), Vector3Add( c, d ) ), 0.25f ) );
        if ( p.has( "stripe" ) && !fin )
        {
            // The outer quarter in the stripe's colour.
            Vector3 m1 = Vector3Lerp( A, B, 0.72f ), m2 = Vector3Lerp( D, C, 0.72f );
            Vector3 m1b = Vector3Lerp( A2, B2, 0.72f ), m2b = Vector3Lerp( D2, C2, 0.72f );
            mb.quad( xf( A ), xf( m1 ), xf( m2 ), xf( D ), col, in );
            mb.quad( xf( m1 ), xf( B ), xf( C ), xf( m2 ), stripe, in );
            mb.quad( xf( A2 ), xf( m1b ), xf( m2b ), xf( D2 ), col, in );
            mb.quad( xf( m1b ), xf( B2 ), xf( C2 ), xf( m2b ), stripe, in );
        }
        else
        {
            mb.quad( xf( A ), xf( B ), xf( C ), xf( D ), col, in );
            mb.quad( xf( A2 ), xf( B2 ), xf( C2 ), xf( D2 ), col, in );
        }
        mb.quad( xf( A ), xf( B ), xf( B2 ), xf( A2 ), col, in );
        mb.quad( xf( B ), xf( C ), xf( C2 ), xf( B2 ), col, in );
        mb.quad( xf( C ), xf( D ), xf( D2 ), xf( C2 ), col, in );
        mb.quad( xf( D ), xf( A ), xf( A2 ), xf( D2 ), col, in );
    }
    else if ( k == "engine" || k == "gun" || k == "disc" || k == "cone" || k == "spike" )
    {
        // Cylinders and cones along z (disc: about y).
        bool  disc = k == "disc", cone = k == "cone" || k == "spike";
        float r = p.num( "r", k == "gun" ? 1.4f : k == "spike" ? 2.0f : 4.0f );
        float r2 = cone ? p.num( "r2", 0.0f ) : p.num( "r2", r );
        float l = p.num( disc ? "h" : "len", k == "gun" ? 12.0f : disc ? 3.0f : 14.0f );
        int   seg = std::clamp( p.integer( "seg", disc ? 16 : 10 ), 3, 32 );
        auto  P = [&]( float a, float rr, float z ) {
            Vector3 v = disc ? Vector3{ std::cos( a ) * rr, z, std::sin( a ) * rr } : Vector3{ std::cos( a ) * rr, std::sin( a ) * rr, z };
            return xf( v );
        };
        // Engines and guns: the front (z0) is -l/2; a cone points forwards (its tip at -l/2).
        float z0 = disc ? -l * 0.5f : -l * 0.5f, z1 = l * 0.5f;
        float rf = cone ? r2 : r, rb = cone ? r : r2;
        for ( int s = 0; s < seg; ++s )
        {
            float a0 = 2 * Pi * s / seg, a1 = 2 * Pi * ( s + 1 ) / seg;
            mb.quad( P( a0, rf, z0 ), P( a1, rf, z0 ), P( a1, rb, z1 ), P( a0, rb, z1 ), col, center );
            if ( rf > 0.01f ) mb.tri( xf( disc ? Vector3{ 0, z0, 0 } : Vector3{ 0, 0, z0 } ), P( a0, rf, z0 ), P( a1, rf, z0 ), col, center );
        }
        Color back = col;
        if ( k == "engine" )
        {
            back = p.color( "glow", { 255, 150, 60, 255 } );
            back.a = 255;
            Vector3 nozzle = xf( { 0, 0, z1 + 0.3f } );
            out.m_engines.push_back( nozzle );
            out.m_engineColors.push_back( back );
        }
        for ( int s = 0; s < seg; ++s )
        {
            float   a0 = 2 * Pi * s / seg, a1 = 2 * Pi * ( s + 1 ) / seg;
            Vector3 mid = xf( disc ? Vector3{ 0, z1, 0 } : Vector3{ 0, 0, z1 } );
            Vector3 inner = xf( disc ? Vector3{ 0, z0, 0 } : Vector3{ 0, 0, z0 } );
            if ( rb > 0.01f ) mb.tri( mid, P( a0, rb * ( k == "engine" ? 0.8f : 1.0f ), z1 + ( k == "engine" ? 0.2f : 0 ) ), P( a1, rb * ( k == "engine" ? 0.8f : 1.0f ), z1 + ( k == "engine" ? 0.2f : 0 ) ), back, inner );
        }
    }
    else if ( k == "dome" || k == "sphere" || k == "ball" || k == "light" )
    {
        bool  half = k == "dome";
        float r = p.num( "r", k == "light" ? 1.6f : 6.0f );
        float rx = p.num( "rx", r ), ry = p.num( "ry", half ? r * 0.7f : r ), rz = p.num( "rz", r );
        int   seg = std::clamp( p.integer( "seg", k == "light" ? 6 : 12 ), 4, 32 );
        int   rings = half ? seg / 3 + 1 : seg / 2;
        if ( k == "light" )
        {
            Color g = p.color( "color", { 255, 220, 140, 255 } );
            g.a = 255;
            col = g;
        }
        if ( k == "dome" && p.num( "glass", 0 ) > 0 ) col.a = (unsigned char)std::max<int>( col.a, 70 );
        auto P = [&]( int i, int j ) {
            float th = half ? ( Pi * 0.5f ) * i / rings : Pi * i / rings;   // from the top
            float ph = 2 * Pi * j / seg;
            return xf( { std::sin( th ) * std::cos( ph ) * rx, std::cos( th ) * ry, std::sin( th ) * std::sin( ph ) * rz } );
        };
        for ( int i = 0; i < rings; ++i )
            for ( int j = 0; j < seg; ++j )
                mb.quad( P( i, j ), P( i, j + 1 ), P( i + 1, j + 1 ), P( i + 1, j ), col, center );
    }
    else if ( k == "box" )
    {
        float w = p.num( "w", 8 ) * 0.5f, h = p.num( "h", 4 ) * 0.5f, d = p.num( "d", 8 ) * 0.5f;
        float bev = clampf( p.num( "taper", 0.0f ), 0.0f, 0.95f );   // the top smaller than the bottom
        Vector3 v[8] = { { -w, -h, -d }, { w, -h, -d }, { w, -h, d }, { -w, -h, d },
                         { -w * ( 1 - bev ), h, -d * ( 1 - bev ) }, { w * ( 1 - bev ), h, -d * ( 1 - bev ) },
                         { w * ( 1 - bev ), h, d * ( 1 - bev ) }, { -w * ( 1 - bev ), h, d * ( 1 - bev ) } };
        for ( Vector3 &q : v ) q = xf( q );
        int f[6][4] = { { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 } };
        for ( auto &q : f ) mb.quad( v[q[0]], v[q[1]], v[q[2]], v[q[3]], col, center );
    }
    else if ( k == "ring" )
    {
        float R = p.num( "r", 14 ), t = p.num( "thick", 2.5f );
        int   seg = std::clamp( p.integer( "seg", 20 ), 6, 48 ), side = 6;
        auto  P = [&]( int i, int j ) {
            float a = 2 * Pi * i / seg, b = 2 * Pi * j / side;
            float rr = R + std::cos( b ) * t;
            return xf( { std::cos( a ) * rr, std::sin( b ) * t, std::sin( a ) * rr } );
        };
        for ( int i = 0; i < seg; ++i )
            for ( int j = 0; j < side; ++j )
            {
                float   a = 2 * Pi * ( i + 0.5f ) / seg;
                Vector3 in = xf( { std::cos( a ) * R, 0, std::sin( a ) * R } );
                mb.quad( P( i, j ), P( i + 1, j ), P( i + 1, j + 1 ), P( i, j + 1 ), col, in );
            }
    }
    else if ( k == "crystal" )
    {
        float   r = p.num( "r", 5 ), l = p.num( "len", 16 );
        int     seg = std::clamp( p.integer( "seg", 4 ), 3, 8 );
        Vector3 top = xf( { 0, 0, -l * 0.5f } ), bot = xf( { 0, 0, l * 0.5f } );
        for ( int s = 0; s < seg; ++s )
        {
            float   a0 = 2 * Pi * s / seg, a1 = 2 * Pi * ( s + 1 ) / seg;
            Vector3 p0 = xf( { std::cos( a0 ) * r, std::sin( a0 ) * r, -l * 0.1f } );
            Vector3 p1 = xf( { std::cos( a1 ) * r, std::sin( a1 ) * r, -l * 0.1f } );
            mb.tri( top, p0, p1, col, center );
            mb.tri( bot, p1, p0, col, center );
        }
    }
    else if ( k == "plate" )
    {
        // A flat outline "x,z;x,z;..." raised by its thickness (a fan from its middle: keep it star-shaped).
        std::vector<Vector2> pts;
        std::string          s = p.str( "pts" );
        size_t               a = 0;
        while ( a < s.size() )
        {
            size_t      b = s.find( ';', a );
            std::string one = s.substr( a, b == std::string::npos ? std::string::npos : b - a );
            float       x = 0, z = 0;
            if ( sscanf( one.c_str(), "%f,%f", &x, &z ) == 2 ) pts.push_back( { x, z } );
            if ( b == std::string::npos ) break;
            a = b + 1;
        }
        if ( pts.size() >= 3 )
        {
            float   t = p.num( "thick", 2.0f ) * 0.5f;
            Vector2 mid = { 0, 0 };
            for ( const Vector2 &q : pts ) mid = add( mid, q );
            mid = mul( mid, 1.0f / pts.size() );
            Vector3 in = xf( { mid.x, 0, mid.y } );
            for ( size_t i = 0; i < pts.size(); ++i )
            {
                Vector2 q0 = pts[i], q1 = pts[( i + 1 ) % pts.size()];
                mb.tri( xf( { mid.x, t, mid.y } ), xf( { q0.x, t, q0.y } ), xf( { q1.x, t, q1.y } ), col, in );
                mb.tri( xf( { mid.x, -t, mid.y } ), xf( { q1.x, -t, q1.y } ), xf( { q0.x, -t, q0.y } ), col, in );
                mb.quad( xf( { q0.x, t, q0.y } ), xf( { q1.x, t, q1.y } ), xf( { q1.x, -t, q1.y } ), xf( { q0.x, -t, q0.y } ), col, in );
            }
        }
    }
    else if ( k == "greeble" )
    {
        int   n = std::clamp( p.integer( "n", 8 ), 1, 200 );
        float w = p.num( "w", 16 ), d = p.num( "d", 24 ), sz = p.num( "size", 2.5f );
        Rng   r;
        r.seed( (uint32_t)p.integer( "seed", 7 ) );
        for ( int i = 0; i < n; ++i )
        {
            float   bw = sz * r.range( 0.5f, 1.4f ), bh = sz * r.range( 0.3f, 1.0f ), bd = sz * r.range( 0.5f, 1.8f );
            Vector3 at = { r.range( -w * 0.5f, w * 0.5f ), bh * 0.5f, r.range( -d * 0.5f, d * 0.5f ) };
            Color   c = scaleColor( col, r.range( 0.75f, 1.15f ) );
            c.a = col.a;
            Vector3 v[8] = { { -bw, -bh, -bd }, { bw, -bh, -bd }, { bw, -bh, bd }, { -bw, -bh, bd },
                             { -bw, bh, -bd },  { bw, bh, -bd },  { bw, bh, bd },  { -bw, bh, bd } };
            for ( Vector3 &q : v ) q = xf( Vector3Add( Vector3Scale( q, 0.5f ), at ) );
            Vector3 in = xf( at );
            int f[5][4] = { { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 } };
            for ( auto &q : f ) mb.quad( v[q[0]], v[q[1]], v[q[2]], v[q[3]], c, in );
        }
    }
}

/** @brief The stand-in for a missing model: a magenta box on wheels. */
ModelDef standIn()
{
    ModelDef d;
    d.m_name = "?";
    d.m_parts.push_back( parseLine( "body len=4.2 wid=1.8 hgt=0.7 y=0.6 color=#e040c0" ) );
    d.m_parts.push_back( parseLine( "cabin len=2.0 wid=1.5 hgt=0.5 y=1.2 z=0.2 color=#e040c0" ) );
    d.m_parts.push_back( parseLine( "wheel r=0.33 w=0.22 x=0.78 z=-1.3 front=1" ) );
    d.m_parts.push_back( parseLine( "wheel r=0.33 w=0.22 x=0.78 z=1.3" ) );
    return d;
}

}   // namespace

namespace
{

/** @brief The driver's colours put in for "paint", "paint2" and "paint3". */
void paintLine( Line &l, const Paint &paint )
{
    for ( const char *key : { "color", "stripe", "glass", "hub" } )
    {
        auto it = l.m_kv.find( key );
        if ( it == l.m_kv.end() ) continue;
        const std::string &v = it->second;
        int                i = v == "paint" ? 0 : v == "paint2" ? 1 : v == "paint3" ? 2 : -1;
        if ( i < 0 ) continue;
        char hex[16];
        snprintf( hex, sizeof hex, "#%02x%02x%02x", paint.m_c[i].r, paint.m_c[i].g, paint.m_c[i].b );
        it->second = hex;
    }
}

}   // namespace

namespace
{
/** @brief The corners of a modelled shape that stay when only a share of its triangles is wanted; worked out once. */
const std::vector<unsigned> &thinned( const std::string &name, const Forge::Glb &g, float keep )
{
    static std::map<std::pair<std::string, int>, std::vector<unsigned>> s_known;
    std::vector<unsigned>                                              &out = s_known[{ name, (int)( keep * 1000 ) }];
    if ( !out.empty() ) return out;
    // Corners of the same place, look and direction are one point: only where the look changes is there a seam.
    std::vector<Vector3>                  pos;
    std::vector<unsigned>                 tris( g.m_slot.size() ), first;
    std::map<std::array<int, 8>, unsigned> seen;
    for ( size_t i = 0; i < g.m_slot.size(); ++i )
    {
        const Color             &c = g.m_col[i];
        const std::array<int, 8> key = { (int)std::lround( g.m_pos[i * 3] * 2e4f ), (int)std::lround( g.m_pos[i * 3 + 1] * 2e4f ), (int)std::lround( g.m_pos[i * 3 + 2] * 2e4f ),
                                         (int)std::lround( g.m_nrm[i * 3] * 2 ), (int)std::lround( g.m_nrm[i * 3 + 1] * 2 ), (int)std::lround( g.m_nrm[i * 3 + 2] * 2 ),
                                         (int)g.m_slot[i], c.r / 48 | c.g / 48 << 4 | c.b / 48 << 8 | c.a << 12 };
        const auto [it, fresh] = seen.emplace( key, (unsigned)pos.size() );
        if ( fresh ) pos.push_back( { g.m_pos[i * 3], g.m_pos[i * 3 + 1], g.m_pos[i * 3 + 2] } ), first.push_back( (unsigned)i );
        tris[i] = it->second;
    }
    out = simplifyMesh( pos, tris, (size_t)( keep * tris.size() / 3 ) );
    for ( unsigned &i : out ) i = first[i];
    return out;
}

/**
 * @brief A modelled vehicle as a part (part shell of=NAME): its paint in color= (col2=), squeezed (sx sy sz), dented
 * (dent=, metres), rusted or burnt (rust=, soot=, 0..1), without its windows (glass=0) or its lamps lit (lights=1); keep= a share of its triangles.
 */
void buildShell( MeshBuilder &mb, const Line &p, const Xf &xf, const Forge::Glb &g )
{
    const Vector3  s = { p.num( "sx", 1.0f ), p.num( "sy", 1.0f ), p.num( "sz", 1.0f ) };
    const float    dent = p.num( "dent", 0.0f ), rust = p.num( "rust", 0.0f ), soot = p.num( "soot", 0.0f );
    const float    bend = p.num( "freq", 1.3f );
    const uint32_t seed = (uint32_t)p.integer( "seed", 1 );
    const bool     glass = p.integer( "glass", 1 ) != 0, lights = p.integer( "lights", 0 ) != 0;
    const Color    paint[3] = { p.color( "color", { 120, 40, 36, 255 } ), p.color( "col2", p.color( "color", { 120, 40, 36, 255 } ) ),
                                p.color( "col3", { 200, 200, 196, 255 } ) };
    const Color    rusty[2] = { p.color( "rustcol", { 122, 62, 30, 255 } ), { 74, 44, 30, 255 } };
    auto noise = [&]( Vector3 q, float f, uint32_t k ) { return smoothNoise( Vector3Scale( q, f ), seed + k ) - 0.5f; };
    auto place = [&]( Vector3 q )
    {
        q = { q.x * s.x, q.y * s.y, q.z * s.z };
        if ( dent <= 0.0f ) return q;
        Vector3 d = { noise( q, bend, 11 ), noise( q, bend, 23 ) - 0.12f, noise( q, bend, 37 ) };
        Vector3 e = { noise( q, bend * 3.1f, 41 ), noise( q, bend * 3.1f, 43 ), noise( q, bend * 3.1f, 47 ) };
        return Vector3Add( q, Vector3Add( Vector3Scale( d, dent * 2.0f ), Vector3Scale( e, dent * 0.7f ) ) );
    };
    const bool moved = dent > 0.0f || s.x != 1.0f || s.y != 1.0f || s.z != 1.0f;
    // keep=0.2: only a fifth of its triangles, for the small ones of a crowd on a large model.
    std::vector<unsigned> order;
    const float           keep = p.num( "keep", 1.0f );
    if ( keep < 1.0f )
        order = thinned( p.str( "of" ), g, keep );
    else
    {
        order.resize( g.m_slot.size() );
        std::iota( order.begin(), order.end(), 0u );
    }
    for ( unsigned i : order )
    {
        const Color &own = g.m_col[i];
        const bool   isPaint = g.m_slot[i] >= 0;
        if ( !isPaint && !glass && own.a == 2 ) continue;
        Vector3 at = { g.m_pos[i * 3], g.m_pos[i * 3 + 1], g.m_pos[i * 3 + 2] };
        Vector3 n = { g.m_nrm[i * 3], g.m_nrm[i * 3 + 1], g.m_nrm[i * 3 + 2] };
        Vector3 to = place( at );
        if ( moved )
        {
            // The surface about the point is carried along: two tangents, and the normal across them.
            Vector3 u = Vector3Normalize( Vector3CrossProduct( n, std::fabs( n.y ) < 0.8f ? Vector3{ 0, 1, 0 } : Vector3{ 1, 0, 0 } ) );
            Vector3 v = Vector3CrossProduct( n, u );
            Vector3 a = Vector3Subtract( place( Vector3Add( at, Vector3Scale( u, 0.03f ) ) ), to );
            Vector3 b = Vector3Subtract( place( Vector3Add( at, Vector3Scale( v, 0.03f ) ) ), to );
            n = Vector3Normalize( Vector3CrossProduct( a, b ) );
        }
        Color         c = isPaint ? paint[g.m_slot[i]] : own;
        unsigned char alpha = isPaint ? 1 : own.a;
        if ( alpha == 6 ) alpha = 0;
        if ( alpha >= 100 && !lights ) alpha = 0, c = scaleColor( c, 0.5f );
        if ( rust > 0.0f && ( isPaint || alpha == 4 ) )
        {
            float r = clampf( ( noise( at, 1.6f, 3 ) + 0.55f * noise( at, 5.5f, 5 ) + rust - 0.42f - 0.12f * at.y ) * 6.0f, 0, 1 );
            Color q = noise( at, 4.0f, 7 ) > 0.0f ? rusty[0] : rusty[1];
            c = mixColor( c, q, r );
            if ( r > 0.4f || rust > 0.6f ) alpha = 0;
        }
        if ( soot > 0.0f )
        {
            float r = clampf( soot * ( 0.85f + noise( at, 2.3f, 9 ) * 0.9f ), 0, 1 );
            c = mixColor( c, { 26, 23, 21, 255 }, r );
            alpha = 0;
        }
        int ao = alpha >= 100 ? 255 : g.m_ao[i];
        mb.vert( xf( to ), xf.turn( n ), { (unsigned char)( c.r * ao / 255 ), (unsigned char)( c.g * ao / 255 ), (unsigned char)( c.b * ao / 255 ), alpha } );
    }
}
}   // namespace

const Forge::Glb *Forge::shell( const std::string &name )
{
    static std::map<std::string, Glb> shells;
    auto it = shells.find( name );
    if ( it == shells.end() )
    {
        Glb &g = shells[name];
        for ( const char *dir : { "/props/", "/cars/" } )
            if ( std::error_code ec; !g.m_ok && std::filesystem::exists( assetDir() + dir + name + ".glb", ec ) )
                g.m_ok = readGlb( assetDir() + dir + name + ".glb", g );
        if ( !g.m_ok ) TraceLog( LOG_WARNING, "Forge: no shell %s", name.c_str() );
        it = shells.find( name );
    }
    return it->second.m_ok ? &it->second : nullptr;
}

ModelMesh Forge::build( const ModelDef &def, bool upload, const Paint &paint )
{
    ModelMesh out;
    MeshB     base, head, spin;
    uint32_t  h = 2166136261u;
    for ( char c : def.m_name ) h = ( h ^ (unsigned char)c ) * 16777619u;
    base.m_rng.seed( h );
    head.m_rng.seed( h + 1 );
    spin.m_rng.seed( h + 2 );
    for ( MeshB *mb : { &base, &head, &spin } ) mb->m_withUv = true;   // for the marks; dropped when there are none
    std::vector<MeshB> moving( def.m_moves.size() );   // one for each group that moves by itself
    for ( size_t k = 0; k < def.m_moves.size(); ++k )
    {
        std::string wrong;
        out.m_moves.push_back( readMove( def.m_moves[k], out.m_moves, def.m_scale, wrong ) );
        if ( !wrong.empty() ) TraceLog( LOG_WARNING, "Forge: %s: %s", def.m_moves[k].where().c_str(), wrong.c_str() );
        moving[k].m_rng.seed( h + 3 + (uint32_t)k );
        moving[k].m_withUv = true;
    }
    float reach = 1.0f;
    // Boxes get their edges broken on everything up to the size of a car; buildings keep theirs sharp.
    float span = 0.0f;
    for ( const Line &p : def.m_parts )
        span = std::max( span, std::max( { std::fabs( p.num( "x" ) ) + p.num( "w" ) * 0.5f, std::fabs( p.num( "z" ) ) + p.num( "d" ) * 0.5f, p.num( "y" ) + p.num( "h" ) * 0.5f } ) );
    const bool bevel = span * def.m_scale < 4.6f;
    for ( const Line &part : def.m_parts )
    {
        Line p = part;
        paintLine( p, paint );
        if ( p.m_key == "light" )
        {
            Color   lc = p.color( "color", { 255, 220, 160, 255 } );
            Vector3 at = { p.num( "x" ), p.num( "y" ), p.num( "z" ) };
            out.m_lights.push_back( { Vector3Scale( at, def.m_scale ), lc } );
            if ( at.x != 0 && p.integer( "mirror", 0 ) )
                out.m_lights.push_back( { Vector3Scale( { -at.x, at.y, at.z }, def.m_scale ), lc } );
        }
        std::string group = p.str( "group", "base" );
        int         mover = -1;
        for ( size_t k = 0; k < out.m_moves.size(); ++k )
            if ( out.m_moves[k].m_name == group ) mover = (int)k;
        if ( p.m_key == "vent" )
        {
            out.m_vents.push_back( readVent( p, def.m_scale ) );
            out.m_vents.back().m_move = mover;
            continue;
        }
        MeshB &mb = mover >= 0 ? moving[(size_t)mover] : group == "head" ? head : group == "spin" ? spin : base;
        if ( group == "head" && p.has( "pivot" ) )
        {
            float px = 0, pz = 0;
            sscanf( p.str( "pivot" ).c_str(), "%f,%f", &px, &pz );
            out.m_pivot = { px * def.m_scale, 0, pz * def.m_scale };
        }
        if ( group == "spin" )
        {
            out.m_spinSpeed = p.num( "spin", out.m_spinSpeed );
            std::string ax = p.str( "spin_axis" );
            if ( ax == "x" ) out.m_spinAxis = { 1, 0, 0 };
            else if ( ax == "z" ) out.m_spinAxis = { 0, 0, 1 };
            else if ( ax == "y" ) out.m_spinAxis = { 0, 1, 0 };
            if ( p.has( "spin_at" ) )
            {
                float ax3[3] = { 0, 0, 0 };
                sscanf( p.str( "spin_at" ).c_str(), "%f,%f,%f", &ax3[0], &ax3[1], &ax3[2] );
                out.m_spinAt = { ax3[0] * def.m_scale, ax3[1] * def.m_scale, ax3[2] * def.m_scale };
            }
        }
        bool autoMirror = p.m_key == "wing" || ( ( p.m_key == "engine" || p.m_key == "gun" || p.m_key == "wheel" ) &&
                                                    p.num( "x" ) != 0 );
        bool mirror = p.integer( "mirror", autoMirror ? 1 : 0 ) != 0;
        for ( int m = 0; m < ( mirror ? 2 : 1 ); ++m )
        {
            Xf xf;
            xf.m_at = { p.num( "x" ), p.num( "y" ), p.num( "z" ) };
            xf.m_yaw = p.num( "rot", 0.0f );
            xf.m_pitch = p.num( "pitch", 0.0f );
            xf.m_roll = p.num( "roll", 0.0f );
            xf.m_flip = m == 1;
            size_t before = mb.m_pos.size();
            size_t crowd = out.m_crowd.size(), banners = out.m_banners.size();
            if ( p.m_key == "shell" )
            {
                if ( const Glb *g = shell( p.str( "of" ) ) ) buildShell( mb, p, xf, *g );
            }
            else
                buildPart( mb, p, xf, out, def.m_scale, bevel );
            int from = (int)( before / 3 );
            // Parts that move with the wind: group=sway bends (its height is the model's, filled in below),
            // group=flag flutters about its pole (pole=x,z, the model's middle by default).
            if ( group == "sway" ) markFrom( mb, from, MARK_WIND, p.num( "sway", 0.5f ), 0.0f, { 0, 0 } );
            if ( group == "float" )
            {
                float px = 0, pz = 0;
                if ( p.has( "pole" ) ) sscanf( p.str( "pole" ).c_str(), "%f,%f", &px, &pz );
                markFrom( mb, from, MARK_FLOAT, p.num( "rock", 0.5f ), 1.0f, { m == 1 ? -px : px, pz } );
            }
            if ( group == "flag" )
            {
                float px = 0, pz = 0;
                if ( p.has( "pole" ) ) sscanf( p.str( "pole" ).c_str(), "%f,%f", &px, &pz );
                if ( m == 1 ) px = -px;
                float far = 0.2f;
                for ( int i = from; i < mb.count(); ++i )
                    far = std::max( far, std::hypot( mb.m_pos[i * 3] - px, mb.m_pos[i * 3 + 2] - pz ) );
                markFrom( mb, from, MARK_FLAG, p.num( "flutter", 0.6f ), far, { px, pz } );
            }
            for ( size_t i = before; i < mb.m_pos.size(); ++i ) mb.m_pos[i] *= def.m_scale;
            if ( def.m_scale != 1.0f )
                for ( size_t i = (size_t)from; i < (size_t)mb.count(); ++i )
                {
                    int kind = (int)std::floor( mb.m_uv[i * 2] + 1e-4f );
                    if ( kind == MARK_NONE ) continue;
                    mb.m_uv[i * 2 + 1] *= def.m_scale;
                    mb.m_uv2[i * 2] *= def.m_scale;
                    mb.m_uv2[i * 2 + 1] *= def.m_scale;
                }
            for ( size_t i = crowd; i < out.m_crowd.size(); ++i ) out.m_crowd[i].m_at = Vector3Scale( out.m_crowd[i].m_at, def.m_scale );
            for ( size_t i = banners; i < out.m_banners.size(); ++i )
                for ( Vector3 &c : out.m_banners[i].m_c ) c = Vector3Scale( c, def.m_scale );
        }
    }
    for ( Vector3 &e : out.m_engines ) e = Vector3Scale( e, def.m_scale );
    for ( WheelSpot &w : out.m_wheels )
    {
        w.m_pos = Vector3Scale( w.m_pos, def.m_scale );
        w.m_r *= def.m_scale;
        w.m_w *= def.m_scale;
    }
    out.m_lamp = def.m_lamp;
    for ( MeshB *mb : { &base, &head, &spin } )
        for ( size_t i = 0; i + 2 < mb->m_pos.size(); i += 3 )
            reach = std::max( reach, std::sqrt( mb->m_pos[i] * mb->m_pos[i] + mb->m_pos[i + 2] * mb->m_pos[i + 2] ) );
    for ( const CrowdSeatSpot &q : out.m_crowd ) reach = std::max( reach, std::hypot( q.m_at.x, q.m_at.z ) + 0.4f );
    // How far the moving groups get: their size round where they are at a few dozen moments.
    out.m_sweep = reach;
    if ( !out.m_moves.empty() )
    {
        std::vector<Vector3>             lo( moving.size() ), hi( moving.size() );
        std::vector<std::vector<Matrix>> at;
        for ( size_t k = 0; k < moving.size(); ++k )
        {
            lo[k] = { 1e9f, 1e9f, 1e9f }, hi[k] = { -1e9f, -1e9f, -1e9f };
            for ( size_t i = 0; i + 2 < moving[k].m_pos.size(); i += 3 )
            {
                Vector3 v = { moving[k].m_pos[i], moving[k].m_pos[i + 1], moving[k].m_pos[i + 2] };
                lo[k] = Vector3Min( lo[k], v ), hi[k] = Vector3Max( hi[k], v );
            }
        }
        for ( int step = 0; step < 40; ++step )
        {
            moveParts( out.m_moves, step * 1.37f, at );
            for ( size_t k = 0; k < at.size(); ++k )
                for ( const Matrix &q : at[k] )
                    if ( hi[k].x >= lo[k].x )
                    {
                        Vector3 mid = Vector3Transform( Vector3Scale( Vector3Add( lo[k], hi[k] ), 0.5f ), q );
                        out.m_sweep = std::max( out.m_sweep, std::hypot( mid.x, mid.z ) + 0.5f * Vector3Distance( lo[k], hi[k] ) );
                    }
        }
        if ( base.m_pos.empty() ) reach = out.m_sweep;
    }
    // A mirrored triangle turns its winding round; the normals were oriented outwards already, so only the order
    // of the vertices matters to nobody (both sides are drawn).
    out.m_radius = reach;
    out.m_height = 0.0f;
    for ( MeshB *mb : { &base, &head, &spin } )
        for ( size_t i = 1; i < mb->m_pos.size(); i += 3 ) out.m_height = std::max( out.m_height, mb->m_pos[i] );
    // A swaying model (sway= in its head line): all of its base bends, the top most; the swaying parts learn the
    // model's height. Models without marks keep no texture coordinates.
    for ( int i = 0; i < base.count(); ++i )
    {
        float &u = base.m_uv[i * 2];
        if ( u < 0.999f && def.m_sway > 0 ) u = (float)MARK_WIND + std::min( 0.99f, def.m_sway );
        if ( u >= 0.999f && u < 1.999f && base.m_uv[i * 2 + 1] <= 0 ) base.m_uv[i * 2 + 1] = out.m_height;
    }
    for ( MeshB *mb : { &base, &head, &spin } ) mb->m_withUv = mb->marked();
    out.m_hasBase = !base.m_pos.empty();
    out.m_hasHead = !head.m_pos.empty();
    out.m_hasSpin = !spin.m_pos.empty();
    if ( out.m_hasBase ) out.m_base = base.mesh( upload );
    if ( out.m_hasHead ) out.m_head = head.mesh( upload );
    if ( out.m_hasSpin ) out.m_spin = spin.mesh( upload );
    for ( MeshB &mb : moving )
    {
        mb.m_withUv = false;
        out.m_moveMesh.push_back( mb.m_pos.empty() ? Mesh{} : mb.mesh( upload ) );
    }
    return out;
}

namespace
{
std::string g_assetDir;

/** @brief Frees a mesh that was never sent to the graphics card. */
void freeCpu( Mesh &m )
{
    MemFree( m.vertices );
    MemFree( m.normals );
    MemFree( m.colors );
    MemFree( m.texcoords );
    MemFree( m.texcoords2 );
    m = {};
}

}   // namespace

void ModelMesh::freeMoves()
{
    for ( Mesh &m : m_moveMesh )
        if ( m.vertexCount ) freeCpu( m );
    m_moveMesh.clear();
}

namespace
{
/** @brief Each vertex once and indices to them (left as it is when 16 bits do not reach). */
void weld( Mesh &m )
{
    CornerTable                 seen;
    std::vector<unsigned short> idx;
    std::vector<int>            from;
    Corner                      key = {};
    idx.reserve( (size_t)m.vertexCount );
    seen.reserve( (size_t)m.vertexCount / 3 );
    for ( int i = 0; i < m.vertexCount; ++i )
    {
        memcpy( key.data(), m.vertices + i * 3, 3 * sizeof( float ) );
        memcpy( key.data() + 3, m.normals + i * 3, 3 * sizeof( float ) );
        memcpy( key.data() + 6, m.colors + i * 4, 4 );
        auto it = seen.find( key );
        if ( it == seen.end() )
        {
            if ( from.size() >= 65535 ) return;
            it = seen.emplace( key, (unsigned short)from.size() ).first;
            from.push_back( i );
        }
        idx.push_back( it->second );
    }
    for ( size_t k = 0; k < from.size(); ++k )
    {
        memmove( m.vertices + k * 3, m.vertices + from[k] * 3, 3 * sizeof( float ) );
        memmove( m.normals + k * 3, m.normals + from[k] * 3, 3 * sizeof( float ) );
        memmove( m.colors + k * 4, m.colors + from[k] * 4, 4 );
    }
    m.vertexCount = (int)from.size();
    m.triangleCount = (int)idx.size() / 3;
    m.indices = (unsigned short *)MemAlloc( (unsigned)( idx.size() * sizeof( unsigned short ) ) );
    memcpy( m.indices, idx.data(), idx.size() * sizeof( unsigned short ) );
}

unsigned char linearToSrgb( float c )
{
    c = clampf( c, 0.0f, 1.0f );
    float s = c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow( c, 1.0f / 2.4f ) - 0.055f;
    return (unsigned char)std::lround( s * 255.0f );
}
}   // namespace

void Forge::setAssetDir( const std::string &dir ) { g_assetDir = dir; }

const std::string &Forge::assetDir() { return g_assetDir; }

void Forge::setPeopleDir( const std::string &dir ) { g_peopleDir = dir; }
const std::string &Forge::peopleDir() { return g_peopleDir; }

bool Forge::readGlb( const std::string &file, Glb &out )
{
    cgltf_options opt = {};
    cgltf_data   *data = nullptr;
    if ( cgltf_parse_file( &opt, file.c_str(), &data ) != cgltf_result_success ) return false;
    bool ok = cgltf_load_buffers( &opt, data, file.c_str() ) == cgltf_result_success;
    for ( cgltf_size n = 0; ok && n < data->nodes_count; ++n )
    {
        const cgltf_node &node = data->nodes[n];
        if ( !node.mesh ) continue;
        float w[16];
        cgltf_node_transform_world( &node, w );
        Matrix xf = { w[0], w[4], w[8],  w[12], w[1], w[5], w[9],  w[13],
                      w[2], w[6], w[10], w[14], w[3], w[7], w[11], w[15] };
        Matrix nm = MatrixTranspose( MatrixInvert( xf ) );
        for ( cgltf_size pi = 0; pi < node.mesh->primitives_count; ++pi )
        {
            const cgltf_primitive &prim = node.mesh->primitives[pi];
            if ( prim.type != cgltf_primitive_type_triangles ) continue;
            const cgltf_accessor *pos = nullptr, *nrm = nullptr, *shade = nullptr;
            for ( cgltf_size a = 0; a < prim.attributes_count; ++a )
            {
                if ( prim.attributes[a].type == cgltf_attribute_type_position ) pos = prim.attributes[a].data;
                if ( prim.attributes[a].type == cgltf_attribute_type_normal ) nrm = prim.attributes[a].data;
                if ( prim.attributes[a].type == cgltf_attribute_type_color && !shade ) shade = prim.attributes[a].data;
            }
            if ( !pos || !nrm ) continue;
            // The material: paint0..2 the driver's colours, light* glows (light_dim* less), the rest its colour.
            std::string name = prim.material && prim.material->name ? prim.material->name : "";
            signed char slot = -1;
            Color       col = { 128, 128, 128, 0 };
            if ( prim.material && prim.material->has_pbr_metallic_roughness )
            {
                const float *f = prim.material->pbr_metallic_roughness.base_color_factor;
                col = { linearToSrgb( f[0] ), linearToSrgb( f[1] ), linearToSrgb( f[2] ), 0 };
            }
            if ( name.rfind( "paint", 0 ) == 0 )
                slot = (signed char)( name.size() > 5 && name[5] >= '0' && name[5] <= '2' ? name[5] - '0' : 0 );
            if ( name.rfind( "light", 0 ) == 0 ) col.a = name.find( "_dim" ) != std::string::npos ? 150 : 255;
            // What mirrors most, for the lit shader's reflections (an alpha far below any glow).
            if ( name == "glass" ) col.a = 2;
            const bool baked = name == "bake";
            bool pane = name == "glass" || name.rfind( "lens", 0 ) == 0;
            if ( name.rfind( "lens", 0 ) == 0 ) col.a = name.find( "_red" ) != std::string::npos ? 5 : 3;
            if ( name == "inside" ) out.m_open = true;
            for ( const char *in : { "bay", "inside", "cloth", "grip", "cage", "curtain" } )   // inside the car: stays when a panel goes
                if ( name.rfind( in, 0 ) == 0 ) col.a = 6;
            if ( name.rfind( "chrome", 0 ) == 0 || name.rfind( "gilt", 0 ) == 0 || name.rfind( "brass", 0 ) == 0 ) col.a = 4;
            cgltf_size count = prim.indices ? prim.indices->count : pos->count;
            for ( cgltf_size k = 0; k < count; ++k )
            {
                cgltf_size i = prim.indices ? cgltf_accessor_read_index( prim.indices, k ) : k;
                float      p[3] = { 0, 0, 0 }, q[3] = { 0, 1, 0 };
                cgltf_accessor_read_float( pos, i, p, 3 );
                cgltf_accessor_read_float( nrm, i, q, 3 );
                Vector3 v = Vector3Transform( { p[0], p[1], p[2] }, xf );
                Vector3 nv = Vector3Normalize( { nm.m0 * q[0] + nm.m4 * q[1] + nm.m8 * q[2],
                                                 nm.m1 * q[0] + nm.m5 * q[1] + nm.m9 * q[2],
                                                 nm.m2 * q[0] + nm.m6 * q[1] + nm.m10 * q[2] } );
                out.m_pos.insert( out.m_pos.end(), { v.x, v.y, v.z } );
                out.m_nrm.insert( out.m_nrm.end(), { nv.x, nv.y, nv.z } );
                float o[4] = { 1, 1, 1, 1 };
                if ( shade ) cgltf_accessor_read_float( shade, i, o, 4 );
                if ( baked )
                {
                    // Figures from tools/props3d: every corner has its own colour, as it is; its alpha says what shines.
                    int code = (int)std::lround( o[3] * 255.0f );
                    slot = code >= 10 && code <= 12 ? (signed char)( code - 10 ) : (signed char)-1;
                    col = { (unsigned char)std::lround( o[0] * 255.0f ), (unsigned char)std::lround( o[1] * 255.0f ), (unsigned char)std::lround( o[2] * 255.0f ),
                            (unsigned char)( code <= 5 ? code : 0 ) };
                }
                out.m_slot.push_back( slot );
                out.m_col.push_back( col );
                out.m_ao.push_back( !baked ? linearToSrgb( o[0] ) : slot >= 0 ? col.r : (unsigned char)255 );
                out.m_pane.push_back( pane );
                out.m_radius = std::max( out.m_radius, std::sqrt( v.x * v.x + v.z * v.z ) );
                out.m_height = std::max( out.m_height, v.y );
            }
        }
    }
    cgltf_free( data );
    return ok && !out.m_pos.empty() && out.m_pos.size() % 9 == 0;
}

Mesh Forge::glbMesh( const Glb &g, const Paint &paint, bool upload, GlbPart part )
{
    MeshB mb;
    mb.m_noise = 0.0f;
    size_t n = g.m_slot.size();
    for ( size_t i = 0; i < n; ++i )
    {
        if ( part != GlbPart::ALL && g.m_pane[i] != ( part == GlbPart::PANES ) ) continue;
        Color c = g.m_slot[i] >= 0 ? paint.m_c[g.m_slot[i]] : g.m_col[i];
        int   ao = g.m_col[i].a >= 100 ? 255 : g.m_ao[i];   // (what glows casts off its shadow)
        mb.vert( { g.m_pos[i * 3], g.m_pos[i * 3 + 1], g.m_pos[i * 3 + 2] }, { g.m_nrm[i * 3], g.m_nrm[i * 3 + 1], g.m_nrm[i * 3 + 2] },
                 { (unsigned char)( c.r * ao / 255 ), (unsigned char)( c.g * ao / 255 ), (unsigned char)( c.b * ao / 255 ),
                   g.m_slot[i] >= 0 ? (unsigned char)1 : g.m_col[i].a } );   // 1: paint, the livery goes there
    }
    Mesh m = mb.mesh( false );
    if ( !upload || !m.vertexCount ) return m;
    weld( m );
    UploadMesh( &m, false );
    return m;
}

const Forge::Glb *Forge::glb( const std::string &name )
{
    auto it = m_glb.find( name );
    if ( it != m_glb.end() ) return it->second.m_ok ? &it->second : nullptr;
    Glb &g = m_glb[name];
    if ( g_assetDir.empty() ) return nullptr;
    std::string     file = g_assetDir + "/cars/" + name + ".glb";
    std::error_code ec;
    if ( !std::filesystem::exists( file, ec ) ) file = g_assetDir + "/props/" + name + ".glb";
    if ( !std::filesystem::exists( file, ec ) ) return nullptr;
    g.m_ok = readGlb( file, g );
    if ( !g.m_ok ) TraceLog( LOG_WARNING, "Forge: could not read %s", file.c_str() );
    return g.m_ok ? &g : nullptr;
}

void Forge::clear()
{
    if ( m_hasWheel ) dropMesh( m_wheel );
    m_hasWheel = false;
    m_glb.clear();
    for ( auto &[n, w] : m_wheels )
        if ( w.vertexCount ) dropMesh( w );
    m_wheels.clear();
    for ( auto &[n, m] : m_cache )
    {
        if ( m.m_hasBase ) dropMesh( m.m_base );
        if ( m.m_hasHead ) dropMesh( m.m_head );
        if ( m.m_hasSpin ) dropMesh( m.m_spin );
        if ( m.m_hasPanes ) dropMesh( m.m_panes );
        for ( Mesh &x : m.m_moveMesh )
            if ( x.vertexCount ) dropMesh( x );
    }
    m_cache.clear();
}

const ModelMesh &Forge::get( const Catalog &cat, const std::string &name, const Paint &paint )
{
    char key[64];
    snprintf( key, sizeof key, "#%02x%02x%02x%02x%02x%02x%02x%02x%02x", paint.m_c[0].r, paint.m_c[0].g, paint.m_c[0].b,
              paint.m_c[1].r, paint.m_c[1].g, paint.m_c[1].b, paint.m_c[2].r, paint.m_c[2].g, paint.m_c[2].b );
    std::string id = name + key;
    auto        it = m_cache.find( id );
    if ( it != m_cache.end() ) return it->second;
    const ModelDef *d = cat.model( name );
    const Glb      *gl = d ? glb( name ) : nullptr;
    ModelMesh       m = d ? build( *d, !gl, paint ) : build( standIn(), true, paint );
    if ( gl )
    {
        // A modelled car: its body from the GLB, its wheels, exhausts and lights from its parts.
        for ( Mesh *x : { &m.m_base, &m.m_head, &m.m_spin } ) freeCpu( *x );
        m.m_base = glbMesh( *gl, paint, true, gl->m_open ? GlbPart::BODY : GlbPart::ALL );
        m.m_hasBase = true;
        if ( gl->m_open ) m.m_panes = glbMesh( *gl, paint, true, GlbPart::PANES );
        m.m_hasPanes = m.m_panes.vertexCount > 0;
        m.m_hasHead = m.m_hasSpin = false;
        m.m_radius = std::max( m.m_radius, gl->m_radius );
        m.m_height = gl->m_height;
    }
    return m_cache[id] = m;
}

const Mesh &Forge::wheel( const std::string &style )
{
    if ( !style.empty() )
    {
        auto it = m_wheels.find( style );
        if ( it == m_wheels.end() )
        {
            const Glb *g = glb( "wheel_" + style );
            it = m_wheels.emplace( style, g ? glbMesh( *g, Paint(), true ) : Mesh{} ).first;
        }
        if ( it->second.vertexCount ) return it->second;
    }
    if ( m_hasWheel ) return m_wheel;
    m_wheel = buildWheel( true );
    m_hasWheel = true;
    return m_wheel;
}

Mesh Forge::buildWheel( bool upload )
{
    // A tyre of radius 1 and width 1 along x, its hub a lighter disc on both faces (white: tinted when drawn).
    MeshB     mb;
    mb.m_noise = 0.0f;
    const int seg = 14;
    Color     tyre = { 34, 34, 38, 0 }, tread = { 26, 26, 28, 0 }, hub = { 255, 255, 255, 0 };
    for ( int s = 0; s < seg; ++s )
    {
        float   a0 = 2 * Pi * s / seg, a1 = 2 * Pi * ( s + 1 ) / seg;
        Vector3 o0 = { 0, std::sin( a0 ), std::cos( a0 ) }, o1 = { 0, std::sin( a1 ), std::cos( a1 ) };
        Vector3 L = { -0.5f, 0, 0 }, R = { 0.5f, 0, 0 };
        mb.quad( Vector3Add( L, o0 ), Vector3Add( R, o0 ), Vector3Add( R, o1 ), Vector3Add( L, o1 ), s % 2 ? tyre : tread,
                 { 0, 0, 0 } );
        for ( float side : { -0.5f, 0.5f } )
        {
            Vector3 p0 = { side, o0.y, o0.z }, p1 = { side, o1.y, o1.z };
            Vector3 h0 = { side * 1.04f, o0.y * 0.62f, o0.z * 0.62f }, h1 = { side * 1.04f, o1.y * 0.62f, o1.z * 0.62f };
            mb.quad( p0, p1, h1, h0, tyre, { 0, 0, 0 } );
            mb.tri( Vector3{ side * 1.06f, 0, 0 }, h0, h1, ( s % 3 == 0 ) ? scaleColor( hub, 0.6f ) : hub, { 0, 0, 0 } );
        }
    }
    return mb.mesh( upload );
}

}   // namespace grave
