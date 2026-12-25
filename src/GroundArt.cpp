/**
 * @file GroundArt.cpp
 * @brief The relief stack of the ground (see GroundArt.h).
 * @author Rene Weller
 */
#include "GroundArt.h"

#include "Gpu.h"

#include <external/glad.h>
#include <raylib.h>
#include <rlgl.h>

#include <algorithm>

namespace grave
{

namespace
{

// One layer: a height over eight metres that repeats, its slope and a mark. Every noise wraps at its period.
const char *ReliefFs = R"(#version 330
in vec2 fragTexCoord;
uniform int layer;
uniform float texel;       // a point's size (m)
out vec4 finalColor;
float hash( vec2 p )
{
    vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
    p3 += dot( p3, p3.yzx + 33.33 );
    return fract( ( p3.x + p3.y ) * p3.z );
}
float vn( vec2 p, float per, float seed )
{
    vec2 i = floor( p ), f = fract( p );
    f = f * f * ( 3.0 - 2.0 * f );
    vec2 a = mod( i, per ) + seed, b = mod( i + 1.0, per ) + seed;
    return mix( mix( hash( a ), hash( vec2( b.x, a.y ) ), f.x ), mix( hash( vec2( a.x, b.y ) ), hash( b ), f.x ), f.y );
}
float fb( vec2 q, float per, float seed )   // q in tiles (0..1)
{
    float s = 0.0, a = 0.5;
    for ( int k = 0; k < 4; ++k )
    {
        s += a * vn( q * per, per, seed + 31.0 * float( k ) );
        per *= 2.0;
        a *= 0.5;
    }
    return s / 0.9375;
}
// The nearest and second nearest of scattered points: distances, the nearest one's number.
vec3 cells( vec2 q, float per, float seed, float loose )
{
    vec2 p = q * per, i = floor( p ), f = fract( p );
    float d1 = 8.0, d2 = 8.0, id = 0.0;
    for ( int y = -1; y <= 1; ++y )
        for ( int x = -1; x <= 1; ++x )
        {
            vec2 g = vec2( x, y ), c = mod( i + g, per ) + seed;
            vec2 o = 0.5 + loose * ( vec2( hash( c ), hash( c + 17.3 ) ) - 0.5 );
            float d = length( g + o - f );
            if ( d < d1 ) { d2 = d1; d1 = d; id = hash( c + 5.7 ); } else if ( d < d2 ) d2 = d;
        }
    return vec3( d1, d2, id );
}
float stones( vec2 q, float per, float seed, float share, out float id )
{
    vec3 c = cells( q, per, seed, 0.85 );
    id = fract( c.z * 7.31 );
    return c.z < share ? sqrt( max( 1.0 - c.x * c.x * 3.4, 0.0 ) ) : 0.0;
}
vec2 shape( vec2 q )      // height (about 0..1), mark
{
    float id;
    if ( layer == 0 )     // asphalt
    {
        float h = 0.40 * stones( q, 128.0, 3.0, 0.9, id ) * ( 0.6 + 0.4 * id );
        float big = stones( q, 56.0, 9.0, 0.35, id );
        h = max( h, 0.55 * big );
        float pit = smoothstep( 0.30, 0.0, cells( q, 34.0, 21.0, 0.9 ).x ) * step( 0.82, vn( q * 34.0, 34.0, 77.0 ) );
        h += 0.30 * fb( q, 12.0, 5.0 ) - 0.35 * pit;
        return vec2( h, id * step( 0.01, big ) + 0.5 * pit );
    }
    if ( layer == 1 )     // cracks
    {
        vec2  w = vec2( fb( q, 10.0, 3.0 ), fb( q, 10.0, 57.0 ) ) - 0.5;
        vec3  a = cells( q + w * 0.10, 5.0, 11.0, 0.95 ), b = cells( q + w * 0.035, 22.0, 71.0, 0.9 );
        float longs = smoothstep( 0.11, 0.0, a.y - a.x );   // a ramp: thin or wide as the shader likes
        float net = smoothstep( 0.075, 0.015, b.y - b.x );
        float slab = 0.25 * fract( b.z * 5.0 );          // the net's pieces have sunk a little, each its own way
        return vec2( 0.75 - 0.5 * net + slab, longs );
    }
    if ( layer == 2 )     // setts
    {
        float rows = 38.0, cols = 32.0;
        float r = q.y * rows + 0.18 * ( vn( q * vec2( 24.0 ), 24.0, 5.0 ) - 0.5 );
        float row = mod( floor( r ), rows ), fy = fract( r );
        float c = q.x * cols + 0.5 * mod( row, 2.0 ) + 0.22 * ( hash( vec2( row, 3.0 ) ) - 0.5 );
        float col = mod( floor( c ), cols ), fx = fract( c );
        float k = hash( vec2( col, row ) + 41.0 ), jut = 0.05 * ( hash( vec2( col, row ) + 13.0 ) - 0.5 );
        vec2  e = vec2( min( fx, 1.0 - fx ) / cols * rows, min( fy, 1.0 - fy ) );   // to the stone's edge, square
        float in2 = min( e.x, e.y ) - 0.07 - abs( jut ) - 0.05 * vn( q * 160.0, 160.0, 8.0 );
        float round2 = length( max( vec2( 0.22 ) - e, 0.0 ) ) / 0.22;
        float h = smoothstep( 0.0, 0.16, in2 ) * ( 0.75 + 0.25 * k ) * ( 1.0 - 0.35 * round2 * round2 );
        h += 0.10 * vn( q * 100.0, 100.0, 19.0 ) * step( 0.0, in2 );
        return vec2( h, step( 0.0, in2 ) * ( 0.25 + 0.75 * k ) );
    }
    if ( layer == 3 )     // gravel
    {
        float ida, idb, idc;
        float a = stones( q, 26.0, 3.0, 0.22, ida ), b = stones( q, 58.0, 9.0, 0.6, idb ), c = stones( q, 120.0, 17.0, 0.95, idc );
        float h = 0.35 * c, m = idc;
        if ( 0.55 * b > h ) h = 0.55 * b, m = idb;
        if ( a > h ) h = a, m = ida;
        return vec2( h + 0.15 * fb( q, 9.0, 23.0 ), 0.2 + 0.8 * m );
    }
    if ( layer == 4 )     // sand
    {
        vec2  w = vec2( fb( q, 5.0, 3.0 ), fb( q, 7.0, 57.0 ) ) - 0.5;
        float t = ( q.x * 19.0 + q.y * 11.0 ) + w.x * 5.0 + w.y * 1.5;
        float f = fract( t );
        float rip = f < 0.68 ? f / 0.68 : ( 1.0 - f ) / 0.32;       // gentle to windward, steep in the lee
        float where = smoothstep( 0.25, 0.6, fb( q, 4.0, 91.0 ) );
        float h = 0.75 * rip * rip * ( 3.0 - 2.0 * rip ) * where + 0.4 * fb( q, 6.0, 13.0 ) + 0.05 * vn( q * 256.0, 256.0, 7.0 );
        return vec2( h, stones( q, 40.0, 33.0, 0.05, id ) );
    }
    if ( layer == 5 )     // turf
    {
        vec2  w = ( vec2( vn( q * 40.0, 40.0, 3.0 ), vn( q * 40.0, 40.0, 57.0 ) ) - 0.5 ) * 0.02;
        float blades = max( vn( ( q + w ) * vec2( 210.0, 70.0 ), 70.0 * 3.0, 11.0 ), vn( ( q + w ).yx * vec2( 210.0, 70.0 ), 70.0 * 3.0, 29.0 ) );
        float clump = fb( q, 18.0, 5.0 );
        return vec2( 0.55 * blades + 0.75 * smoothstep( 0.3, 0.75, clump ), clump );
    }
    if ( layer == 6 )     // mud
    {
        float a = fb( q, 14.0, 3.0 ), b = fb( q, 40.0, 57.0 ), pool = smoothstep( 0.42, 0.34, fb( q, 5.0, 19.0 ) );
        float lumps = smoothstep( 0.35, 0.7, a ) * 0.8 + 0.35 * b;
        return vec2( mix( lumps, 0.12, pool ), pool );
    }
    if ( layer == 7 )     // snow
    {
        vec2  w = vec2( fb( q, 4.0, 3.0 ), fb( q, 6.0, 57.0 ) ) - 0.5;
        float ridge = 1.0 - abs( 2.0 * vn( vec2( q.x * 7.0 + w.x * 2.0, q.y * 21.0 + w.y * 4.0 ), 21.0 * 7.0, 11.0 ) - 1.0 );
        float h = 0.8 * fb( q, 5.0, 23.0 ) + 0.35 * ridge * ridge + 0.06 * vn( q * 128.0, 128.0, 7.0 );
        return vec2( h, 0.0 );
    }
    // concrete
    vec3  c = cells( q + 0.03 * ( vec2( fb( q, 8.0, 3.0 ), fb( q, 8.0, 57.0 ) ) - 0.5 ), 3.0, 11.0, 0.95 );
    float hair = smoothstep( 0.012, 0.002, c.y - c.x ) * step( 0.4, vn( q * 6.0, 6.0, 3.0 ) );
    float pore = smoothstep( 0.25, 0.05, cells( q, 70.0, 5.0, 0.9 ).x ) * step( 0.7, vn( q * 70.0, 70.0, 9.0 ) );
    float trowel = vn( vec2( q.x * 8.0, q.y * 120.0 ), 120.0 * 8.0, 15.0 );
    float h = 0.45 + 0.35 * fb( q, 24.0, 5.0 ) + 0.12 * trowel - 0.35 * pore - 0.4 * hair;
    return vec2( h, hair );
}
void main()
{
    vec2  q = fragTexCoord, e = vec2( texel / 8.0, 0.0 );
    vec2  a = shape( q );
    float dx = shape( q + e.xy ).x - shape( q - e.xy ).x, dz = shape( q + e.yx ).x - shape( q - e.yx ).x;
    // Heights are in units of about two centimetres.
    vec2  lean = clamp( vec2( dx, dz ) * 0.02 / ( 2.0 * texel ), -1.0, 1.0 );
    finalColor = vec4( lean * 0.5 + 0.5, clamp( a.x, 0.0, 1.0 ), clamp( a.y, 0.0, 1.0 ) );
}
)";

// Reading it. Two looks at a layer, turned and scaled against each other, change places in patches: no repeat shows.
const char *ReliefGlsl = R"(
uniform sampler2DArray reliefMap;
uniform float reliefOn;
int reliefOf( int kind )      // by the surface's kind (Data.h's SurfaceE)
{
    if ( kind == 0 ) return 0;
    if ( kind == 1 ) return 8;
    if ( kind == 2 ) return 2;
    if ( kind == 3 || kind == 4 ) return 3;
    if ( kind == 5 ) return 4;
    if ( kind == 6 ) return 6;
    if ( kind == 7 ) return 7;
    if ( kind == 12 ) return 5;
    return -1;
}
// x, y: the lean, z: the height, w: the mark. swap: which of the two looks (0..1), from a slow noise.
vec4 relief( int layer, vec2 w, float swap )
{
    vec4 a = texture( reliefMap, vec3( w * 0.125, float( layer ) ) );
    if ( layer == 2 ) return vec4( a.xy * 2.0 - 1.0, a.zw );    // laid stones do not turn
    const mat2 T = mat2( 0.7986, 0.6018, -0.6018, 0.7986 );
    vec4 b = texture( reliefMap, vec3( T * w * 0.0931 + 0.37, float( layer ) ) );
    a.xy = a.xy * 2.0 - 1.0;
    b.xy = ( b.xy * 2.0 - 1.0 ) * T;
    return mix( a, b, smoothstep( 0.4, 0.6, swap ) );
}
)";

}   // namespace

unsigned makeRelief( int size )
{
    if ( !glad_glTexImage3D || !glad_glCopyTexSubImage3D || !glad_glGenerateMipmap ) return 0;
    size = std::max( 64, size );
    unsigned id = 0;
    glGenTextures( 1, &id );
    glBindTexture( GL_TEXTURE_2D_ARRAY, id );
    int levels = 1;
    for ( int s = size; s > 1; s /= 2 ) ++levels;
    for ( int k = 0, s = size; k < levels; ++k, s = std::max( 1, s / 2 ) )
        glTexImage3D( GL_TEXTURE_2D_ARRAY, k, GL_RGBA8, s, s, (int)ReliefE::COUNT, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr );
    glTexParameteri( GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT );
    glTexParameteri( GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT );
    glTexParameteri( GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
    glTexParameteri( GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
    glBindTexture( GL_TEXTURE_2D_ARRAY, 0 );

    RenderTexture2D page = LoadRenderTexture( size, size );
    Shader          s = LoadShaderFromMemory( nullptr, ReliefFs );
    float           texel = 8.0f / size;
    SetShaderValue( s, GetShaderLocation( s, "texel" ), &texel, SHADER_UNIFORM_FLOAT );
    for ( int k = 0; k < (int)ReliefE::COUNT; ++k )
    {
        SetShaderValue( s, GetShaderLocation( s, "layer" ), &k, SHADER_UNIFORM_INT );
        BeginTextureMode( page );
        rlDisableColorBlend();
        BeginShaderMode( s );
        // (raylib's own white texture as the carrier; the picture's rows run with z)
        Texture2D one = { rlGetTextureIdDefault(), 1, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        DrawTexturePro( one, { 0, 0, 1, -1 }, { 0, 0, (float)size, (float)size }, { 0, 0 }, 0, WHITE );
        EndShaderMode();
        rlDrawRenderBatchActive();
        rlEnableColorBlend();
        glBindTexture( GL_TEXTURE_2D_ARRAY, id );
        glCopyTexSubImage3D( GL_TEXTURE_2D_ARRAY, 0, 0, 0, k, 0, 0, size, size );
        glBindTexture( GL_TEXTURE_2D_ARRAY, 0 );
        EndTextureMode();
    }
    UnloadShader( s );
    UnloadRenderTexture( page );
    glBindTexture( GL_TEXTURE_2D_ARRAY, id );
    glGenerateMipmap( GL_TEXTURE_2D_ARRAY );
    glBindTexture( GL_TEXTURE_2D_ARRAY, 0 );
    return id;
}

void dropRelief( unsigned id )
{
    if ( id ) glDeleteTextures( 1, &id );
}

void bindRelief( int slot, unsigned id )
{
    glActiveTexture( GL_TEXTURE0 + slot );
    glBindTexture( GL_TEXTURE_2D_ARRAY, id );
    glActiveTexture( GL_TEXTURE0 );
}

const char *reliefGlsl() { return ReliefGlsl; }

}   // namespace grave
