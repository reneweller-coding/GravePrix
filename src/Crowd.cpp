/**
 * @file Crowd.cpp
 * @brief The spectators: their file, their clothes and things, what they do, how they are drawn.
 * @author Rene Weller
 */
#include "Crowd.h"

#include "Sim.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace grave
{

// ---------------------------------------------------------------------------------------------------- the shaders

const char *CrowdVs = R"(#version 330
layout( location = 0 ) in vec3 vertexPosition;
layout( location = 1 ) in vec3 vertexNormal;
layout( location = 2 ) in vec4 vertexColor;     // brightness (or a colour), what it is (CrowdRoleE)
layout( location = 3 ) in vec4 vertexBones;
layout( location = 4 ) in vec4 vertexWeights;
layout( location = 5 ) in vec4 instPlace;       // feet, facing
layout( location = 6 ) in vec4 instAnim;        // row, row fading out, its share, scale
layout( location = 7 ) in vec4 instTop;
layout( location = 8 ) in vec4 instAccent;
layout( location = 9 ) in vec4 instLegs;
layout( location = 10 ) in vec4 instHair;
layout( location = 11 ) in vec4 instSkin;
uniform mat4 viewProj;
uniform sampler2D boneTex;
uniform vec2 boneSize;       // 1 / its width, 1 / its height
uniform vec4 head;           // the skull's top, its middle (z), the shoulders' height, how far stouter ones bulge
uniform float crowdTime;
uniform float crowdWind;
out vec3 fragPos;
out vec3 fragNormal;
out vec3 fragColor;
out vec4 fragLocal;          // the rest pose (a shirt's pattern), 1 on the shirt; a cloth: u, v, 0, 2
flat out vec4 fragAccent;    // the second colour, the pattern
flat out vec2 fragMore;      // the number, the shine
mat4 bone( float row, float id )
{
    float v = ( row + 0.5 ) * boneSize.y, u = ( id * 3.0 + 0.5 ) * boneSize.x;
    return transpose( mat4( textureLod( boneTex, vec2( u, v ), 0.0 ), textureLod( boneTex, vec2( u + boneSize.x, v ), 0.0 ),
                            textureLod( boneTex, vec2( u + 2.0 * boneSize.x, v ), 0.0 ), vec4( 0.0, 0.0, 0.0, 1.0 ) ) );
}
mat4 skinAt( float row )
{
    mat4 m = bone( row, vertexBones.x ) * vertexWeights.x;
    if ( vertexWeights.y > 0.0 ) m += bone( row, vertexBones.y ) * vertexWeights.y;
    if ( vertexWeights.z > 0.0 ) m += bone( row, vertexBones.z ) * vertexWeights.z;
    if ( vertexWeights.w > 0.0 ) m += bone( row, vertexBones.w ) * vertexWeights.w;
    return m;
}
void main()
{
    int  role = int( vertexColor.a * 255.0 + 0.5 );
    mat4 skin = skinAt( instAnim.x );
    if ( instAnim.z > 0.001 ) skin = skin * ( 1.0 - instAnim.z ) + skinAt( instAnim.y ) * instAnim.z;
    vec3 p = vertexPosition, n = vertexNormal;
    bool cloth = role == 240;
    if ( head.w > 0.0 )
    {
        // Stouter ones: the trunk bulges, the most at the belly; a hat presses the hair flat.
        // The hem of the shirt keeps clear of the waistband, whatever the pose.
        float up = p.y / head.z;
        if ( role == 40 )
            p += n * ( instAccent.a * head.w * ( 0.35 + 0.65 * exp( -pow( ( p.y - head.z + 0.36 ) / 0.16, 2.0 ) ) ) + 0.014 * ( 1.0 - smoothstep( 0.60, 0.74, up ) ) );
        if ( role == 80 ) p += n * ( instAccent.a * head.w * 0.35 * ( 1.0 - 0.8 * smoothstep( 0.46, 0.60, up ) ) );
        if ( role == 120 && instLegs.a > 0.5 && p.y > head.x - 0.11 )
        {
            vec3 c = vec3( 0.0, head.x - 0.10, head.y );
            p = c + ( p - c ) * vec3( 0.80, 0.70, 0.80 );
        }
    }
    vec4 q = skin * vec4( p, 1.0 );
    n = mat3( skin ) * n;
    if ( cloth )
    {
        // A flag flutters, the more the further from its pole.
        float w = crowdTime * ( 7.0 + 3.0 * crowdWind ) + fract( instPlace.x * 0.37 + instPlace.z * 0.71 ) * 6.2832 - vertexColor.r * 5.0;
        float far = instSkin.a > 0.5 ? 0.25 : vertexColor.r;   // (a banner hangs between two hands)
        n = normalize( n );
        q.xyz += n * ( sin( w ) * 0.06 + sin( w * 1.7 + 1.3 ) * 0.03 ) * far;
        q.y -= far * far * 0.10 * ( 1.0 - crowdWind );
    }
    float c = cos( instPlace.w ), s = sin( instPlace.w );
    mat3  turn = mat3( c, 0.0, s, 0.0, 1.0, 0.0, -s, 0.0, c );
    vec3  wp = instPlace.xyz + turn * ( q.xyz * instAnim.w );
    fragPos = wp;
    fragNormal = turn * n;
    vec3 k = vertexColor.rgb * 1.5;   // 170 is the mean
    fragColor = role == 0 ? vertexColor.rgb : role == 40 ? k * instTop.rgb : role == 80 ? k * instLegs.rgb :
                role == 120 ? k * instHair.rgb : role == 160 ? k * instSkin.rgb : role == 200 ? k * instAccent.rgb : instTop.rgb;
    fragLocal = cloth ? vec4( vertexColor.rg, 0.0, 2.0 ) : vec4( vertexPosition.x, vertexPosition.y - head.z, vertexPosition.z, role == 40 && head.w > 0.0 ? 1.0 : 0.0 );
    fragAccent = vec4( instAccent.rgb, floor( instTop.a * 255.0 + 0.5 ) );
    fragMore = vec2( floor( instHair.a * 255.0 + 0.5 ), instSkin.a );
    gl_Position = viewProj * vec4( wp, 1.0 );
}
)";

const char *CrowdFsBody = R"(
in vec3 fragPos;
in vec3 fragNormal;
in vec3 fragColor;
in vec4 fragLocal;
flat in vec4 fragAccent;
flat in vec2 fragMore;
out vec4 finalColor;
uniform sampler2D digitTex;   // 0..9 side by side
// How much ink a number has at p (y up, its digits 2 high and 1.25 wide, the middle at 0).
float number( vec2 p, int n )
{
    float two = n < 10 ? 0.0 : 0.625, x = p.x + two;
    int   d = n < 10 ? n : x < 0.625 ? n / 10 : n % 10;
    if ( n >= 10 && x >= 0.625 ) x -= 1.25;
    if ( abs( x ) > 0.62 || abs( p.y ) > 1.0 ) return 0.0;
    return smoothstep( 0.35, 0.65, textureLod( digitTex, vec2( ( float( d ) + 0.5 + x / 1.25 ) / 10.0, 0.5 - 0.5 * p.y ), 0.0 ).r );
}
void main()
{
    vec3  n = normalize( fragNormal ), v = camPos - fragPos, col = fragColor, acc = fragAccent.rgb;
    float spec = 0.03 + 0.5 * fragMore.y;
    if ( dot( n, v ) < 0.0 ) n = -n;
    int   how = int( fragAccent.a + 0.5 );
    if ( fragLocal.w > 1.5 )
    {
        // A cloth: two halves, checkers, three stripes, a number between two bars, a banner.
        vec2 q = fragLocal.xy;
        if ( how == 1 ) col = mod( floor( q.x * 6.0 ) + floor( q.y * 4.0 ), 2.0 ) < 0.5 ? vec3( 0.03 ) : vec3( 0.86 );
        else if ( how == 2 ) col = q.x < 0.34 ? fragColor : q.x < 0.67 ? vec3( 0.86, 0.84, 0.78 ) : acc;
        else if ( how == 3 )
        {
            col = mix( col, acc, step( 0.36, abs( q.y - 0.5 ) ) * step( abs( q.y - 0.5 ), 0.44 ) );
            col = mix( col, acc, number( ( q - vec2( 0.5 ) ) * vec2( 1.5, 1.0 ) / 0.28, int( fragMore.x ) % 100 ) );
        }
        else if ( how == 4 )
        {
            // A banner: a border, checkers at both ends, the number in the middle and two bars of writing beside it.
            vec2 e = min( q, 1.0 - q );
            float chk = mod( floor( q.x * 24.0 ) + floor( q.y * 6.0 ), 2.0 );
            if ( e.x < 0.125 ) col = chk < 0.5 ? vec3( 0.03 ) : vec3( 0.86 );
            col = mix( col, acc, number( ( q - vec2( 0.5 ) ) * vec2( 3.6, 1.0 ) / 0.36, int( fragMore.x ) % 100 ) );
            float w = step( abs( q.y - 0.5 ), 0.16 ) * step( 0.16, e.x ) * step( e.x, 0.36 );
            col = mix( col, acc, w * step( 0.28, fract( q.x * 23.0 ) ) );
        }
        else if ( how == 0 ) col = q.y > 0.5 ? fragColor : acc;
        spec = 0.02;
    }
    else if ( fragLocal.w > 0.55 && how > 0 )
    {
        // The shirt's or the jacket's pattern, painted in the rest pose (x across, y from the shoulders).
        vec3  p = fragLocal.xyz;
        float ax = abs( p.x );
        if ( how == 1 ) col = mix( col, acc, step( abs( p.y + 0.16 ), 0.05 ) );                                 // a band
        else if ( how == 2 ) col = mix( col, acc, smoothstep( 0.165, 0.175, ax ) );                              // sleeves
        else if ( how == 3 ) col = mix( col, acc, smoothstep( -0.095, -0.085, p.y ) );                           // a yoke
        else if ( how == 4 ) col = mix( col, acc, step( abs( ax - 0.055 ), 0.022 ) );                            // racing stripes
        else if ( how == 5 && abs( p.y + 0.17 ) < 0.075 )                                                        // checkers
            col = mod( floor( p.x / 0.05 ) + floor( ( p.y + 0.17 ) / 0.05 + 0.5 ), 2.0 ) < 0.5 ? vec3( 0.03 ) : vec3( 0.86 );
        else if ( how == 6 ) col = mix( col, acc, step( 0.5, fract( p.y / 0.085 ) ) );                           // hoops
        else if ( how == 7 && p.z < 0.0 )                                                                        // a driver's number on the back
            col = mix( col, acc, number( vec2( -p.x, p.y + 0.22 ) / 0.105, int( fragMore.x ) % 100 ) );
        else if ( how == 7 ) col = mix( col, acc, number( vec2( p.x, p.y + 0.17 ) / 0.07, int( fragMore.x ) % 100 ) );   // (and small before)
        else if ( how == 8 )                                                                                     // checked
        {
            float a = step( 0.55, fract( p.x / 0.09 ) ), b = step( 0.55, fract( p.y / 0.09 ) );
            col = mix( col, acc, 0.42 * a + 0.42 * b );
        }
        else if ( how == 9 && p.z > 0.0 ) col = mix( col, acc, step( ax, 0.036 + 0.05 * max( 0.0, p.y + 0.16 ) / 0.16 ) );   // an open jacket
    }
    finalColor = vec4( fogged( lighting( fragPos, n, col, spec, 26.0 ), fragPos ), 1.0 );
}
)";

// ---------------------------------------------------------------------------------------------------- the file

namespace
{

constexpr char Magic[8] = { 'G', 'P', 'C', 'R', 'O', 'W', 'D', '1' };

template <class T> void put( std::vector<unsigned char> &o, const T *p, size_t n )
{
    const unsigned char *b = reinterpret_cast<const unsigned char *>( p );
    o.insert( o.end(), b, b + n * sizeof( T ) );
}

/** @brief Reads in order; ok() turns false at the end. */
struct Reader
{
    const unsigned char *m_p, *m_end;
    bool                 m_ok = true;
    template <class T> void get( T *p, size_t n )
    {
        if ( !m_ok || (size_t)( m_end - m_p ) < n * sizeof( T ) )
        {
            m_ok = false;
            return;
        }
        memcpy( p, m_p, n * sizeof( T ) );
        m_p += n * sizeof( T );
    }
};

}   // namespace

const char *const *crowdBodyNames()
{
    static const char *const names[CrowdBodies] = { "crowd_tee",  "crowd_sweat",   "crowd_check",  "crowd_jacket",  "crowd_work", "crowd_ftee",
                                                    "crowd_fshorts", "crowd_fsweat", "crowd_fjacket", "suit", "widow" };
    return names;
}

bool saveCrowd( const std::string &file, const CrowdFile &c )
{
    std::vector<unsigned char> o;
    int head[4] = { (int)c.m_body.size(), c.m_rows, CrowdClips, CrowdBones };
    put( o, head, 4 );
    put( o, c.m_first, CrowdClips );
    put( o, c.m_count, CrowdClips );
    put( o, c.m_length, CrowdClips );
    for ( const CrowdBodyFile &b : c.m_body )
    {
        int   n[1 + CrowdLevels] = { (int)b.m_v.size() };
        float f[3] = { b.m_top, b.m_headZ, b.m_shoulder };
        for ( int l = 0; l < CrowdLevels; ++l ) n[1 + l] = (int)b.m_i[l].size();
        put( o, n, 1 + CrowdLevels );
        put( o, f, 3 );
        put( o, b.m_v.data(), b.m_v.size() );
        for ( int l = 0; l < CrowdLevels; ++l ) put( o, b.m_i[l].data(), b.m_i[l].size() );
    }
    put( o, c.m_bones.data(), c.m_bones.size() );
    int            size = 0, raw = (int)o.size();
    unsigned char *z = CompressData( o.data(), raw, &size );
    if ( !z ) return false;
    std::vector<unsigned char> f;
    put( f, Magic, 8 );
    put( f, &raw, 1 );
    put( f, z, (size_t)size );
    MemFree( z );
    return SaveFileData( file.c_str(), f.data(), (int)f.size() );
}

bool loadCrowd( const std::string &file, CrowdFile &c )
{
    int            n = 0;
    unsigned char *d = FileExists( file.c_str() ) ? LoadFileData( file.c_str(), &n ) : nullptr;
    if ( !d ) return false;
    int raw = 0, got = 0;
    if ( n > 12 && memcmp( d, Magic, 8 ) == 0 ) memcpy( &raw, d + 8, 4 );
    unsigned char *o = raw > 0 ? DecompressData( d + 12, n - 12, &got ) : nullptr;
    UnloadFileData( d );
    if ( !o ) return false;
    Reader r{ o, o + got };
    int    head[4] = {};
    r.get( head, 4 );
    bool ok = got == raw && head[0] == CrowdBodies && head[2] == CrowdClips && head[3] == CrowdBones;
    if ( ok )
    {
        c.m_rows = head[1];
        r.get( c.m_first, CrowdClips );
        r.get( c.m_count, CrowdClips );
        r.get( c.m_length, CrowdClips );
        c.m_body.resize( (size_t)head[0] );
        for ( CrowdBodyFile &b : c.m_body )
        {
            int   m[1 + CrowdLevels] = {};
            float f[3] = {};
            r.get( m, 1 + CrowdLevels );
            r.get( f, 3 );
            if ( !r.m_ok || m[0] < 0 || m[0] > 65535 ) break;
            b.m_top = f[0], b.m_headZ = f[1], b.m_shoulder = f[2];
            b.m_v.resize( (size_t)m[0] );
            r.get( b.m_v.data(), b.m_v.size() );
            for ( int l = 0; l < CrowdLevels && r.m_ok; ++l )
            {
                b.m_i[l].resize( (size_t)std::max( 0, std::min( m[1 + l], 1 << 20 ) ) );
                r.get( b.m_i[l].data(), b.m_i[l].size() );
            }
        }
        c.m_bones.resize( (size_t)c.m_rows * CrowdBodies * CrowdBones * 12 );
        r.get( c.m_bones.data(), c.m_bones.size() );
        ok = r.m_ok;
    }
    MemFree( o );
    return ok;
}

// ---------------------------------------------------------------------------------------------------- what they wear

namespace
{

/** @brief What they wear and carry (m_thing). */
enum ThingE
{
    TH_CAP,
    TH_CAP_BACK,
    TH_SUNHAT,
    TH_BEANIE,
    TH_TOPHAT,
    TH_VEIL,
    TH_EARS,
    TH_SHADES,
    TH_SCARF,
    TH_PHONE,
    TH_CAMERA,
    TH_BINOCULARS,
    TH_CUP,
    TH_FLAG,
    TH_BANNER,
    TH_FOAM,
    TH_UMBRELLA,
    TH_COUNT
};

/** @brief What the hands hold (Fan::m_item). */
enum ItemE
{
    IT_NONE,
    IT_PHONE,
    IT_CAMERA,
    IT_BINOCULARS,
    IT_CUP,
    IT_FLAG,
    IT_BANNER,
    IT_FOAM,
    IT_UMBRELLA
};

/** @brief Builds a thing on one bone: round shapes with smooth normals. */
struct ThingBuilder
{
    std::vector<CrowdVertex>    m_v;
    std::vector<unsigned short> m_i;
    int                         m_bone = CROWD_HAT;

    int vert( Vector3 p, Vector3 n, Color c, int role )
    {
        n = Vector3Normalize( n );
        CrowdVertex v = {};
        v.m_pos[0] = p.x, v.m_pos[1] = p.y, v.m_pos[2] = p.z;
        v.m_nrm[0] = (signed char)( n.x * 127 ), v.m_nrm[1] = (signed char)( n.y * 127 ), v.m_nrm[2] = (signed char)( n.z * 127 );
        v.m_col[0] = c.r, v.m_col[1] = c.g, v.m_col[2] = c.b, v.m_col[3] = (unsigned char)role;
        v.m_ids[0] = (unsigned char)m_bone;
        v.m_wts[0] = 255;
        m_v.push_back( v );
        return (int)m_v.size() - 1;
    }
    void tri( int a, int b, int c ) { m_i.insert( m_i.end(), { (unsigned short)a, (unsigned short)b, (unsigned short)c } ); }

    /**
     * @brief A lathe: a profile of (radius, height) turned round an axis through 'at'.
     * @param[in] at    a point of the axis
     * @param[in] ax    the axis
     * @param[in] p     the profile, bottom to top (outside to the right of its way)
     * @param[in] seg   segments round
     * @param[in] c     colour (tinted roles: 170 grey is the instance's own)
     * @param[in] role  CrowdRoleE
     * @param[in] sx    how wide across x against z
     */
    void lathe( Vector3 at, Vector3 ax, const std::vector<Vector2> &p, int seg, Color c, int role, float sx = 1.0f, float sz = 1.0f )
    {
        ax = Vector3Normalize( ax );
        Vector3 u = std::fabs( ax.y ) > 0.9f ? Vector3{ 1, 0, 0 } : Vector3Normalize( Vector3CrossProduct( { 0, 1, 0 }, ax ) );
        Vector3 w = Vector3CrossProduct( ax, u );
        for ( size_t k = 0; k + 1 < p.size(); ++k )
        {
            // Each band has its own vertices; along the profile its normal turns only where it bends softly.
            auto slope = [&]( size_t a ) {
                Vector2 d = { p[a + 1].x - p[a].x, p[a + 1].y - p[a].y };
                float   l = std::max( 1e-6f, std::hypot( d.x, d.y ) );
                return Vector2{ d.y / l, -d.x / l };
            };
            Vector2 s = slope( k ), s0 = s, s1 = s;
            if ( k > 0 )
            {
                Vector2 q = slope( k - 1 );
                if ( q.x * s.x + q.y * s.y > 0.5f ) s0 = { q.x + s.x, q.y + s.y };
            }
            if ( k + 2 < p.size() )
            {
                Vector2 q = slope( k + 1 );
                if ( q.x * s.x + q.y * s.y > 0.5f ) s1 = { q.x + s.x, q.y + s.y };
            }
            int first = (int)m_v.size();
            for ( int j = 0; j <= seg; ++j )
            {
                float   a = j * 2.0f * Pi / seg;
                Vector3 out = Vector3Add( Vector3Scale( u, std::cos( a ) ), Vector3Scale( w, std::sin( a ) ) );
                auto    put = [&]( Vector2 q, Vector2 n ) {
                    Vector3 x = Vector3Add( at, Vector3Add( Vector3Scale( out, q.x ), Vector3Scale( ax, q.y ) ) );
                    x.x = at.x + ( x.x - at.x ) * sx, x.z = at.z + ( x.z - at.z ) * sz;
                    vert( x, Vector3Add( Vector3Scale( out, n.x ), Vector3Scale( ax, n.y ) ), c, role );
                };
                put( p[k], s0 );
                put( p[k + 1], s1 );
            }
            for ( int j = 0; j < seg; ++j )
            {
                int a = first + j * 2;
                if ( p[k].x > 1e-5f ) tri( a, a + 1, a + 2 );
                if ( p[k + 1].x > 1e-5f ) tri( a + 1, a + 3, a + 2 );
            }
        }
    }

    /** @brief A box with flat sides. */
    void box( Vector3 c, Vector3 h, Color col, int role )
    {
        for ( int a = 0; a < 3; ++a )
            for ( float s : { -1.0f, 1.0f } )
            {
                Vector3 n = a == 0 ? Vector3{ s, 0, 0 } : a == 1 ? Vector3{ 0, s, 0 } : Vector3{ 0, 0, s };
                Vector3 u = a == 0 ? Vector3{ 0, h.y, 0 } : Vector3{ h.x, 0, 0 }, w = a == 2 ? Vector3{ 0, h.y, 0 } : Vector3{ 0, 0, h.z };
                Vector3 m = Vector3Add( c, { n.x * h.x, n.y * h.y, n.z * h.z } );
                int     i = vert( Vector3Subtract( Vector3Subtract( m, u ), w ), n, col, role );
                vert( Vector3Subtract( Vector3Add( m, u ), w ), n, col, role );
                vert( Vector3Add( Vector3Add( m, u ), w ), n, col, role );
                vert( Vector3Add( Vector3Subtract( m, u ), w ), n, col, role );
                tri( i, i + 1, i + 2 );
                tri( i, i + 2, i + 3 );
            }
    }

    /** @brief A surface over a grid: at( u, v ) gives the point. */
    template <class At> void sheet( int nu, int nv, At at, Color c, int role, bool uv = false )
    {
        int first = (int)m_v.size();
        for ( int j = 0; j <= nv; ++j )
            for ( int i = 0; i <= nu; ++i )
            {
                float   u = (float)i / nu, v = (float)j / nv, e = 0.01f;
                Vector3 du = Vector3Subtract( at( u + e, v ), at( u - e, v ) ), dv = Vector3Subtract( at( u, v + e ), at( u, v - e ) );
                Color   k = uv ? Color{ (unsigned char)( u * 255 ), (unsigned char)( v * 255 ), 0, 255 } : c;
                vert( at( u, v ), Vector3CrossProduct( du, dv ), k, role );
            }
        for ( int j = 0; j < nv; ++j )
            for ( int i = 0; i < nu; ++i )
            {
                int a = first + j * ( nu + 1 ) + i;
                tri( a, a + 1, a + nu + 2 );
                tri( a, a + nu + 2, a + nu + 1 );
            }
    }
};

const Color Mean = { 170, 170, 170, 255 };   ///< the instance's own colour, neither darker nor brighter

Color grey( int v ) { return { (unsigned char)v, (unsigned char)v, (unsigned char)v, 255 }; }

/** @brief Builds one of the things. */
void buildThing( ThingBuilder &b, int kind )
{
    const Vector3 up = { 0, 1, 0 };
    auto          crown = [&]( float r, float h, float low, Color c, int role, int seg ) {
        // A dome over the skull: from 'low' under its top to h over it.
        std::vector<Vector2> p;
        for ( int k = 0; k <= 5; ++k )
        {
            float a = k * Pi / 10;
            p.push_back( { r * std::cos( a ), low + ( h - low ) * std::sin( a ) } );
        }
        b.lathe( { 0, 0, 0 }, up, p, seg, c, role, 0.90f, 1.10f );
    };
    switch ( kind )
    {
    case TH_CAP:
    case TH_CAP_BACK:
    {
        crown( 0.097f, 0.022f, -0.072f, Mean, CROWD_TOP, 14 );
        float way = kind == TH_CAP ? -1.0f : 1.0f;   // the peak to the front, or a boy's to the back
        for ( float side : { 0.0f, -0.006f } )
            b.sheet( 6, 2, [&]( float u, float v ) {
                float a = ( u - 0.5f ) * 2.2f, r = 0.092f + 0.082f * v * std::cos( a * 0.9f );
                return Vector3{ std::sin( a ) * r * 0.95f, -0.064f + side - 0.030f * v - 0.012f * std::fabs( std::sin( a ) ), way * ( std::cos( a ) * r * 1.08f ) };
            }, side < 0 ? grey( 120 ) : Mean, CROWD_ACCENT );
        b.lathe( { 0, 0.018f, 0 }, up, { { 0.010f, 0 }, { 0.008f, 0.008f }, { 0, 0.010f } }, 6, Mean, CROWD_ACCENT );
        break;
    }
    case TH_SUNHAT:
        b.lathe( { 0, 0, 0 }, up, { { 0.105f, -0.070f }, { 0.185f, -0.088f }, { 0.186f, -0.084f }, { 0.104f, -0.060f }, { 0.098f, 0.005f }, { 0.080f, 0.026f }, { 0, 0.030f } }, 18,
                 Mean, CROWD_TOP, 0.92f, 1.10f );
        b.lathe( { 0, 0, 0 }, up, { { 0.1055f, -0.062f }, { 0.1035f, -0.034f } }, 18, Mean, CROWD_ACCENT, 0.93f, 1.11f );
        break;
    case TH_BEANIE:
        crown( 0.099f, 0.030f, -0.085f, Mean, CROWD_TOP, 14 );
        b.lathe( { 0, 0, 0 }, up, { { 0.100f, -0.094f }, { 0.107f, -0.090f }, { 0.106f, -0.058f }, { 0.099f, -0.054f } }, 14, Mean, CROWD_ACCENT, 0.90f, 1.10f );
        break;
    case TH_TOPHAT:
        b.lathe( { 0, 0, 0 }, up, { { 0.100f, -0.062f }, { 0.150f, -0.052f }, { 0.152f, -0.046f }, { 0.099f, -0.052f }, { 0.094f, 0.02f }, { 0.099f, 0.120f }, { 0, 0.122f } }, 18, Mean,
                 CROWD_TOP, 0.94f, 1.10f );
        b.lathe( { 0, 0, 0 }, up, { { 0.0985f, -0.052f }, { 0.0965f, -0.022f } }, 18, Mean, CROWD_ACCENT, 0.95f, 1.11f );
        break;
    case TH_VEIL:
        b.lathe( { 0, 0, 0 }, up, { { 0.092f, -0.040f }, { 0.165f, -0.058f }, { 0.166f, -0.052f }, { 0.090f, -0.030f }, { 0.080f, 0.022f }, { 0, 0.028f } }, 18, Mean, CROWD_TOP, 0.94f, 1.08f );
        // The veil over the brow, a hand wide.
        b.sheet( 8, 2, [&]( float u, float v ) {
            float a = ( u - 0.5f ) * 2.6f, r = 0.112f + 0.012f * v;
            return Vector3{ std::sin( a ) * r * 0.92f, -0.045f - 0.085f * v, -std::cos( a ) * r * 1.12f };
        }, grey( 120 ), CROWD_TOP );
        break;
    case TH_EARS:
    {
        for ( float s : { -1.0f, 1.0f } )
        {
            b.lathe( { s * 0.070f, -0.125f, 0.008f }, { s, 0, 0 }, { { 0.030f, 0.0f }, { 0.040f, 0.006f }, { 0.040f, 0.030f }, { 0.028f, 0.040f }, { 0, 0.041f } }, 12, Mean, CROWD_TOP );
            b.lathe( { s * 0.066f, -0.125f, 0.008f }, { s, 0, 0 }, { { 0.036f, 0.0f }, { 0.036f, 0.010f } }, 12, grey( 40 ), CROWD_KEEP );
        }
        // The band over the head.
        b.sheet( 10, 1, [&]( float u, float v ) {
            float a = u * Pi;
            return Vector3{ -std::cos( a ) * 0.100f, -0.110f + std::sin( a ) * 0.135f, 0.004f + ( v - 0.5f ) * 0.026f };
        }, grey( 34 ), CROWD_KEEP );
        break;
    }
    case TH_SHADES:
        for ( float s : { -1.0f, 1.0f } )
        {
            b.sheet( 3, 2, [&]( float u, float v ) {
                float a = ( u - 0.5f ) * 0.9f;
                float x = s * 0.034f + std::sin( a ) * 0.052f;
                return Vector3{ x, -0.090f - v * 0.036f + 0.004f * std::cos( u * 6.2832f ), -0.121f + 5.5f * x * x };
            }, grey( 16 ), CROWD_KEEP );
            b.box( { s * 0.074f, -0.096f, -0.038f }, { 0.002f, 0.004f, 0.056f }, grey( 26 ), CROWD_KEEP );
        }
        b.box( { 0, -0.096f, -0.121f }, { 0.012f, 0.003f, 0.002f }, grey( 26 ), CROWD_KEEP );
        break;
    case TH_SCARF:
        b.m_bone = CROWD_NECK;
        // Round the neck, both ends hanging down the chest.
        b.lathe( { 0, 0.045f, -0.012f }, { 0, 1, 0.25f }, { { 0.062f, -0.030f }, { 0.090f, -0.018f }, { 0.092f, 0.010f }, { 0.072f, 0.032f }, { 0.060f, 0.030f } }, 14, Mean, CROWD_TOP );
        for ( float s : { -1.0f, 1.0f } )
            for ( int k = 0; k < 4; ++k )
                b.box( { s * 0.045f, -0.02f - k * 0.075f, -0.118f - 0.012f * k + 0.004f * k * k }, { 0.036f, 0.039f, 0.010f }, Mean, k % 2 ? CROWD_ACCENT : CROWD_TOP );
        break;
    case TH_PHONE:
        b.m_bone = CROWD_UP;
        b.box( { 0, 0.03f, 0 }, { 0.076f, 0.038f, 0.005f }, grey( 24 ), CROWD_KEEP );
        b.box( { 0, 0.03f, 0.0052f }, { 0.071f, 0.034f, 0.0006f }, { 120, 170, 220, 255 }, CROWD_KEEP );
        break;
    case TH_CAMERA:
        b.m_bone = CROWD_UP;
        b.box( { 0, 0.03f, 0 }, { 0.068f, 0.045f, 0.030f }, grey( 28 ), CROWD_KEEP );
        b.box( { 0, 0.085f, 0 }, { 0.024f, 0.014f, 0.022f }, grey( 34 ), CROWD_KEEP );
        b.lathe( { 0, 0.03f, -0.028f }, { 0, 0, -1 }, { { 0.036f, 0 }, { 0.036f, 0.060f }, { 0.044f, 0.066f }, { 0.044f, 0.150f }, { 0.036f, 0.152f }, { 0, 0.140f } }, 14, grey( 40 ), CROWD_KEEP );
        break;
    case TH_BINOCULARS:
        b.m_bone = CROWD_UP;
        for ( float s : { -1.0f, 1.0f } )
            b.lathe( { s * 0.034f, 0.03f, 0.045f }, { 0, 0, -1 }, { { 0.016f, 0 }, { 0.018f, 0.045f }, { 0.030f, 0.075f }, { 0.031f, 0.130f }, { 0, 0.122f } }, 12, grey( 34 ), CROWD_KEEP );
        b.box( { 0, 0.03f, 0 }, { 0.022f, 0.012f, 0.026f }, grey( 28 ), CROWD_KEEP );
        break;
    case TH_CUP:
        b.m_bone = CROWD_UP;
        b.lathe( { 0, -0.05f, -0.02f }, up, { { 0, 0 }, { 0.030f, 0 }, { 0.040f, 0.120f }, { 0.036f, 0.118f }, { 0, 0.105f } }, 12, Mean, CROWD_TOP );
        break;
    case TH_FLAG:
        b.m_bone = CROWD_FORE;
        b.lathe( { 0, -0.18f, 0 }, up, { { 0.011f, 0 }, { 0.011f, 1.18f }, { 0.018f, 1.19f }, { 0, 1.22f } }, 6, { 110, 84, 52, 255 }, CROWD_KEEP );
        b.sheet( 8, 4, []( float u, float v ) { return Vector3{ 0.012f + u * 0.72f, 0.50f + v * 0.48f, 0 }; }, WHITE, CROWD_CLOTH, true );
        break;
    case TH_BANNER:
        b.m_bone = CROWD_FORE;
        b.sheet( 14, 3, []( float u, float v ) { return Vector3{ u - 0.5f, -0.40f + v * 0.42f, 0 }; }, WHITE, CROWD_CLOTH, true );
        break;
    case TH_FOAM:
        // A foam hand with its finger up.
        b.m_bone = CROWD_FORE;
        b.box( { 0, 0.13f, 0 }, { 0.105f, 0.115f, 0.030f }, Mean, CROWD_TOP );
        b.lathe( { -0.055f, 0.24f, 0 }, up, { { 0.045f, 0 }, { 0.043f, 0.20f }, { 0.028f, 0.235f }, { 0, 0.245f } }, 10, Mean, CROWD_TOP, 1.0f, 0.68f );
        for ( int k = 0; k < 3; ++k ) b.lathe( { 0.005f + k * 0.040f, 0.225f, 0 }, up, { { 0.022f, 0 }, { 0.021f, 0.030f }, { 0, 0.046f } }, 8, Mean, CROWD_TOP, 1.0f, 1.2f );
        b.lathe( { 0.095f, 0.11f, 0 }, { 0.75f, 1, 0 }, { { 0.030f, 0 }, { 0.028f, 0.085f }, { 0, 0.105f } }, 8, Mean, CROWD_TOP );
        b.box( { 0, 0.12f, -0.0305f }, { 0.050f, 0.012f, 0.001f }, Mean, CROWD_ACCENT );
        b.box( { 0, 0.155f, -0.0305f }, { 0.065f, 0.012f, 0.001f }, Mean, CROWD_ACCENT );
        break;
    case TH_UMBRELLA:
        b.m_bone = CROWD_UP;
        b.lathe( { 0, -0.16f, 0 }, up, { { 0.010f, 0 }, { 0.010f, 1.18f } }, 6, grey( 60 ), CROWD_KEEP );
        // Eight panels, sagging between the ribs, every other one in the second colour.
        for ( int k = 0; k < 8; ++k )
            b.sheet( 3, 4, [&]( float u, float v ) {
                float a = ( k + u ) * Pi / 4, r = 0.56f * v, sag = 0.05f * v * std::sin( u * Pi );
                float rim = 1.0f - 0.045f * std::sin( u * Pi ) * v;
                return Vector3{ std::cos( a ) * r * rim, 1.04f - 0.27f * v * v - sag, std::sin( a ) * r * rim };
            }, Mean, k % 2 ? CROWD_ACCENT : CROWD_TOP );
        b.lathe( { 0, 1.03f, 0 }, up, { { 0.012f, 0 }, { 0.006f, 0.05f }, { 0, 0.055f } }, 6, grey( 60 ), CROWD_KEEP );
        break;
    default: break;
    }
}

void colour( unsigned char out[4], Color c, int a )
{
    out[0] = c.r, out[1] = c.g, out[2] = c.b, out[3] = (unsigned char)std::clamp( a, 0, 255 );
}

}   // namespace

// ---------------------------------------------------------------------------------------------------- the people

Crowd &crowd()
{
    static Crowd c;
    return c;
}

namespace
{

/** @brief A mesh's buffers: the vertices, a list of triangles for each level. */
void upload( unsigned &vao, unsigned &vbo, unsigned *ebo, int *n, const std::vector<CrowdVertex> &v, const std::vector<unsigned short> *i, int levels )
{
    vao = rlLoadVertexArray();
    rlEnableVertexArray( vao );
    vbo = rlLoadVertexBuffer( v.data(), (int)( v.size() * sizeof( CrowdVertex ) ), false );
    const int st = sizeof( CrowdVertex );
    rlSetVertexAttribute( 0, 3, RL_FLOAT, false, st, (int)offsetof( CrowdVertex, m_pos ) );
    rlSetVertexAttribute( 1, 3, 0x1400 /* GL_BYTE */, true, st, (int)offsetof( CrowdVertex, m_nrm ) );
    rlSetVertexAttribute( 2, 4, RL_UNSIGNED_BYTE, true, st, (int)offsetof( CrowdVertex, m_col ) );
    rlSetVertexAttribute( 3, 4, RL_UNSIGNED_BYTE, false, st, (int)offsetof( CrowdVertex, m_ids ) );
    rlSetVertexAttribute( 4, 4, RL_UNSIGNED_BYTE, true, st, (int)offsetof( CrowdVertex, m_wts ) );
    for ( int a = 0; a < 5; ++a ) rlEnableVertexAttribute( a );
    for ( int l = 0; l < levels; ++l )
    {
        n[l] = (int)i[l].size();
        ebo[l] = rlLoadVertexBufferElement( i[l].data(), (int)( i[l].size() * sizeof( unsigned short ) ), false );
    }
    rlDisableVertexArray();
    rlDisableVertexBuffer();
    rlDisableVertexBufferElement();
}

}   // namespace

bool Crowd::ready()
{
    if ( m_state != 0 ) return m_state > 0;
    m_state = -1;
    std::string dir = Forge::peopleDir();
    if ( dir.empty() || !loadCrowd( dir + "/crowd.bin", m_file ) ) return false;
    for ( int k = 0; k < CrowdBodies; ++k )
    {
        GpuMesh &g = m_mesh[k];
        CrowdBodyFile &b = m_file.m_body[(size_t)k];
        upload( g.m_vao, g.m_vbo, g.m_ebo, g.m_n, b.m_v, b.m_i, CrowdLevels );
        b.m_v = {};
        for ( auto &i : b.m_i ) i = {};
    }
    things();
    m_texH = m_file.m_rows * CrowdBodies;
    m_tex = rlLoadTexture( m_file.m_bones.data(), CrowdBones * 3, m_texH, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1 );
    rlTextureParameters( m_tex, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_LINEAR );
    rlTextureParameters( m_tex, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_LINEAR );
    rlTextureParameters( m_tex, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_CLAMP );
    rlTextureParameters( m_tex, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP );
    m_file.m_bones = {};
    // The digits of the shirts, flags and banners: the game's font, drawn fat.
    {
        Image img = GenImageColor( 400, 64, BLACK );
        Font  f = LoadFontEx( ( dir + "/../../fonts/Barlow-Regular.ttf" ).c_str(), 64, nullptr, 0 );
        for ( int d = 0; d < 10; ++d )
        {
            const char  *t = TextFormat( "%d", d );
            const float  size = 80.0f, w = MeasureTextEx( f, t, size, 0 ).x;
            for ( int k = 0; k < 12; ++k )
                ImageDrawTextEx( &img, f, t, { d * 40 + 20 - w * 0.5f + 2.4f * std::cos( k * Pi / 6 ), -9.0f + 2.4f * std::sin( k * Pi / 6 ) }, size, 0, WHITE );
        }
        UnloadFont( f );
        ImageFormat( &img, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE );
        m_digits = rlLoadTexture( img.data, img.width, img.height, img.format, 1 );
        rlTextureParameters( m_digits, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_LINEAR );
        rlTextureParameters( m_digits, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_LINEAR );
        UnloadImage( img );
    }
    m_rng.seed( 77 );
    m_state = m_tex ? 1 : -1;
    return m_state > 0;
}

void Crowd::things()
{
    m_thing.resize( TH_COUNT );
    for ( int k = 0; k < TH_COUNT; ++k )
    {
        ThingBuilder b;
        buildThing( b, k );
        upload( m_thing[(size_t)k].m_vao, m_thing[(size_t)k].m_vbo, m_thing[(size_t)k].m_ebo, m_thing[(size_t)k].m_n, b.m_v, &b.m_i, 1 );
    }
}

void Crowd::unload()
{
    auto drop = []( GpuMesh &g ) {
        if ( g.m_vao ) rlUnloadVertexArray( g.m_vao );
        if ( g.m_vbo ) rlUnloadVertexBuffer( g.m_vbo );
        for ( unsigned e : g.m_ebo )
            if ( e ) rlUnloadVertexBuffer( e );
        g = GpuMesh();
    };
    for ( GpuMesh &g : m_mesh ) drop( g );
    for ( GpuMesh &g : m_thing ) drop( g );
    m_thing.clear();
    if ( m_tex ) rlUnloadTexture( m_tex );
    if ( m_digits ) rlUnloadTexture( m_digits );
    if ( m_vbo ) rlUnloadVertexBuffer( m_vbo );
    m_tex = m_digits = m_vbo = 0;
    m_room = 0;
    m_state = 0;
    m_file = CrowdFile();
}

void Crowd::use( const void *who )
{
    m_now = &m_sets[who];
}

void Crowd::forget( const void *who )
{
    auto it = m_sets.find( who );
    if ( !who || it == m_sets.end() ) return;
    if ( m_now == &it->second ) m_now = &m_sets[nullptr];
    m_sets.erase( it );
}

void Crowd::clear()
{
    m_now->m_fans.clear();
    m_now->m_stands.clear();
}

void Crowd::dress( Fan &f, const CrowdSeatSpot &s, Rng &r )
{
    static const Color skins[] = { { 202, 152, 122, 255 }, { 188, 134, 102, 255 }, { 210, 164, 138, 255 }, { 164, 110, 78, 255 },
                                   { 116, 72, 48, 255 },   { 72, 45, 32, 255 } };
    static const Color hairs[] = { { 30, 24, 20, 255 },    { 66, 46, 30, 255 },    { 110, 78, 46, 255 }, { 196, 164, 98, 255 },
                                   { 100, 100, 104, 255 }, { 138, 60, 28, 255 },   { 24, 22, 24, 255 } };
    static const Color casual[] = { { 58, 74, 106, 255 },  { 112, 112, 114, 255 }, { 30, 32, 36, 255 },  { 90, 96, 62, 255 },
                                    { 214, 212, 204, 255 }, { 168, 44, 38, 255 },  { 214, 176, 48, 255 }, { 100, 140, 178, 255 },
                                    { 54, 112, 76, 255 },   { 122, 58, 106, 255 }, { 206, 98, 34, 255 },  { 36, 100, 116, 255 } };
    static const Color denim[] = { { 58, 82, 118, 255 }, { 40, 52, 78, 255 }, { 92, 116, 146, 255 }, { 30, 32, 38, 255 },
                                   { 84, 78, 70, 255 },  { 142, 126, 96, 255 }, { 66, 70, 58, 255 } };
    static const Color leather[] = { { 26, 24, 26, 255 }, { 62, 38, 26, 255 }, { 92, 54, 32, 255 }, { 30, 32, 40, 255 } };
    static const Color blacks[] = { { 20, 18, 22, 255 }, { 28, 26, 30, 255 }, { 34, 30, 34, 255 } };
    static const Color brollies[] = { { 168, 30, 32, 255 }, { 34, 56, 100, 255 }, { 218, 178, 48, 255 }, { 38, 96, 62, 255 }, { 226, 222, 210, 255 } };
    auto pick = [&]( const auto &a ) { return a[r.below( (int)( sizeof a / sizeof a[0] ) )]; };
    auto team = [&]() { return s.m_teams > 0 ? s.m_team[r.below( s.m_teams )] : pick( casual ); };
    f.m_calm = s.m_mourner;
    f.m_seated = s.m_seated;
    bool female = r.chance( 0.42f );
    f.m_body = s.m_mourner ? ( female ? 10 : 9 ) : female ? 5 + r.below( 4 ) : r.below( 5 );
    f.m_scale = r.range( 0.94f, 1.05f );
    if ( !s.m_seated && !s.m_mourner && r.chance( 0.05f ) )
    {
        f.m_scale = r.range( 0.68f, 0.82f );   // a child, in a T-shirt
        f.m_body = r.chance( 0.5f ) ? 0 : 5;
    }
    f.m_eager = r.unit();
    bool  jacket = f.m_body == 3 || f.m_body == 8, fan = r.chance( 0.55f );
    Color top = s.m_mourner ? pick( blacks ) : jacket ? ( r.chance( 0.6f ) ? pick( leather ) : pick( denim ) ) : fan ? team() : pick( casual );
    Color accent = fan ? team() : pick( casual );
    if ( !s.m_mourner && std::abs( top.r - accent.r ) + std::abs( top.g - accent.g ) + std::abs( top.b - accent.b ) < 90 )
        accent = top.r + top.g + top.b > 330 ? Color{ 28, 28, 32, 255 } : Color{ 226, 222, 210, 255 };
    Color legs = s.m_mourner ? pick( blacks ) : pick( denim );
    int   pattern = 0, shine = 0;
    if ( jacket ) pattern = 9, shine = top.b < 60 ? 110 : 10;
    else if ( f.m_body == 2 ) pattern = r.chance( 0.7f ) ? 8 : 0;   // the checked shirt
    else if ( !s.m_mourner && f.m_body != 4 )
        pattern = fan ? ( r.chance( 0.4f ) ? 7 : 1 + r.below( 6 ) ) : r.chance( 0.5f ) ? 0 : 1 + r.below( 6 );
    int number = 1 + r.below( 99 );
    // The hat: a cap most of all; a mourner's top hat or veil.
    float h = r.unit();
    bool  longHair = f.m_body == 6 || f.m_body == 7 || f.m_body == 8;
    if ( s.m_mourner ) f.m_hat = h < 0.55f ? ( female ? 1 + TH_VEIL : 1 + TH_TOPHAT ) : 0;
    else if ( h < ( longHair ? 0.18f : 0.38f ) ) f.m_hat = 1 + ( r.chance( 0.2f ) ? TH_CAP_BACK : TH_CAP );
    else if ( h < 0.46f ) f.m_hat = 1 + TH_SUNHAT;
    else if ( h < 0.52f ) f.m_hat = 1 + TH_BEANIE;
    f.m_hatColor = s.m_mourner ? blacks[0] : r.chance( 0.6f ) ? team() : pick( casual );
    f.m_hatColor2 = s.m_mourner ? Color{ 60, 20, 24, 255 } : r.chance( 0.5f ) ? f.m_hatColor : team();
    if ( f.m_hat == 1 + TH_SUNHAT && r.chance( 0.6f ) ) f.m_hatColor = { 206, 184, 138, 255 };
    f.m_ears = !s.m_mourner && f.m_hat != 1 + TH_SUNHAT && r.chance( 0.17f );
    f.m_shades = !s.m_mourner && r.chance( 0.22f );
    f.m_scarf = !s.m_mourner && fan && f.m_body != 2 && r.chance( 0.14f );
    // What the hands hold.
    float i = r.unit();
    if ( s.m_umbrella ) f.m_item = IT_UMBRELLA;
    else if ( s.m_mourner ) f.m_item = IT_NONE;
    else if ( s.m_flag ) f.m_item = IT_FLAG;
    else if ( i < 0.10f ) f.m_item = IT_PHONE;
    else if ( i < 0.14f ) f.m_item = IT_CAMERA;
    else if ( i < 0.18f ) f.m_item = IT_BINOCULARS;
    else if ( i < 0.27f ) f.m_item = IT_CUP;
    else if ( i < 0.31f ) f.m_item = IT_FOAM;
    else if ( i < 0.34f && !s.m_seated ) f.m_item = IT_BANNER;
    f.m_itemColor = f.m_item == IT_UMBRELLA ? ( s.m_mourner ? Color{ 16, 16, 18, 255 } : pick( brollies ) ) : f.m_item == IT_CUP ? ( r.chance( 0.5f ) ? Color{ 200, 40, 36, 255 } : Color{ 226, 224, 216, 255 } ) : team();
    f.m_itemColor2 = f.m_item == IT_UMBRELLA ? ( s.m_mourner ? Color{ 22, 22, 26, 255 } : r.chance( 0.5f ) ? Color{ 226, 222, 210, 255 } : f.m_itemColor ) : f.m_itemColor.r + f.m_itemColor.g + f.m_itemColor.b > 360 ? Color{ 24, 24, 28, 255 } : Color{ 232, 228, 214, 255 };
    f.m_cloth = f.m_item == IT_BANNER ? 4 : r.below( 4 );
    float stout = clampf( r.range( -0.5f, 1.0f ), 0.0f, 1.0f );
    colour( f.m_look.m_top, top, pattern );
    colour( f.m_look.m_accent, accent, (int)( stout * 255 ) );
    colour( f.m_look.m_legs, legs, f.m_hat || f.m_ears ? 255 : 0 );
    colour( f.m_look.m_hair, s.m_mourner && r.chance( 0.5f ) ? hairs[4] : pick( hairs ), number );
    colour( f.m_look.m_skin, r.chance( 0.62f ) ? skins[r.below( 3 )] : pick( skins ), shine );
}

int Crowd::add( const std::vector<CrowdSeatSpot> &seats, const Matrix &xf, bool group )
{
    Stand st;
    st.m_first = (int)m_now->m_fans.size();
    st.m_group = group;
    st.m_at = { xf.m12, xf.m14 };
    st.m_ola = m_rng.range( 6.0f, 26.0f );
    float   size = std::sqrt( xf.m0 * xf.m0 + xf.m1 * xf.m1 + xf.m2 * xf.m2 );
    Vector3 along = Vector3Scale( { xf.m0, xf.m1, xf.m2 }, 1.0f / std::max( 1e-3f, size ) );
    for ( const CrowdSeatSpot &s : seats )
    {
        Rng r;
        r.seed( s.m_seed * 7919u + (uint32_t)( std::fabs( xf.m12 ) * 13 ) + (uint32_t)( std::fabs( xf.m14 ) * 29 ) + 11u );
        r.next();
        Fan f;
        f.m_stand = (int)m_now->m_stands.size();
        f.m_at = Vector3Transform( s.m_at, xf );
        Vector3 nose = Vector3Subtract( Vector3Transform( Vector3Add( s.m_at, { std::sin( s.m_yaw ), 0, -std::cos( s.m_yaw ) } ), xf ), f.m_at );
        f.m_yaw = std::atan2( nose.x, -nose.z );
        f.m_seed = r.unit();
        dress( f, s, r );
        f.m_scale *= size;
        f.m_along = Vector3DotProduct( Vector3Subtract( f.m_at, { xf.m12, xf.m13, xf.m14 } ), along );
        st.m_r = std::max( st.m_r, len( sub( Vector2{ f.m_at.x, f.m_at.z }, st.m_at ) ) + 1.0f );
        f.m_clip = f.m_was = f.m_seated ? CrowdClip::SIT : f.m_calm ? CrowdClip::MOURN : CrowdClip::STAND;
        f.m_t = r.range( 0.0f, 20.0f );
        f.m_hold = r.range( 0.0f, 1.5f );
        m_now->m_fans.push_back( f );
    }
    st.m_count = (int)m_now->m_fans.size() - st.m_first;
    st.m_half = st.m_r;
    m_now->m_stands.push_back( st );
    return (int)m_now->m_stands.size() - 1;
}

void Crowd::setGroup( int g, Vector3 shift, bool scared )
{
    if ( g < 0 || g >= (int)m_now->m_stands.size() ) return;
    m_now->m_stands[(size_t)g].m_shift = shift;
    m_now->m_stands[(size_t)g].m_scared = scared;
}

void Crowd::heads( int stand, std::vector<Vector3> &out ) const
{
    out.clear();
    if ( stand < 0 || stand >= (int)m_now->m_stands.size() ) return;
    const Stand &s = m_now->m_stands[(size_t)stand];
    for ( int k = s.m_first; k < s.m_first + s.m_count; ++k )
        if ( !m_now->m_fans[(size_t)k].m_calm ) out.push_back( Vector3Add( m_now->m_fans[(size_t)k].m_at, { 0, m_now->m_fans[(size_t)k].m_seated ? 1.25f : 1.6f, 0 } ) );
}

void Crowd::play( Fan &f, CrowdClip c, Rng &r )
{
    if ( f.m_clip == c ) return;
    f.m_was = f.m_clip;
    f.m_wasT = f.m_t;
    f.m_clip = c;
    f.m_t = c == CrowdClip::OLA ? 0.0f : r.range( 0.0f, 10.0f );
    f.m_fade = 0;
}

void Crowd::update( const World *w, float joy, float dt, Vector2 focus, float reach )
{
    if ( m_state <= 0 ) return;
    m_time += dt;
    struct Near
    {
        Vector2 m_at;
        float   m_fast;
    };
    Near cars[16];
    int  n = 0;
    if ( w )
        for ( const Car &c : w->m_cars )
            if ( !c.m_wrecked && n < 16 ) cars[n++] = { c.m_pos, clampf( ( len( c.m_vel ) - 5.0f ) / 18.0f, 0.0f, 1.0f ) };
    for ( Stand &s : m_now->m_stands )
    {
        if ( dist2( s.m_at, focus ) > ( reach + s.m_r ) * ( reach + s.m_r ) ) continue;
        // The wave: every half a minute or so from one end of a stand to the other.
        if ( !s.m_group && s.m_count > 60 )
        {
            if ( s.m_front < s.m_half + 4.0f ) s.m_front += dt * 11.0f;
            else if ( ( s.m_ola -= dt ) <= 0 )
            {
                s.m_front = -s.m_half - 4.0f;
                s.m_ola = m_rng.range( 24.0f, 48.0f );
            }
        }
        for ( int k = s.m_first; k < s.m_first + s.m_count; ++k )
        {
            Fan  &f = m_now->m_fans[(size_t)k];
            float speed = 0.92f + 0.16f * f.m_seed;
            f.m_t += dt * speed;
            f.m_wasT += dt * speed;
            f.m_fade = std::min( 1.0f, f.m_fade + dt / 0.38f );
            f.m_hold -= dt;
            f.m_ola -= dt;
            Vector2 at = { f.m_at.x, f.m_at.z };
            if ( !f.m_calm && !s.m_group && f.m_ola <= 0 && std::fabs( f.m_along - s.m_front ) < 0.9f )
            {
                play( f, CrowdClip::OLA, m_rng );
                f.m_hold = 1.45f;
                f.m_ola = 12.0f;
                continue;
            }
            // How excited: a fast car near, a finish; the eager ones first.
            float ex = joy;
            for ( int c = 0; c < n; ++c )
            {
                float d = dist2( cars[c].m_at, at );
                if ( d < 44.0f * 44.0f ) ex = std::max( ex, ( 1.0f - clampf( ( std::sqrt( d ) - 13.0f ) / 31.0f, 0.0f, 1.0f ) ) * cars[c].m_fast );
            }
            if ( s.m_scared ) ex = 1.0f;
            bool excited = !f.m_calm && ex > 0.12f + 0.5f * ( 1.0f - f.m_eager );
            bool was = ( f.m_clip >= CrowdClip::CLAP && f.m_clip <= CrowdClip::POINT ) || f.m_clip == CrowdClip::FLAG || f.m_clip == CrowdClip::BANNER_UP ||
                       f.m_clip == CrowdClip::FILM || f.m_clip == CrowdClip::SIT_CLAP || f.m_clip == CrowdClip::SIT_FILM || f.m_clip == CrowdClip::BINO;
            if ( f.m_hold > 0 && !( excited && !was && f.m_clip != CrowdClip::OLA && f.m_hold < 90.0f ) ) continue;
            CrowdClip c = CrowdClip::STAND;
            float     hold = m_rng.range( 4.0f, 12.0f ), u = m_rng.unit();
            bool      sit = f.m_seated;
            if ( f.m_calm ) c = f.m_item == IT_UMBRELLA ? ( sit ? CrowdClip::SIT_HOLD : CrowdClip::HOLD ) : sit ? ( u < 0.6f ? CrowdClip::SIT : CrowdClip::SIT_LEAN ) : CrowdClip::MOURN;
            else if ( f.m_item == IT_UMBRELLA ) c = sit && !excited ? CrowdClip::SIT_HOLD : CrowdClip::HOLD;
            else if ( excited )
            {
                // A second is enough for many of them; a few stay in their seats.
                hold = m_rng.range( 1.6f, 3.6f );
                bool stays = sit && f.m_eager < 0.25f;
                if ( f.m_item == IT_FLAG ) c = CrowdClip::FLAG;
                else if ( f.m_item == IT_BANNER ) c = CrowdClip::BANNER_UP;
                else if ( f.m_item == IT_PHONE || f.m_item == IT_CAMERA ) c = stays ? CrowdClip::SIT_FILM : CrowdClip::FILM;
                else if ( f.m_item == IT_BINOCULARS ) c = CrowdClip::BINO;
                else if ( f.m_item == IT_CUP ) c = u < 0.5f ? CrowdClip::HOLD : CrowdClip::FIST;
                else if ( f.m_item == IT_FOAM ) c = u < 0.5f ? CrowdClip::WAVE : u < 0.8f ? CrowdClip::FIST : CrowdClip::POINT;
                else if ( stays ) c = CrowdClip::SIT_CLAP;
                else c = u < 0.24f ? CrowdClip::CLAP : u < 0.48f ? CrowdClip::CHEER : u < 0.64f ? CrowdClip::JUMP : u < 0.78f ? CrowdClip::FIST : u < 0.90f ? CrowdClip::WAVE : CrowdClip::POINT;
            }
            else if ( f.m_item == IT_FLAG || f.m_item == IT_CUP ) c = sit ? CrowdClip::SIT_HOLD : CrowdClip::HOLD;
            else if ( f.m_item == IT_BANNER ) c = CrowdClip::BANNER;
            else if ( sit ) c = u < 0.40f ? CrowdClip::SIT : u < 0.68f ? CrowdClip::SIT_CHAT : u < 0.92f || f.m_item != IT_PHONE ? CrowdClip::SIT_LEAN : CrowdClip::SIT_FILM;
            else c = u < 0.42f ? CrowdClip::STAND : u < 0.70f ? CrowdClip::CHAT : u < 0.90f || f.m_item != IT_PHONE ? ( f.m_item == IT_FOAM ? CrowdClip::STAND : CrowdClip::FOLD ) : CrowdClip::CALL;
            play( f, c, m_rng );
            f.m_hold = hold;
        }
    }
}

float Crowd::row( const Fan &f, CrowdClip c, float t ) const
{
    int   k = (int)c, n = m_file.m_count[k] - 1;
    float l = m_file.m_length[k], s = c == CrowdClip::OLA ? std::min( t, l ) : std::fmod( t, l );
    return (float)( f.m_body * m_file.m_rows + m_file.m_first[k] ) + s / l * n;
}

void Crowd::drawMesh( Shader s, const GpuMesh &m, int level, const std::vector<Instance> &list, int body )
{
    if ( list.empty() || !m.m_vao || !m.m_n[level] ) return;
    int size = (int)( list.size() * sizeof( Instance ) );
    if ( (int)list.size() > m_room )
    {
        if ( m_vbo ) rlUnloadVertexBuffer( m_vbo );
        m_room = std::max( 256, (int)list.size() * 3 / 2 );
        m_vbo = rlLoadVertexBuffer( nullptr, m_room * (int)sizeof( Instance ), true );
    }
    rlUpdateVertexBuffer( m_vbo, list.data(), size, 0 );
    Vector4 head = { 0, 0, 0, 0 };
    if ( body >= 0 )
    {
        const CrowdBodyFile &b = m_file.m_body[(size_t)body];
        head = { b.m_top, b.m_headZ, b.m_shoulder, 0.05f };
    }
    SetShaderValue( s, GetShaderLocation( s, "head" ), &head, SHADER_UNIFORM_VEC4 );
    rlEnableShader( s.id );
    rlEnableVertexArray( m.m_vao );
    rlEnableVertexBuffer( m_vbo );
    const int st = sizeof( Instance );
    for ( int a = 0; a < 2; ++a ) rlSetVertexAttribute( 5 + a, 4, RL_FLOAT, false, st, a * 16 );
    for ( int a = 0; a < 5; ++a ) rlSetVertexAttribute( 7 + a, 4, RL_UNSIGNED_BYTE, true, st, 32 + a * 4 );
    for ( int a = 5; a < 12; ++a )
    {
        rlEnableVertexAttribute( a );
        rlSetVertexAttributeDivisor( a, 1 );
    }
    rlEnableVertexBufferElement( m.m_ebo[level] );
    rlDrawVertexArrayElementsInstanced( 0, m.m_n[level], nullptr, (int)list.size() );
    rlDisableVertexArray();
    rlDisableVertexBuffer();
    rlDisableVertexBufferElement();
}

void Crowd::draw( Shader lit, bool shadow, Vector3 eye, float px, Vector2 focus, float reach )
{
    if ( m_state <= 0 || m_now->m_fans.empty() ) return;
    static std::vector<Instance> body[CrowdBodies][CrowdLevels], thing[TH_COUNT];
    for ( auto &b : body )
        for ( auto &l : b ) l.clear();
    for ( auto &t : thing ) t.clear();
    rlDrawRenderBatchActive();
    const Matrix vp = MatrixMultiply( rlGetMatrixModelview(), rlGetMatrixProjection() );
    int          any = 0;
    for ( const Stand &s : m_now->m_stands )
    {
        if ( dist2( s.m_at, focus ) > ( reach + s.m_r ) * ( reach + s.m_r ) ) continue;
        for ( int k = s.m_first; k < s.m_first + s.m_count; ++k )
        {
            const Fan &f = m_now->m_fans[(size_t)k];
            Vector3    at = Vector3Add( f.m_at, s.m_shift );
            // Outside the picture (a sphere round the chest)?
            Vector3 c = { at.x, at.y + 1.1f * f.m_scale, at.z };
            float   cw = vp.m3 * c.x + vp.m7 * c.y + vp.m11 * c.z + vp.m15, r = 1.5f * f.m_scale;
            float   cx = vp.m0 * c.x + vp.m4 * c.y + vp.m8 * c.z + vp.m12, cy = vp.m1 * c.x + vp.m5 * c.y + vp.m9 * c.z + vp.m13;
            float   rx = r * std::sqrt( vp.m0 * vp.m0 + vp.m4 * vp.m4 + vp.m8 * vp.m8 ), ry = r * std::sqrt( vp.m1 * vp.m1 + vp.m5 * vp.m5 + vp.m9 * vp.m9 );
            if ( std::fabs( cx ) > cw + rx || std::fabs( cy ) > cw + ry ) continue;
            float tall = shadow ? 0.0f : 1.75f * f.m_scale * px / std::max( 1.0f, Vector3Distance( eye, c ) );
            int   level = tall > 190.0f ? 0 : tall > 62.0f ? 1 : 2;
            Instance i = f.m_look;
            i.m_place[0] = at.x, i.m_place[1] = at.y, i.m_place[2] = at.z, i.m_place[3] = f.m_yaw;
            i.m_anim[0] = row( f, f.m_clip, f.m_t );
            i.m_anim[1] = row( f, f.m_was, f.m_wasT );
            i.m_anim[2] = f.m_fade < 1.0f ? 1.0f - f.m_fade * f.m_fade * ( 3.0f - 2.0f * f.m_fade ) : 0.0f;
            i.m_anim[3] = f.m_scale;
            body[f.m_body][level].push_back( i );
            ++any;
            // What they wear and carry; the small things only near enough to be seen.
            auto wear = [&]( int t, Color a, Color b, int how, int number ) {
                Instance q = i;
                colour( q.m_top, a, how );
                colour( q.m_accent, b, 0 );
                q.m_hair[3] = (unsigned char)number;
                q.m_skin[3] = t == TH_BANNER ? 255 : 0;
                thing[t].push_back( q );
            };
            if ( f.m_hat && ( !shadow || f.m_hat == 1 + TH_TOPHAT || f.m_hat == 1 + TH_SUNHAT ) ) wear( f.m_hat - 1, f.m_hatColor, f.m_hatColor2, 0, 0 );
            if ( !shadow )
            {
                if ( f.m_ears && tall > 24.0f ) wear( TH_EARS, f.m_hatColor2, f.m_hatColor, 0, 0 );
                if ( f.m_shades && tall > 60.0f ) wear( TH_SHADES, BLACK, BLACK, 0, 0 );
                if ( f.m_scarf ) wear( TH_SCARF, f.m_itemColor, f.m_itemColor2, 0, 0 );
            }
            bool eyes = f.m_clip == CrowdClip::FILM || f.m_clip == CrowdClip::SIT_FILM || f.m_clip == CrowdClip::BINO;
            switch ( f.m_item )
            {
            case IT_PHONE:
                if ( !shadow && tall > 30.0f && ( eyes || f.m_clip == CrowdClip::CALL ) ) wear( TH_PHONE, BLACK, BLACK, 0, 0 );
                break;
            case IT_CAMERA:
                if ( !shadow && tall > 24.0f && eyes ) wear( TH_CAMERA, BLACK, BLACK, 0, 0 );
                break;
            case IT_BINOCULARS:
                if ( !shadow && tall > 24.0f && eyes ) wear( TH_BINOCULARS, BLACK, BLACK, 0, 0 );
                break;
            case IT_CUP:
                if ( !shadow && tall > 40.0f && ( f.m_clip == CrowdClip::HOLD || f.m_clip == CrowdClip::SIT_HOLD || f.m_clip == CrowdClip::FIST ) ) wear( TH_CUP, f.m_itemColor, f.m_itemColor, 0, 0 );
                break;
            case IT_FLAG: wear( TH_FLAG, f.m_itemColor, f.m_itemColor2, f.m_cloth, 1 + (int)( f.m_seed * 98 ) ); break;
            case IT_BANNER:
                if ( f.m_clip == CrowdClip::BANNER || f.m_clip == CrowdClip::BANNER_UP ) wear( TH_BANNER, f.m_itemColor, f.m_itemColor2, 4, 1 + (int)( f.m_seed * 98 ) );
                break;
            case IT_FOAM: wear( TH_FOAM, f.m_itemColor, f.m_itemColor2, 0, 0 ); break;
            case IT_UMBRELLA:
                if ( f.m_clip == CrowdClip::HOLD || f.m_clip == CrowdClip::SIT_HOLD ) wear( TH_UMBRELLA, f.m_itemColor, f.m_itemColor2, 0, 0 );
                break;
            default: break;
            }
        }
    }
    if ( !any ) return;
    float size[2] = { 1.0f / ( CrowdBones * 3 ), 1.0f / m_texH };
    int   slot = 5;
    SetShaderValue( lit, GetShaderLocation( lit, "boneSize" ), size, SHADER_UNIFORM_VEC2 );
    SetShaderValue( lit, GetShaderLocation( lit, "boneTex" ), &slot, SHADER_UNIFORM_INT );
    SetShaderValue( lit, GetShaderLocation( lit, "crowdTime" ), &m_time, SHADER_UNIFORM_FLOAT );
    rlEnableShader( lit.id );
    rlSetUniformMatrix( GetShaderLocation( lit, "viewProj" ), vp );
    rlActiveTextureSlot( slot );
    rlEnableTexture( m_tex );
    int digits = 4;
    SetShaderValue( lit, GetShaderLocation( lit, "digitTex" ), &digits, SHADER_UNIFORM_INT );
    rlActiveTextureSlot( digits );
    rlEnableTexture( m_digits );
    for ( int k = 0; k < CrowdBodies; ++k )
        for ( int l = 0; l < CrowdLevels; ++l ) drawMesh( lit, m_mesh[k], l, body[k][l], k );
    for ( int k = 0; k < TH_COUNT; ++k ) drawMesh( lit, m_thing[(size_t)k], 0, thing[k], -1 );
    rlActiveTextureSlot( slot );
    rlDisableTexture();
    rlActiveTextureSlot( digits );
    rlDisableTexture();
    rlActiveTextureSlot( 0 );
    rlDisableShader();
}

}   // namespace grave
