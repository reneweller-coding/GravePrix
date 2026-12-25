/**
 * @file Fire.cpp
 * @brief The book of fire and smoke and its shader (see Fire.h).
 * @author Rene Weller
 */
#include "Fire.h"

#include "Gpu.h"

#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

constexpr float Turn = 1.2f;   ///< the picture's number as an angle (rlgl makes every normal one long)

// The book. Fireballs and smoke are looked through in steps, from the eye into the depth.
const char *BookFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D noiseMap;
out vec4 finalColor;
float N( vec2 p )
{
    vec2 i = floor( p ), f = fract( p );
    f = f * f * ( 3.0 - 2.0 * f );
    return textureLod( noiseMap, ( i + f + 0.5 ) / 256.0, 0.0 ).r;
}
float n3( vec3 p )
{
    float z = floor( p.z ), f = p.z - z;
    f = f * f * ( 3.0 - 2.0 * f );
    vec2 a = p.xy + z * vec2( 37.0, 17.0 );
    return mix( N( a ), N( a + vec2( 37.0, 17.0 ) ), f );
}
float fb3( vec3 p ) { return 0.53 * n3( p ) + 0.29 * n3( p * 2.1 + 9.1 ) + 0.18 * n3( p * 4.3 + 4.7 ); }
vec4 ball( vec2 p, float t, bool fire )
{
    float R = fire ? 0.30 + 0.50 * ( 1.0 - exp( -5.0 * t ) ) : 0.44 + 0.36 * sqrt( t );
    float A = 0.0, G = 0.0, Z = 0.0;
    const int Steps = 18;
    for ( int i = 0; i < Steps && A < 0.98; ++i )
    {
        float z = 1.0 - 2.0 * ( float( i ) + 0.5 ) / float( Steps );
        vec3  q = vec3( p, z );
        float r = length( q );
        if ( r > 1.0 ) continue;
        // It boils: the lumps wander outwards, and it turns over itself.
        vec3  c = fire ? q * ( 1.55 / R ) - normalize( q + 1e-4 ) * t * 1.6 + vec3( 11.0, 3.0, 40.0 + t * 1.3 )
                       : q * ( 1.25 / R ) + vec3( 71.0, 23.0, 90.0 + t * 0.9 );
        float turb = fb3( c );
        float d = R * ( fire ? 0.50 + 1.02 * turb : 0.26 + 1.42 * turb ) - r;
        if ( d <= 0.0 ) continue;
        float dens = clamp( d * ( fire ? 7.0 : 3.6 ), 0.0, 1.0 );
        // Late, holes open in it.
        float gone = fire ? smoothstep( 0.45, 1.0, t ) : smoothstep( 0.35, 1.0, t );
        dens *= 1.0 - gone * smoothstep( 0.72, 0.40, turb );
        float w = ( 1.0 - A ) * dens * ( fire ? 0.55 : 0.34 );
        A += w;
        Z += w * z;
        G += w * ( fire ? clamp( 0.62 + d / R * 1.1 - t * 1.88 + ( turb - 0.5 ) * 1.5, 0.0, 1.0 ) : clamp( 0.5 + ( turb - 0.52 ) * 2.6 + d * 0.4, 0.0, 1.0 ) );
    }
    if ( A < 0.004 ) return vec4( 0.0, 0.0, 0.0, 0.0 );
    return vec4( A, G / A, Z / A, 1.0 );
}
vec2 tongue( vec2 p, float t )
{
    // Seen from above a flame is short: wide at its foot, torn at its tip. The noise runs up and comes round again.
    vec3  a = vec3( p.x * 1.9, p.y * 1.25 - t * 2.6, 5.0 ), b = vec3( p.x * 1.9, p.y * 1.25 - ( t - 1.0 ) * 2.6, 5.0 );
    float n = mix( fb3( b + vec3( 13.0, 0.0, 0.0 ) ), fb3( a + vec3( 13.0, 0.0, 0.0 ) ), smoothstep( 0.0, 1.0, t ) );
    float m = mix( fb3( b * 1.7 + 31.0 ), fb3( a * 1.7 + 31.0 ), smoothstep( 0.0, 1.0, t ) );
    float up = p.y * 0.5 + 0.5;
    float x = p.x + ( m - 0.5 ) * 1.1 * up;
    float wide = 0.62 * ( 1.0 - 0.72 * up * up ) * smoothstep( 0.0, 0.22, up );
    float f = 1.0 - abs( x ) / max( wide, 0.02 );
    f = f * ( 1.15 - 0.55 * up ) + ( n - 0.5 ) * ( 0.9 + 1.5 * up ) - 0.38 * smoothstep( 0.45, 1.0, up );
    return vec2( smoothstep( 0.02, 0.42, f ), clamp( f * 0.95 + 0.22 - 0.35 * up, 0.0, 1.0 ) );
}
void main()
{
    vec2  c = fragTexCoord * 8.0;
    vec2  cell = floor( c ), p = fract( c ) * 2.0 - 1.0;
    float k = cell.y * 8.0 + cell.x;
    p *= 1.04;
    float rim = smoothstep( 1.0, 0.90, max( abs( p.x ), abs( p.y ) ) );
    if ( k < 32.0 || k >= 48.0 )
    {
        bool  fire = k < 32.0;
        float t = fire ? k / 31.0 : ( k - 48.0 ) / 15.0;
        vec4  q = ball( p, t, fire );
        // Which way it faces, from the depth of its neighbours.
        vec2  n = p * 0.55 - clamp( vec2( dFdx( q.z ) / dFdx( p.x ), dFdy( q.z ) / dFdy( p.y ) ), -1.4, 1.4 ) * 0.45 * step( 0.02, q.x );
        n = clamp( n, vec2( -1.0 ), vec2( 1.0 ) );
        finalColor = vec4( q.x * rim, q.y, n * 0.5 + 0.5 );
        return;
    }
    vec2 f = tongue( p, ( k - 32.0 ) / 16.0 );
    finalColor = vec4( f.x * rim, f.y, 0.5, 0.5 );
}
)";

const char *BodyVs = R"(
in vec3 vertexPosition;
in vec2 vertexTexCoord;     // the corner (0 or 1), x: + 2 x eight times the brightness
in vec3 vertexNormal;       // how it is turned (xy) and which picture (z), as a direction
in vec4 vertexColor;
uniform mat4 mvp;
uniform vec3 camRight;
uniform vec3 camUp;
out vec2 uvA;
out vec2 uvB;
out vec2 raw;
out vec4 fragColor;
out vec3 fragLight;         // all the light that falls on it
out vec2 fragDir;           // where most of it comes from, in the picture's own plane
out vec3 fragPos;
flat out int page;          // 0 blast, 1 flame, 2 smoke
flat out float between;
flat out float boost;
void main()
{
    vec3  p = vertexPosition, dirs = normalize( vertexNormal );
    float picture = asin( clamp( dirs.z, -1.0, 1.0 ) ) / TURN * 64.0;
    vec2  turn = length( dirs.xy ) > 1e-5 ? normalize( dirs.xy ) : vec2( 1.0, 0.0 );
    vec3  X = camRight * turn.x + camUp * turn.y, Y = camUp * turn.x - camRight * turn.y;
    boost = floor( vertexTexCoord.x * 0.5 ) / 8.0;
    vec2  corner = vec2( vertexTexCoord.x - 2.0 * floor( vertexTexCoord.x * 0.5 ), vertexTexCoord.y );
    float a = floor( picture + 1e-3 ), b = a + 1.0;
    page = a < 32.0 ? 0 : a < 48.0 ? 1 : 2;
    b = page == 0 ? min( b, 31.0 ) : page == 1 ? ( b > 47.5 ? 32.0 : b ) : min( b, 63.0 );
    between = clamp( picture - a, 0.0, 1.0 );
    raw = corner;
    vec2 inner = clamp( corner, 0.01, 0.99 );
    uvA = ( vec2( mod( a, 8.0 ), floor( a / 8.0 ) ) + inner ) / 8.0;
    uvB = ( vec2( mod( b, 8.0 ), floor( b / 8.0 ) ) + inner ) / 8.0;
    // Light goes a good way into smoke: the far side still gets a third of it.
    float sh = shadowAt( p, vec3( 0.0, 1.0, 0.0 ) );
    vec3  l = ambient * 0.95 + sunColor * sh * 0.52;
    const vec3 Lum = vec3( 0.35, 0.5, 0.15 );
    float lum = dot( ambient, Lum ) * 0.95 + 0.001;
    vec2  dir = vec2( 0.0 );
    float k = dot( sunColor, Lum ) * sh * 0.52;
    dir += k * vec2( dot( -sunDir, X ), dot( -sunDir, Y ) );
    lum += k;
    for ( int i = 0; i < COUNTED( lightCount ); ++i )
    {
        vec3  L = lightPos[i].xyz - p;
        float d2 = dot( L, L ), R = lightPos[i].w;
        if ( d2 >= R * R ) continue;
        float d = sqrt( d2 ), att = 1.0 - d / R;
        vec3  c = lightCol[i].rgb * lightCol[i].a * att * att * 0.62;
        l += c;
        k = dot( c, Lum );
        lum += k;
        dir += k * vec2( dot( L, X ), dot( L, Y ) ) / max( d, 1.5 );    // inside the smoke the light has no side
    }
    for ( int i = 0; i < COUNTED( spotCount ); ++i )
    {
        vec3  L = spotPos[i].xyz - p;
        float d = length( L );
        if ( d >= spotPos[i].w ) continue;
        vec3  Ld = L / max( d, 0.001 );
        float cone = dot( -Ld, spotDir[i].xyz );
        float edge = smoothstep( spotDir[i].w - 0.04, spotDir[i].w + 0.12, cone );
        if ( edge <= 0.0 ) continue;
        float att = 1.0 - d / spotPos[i].w;
        if ( lampOn[i] > 0.0 ) att *= mix( 1.0, lampShadow( i, p, vec3( 0.0, 1.0, 0.0 ) ), lampOn[i] );
        vec3  c = spotCol[i].rgb * spotCol[i].a * edge * att * 0.42;
        l += c;
        k = dot( c, Lum );
        lum += k;
        dir += k * vec2( dot( Ld, X ), dot( Ld, Y ) );
    }
    l += flash * vec3( 0.7, 0.75, 1.0 ) * 0.7 + spillAt( p, vec3( 0.0, 1.0, 0.0 ) ) * 0.8;
    fragLight = l;
    fragDir = dir / lum;
    fragColor = vertexColor;
    fragPos = p;
    gl_Position = mvp * vec4( p, 1.0 );
}
)";

const char *BodyFs = R"(#version 330
in vec2 uvA;
in vec2 uvB;
in vec2 raw;
in vec4 fragColor;
in vec3 fragLight;
in vec2 fragDir;
in vec3 fragPos;
flat in int page;
flat in float between;
flat in float boost;
uniform sampler2D texture0;
uniform vec3 fogColor;
uniform float fogDensity;
uniform vec2 focus;
out vec4 finalColor;
vec3 glow( float h )     // cooling: white, yellow, orange, dull red
{
    return vec3( smoothstep( 0.04, 0.45, h ), 0.05 + 0.75 * pow( smoothstep( 0.14, 0.95, h ), 1.5 ), 0.55 * pow( smoothstep( 0.50, 1.05, h ), 2.0 ) )
           * ( 0.06 + 0.55 * h + 2.8 * h * h ) * smoothstep( 0.02, 0.20, h );
}
void main()
{
    vec4  q = mix( texture( texture0, uvA ), texture( texture0, uvB ), between );
    vec2  n = q.ba * 2.0 - 1.0;
    // No hard edge where it meets the ground.
    float a = q.r * smoothstep( 0.0, page == 2 ? 0.7 : 0.35, fragPos.y );
    float shade = 0.66 + 0.85 * dot( n, fragDir );
    vec3  body, fire = vec3( 0.0 );
    if ( page == 2 )
    {
        body = fragColor.rgb * fragLight * max( shade * ( 0.62 + 0.62 * q.g ), 0.12 ) * 1.25;
        a *= fragColor.a;
    }
    else if ( page == 0 )
    {
        body = vec3( 0.10, 0.092, 0.085 ) * fragLight * max( shade, 0.15 );
        fire = glow( q.g ) * fragColor.rgb * boost;
        a *= fragColor.a;
    }
    else
    {
        // A flame is nearly all light: what is behind it shines through.
        body = vec3( 0.0 );
        fire = mix( fragColor.rgb, vec3( 1.0, 0.93, 0.80 ), 0.55 * smoothstep( 0.55, 1.0, q.g ) ) * ( 0.25 + 1.5 * q.g * q.g ) * boost;
        a *= fragColor.a;
        finalColor = vec4( fire * a, a * 0.30 );
        return;
    }
    float f = 1.0 - exp( -length( fragPos.xz - focus ) * fogDensity );
    body = mix( body, fogColor, clamp( f, 0.0, 0.97 ) );
    finalColor = vec4( ( body + fire ) * a, a );
}
)";

}   // namespace

RenderTexture2D makeFireBook( int size, Texture2D noise )
{
    RenderTexture2D book = LoadRenderTexture( size, size );
    Shader          s = LoadShaderFromMemory( nullptr, BookFs );
    BeginTextureMode( book );
    rlDisableColorBlend();
    BeginShaderMode( s );
    SetShaderValueTexture( s, GetShaderLocation( s, "noiseMap" ), noise );
    Texture2D one = { rlGetTextureIdDefault(), 1, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    DrawTexturePro( one, { 0, 0, 1, -1 }, { 0, 0, (float)size, (float)size }, { 0, 0 }, 0, WHITE );
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableColorBlend();
    EndTextureMode();
    UnloadShader( s );
    GenTextureMipmaps( &book.texture );
    SetTextureFilter( book.texture, TEXTURE_FILTER_TRILINEAR );
    SetTextureWrap( book.texture, TEXTURE_WRAP_CLAMP );
    return book;
}

const char *fireVs()
{
    static const std::string code = [] {
        std::string s = BodyVs;
        size_t      at = s.find( "TURN" );
        return s.replace( at, 4, TextFormat( "%.4f", Turn ) );
    }();
    return code.c_str();
}

const char *fireFs() { return BodyFs; }

void fireSheet( const FireSheet &s )
{
    float   e = std::clamp( s.m_picture, 0.0f, 63.999f ) / 64.0f * Turn, ce = std::cos( e ), cs = std::cos( s.m_rot ), sn = std::sin( s.m_rot );
    Vector3 packed = { cs * ce, sn * ce, std::sin( e ) };
    Vector3 x = { s.m_right.x * cs + s.m_up.x * sn, s.m_right.y * cs + s.m_up.y * sn, s.m_right.z * cs + s.m_up.z * sn };
    Vector3 y = { s.m_up.x * cs - s.m_right.x * sn, s.m_up.y * cs - s.m_right.y * sn, s.m_up.z * cs - s.m_right.z * sn };
    float   bright = 2.0f * std::floor( std::clamp( s.m_boost, 0.0f, 30.0f ) * 8.0f + 0.5f );
    rlColor4ub( s.m_color.r, s.m_color.g, s.m_color.b, s.m_color.a );
    auto corner = [&]( float u, float v ) {
        float a = u * 2.0f - 1.0f, b = v * 2.0f - 1.0f;
        rlNormal3f( packed.x, packed.y, packed.z );
        rlTexCoord2f( bright + u, v );
        rlVertex3f( s.m_at.x + x.x * a + y.x * b, s.m_at.y + x.y * a + y.y * b, s.m_at.z + x.z * a + y.z * b );
    };
    corner( 0, 0 );
    corner( 1, 0 );
    corner( 1, 1 );
    corner( 0, 1 );
}

}   // namespace grave
