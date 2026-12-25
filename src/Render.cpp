/**
 * @file Render.cpp
 * @brief The renderer: shaders, the static scene, cars, effects, lights, shadows and the picture's last steps.
 * @author Rene Weller
 */
#include "Kits.h"
#include "Gpu.h"
#include "Render.h"

#include "Crowd.h"
#include "Fire.h"
#include "ForgeShapes.h"
#include "GroundArt.h"
#include "People.h"
#include "Ui.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

namespace grave
{

namespace
{

constexpr int MaxLights = 24;
constexpr int MaxSpots = 8;
constexpr int ReliefSlot = 16;   ///< the ground's relief stack (0..15: see makeShared and the passes that bind them)

// ---------------------------------------------------------------------------------------------------- shaders

// What moves in the vertex shaders (the lit one and the shadow's): the marked vertices of the Forge's models and the
// baked prop chunks (MarkE, docs/DESIGN.md "Life on the stands, wind"). Off (anim 0) for everything else: a mesh
// without texture coordinates reads garbage there.
const char *AnimGlsl = R"(
in vec2 vertexTexCoord;
in vec2 vertexTexCoord2;
uniform float anim;          // 1: this mesh carries marks
uniform float animTime;
uniform vec4 wind;           // xy: where it blows to (x, z), z: how strong (0 calm .. 1 storm)
float animHash( vec2 p )
{
    vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
    p3 += dot( p3, p3.yzx + 33.33 );
    return fract( ( p3.x + p3.y ) * p3.z );
}
void animate( inout vec3 p, inout vec3 n )
{
    if ( anim < 0.5 ) return;
    float kind = floor( vertexTexCoord.x + 0.0001 );
    if ( kind < 0.5 || kind > 3.5 ) return;
    float share = vertexTexCoord.x - kind;
    vec2  at = vertexTexCoord2;
    float r = animHash( at * 3.7 + 0.31 );
    if ( kind < 1.5 )   // wind: the top bends most, in gusts, a little across as well
    {
        float H = max( vertexTexCoord.y, 0.4 );
        float k = clamp( p.y / H, 0.0, 1.2 );
        float gust = 0.6 + 0.4 * sin( animTime * 0.73 + dot( at, vec2( 0.031, 0.023 ) ) ) * sin( animTime * 0.29 + r * 4.0 );
        float push = wind.z * ( 0.55 * gust + 0.45 * sin( animTime * ( 1.4 + r ) + r * 6.28 ) );
        vec2  off = wind.xy * push + vec2( -wind.y, wind.x ) * 0.3 * wind.z * sin( animTime * 2.3 + r * 9.0 );
        p.xz += off * k * k * sqrt( H ) * ( 0.04 + 0.2 * share );
        return;
    }
    if ( kind > 2.5 )   // afloat: it rolls, pitches and rides up and down about where it lies
    {
        float a = animTime * ( 0.75 + 0.35 * r ) + r * 6.28, sea = share * ( 0.45 + 0.55 * wind.z );
        vec2  lean = vec2( sin( a ), sin( a * 0.77 + 1.3 ) ) * sea * 0.15, d = p.xz - at;
        p.xz += lean * p.y;
        p.y += sea * 0.16 * sin( a * 1.13 + 2.1 ) - dot( d, lean );
        n = normalize( n + vec3( lean.x * n.y, -dot( lean, n.xz ), lean.y * n.y ) );
        return;
    }
    // A flag: waves run out from the pole, wider at the loose end.
    float L = max( vertexTexCoord.y, 0.2 );
    vec2  rel = p.xz - at;
    float d = length( rel );
    vec2  across = d > 0.01 ? vec2( -rel.y, rel.x ) / d : vec2( 0.0 );
    float wave = sin( d * 4.5 - animTime * ( 6.0 + 4.0 * wind.z ) + r * 6.28 );
    p.xz += across * wave * ( d / L ) * L * ( 0.05 + 0.15 * share ) * ( 0.3 + wind.z );
}
)";

const char *LitVsHead = R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 fragPos;
out vec3 fragNormal;
out vec4 fragColor;
out vec2 fragUV;
out vec2 fragUV2;
out vec3 fragLocal;      // the point in the model's own space (a car's panels, its dents)
out vec3 fragLocalN;     // and its normal there (a car's livery)
)";

const char *LitVsMain = R"(
void main()
{
    vec3 p = vertexPosition, n = vertexNormal;
    fragLocal = vertexPosition;
    fragLocalN = vertexNormal;
    animate( p, n );
    fragPos = ( matModel * vec4( p, 1.0 ) ).xyz;
    fragNormal = normalize( ( matNormal * vec4( n, 0.0 ) ).xyz );
    fragColor = vertexColor;
    fragUV = vertexTexCoord;
    fragUV2 = vertexTexCoord2;
    gl_Position = mvp * vec4( p, 1.0 );
}
)";

/// What a vertex shader with the lamps' loops begins with (see COUNTED).
const char *VertexHead = "#version 330\n#define COUNTED( n ) ( ( n ) + int( gl_VertexID < -1 ) )\n";

// The lighting both the models and the ground use: the sun with its shadow, the sky, the lamps and fires, the
// headlights, and the fog that thickens away from where the camera looks.
const char *LightGlsl = R"(
uniform vec3 sunDir;
uniform vec3 sunColor;
uniform vec3 ambient;
uniform vec3 camPos;
uniform vec3 fogColor;
uniform float fogDensity;
uniform vec2 focus;
// How often a loop runs. Mesa builds a vertex shader anew for every new value of a uniform that ends a loop (up to 220 ms on
// the Steam Deck, in the middle of a race): there it must not look like one (COUNTED in the vertex shaders).
#ifndef COUNTED
#define COUNTED( n ) ( n )
#endif
uniform int lightCount;
uniform vec4 lightPos[24];
uniform vec4 lightCol[24];
uniform int spotCount;
uniform vec4 spotPos[8];
uniform vec4 spotDir[8];
uniform vec4 spotCol[8];
uniform sampler2DShadow shadowMap;
uniform mat4 lightVP;
uniform float shadowOn;
uniform float flash;
// What the lamps throw: tiles in one depth picture, a spot's own, the strongest fire's four sides after them.
uniform sampler2DShadow lampMap;
uniform mat4 lampVP[12];
uniform float lampOn[12];
uniform int fireLight;      // which light is that fire (-1 none)
uniform float lampTexel;
float lampShadow( int tile, vec3 p, vec3 n )
{
    vec4 q = lampVP[tile] * vec4( p + n * 0.08, 1.0 );
    if ( q.w <= 0.0 ) return 1.0;
    vec3 s = q.xyz / q.w;
    s.z -= 0.0004;
    float e = lampTexel * 0.8;
    return 0.25 * ( texture( lampMap, s + vec3( -e, -e, 0.0 ) ) + texture( lampMap, s + vec3( e, -e, 0.0 ) ) +
                    texture( lampMap, s + vec3( -e, e, 0.0 ) ) + texture( lampMap, s + vec3( e, e, 0.0 ) ) );
}
// The baked contact shadows (RenderLook.cpp): r beside things standing on the ground, g under and beside tall ones.
uniform sampler2D contactMap;
uniform vec4 contactRect;   // x0, z0, 1 / size, on
uniform vec3 contactK;      // how dark beside things, under tall ones; how much an upward face keeps of the sky
float contactAt( vec3 p, vec3 n )
{
    if ( contactRect.w <= 0.0 ) return 1.0;
    vec2 uv = ( p.xz - contactRect.xy ) * contactRect.z;
    if ( uv.x <= 0.0 || uv.y <= 0.0 || uv.x >= 1.0 || uv.y >= 1.0 ) return 1.0;
    vec2 c = texture( contactMap, uv ).rg;
    float ao = max( 1.0 - contactK.x * c.r - contactK.y * c.g, 0.2 );
    ao = mix( ao, 1.0, max( n.y, 0.0 ) * contactK.z );        // a model's tops see the sky
    return mix( ao, 1.0, smoothstep( 0.0, 2.5, p.y ) );        // only near the ground
}
// The light that everything glowing throws around it (RenderLook.cpp's bakeSpill): neon, shop windows, signs, bulbs.
uniform sampler2D spillMap;
uniform vec4 spillRect;     // x0, z0, 1 / size, how strong
vec3 spillAt( vec3 p, vec3 n )
{
    if ( spillRect.w <= 0.0 ) return vec3( 0.0 );
    // Read a step before the surface: a wall that faces the light gets more of it than its back.
    vec2 uv = ( p.xz + n.xz * 1.1 - spillRect.xy ) * spillRect.z;
    if ( uv.x <= 0.0 || uv.y <= 0.0 || uv.x >= 1.0 || uv.y >= 1.0 ) return vec3( 0.0 );
    // The map's lower half is the ground's, the upper what lamps and signs on roofs throw on those.
    uv.y *= 0.5;
    vec3 low = p.y < 24.0 ? textureLod( spillMap, uv, 0.0 ).rgb * exp( -max( p.y - 4.0, 0.0 ) * 0.22 ) : vec3( 0.0 );
    if ( p.y > 7.0 ) low += textureLod( spillMap, uv + vec2( 0.0, 0.5 ), 0.0 ).rgb * smoothstep( 7.0, 8.6, p.y );
    return low * spillRect.w;
}
float shadowAt( vec3 p, vec3 n )
{
    if ( shadowOn < 0.5 ) return 1.0;
    vec4 q = lightVP * vec4( p + n * 0.06, 1.0 );
    vec3 s = q.xyz / q.w * 0.5 + 0.5;
    if ( s.x <= 0.0 || s.x >= 1.0 || s.y <= 0.0 || s.y >= 1.0 || s.z >= 1.0 ) return 1.0;
    // Four reads, each compared and smoothed over four texels by the card (compareDepth), cover the same 3 x 3.
    vec2  e = 0.75 / vec2( textureSize( shadowMap, 0 ) );
    float z = s.z - 0.0012;
    return 0.25 * ( texture( shadowMap, vec3( s.xy + vec2( -e.x, -e.y ), z ) ) + texture( shadowMap, vec3( s.xy + vec2( e.x, -e.y ), z ) ) +
                    texture( shadowMap, vec3( s.xy + vec2( -e.x, e.y ), z ) ) + texture( shadowMap, vec3( s.xy + e, z ) ) );
}
// A lamp a metre up hits the road at a glancing angle: so much of it counts however flat, or the beams would end after
// ten metres. A car's roof and bonnet take less of it, or a white car vanishes in the beam behind it.
float glance = 0.17;
vec3 lighting( vec3 p, vec3 n, vec3 albedo, float spec, float rough )
{
    vec3 v = normalize( camPos - p );
    vec3 l = -sunDir;
    float ndl = max( dot( n, l ), 0.0 );
    float sh = shadowAt( p, n );
    // The contact shadow takes the sky's light; of the sun's only what the shadow map has not taken already (the
    // two must not darken a place twice).
    float ao = contactAt( p, n );
    float sd = min( sh, mix( 1.0, ao, 0.7 ) );
    vec3 col = albedo * ( ambient * ( 0.6 + 0.4 * n.y ) * ao + sunColor * ndl * sd );
    vec3 h = normalize( l + v );
    col += sunColor * pow( max( dot( n, h ), 0.0 ), rough ) * spec * sd;
    col += albedo * spillAt( p, n ) * ao;
    for ( int i = 0; i < COUNTED( lightCount ); ++i )
    {
        vec3 L = lightPos[i].xyz - p;
        float d2 = dot( L, L );
        if ( d2 >= lightPos[i].w * lightPos[i].w ) continue;   // most lamps are out of a pixel's reach
        float d = sqrt( d2 );
        float att = 1.0 - d / lightPos[i].w;
        att *= att;
        if ( i == fireLight )
        {
            // The side of the fire this point lies on; right under it no tile looks.
            int   side = abs( L.x ) > abs( L.z ) ? ( L.x > 0.0 ? 0 : 1 ) : ( L.z > 0.0 ? 2 : 3 );
            float out2 = max( abs( L.x ), abs( L.z ) );
            if ( out2 > abs( L.y ) * 1.05 ) att *= mix( 0.12, 1.0, lampShadow( 8 + side, p, n ) );
        }
        vec3 Ld = L / max( d, 0.001 );
        float nl = max( dot( n, Ld ), 0.0 ) * 0.8 + 0.2;
        vec3 lc = lightCol[i].rgb * lightCol[i].a * att;
        col += albedo * lc * nl + lc * pow( max( dot( n, normalize( Ld + v ) ), 0.0 ), rough ) * spec;
    }
    for ( int i = 0; i < COUNTED( spotCount ); ++i )
    {
        vec3 L = spotPos[i].xyz - p;
        float d = length( L );
        vec3 Ld = L / max( d, 0.001 );
        float cone = dot( -Ld, spotDir[i].xyz );
        if ( cone <= spotDir[i].w || d >= spotPos[i].w ) continue;
        // A hot core and soft sides, and the light thins out along the way: the road keeps its darks in the beam.
        float edge = smoothstep( spotDir[i].w, spotDir[i].w + 0.1, cone );
        edge *= 0.35 + 0.65 * edge;
        float att = ( 1.0 - d / spotPos[i].w ) * ( 0.34 + 0.66 / ( 1.0 + d * d / 230.0 ) );
        if ( lampOn[i] > 0.0 ) att *= mix( 1.0, lampShadow( i, p, n ), lampOn[i] );
        vec3 lc = spotCol[i].rgb * spotCol[i].a * edge * att;
        col += albedo * lc * ( glance + ( 1.0 - glance ) * max( dot( n, Ld ), 0.0 ) ) + lc * pow( max( dot( n, normalize( Ld + v ) ), 0.0 ), rough ) * spec;
    }
    // Lightning: a cold light from the sky that throws the shadows of the moon's direction for a moment.
    col += albedo * flash * vec3( 0.7, 0.75, 1.0 ) * ( 0.3 + 0.7 * sh ) * ao;
    return col;
}
vec3 fogged( vec3 col, vec3 p )
{
    float d = length( p.xz - focus );
    float f = 1.0 - exp( -d * fogDensity );
    return mix( col, fogColor, clamp( f, 0.0, 0.97 ) );
}
)";

// Water (docs/DESIGN.md "Water"): in the berths and pools of the models (mat=water), in the swamp's ground and over the
// flooded pieces of road.
const char *WaterGlsl = R"(
uniform sampler2D fbmMap;     // four octaves of noise over 64 x 64 cells, made once (Renderer's makeShared)
uniform vec3 envTop;          // the sky overhead
uniform vec3 envSide;         // what stands around
uniform sampler2D reflMap;    // the last picture's bright parts, blurred: wet roads and water mirror them
uniform vec4 reflK;           // how much (0 dry), 1 / the picture's size, the streaks' length (share of its height)
uniform vec4 waterK;          // the time, the wind and the rain on it (0 .. 1), how much it mirrors of the picture
uniform int  wakeCount;
uniform vec4 wakeAt[10];      // the cars: x, z, -, how much water they throw up (0 .. 1)
vec3 streaks( float wob )
{
    // From here up the screen (away from the eye) stands what the eye sees in the water, drawn out into long streaks.
    // The steps begin at another place in every pixel: they melt into one another.
    vec2  uv = gl_FragCoord.xy * reflK.yz;
    float jit = fract( 52.9829189 * fract( dot( gl_FragCoord.xy, vec2( 0.06711056, 0.00583715 ) ) ) );
    vec3  sum = vec3( 0.0 );
    for ( int i = 0; i < 12; ++i )
    {
        float t = ( float( i ) + 0.15 + 0.85 * jit ) / 12.0;
        sum += textureLod( reflMap, uv + vec2( wob * t, t * reflK.w ), 0.0 ).rgb * ( 1.0 - t ) * ( 1.0 - t );
    }
    return min( sum * 0.24, vec3( 1.3 ) );
}
float swell( vec2 w )
{
    // Two nets of waves run through one another: their crests rise, wander and sink again.
    float t = waterK.x;
    float a = textureLod( fbmMap, ( w * vec2( 0.8, 1.25 ) + vec2( t * 0.50, t * 0.28 ) ) / 64.0, 0.0 ).r;
    float b = textureLod( fbmMap, ( w.yx * vec2( 1.0, 1.45 ) + vec2( 17.0 - t * 0.38, t * 0.33 ) ) / 64.0, 0.0 ).r;
    return 1.0 - min( abs( a + b - 1.0 ) * 3.2, 1.0 );
}
float dropHash( vec2 p )
{
    vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
    p3 += dot( p3, p3.yzx + 33.33 );
    return fract( ( p3.x + p3.y ) * p3.z );
}
// deep: its colour, open: how far the wind gets at it (0 a pool .. 1 a harbour), shore: 0 open water .. 1 at the edge.
vec3 water( vec3 p, vec3 deep, float open, float shore )
{
    vec2  w = p.xz;
    float amp = mix( 0.14, 1.0, open ) * ( 0.35 + 0.65 * waterK.y ), h = swell( w ), foam = shore * ( 0.30 + 0.60 * open );
    vec2  tilt = vec2( swell( w + vec2( 0.16, 0.0 ) ) - h, swell( w + vec2( 0.0, 0.16 ) ) - h ) * amp * 0.65;
    if ( waterK.z > 0.01 )   // rain: rings
        for ( int k = 0; k < 2; ++k )
        {
            vec2  q = w * ( 0.9 + 0.5 * float( k ) ) + 7.3 * float( k ), c = floor( q );
            float t = waterK.x * 1.2 + dropHash( c + 3.0 ), turn = floor( t ), age = t - turn;
            vec2  d = fract( q ) - 0.5 - 0.4 * ( vec2( dropHash( c + turn * 1.7 ), dropHash( c + turn * 2.3 + 5.0 ) ) - 0.5 );
            float l = length( d ), ring = l - age * 0.27;
            // (not in every cell every time: no grid of them)
            tilt += d / max( l, 0.01 ) * ring * 24.0 * exp( -ring * ring * 260.0 ) * ( 1.0 - age ) * waterK.z * step( 0.55, dropHash( c * 1.3 + turn * 3.1 ) );
        }
    for ( int k = 0; k < wakeCount; ++k )
    {
        vec2  d = w - wakeAt[k].xy;
        float l = length( d );
        if ( l > 9.0 ) continue;
        float f = wakeAt[k].w * exp( -l * 0.30 ) * smoothstep( 9.0, 6.0, l );
        tilt += d / max( l, 0.2 ) * sin( l * 4.2 - waterK.x * 14.0 ) * f * 0.7;
        foam = max( foam, f * 1.5 * smoothstep( 4.0, 1.4, l ) );
    }
    vec3  n = normalize( vec3( -tilt.x, 1.0, -tilt.y ) ), v = normalize( camPos - p ), r = reflect( -v, n );
    // (clamped: straight along the normal the product may come out a hair above 1, and a power of less than nothing is no number)
    float edge = pow( 1.0 - clamp( dot( n, v ), 0.0, 1.0 ), 3.0 );
    // The sky with its clouds, broken by the waves.
    float cloud = textureLod( fbmMap, ( w * 0.06 + r.xz * 2.6 + waterK.x * 0.03 ) / 64.0, 0.0 ).r;
    vec3  sky = mix( envSide, envTop, smoothstep( 0.0, 0.7, r.y ) ) * ( 0.55 + 0.95 * smoothstep( 0.36, 0.66, cloud ) );
    vec3  lit = lighting( p, n, deep * ( 0.6 + 0.8 * h * amp ), 1.5, 150.0 ) + sky * ( 0.17 + 0.7 * edge );
    lit += envTop * 0.20 * smoothstep( 0.80, 1.0, h ) * amp;
    if ( waterK.w > 0.0 ) lit += streaks( tilt.x * 0.10 ) * waterK.w;
    foam += smoothstep( 0.95, 1.0, h ) * max( amp - 0.70, 0.0 ) * 0.9;
    float lace = textureLod( fbmMap, ( w * 2.6 + vec2( -waterK.x * 0.25, waterK.x * 0.18 ) + tilt * 1.5 ) / 64.0, 0.0 ).r;
    float white = smoothstep( 0.34, 0.50, foam * ( 0.30 + 1.0 * lace + 0.25 * h ) );
    return mix( lit, lighting( p, vec3( 0.0, 1.0, 0.0 ), vec3( 0.60, 0.64, 0.64 ), 0.0, 10.0 ), white * 0.75 );
}
)";

const char *LitFsBody = R"(
in vec3 fragPos;
in vec3 fragNormal;
in vec4 fragColor;
in vec3 fragLocal;
in vec3 fragLocalN;
uniform sampler2D decalMap;   // the liveries (Livery.cpp), a cell for each car: 1/4 x 1/3 of it
uniform vec4 decal;           // the cell's corner, its points a metre, on
uniform vec4 coat;            // the paint's mirror, flakes in it, chrome
// A car's panels (Renderer::panelAt): the ones lost are not drawn on the car; a part lying on the road is one alone.
uniform int partLost;      // a bit for each panel gone
uniform int partOnly;      // 0 the whole model, k + 1: only panel k
uniform vec4 panelC[6];    // each panel's box: its middle, how much wider it gets towards the rear
uniform vec3 panelH[6];    // half its size
uniform vec4 carBox;       // half width, roof height, half length, where the bonnet ends (z)
// The reflections on paint and glass (docs/DESIGN.md "Paint, glass and the wet road").
uniform float gloss;       // 0 none .. 1 polished; below zero: only parts that say what they are made of (props)
uniform vec3 envLampA;     // the lights over the road: they glide across the roof as the car passes under them
uniform vec3 envLampB;
uniform vec4 envWay;       // the way the rows of lights run (x, z), their distance, how sharp
uniform vec4 tint;
uniform float emitBoost;
uniform float specular;
uniform vec4 grime;        // dirt on the paint: its colour and how much
uniform vec4 scars;        // scratches down to the metal: front, right, rear, left
uniform float dent;        // 0 whole .. 1 a wreck: dented panels and soot
uniform float panes;       // 1 while the see-through windows and lamp covers are drawn
out vec4 finalColor;
vec3 hash33( vec3 p )
{
    p = fract( p * vec3( 0.1031, 0.1030, 0.0973 ) );
    p += dot( p, p.yxz + 33.33 );
    return fract( ( p.xxy + p.yxx ) * p.zyx );
}
float blot( vec3 p )
{
    vec3 i = floor( p ), f = fract( p );
    f = f * f * ( 3.0 - 2.0 * f );
    float s = 0.0;
    for ( int k = 0; k < 8; ++k )
    {
        vec3 o = vec3( k & 1, ( k >> 1 ) & 1, k >> 2 ), m = mix( 1.0 - f, f, o );
        s += hash33( i + o + 9.0 ).x * m.x * m.y * m.z;
    }
    return s;
}
bool panelHas( int k, vec3 l )
{
    vec3 d = l - panelC[k].xyz;
    return all( lessThan( abs( d ), panelH[k] + vec3( panelC[k].w * d.z, 0.0, 0.0 ) ) );
}
int panelOf( vec3 l )
{
    // Front bumper, rear bumper, bonnet, left door, right door, boot: the first that holds the point.
    return panelHas( 0, l ) ? 0 : panelHas( 1, l ) ? 1 : panelHas( 2, l ) ? 2 : panelHas( 3, l ) ? 3 : panelHas( 4, l ) ? 4 : panelHas( 5, l ) ? 5 : -1;
}
vec3 mirrored( vec3 p, vec3 n, vec3 v )
{
    // What the reflected ray meets: the sky, the surroundings low down, and rows of lights fourteen metres up that
    // stand still in the world, so they glide over a car driving under them.
    vec3 r = reflect( -v, n );
    vec3 env = mix( envSide, envTop, smoothstep( -0.05, 0.75, r.y ) );
    vec2 q = p.xz + r.xz / max( r.y, 0.4 ) * 14.0;
    float along = dot( q, envWay.xy ) / envWay.z, cell = floor( along );
    float d = abs( fract( along ) - 0.5 );
    float lamp = exp( -d * d * envWay.w ) * smoothstep( 0.15, 0.6, r.y );
    env += mix( envLampA, envLampB, step( 0.5, fract( cell * 0.5 + 0.25 ) ) ) * lamp;
    return env;
}
uniform float seconds;      // the race's clock: televisions, running lights, tubes that flicker
float chance( int number, float k ) { return fract( sin( float( number ) * 12.9898 + k * 78.233 ) * 43758.5453 ); }
// The room behind a window: the ray goes on through the pane into a box with a floor, walls, a lamp, a rug, a table and
// now and then somebody; which room it is, whether it is lit and in what colour follows from the window's number
// (Forge.cpp's windowLit does the same sums). at: where on the pane, code: its shape. @return what it shines with.
vec3 roomBehind( vec2 at, int number, int code, vec3 n, vec3 d, out float frame )
{
    bool  shop = code >= 18;
    float wide = shop ? float[6]( 2.0, 3.0, 4.5, 6.5, 9.0, 13.0 )[code - 18] : float[8]( 0.5, 0.8, 1.2, 1.8, 2.6, 4.0, 6.0, 9.0 )[code - 10];
    bool  lit = ( number * 73 + 41 ) % 100 < ( shop ? 88 : 46 );
    vec3  lamp = vec3[8]( vec3( 1.0, 0.74, 0.42 ), vec3( 1.0, 0.84, 0.60 ), vec3( 1.0, 0.66, 0.34 ), vec3( 0.70, 0.84, 1.0 ), vec3( 1.0, 0.80, 0.52 ),
                          vec3( 1.0, 0.45, 0.62 ), vec3( 0.62, 1.0, 0.78 ), vec3( 1.0, 0.90, 0.72 ) )[( number * 29 + 7 ) % 8];
    float power = lit ? 1.0 : 0.035;
    if ( !lit && !shop && chance( number, 9.0 ) < 0.16 )
    {
        lamp = vec3( 0.34, 0.52, 1.0 );   // a television
        power = 0.30 + 0.28 * chance( int( seconds * 7.0 ) + number, 4.0 );
    }
    // The pane's frame: about it and between its panes, never thinner than a pixel.
    vec2  p = vec2( ( at.x - 0.5 ) * wide, at.y - 0.5 ), px = max( fwidth( p ), 1e-4 );
    vec2  rim = vec2( 0.5 * wide, 0.5 ) - abs( p );
    float bars = wide < 1.0 ? abs( p.x ) : wide < 1.6 ? abs( abs( p.x ) - 0.0 ) : abs( mod( p.x + 0.5 * wide, 1.15 ) - 0.575 );
    frame = 1.0 - min( smoothstep( 0.04 - px.x, 0.04 + px.x, rim.x ), smoothstep( 0.04 - px.y, 0.04 + px.y, rim.y ) ) * smoothstep( 0.018 - px.x, 0.018 + px.x, bars );
    if ( !shop && wide < 1.3 ) frame = max( frame, 1.0 - smoothstep( 0.018 - px.y, 0.018 + px.y, abs( p.y - 0.12 ) ) );
    // Curtains and blinds hang right behind the pane.
    float drawn = shop ? 0.0 : chance( number, 1.0 );
    float cloth = wide * 0.5 * ( 1.0 - 0.75 * drawn * drawn );
    if ( !shop && drawn > 0.35 && abs( p.x ) > cloth )
        return lamp * power * 0.40 * ( 0.75 + 0.25 * sin( p.x * 55.0 ) ) * mix( vec3( 1.0 ), vec3( chance( number, 2.0 ), chance( number, 3.0 ), chance( number, 4.0 ) ), 0.35 );
    float blind = chance( number, 5.0 );
    if ( !shop && blind > 0.68 && p.y > 0.5 - ( blind - 0.68 ) * 2.6 ) return lamp * power * 0.34 * ( 0.8 + 0.2 * sin( p.y * 90.0 ) );
    // Into the room (sizes in the window's height).
    vec3  t = vec3( n.z, 0.0, -n.x ) * 1.0, r = vec3( dot( d, t ), d.y, max( -dot( d, n ), 0.02 ) ), o = vec3( p, 0.0 );
    vec3  half3 = vec3( 0.5 * wide + ( shop ? 0.02 : 0.35 ), shop ? 0.5 : 0.62, shop ? 1.5 : 1.9 );
    float side = ( sign( r.x ) * half3.x - o.x ) / ( abs( r.x ) < 1e-3 ? 1e-3 * ( r.x < 0.0 ? -1.0 : 1.0 ) : r.x );
    float flat2 = ( sign( r.y ) * half3.y - o.y ) / ( abs( r.y ) < 1e-3 ? 1e-3 * ( r.y < 0.0 ? -1.0 : 1.0 ) : r.y );
    float back = half3.z / r.z, hit = min( side, min( flat2, back ) );
    vec3  q = o + r * hit, wall = mix( vec3( 0.62, 0.58, 0.50 ), vec3( chance( number, 6.0 ), chance( number, 7.0 ), chance( number, 8.0 ) ), 0.30 ), c = wall;
    if ( hit == flat2 )
    {
        if ( r.y > 0.0 ) c = vec3( 0.75 );
        else
        {
            // Boards or tiles, and a rug on them.
            c = shop ? vec3( 0.42, 0.40, 0.38 ) * ( mod( floor( q.x * 3.0 ) + floor( q.z * 3.0 ), 2.0 ) < 0.5 ? 1.0 : 0.72 )
                     : vec3( 0.44, 0.30, 0.18 ) * ( 0.8 + 0.3 * chance( int( floor( q.x * 9.0 ) ) + 40, 1.0 ) );
            vec2 rug = abs( vec2( q.x, q.z - half3.z * 0.5 ) ) / vec2( 0.34 * wide + 0.12, 0.55 );
            if ( !shop && max( rug.x, rug.y ) < 1.0 ) c = mix( vec3( 0.5, 0.12, 0.10 ), vec3( 0.16, 0.24, 0.42 ), chance( number, 11.0 ) ) * ( max( rug.x, rug.y ) > 0.82 ? 1.5 : 1.0 );
        }
    }
    else if ( hit == back )
    {
        // A door or a picture on the back wall; shelves in a shop.
        if ( shop ) c = fract( ( q.y + 0.5 ) * 4.0 ) < 0.12 ? vec3( 0.2, 0.16, 0.12 ) : vec3( chance( int( floor( q.x * 6.0 ) ) + number, 1.0 ), chance( int( floor( q.x * 6.0 ) ) + number, 2.0 ), chance( int( floor( q.x * 6.0 ) ) + number, 3.0 ) ) * 0.7 + 0.15;
        else if ( abs( q.x - 0.2 * wide ) < 0.17 && q.y < 0.25 ) c = vec3( 0.30, 0.20, 0.13 );
        else if ( abs( q.x + 0.22 * wide ) < 0.2 && abs( q.y - 0.1 ) < 0.14 ) c = vec3( 0.75, 0.65, 0.35 ) * ( 0.4 + 0.8 * chance( number, 12.0 ) );
    }
    // Tables, beds, stands in a shop: tops at half the pane's height, seen with their parallax.
    float top = shop ? -0.22 : -0.34, step1 = shop ? 0.9 : max( 0.9, wide * 0.55 );
    if ( r.y < -1e-3 && o.y > top )
    {
        float tt = ( top - o.y ) / r.y;
        vec3  s = o + r * tt;
        float cell = floor( s.x / step1 );
        int   which = int( cell ) + 20 + number * 3;
        vec2  e = vec2( s.x - ( cell + 0.5 ) * step1, s.z - ( shop ? 0.55 : 0.75 ) );
        float lx = shop ? 0.30 : 0.26 + 0.16 * chance( which, 2.0 ), lz = shop ? 0.30 : 0.22 + 0.2 * chance( which, 3.0 );
        if ( tt < hit && abs( s.x ) < half3.x && chance( which, 1.0 ) < ( shop ? 0.9 : 0.6 ) && abs( e.x ) < lx && abs( e.y ) < lz )
        {
            q = s;
            c = shop ? vec3( 0.85, 0.82, 0.76 ) : vec3( 0.50, 0.36, 0.22 );
            // What lies on it.
            vec2 thing = abs( e - vec2( 0.08, -0.03 ) );
            if ( max( thing.x, thing.y ) < 0.13 ) c = vec3( chance( which, 5.0 ), chance( which, 6.0 ), chance( which, 7.0 ) ) * 0.9 + 0.1;
        }
    }
    // Somebody: a head and shoulders a step into the room, walking up and down.
    if ( lit && chance( number, 13.0 ) < 0.30 )
    {
        vec3 s = o + r * ( 0.55 / r.z );
        vec2 e = vec2( s.x - 0.3 * wide * sin( seconds * ( 0.15 + 0.3 * chance( number, 14.0 ) ) + float( number ) ), s.y );
        if ( 0.55 / r.z < hit && ( length( e - vec2( 0.0, 0.10 ) ) < 0.075 || ( abs( e.x ) < 0.13 - 0.05 * smoothstep( -0.05, 0.02, e.y ) && e.y < 0.02 ) ) )
            return lamp * power * 0.06;
    }
    vec3 l = vec3( 0.0, half3.y - 0.1, half3.z * 0.45 ) - q;
    l.x = shop ? mod( q.x + 0.6, 1.2 ) - 0.6 : l.x * 0.7;   // a row of lamps in a shop
    return c * lamp * power * ( 0.10 + 0.62 / ( 0.30 + dot( l, l ) ) );
}
void main()
{
    bool inner = abs( fragColor.a * 255.0 - 6.0 ) < 0.5;   // the cabin, the engine: they stay
    if ( partOnly > 0 || partLost > 0 )
    {
        int k = inner ? -1 : panelOf( fragLocal );
        if ( partOnly > 0 ? k != partOnly - 1 : k >= 0 && ( partLost & ( 1 << k ) ) != 0 ) discard;
    }
    vec3 n = normalize( fragNormal );
    int  what = int( fragColor.a * 255.0 + 0.5 );
    if ( what >= 10 && what < 26 && panes < 0.5 )
    {
        float frame;
        vec3  v = normalize( camPos - fragPos ), room = roomBehind( fragColor.rg, int( fragColor.b * 255.0 + 0.5 ), what, n, -v, frame );
        float edge = pow( 1.0 - clamp( dot( n, v ), 0.0, 1.0 ), 3.0 );
        vec3  wood = lighting( fragPos, n, vec3( 0.30, 0.29, 0.27 ), 0.05, 20.0 );
        vec3  glass = room * emitBoost * 0.62 + mirrored( fragPos, n, v ) * ( 0.10 + 0.55 * edge ) + lighting( fragPos, n, vec3( 0.02, 0.025, 0.03 ), 0.4, 60.0 );
        finalColor = vec4( fogged( mix( glass, wood, frame ), fragPos ), 1.0 );
        return;
    }
    if ( what == 7 )   // water: foam where something stands in it
    {
        float near = contactRect.w > 0.0 ? textureLod( contactMap, ( fragPos.xz - contactRect.xy ) * contactRect.z, 0.0 ).r : 0.0;
        finalColor = vec4( fogged( water( fragPos, fragColor.rgb, smoothstep( 0.08, 0.19, fragColor.b ), smoothstep( 0.30, 0.95, near ) ), fragPos ), 1.0 );
        return;
    }
    vec3 albedo = fragColor.rgb * tint.rgb;
    bool painted = abs( fragColor.a * 255.0 - 1.0 ) < 0.5;
    if ( painted && decal.w > 0.0 )
    {
        // The livery: seen from above, or from the side on the flanks.
        vec3  ln = normalize( fragLocalN );
        float a = clamp( fragLocal.z / carBox.z * 0.5 + 0.5, 0.002, 0.998 ), foot = max( length( dFdx( fragLocal ) ), length( dFdy( fragLocal ) ) );
        vec2  at = vec2( -1.0 );
        if ( ln.y > 0.5 ) at = vec2( a, ( 0.5 - clamp( fragLocal.x / carBox.x * 0.5, -0.49, 0.49 ) ) * 0.5 );
        else if ( abs( ln.x ) > 0.45 )
        {
            float h = 1.0 - clamp( fragLocal.y / carBox.y, 0.01, 0.99 );
            at = ln.x < 0.0 ? vec2( a, 0.5 + h * 0.25 ) : vec2( 1.0 - a, 0.75 + h * 0.25 );
        }
        if ( at.x >= 0.0 )
        {
            vec2 q = decal.xy + at * vec2( 0.25, 1.0 / 3.0 );
            vec4 d = textureLod( decalMap, vec2( q.x, 1.0 - q.y ), clamp( log2( max( foot * decal.z, 1.0 ) ), 0.0, 5.0 ) );
            albedo = albedo * ( 1.0 - d.a ) + d.rgb * tint.rgb;
        }
        if ( coat.y > 0.0 )   // flakes, seen only from near
            albedo *= 1.0 + coat.y * ( hash33( floor( fragLocal * 70.0 ) ).x - 0.45 ) * 0.6 * ( 1.0 - smoothstep( 0.004, 0.014, foot ) );
    }
    if ( dent > 0.0 && fragColor.a < 0.5 )
    {
        // Crumpled sheet: the normal bends over hollows a hand to an arm wide, soot lies in clouds.
        vec3 lp = fragLocal + 0.35 * blot( fragLocal * 1.9 + 41.0 );
        vec3 h = vec3( blot( lp * 3.4 + 3.1 ), blot( lp * 3.4 + 13.7 ), blot( lp * 3.4 + 27.3 ) );
        float amt = dent * smoothstep( 0.80 - dent * 0.62, 0.95 - dent * 0.55, blot( lp * 1.5 + 5.0 ) + 0.12 );
        n = normalize( n + ( h - 0.5 ) * amt * 2.6 );
        float soot = smoothstep( 0.40, 0.75, blot( lp * 1.6 + 7.7 ) ) * dent;
        albedo *= 1.0 - soot * 0.65;
    }
    float em = fragColor.a, shine = abs( gloss ), sp = specular;
    if ( what > 25 && what < 28 ) em = 0.9;
    bool  prop = gloss < 0.0;   // things by the road: only what says so mirrors anything
    if ( em < 0.5 && dot( scars, vec4( 1.0 ) ) > 0.01 )
    {
        // Scratches: long lines along the flanks, across nose and tail, down to the bare metal.
        vec3  l = vec3( fragLocal.x / carBox.x, fragLocal.y, fragLocal.z / carBox.z );
        float front = smoothstep( 0.72, 0.98, -l.z ) * scars.x, rear = smoothstep( 0.72, 0.98, l.z ) * scars.z;
        float side = smoothstep( 0.60, 0.95, abs( l.x ) ) * ( l.x > 0.0 ? scars.y : scars.w );
        float lines = side > max( front, rear ) ? blot( vec3( fragLocal.x * 26.0, l.y * 26.0, fragLocal.z * 1.3 ) ) : blot( vec3( fragLocal.x * 1.6, l.y * 26.0, fragLocal.z * 26.0 ) );
        float much = max( side, max( front, rear ) ) * ( 0.6 + 0.8 * blot( fragLocal * 1.7 + 4.0 ) );
        float bare = smoothstep( 1.0 - 0.62 * much, 1.10 - 0.62 * much, lines + 0.12 );
        albedo = mix( albedo, vec3( 0.42, 0.41, 0.40 ), bare );
        albedo *= 1.0 - 0.35 * much * smoothstep( 0.45, 0.7, lines ) * ( 1.0 - bare );
        shine *= 1.0 - 0.6 * bare;
    }
    if ( grime.a > 0.01 && em < 0.5 )
    {
        // Dirt: thick on the sills and behind, splashes on the roof; it takes the shine away.
        float h = fragLocal.y / carBox.y, zn = fragLocal.z / carBox.z;
        vec3  q = fragLocal + 0.55 * vec3( blot( fragLocal * 1.7 + 3.0 ), blot( fragLocal * 1.7 + 17.0 ), blot( fragLocal * 1.7 + 31.0 ) );
        float b = 0.45 * blot( q * 2.3 ) + 0.33 * blot( q * 5.9 ) + 0.22 * blot( q * 14.0 );
        float cover = grime.a * ( 0.50 + 0.55 * ( 1.0 - smoothstep( 0.1, 0.8, h ) ) + 0.22 * smoothstep( -0.2, 1.0, zn ) + 0.12 * smoothstep( 0.4, 1.0, abs( fragLocal.x / carBox.x ) ) );
        float film = min( cover * 0.62, 0.62 ) * ( 0.55 + 0.8 * b ), caked = smoothstep( 0.71 - 0.64 * cover, 0.93 - 0.64 * cover, b + 0.06 ) * 0.92;
        float k = max( film, caked );
        albedo = mix( albedo, grime.rgb * ( 0.78 + 0.45 * b ), k );
        shine *= 1.0 - 0.9 * k;
        sp *= 1.0 - 0.8 * k;
    }
    if ( !prop ) glance = 0.05;
    // A car's flanks darken towards the road.
    if ( !prop && decal.w > 0.0 && em < 0.1 ) albedo *= mix( 0.42, 1.0, smoothstep( 0.05, 0.62, fragLocal.y / carBox.y ) );
    vec3 col = lighting( fragPos, n, albedo, sp, 40.0 );
    if ( !prop && !inner && em < 0.1 )
    {
        // The rim: where a car's body bends away from the camera it takes the sky, a line round it that tells it from the road.
        float away = 1.0 - max( dot( n, normalize( camPos - fragPos ) ), 0.0 );
        float side = 0.55 + 0.45 * dot( n, -sunDir );
        col += ( envTop * 1.6 + sunColor * 0.16 + vec3( 0.05, 0.06, 0.08 ) ) * smoothstep( 0.30, 0.85, away ) * side * smoothstep( 0.1, 0.7, fragLocal.y / carBox.y );
    }
    if ( panes > 0.5 )
    {
        // Glass: what it mirrors lies over what is behind it; tinted panes hold more of the view back than a lamp's cover.
        float code = em * 255.0, hold = code > 4.5 ? 0.45 : code > 2.5 ? 0.10 : 0.42;
        vec3  v = normalize( camPos - fragPos );
        float face = dot( n, v ), edge = pow( 1.0 - min( abs( face ), 1.0 ), 3.0 );
        vec3  env = mirrored( fragPos, face < 0.0 ? -n : n, v ) * ( 0.22 + 0.6 * edge ) * shine;
        float a = clamp( max( max( hold + 0.4 * edge, grime.a * 0.35 ), max( env.r, max( env.g, env.b ) ) * 0.8 ), 0.0, 0.97 );
        col = mix( ( col * hold + env ) / a, vec3( 2.2, 2.1, 2.0 ), tint.a );
        finalColor = vec4( fogged( col, fragPos ), a );
        return;
    }
    if ( what == 26 )   // running lights: every third bulb is dark, and the dark ones move on
        em = fract( ( fragPos.x + fragPos.y + fragPos.z ) * 0.55 - seconds * 1.6 ) < 0.34 ? 0.12 : 0.95;
    else if ( what == 27 )   // a tube that has seen better days
        em = 0.9 * ( chance( int( seconds * 11.0 ), 3.0 ) < 0.10 && fract( seconds * 0.13 ) < 0.35 ? 0.35 : 1.0 );
    col += fragColor.rgb * em * emitBoost;
    float code = em * 255.0;
    if ( shine > 0.0 && em < 0.5 && ( !prop || ( code > 0.5 && code < 5.5 ) ) )
    {
        float how = inner ? 0.05 : code > 3.5 ? 0.75 : code > 1.5 ? 0.4 : painted ? ( prop ? 0.17 : coat.x ) : 0.12;
        vec3  v = normalize( camPos - fragPos );
        float edge = pow( 1.0 - clamp( dot( n, v ), 0.0, 1.0 ), 4.0 );
        vec3  env = mirrored( fragPos, n, v );
        if ( ( code > 3.5 && !inner ) || ( painted && !prop && coat.z > 0.5 ) ) env *= albedo * 1.6;
        // What is mirrored takes the place of a part of the paint's own light: the colour stays deep.
        float k = shine * ( how + ( 1.0 - how ) * 0.4 * edge );
        col = col * ( 1.0 - ( code > 3.5 && !inner ? 1.15 : 0.7 ) * k ) + env * k;   // (metal has next to no colour of its own light)
    }
    col = mix( col, vec3( 2.2, 2.1, 2.0 ), tint.a );
    finalColor = vec4( fogged( col, fragPos ), 1.0 );
}
)";

// The ground: one shader for the road, the shoulders, the patches and the land around, its look drawn from the
// surface kind (in the colour's alpha), the distance along the track and the side position (texture coordinates).
const char *SurfaceFsBody = R"(
in vec3 fragPos;
in vec3 fragNormal;
in vec4 fragColor;
in vec2 fragUV;
in vec2 fragUV2;
uniform vec3 lineColor;
uniform vec3 groundA;
uniform vec3 groundB;
uniform float wet;
uniform vec4 roadK;        // the lap's length, the starting places (0 none), rubber on the line, repairs
uniform sampler2D paintMap;   // what is painted on the road: rows of text, white on black
uniform vec4 adAt[4];      // where along the lap, its length, its middle across, its width
uniform vec4 adRow[4];     // the row's top and height in the texture, which way up (0..3), on
uniform vec4 mouth[2];     // where a side way leaves and meets the road: from, to (along the lap), its side, on
uniform float landStyle;   // the venue's ground: 1 junk, 2 desert, 3 cemetery, 4 docks, 5 snow, 6 swamp, 7 refinery, 8 city, 9 fair, 10 proving, 11 estate, 12 underground, 13 lake, 14 airport
uniform int  iceCount;        // the lake's thin places near the view
uniform vec4 iceAt[8];        // where (x, z), how wide, how cracked (0..1; 2 and the seconds since: a hole)
uniform float time;
uniform sampler2D rutMap;     // what the tyres dug into loose ground
uniform vec4 rutK;            // the map's corner, 1 / its size, a point of it (share)
uniform sampler2D dryMap;     // across the road and along the lap: how dry the wheels have driven it
uniform float dryK;           // whether it counts
uniform vec3 edgeCol;         // the shoulders' colour: it lies on the road's edge
uniform vec4 edgeK;           // the shoulders' kind, how much of it drifts onto the road, kerbs (1), how worn the road is
uniform vec4 drains;          // manholes (one in so many metres), gullies, sealed cracks, wandering cracks: 0 none .. 1
out vec4 finalColor;
// A hash without sin(): stays smooth far from the origin (the sin hash turns blocky at large world coordinates).
float hash( vec2 p )
{
    vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
    p3 += dot( p3, p3.yzx + 33.33 );
    return fract( ( p3.x + p3.y ) * p3.z );
}
uniform sampler2D noiseMap;   // 256 x 256 random values: smooth noise with one read
float noise( vec2 p )
{
    vec2 i = floor( p ), f = fract( p );
    f = f * f * ( 3.0 - 2.0 * f );
    return textureLod( noiseMap, ( i + f + 0.5 ) / 256.0, 0.0 ).r;
}
float fbm( vec2 p ) { return textureLod( fbmMap, p / 64.0, 0.0 ).r; }
vec2 cells( vec2 p )
{
    vec2 i = floor( p ), f = fract( p );
    float d1 = 8.0, d2 = 8.0;
    for ( int y = -1; y <= 1; ++y )
        for ( int x = -1; x <= 1; ++x )
        {
            vec2 g = vec2( x, y );
            vec2 o = vec2( hash( i + g ), hash( i + g + 17.3 ) ) * 0.8 + 0.1;
            float d = length( g + o - f );
            if ( d < d1 ) { d2 = d1; d1 = d; } else if ( d < d2 ) d2 = d;
        }
    return vec2( d1, d2 );
}
void main()
{
    int kind = int( fragColor.a * 255.0 + 0.5 );
    int role = int( fragUV2.y + 0.5 );   // 0 road (+ the racing line's place, 0..0.45), 1 shoulder, 2 land, 3 patch
    vec2 w = fragPos.xz;
    float s = fragUV.x, lat = fragUV.y, halfW = fragUV2.x;
    vec3 base = fragColor.rgb;
    float rim = 1.0;   // a patch: 0 at its edge .. 1 well inside
    if ( role == 3 && kind > 2 && kind != 9 && kind != 10 )
    {
        // Mud, sand, ice ... end in a ragged line, not in a ruler's. (fragUV2: across it -1 .. 1, 3 + the metres from its
        // nearer end, up to three, by 0.13.)
        float wide = length( vec2( dFdx( lat ), dFdy( lat ) ) ) / max( length( vec2( dFdx( halfW ), dFdy( halfW ) ) ), 1e-6 );
        vec2  far = max( 3.0 - vec2( ( 1.0 - abs( halfW ) ) * wide, ( fragUV2.y - 3.0 ) / 0.13 ), 0.0 );   // round corners
        float inside = 3.0 - length( far ) - 1.15 * smoothstep( 0.25, 0.75, noise( w * 0.42 + 5.0 ) ) - 0.5 * noise( w * 1.3 ) - 0.16 * noise( w * 4.0 );
        if ( inside < 0.0 ) discard;
        rim = smoothstep( 0.0, 0.7, inside );
    }
    float spec = 0.04, rough = 24.0, hard = 1.0;
    vec3 n = role == 5 ? normalize( fragNormal ) : vec3( 0.0, 1.0, 0.0 );
    float big = fbm( w * 0.045 );
    float mid = fbm( w * 0.4 );
    float fine = noise( w * 6.0 );
    // Its relief (GroundArt.cpp): how it leans, how high it is, the layer's mark. `lean` is how strongly it shows.
    // `rise` gathers what stands out of the ground or sinks into it (m): holes, covers, kerbs' ridges.
    float rise = 0.0;
    int   st = int( landStyle + 0.5 ), layer = reliefOf( kind );
    float swap = noise( w * 0.11 + 31.0 ), lean = 0.8;
    vec4  rel = vec4( 0.0, 0.0, 0.5, 0.0 );
    if ( layer >= 0 && reliefOn > 0.5 ) rel = relief( layer, w, swap );
    float worn = edgeK.w;
    vec3 col = base;
    float pond = 0.0, shore = 0.0;   // how much of it is water, how near its edge
    vec3  deep = vec3( 0.0 );
    if ( role == 2 ) base = mix( groundA, groundB, smoothstep( 0.35, 0.7, big ) );
    if ( kind == 0 )        // asphalt
    {
        col = base * ( 0.80 + 0.32 * mid ) * ( 0.66 + 0.62 * rel.z );
        col = mix( col, base * 1.65 + 0.02, 0.35 * smoothstep( 0.35, 0.7, rel.w ) );   // pale stones in the tar
        col *= 0.9 + 0.2 * smoothstep( 0.55, 0.75, fbm( w * 0.09 + 9.0 ) );   // patched repairs
        spec = 0.05 + 0.12 * rel.z;
        lean = 1.0;
    }
    else if ( kind == 1 )   // concrete: slabs
    {
        col = base * ( 0.86 + 0.2 * mid );
        float jx = smoothstep( 0.06, 0.0, abs( fract( s / 5.0 ) - 0.5 ) - 0.47 );
        float jy = role == 0 ? smoothstep( 0.06, 0.0, abs( lat ) - 0.0 ) * 0.0 : 0.0;
        vec2 slab = fract( w / 5.0 );
        float grid = max( smoothstep( 0.97, 1.0, slab.x ), smoothstep( 0.97, 1.0, slab.y ) );
        if ( role == 0 ) jy = smoothstep( 0.05, 0.02, abs( lat ) );                    // two lanes of slabs
        col *= 0.74 + 0.5 * rel.z;
        col *= 1.0 - 0.45 * max( max( jx, jy ), role == 0 ? 0.0 : grid ) - 0.4 * rel.w;
        if ( role == 0 )
        {
            // Each slab a little its own way: its shade, its tilt, a corner that broke off now and then.
            vec2  id = vec2( floor( s / 5.0 + 0.5 ), step( 0.0, lat ) );
            float h = hash( id + 3.0 );
            col *= 0.88 + 0.2 * h;
            n.xz += ( vec2( hash( id + 7.0 ), hash( id + 11.0 ) ) - 0.5 ) * 0.05;
            vec2  corner = vec2( abs( fract( s / 5.0 ) - 0.5 ) * 5.0, abs( lat ) );
            float broke = step( 0.8, hash( id + 19.0 ) ) * smoothstep( 0.9, 0.8, corner.x + corner.y + 0.35 * ( noise( w * 2.2 ) - 0.5 ) );
            col *= 1.0 - 0.38 * broke;
        }
        else
            col *= 0.92 + 0.12 * hash( floor( w / 5.0 ) );
        spec = 0.06;
        lean = 0.7;
    }
    else if ( kind == 2 )   // cobble
    {
        float gap = smoothstep( 0.1, 0.5, rel.z );
        col = base * ( 0.62 + 0.75 * rel.w ) * ( 0.8 + 0.3 * mid ) * mix( 0.32, 1.0, gap );
        col = mix( col, vec3( 0.10, 0.14, 0.06 ), ( 1.0 - gap ) * 0.7 * smoothstep( 0.5, 0.65, fbm( w * 0.12 + 5.0 ) ) );   // moss
        spec = 0.16 * gap;
        rough = 40.0;
        lean = 1.15;
    }
    else if ( kind == 3 )   // dirt: ruts along the way
    {
        // Beaten earth with stones in it, more of them in patches.
        float st2 = smoothstep( 0.45, 0.7, fbm( w * 0.17 + 7.0 ) ), loose = mix( 0.3, 1.0, st2 );
        col = base * ( 0.72 + 0.4 * mid ) * ( 0.9 + 0.2 * fine ) * mix( 1.0, 0.62 + 0.85 * rel.z, loose );
        col = mix( col, base * ( 0.7 + 0.9 * rel.w ), 0.45 * loose * smoothstep( 0.45, 0.7, rel.z ) );
        lean = 0.35 + 0.65 * loose;
        if ( role == 0 ) col *= 1.0 - 0.09 * smoothstep( 1.4, 0.2, abs( abs( lat ) - halfW * 0.45 ) );
        hard = 0.4;
    }
    else if ( kind == 4 )   // gravel
    {
        col = base * ( 0.55 + 0.75 * rel.w ) * ( 0.45 + 0.85 * smoothstep( 0.0, 0.7, rel.z ) ) * ( 0.85 + 0.25 * mid );
        lean = 1.1;
        hard = 0.3;
    }
    else if ( kind == 5 )   // sand: ripples
    {
        col = base * ( 0.80 + 0.32 * rel.z ) * ( 0.9 + 0.15 * mid ) * ( 0.94 + 0.1 * fine );
        lean = 1.2;
        if ( role == 0 ) col *= 1.0 - 0.05 * smoothstep( 1.4, 0.2, abs( abs( lat ) - halfW * 0.45 ) );
        hard = 0.2;
    }
    else if ( kind == 6 )   // mud: dark, shiny where it is wet
    {
        float pud = max( smoothstep( 0.5, 0.65, fbm( w * 0.25 + 2.0 ) + 0.25 * ( 0.4 - rel.z ) ), rel.w );
        col = base * ( 0.7 + 0.35 * mid ) * ( 0.6 + 0.7 * rel.z ) * mix( 1.0, 0.55, pud );
        lean = 1.6 * ( 1.0 - 0.85 * pud );
        spec = 0.15 + 0.9 * pud;
        rough = mix( 16.0, 90.0, pud );
        hard = 0.2;
    }
    else if ( kind == 7 )   // snow: bright; the wheel tracks come with the race (rutMap)
    {
        col = base * ( 0.92 + 0.1 * mid ) * ( 0.86 + 0.22 * rel.z );
        lean = 1.5;
        spec = 0.25 * step( 0.985, hash( floor( w * 30.0 ) ) ) + 0.05;
        rough = 60.0;
        hard = 0.0;
    }
    if ( kind == 7 && role < 2 && int( landStyle + 0.5 ) == 13 )
    {
        // The road over the lake: the wind has swept it, the ice shows through in long streaks.
        float bare = smoothstep( 0.47, 0.60, fbm( w * 0.055 + 2.0 ) + 0.10 * ( noise( vec2( s * 0.12, lat * 1.1 ) ) - 0.5 ) );
        vec2  c = cells( w * 0.11 );
        vec3  ice = mix( vec3( 0.23, 0.38, 0.46 ), vec3( 0.36, 0.52, 0.60 ), mid );
        ice = mix( ice, vec3( 0.80, 0.90, 0.95 ), 0.6 * smoothstep( 0.03, 0.0, c.y - c.x ) );
        col = mix( col, ice, bare * ( role == 0 ? 0.62 : 0.35 ) );
        spec = mix( spec, 0.7, bare );
        rough = mix( rough, 130.0, bare );
    }
    else if ( kind == 8 )   // ice: glossy, cracked
    {
        col = base * ( 0.85 + 0.2 * mid );
        vec2  c = cells( w * 0.7 );
        float crack = smoothstep( 0.02, 0.0, c.y - c.x );
        col = mix( col, vec3( 0.9, 0.96, 1.0 ), crack * 0.5 );
        spec = 0.9;
        rough = 140.0;
        hard = 0.0;
    }
    else if ( kind == 9 )   // metal plates: a raised diamond pattern
    {
        vec2 q = w * 3.0;
        float d1 = abs( fract( q.x + q.y ) - 0.5 ), d2 = abs( fract( q.x - q.y ) - 0.5 );
        float bump = smoothstep( 0.1, 0.0, min( d1, d2 ) );
        vec2 plate = fract( w / 3.0 );
        float seam = max( smoothstep( 0.98, 1.0, plate.x ), smoothstep( 0.98, 1.0, plate.y ) );
        col = base * ( 0.8 + 0.25 * mid ) * ( 1.0 + 0.15 * bump ) * ( 1.0 - 0.5 * seam );
        col *= 0.85 + 0.25 * smoothstep( 0.6, 0.8, fbm( w * 0.3 + 7.0 ) ) * vec3( 1.1, 0.8, 0.6 );   // rust
        spec = 0.5;
        rough = 50.0;
    }
    else if ( kind == 10 )  // wood: planks across the way
    {
        float along = role == 3 || role == 0 ? s : w.x;
        float plank = floor( along / 0.32 );
        float gap = smoothstep( 0.0, 0.05, abs( fract( along / 0.32 ) - 0.5 ) - 0.44 );
        float grain = noise( vec2( lat * 1.5, plank * 7.0 ) * vec2( 2.0, 1.0 ) + vec2( noise( vec2( lat * 0.3, plank ) ) * 3.0 ) );
        col = base * ( 0.75 + 0.35 * hash( vec2( plank, 3.0 ) ) ) * ( 0.85 + 0.25 * grain ) * ( 1.0 - 0.6 * gap );
        spec = 0.06;
    }
    else if ( kind == 11 )  // water over the road: shallow at its edge, murky in the middle
    {
        // The road shows through where it is shallow.
        pond = 0.25 + 0.60 * smoothstep( 0.0, 0.9, rim );
        col = vec3( 0.055, 0.052, 0.050 ) * ( 0.7 + 0.6 * mid );
        deep = base * vec3( 0.26, 0.28, 0.30 );
        shore = 0.35 * smoothstep( 0.45, 0.05, rim );
        hard = 0.0;
    }
    else if ( kind == 12 )  // grass: blades and patches
    {
        col = base * ( 0.7 + 0.45 * mid ) * ( 0.42 + 1.0 * rel.z );
        lean = 1.0;
        col = mix( col, col * vec3( 1.25, 1.1, 0.6 ), smoothstep( 0.6, 0.8, fbm( w * 0.15 + 3.0 ) ) );
        hard = 0.3;
    }
    else if ( kind == 13 )  // oil: black with a rainbow sheen
    {
        float th = fbm( w * 0.8 + time * 0.05 );
        col = vec3( 0.03 ) + 0.06 * ( 0.5 + 0.5 * cos( 6.2831 * ( th * 2.0 + vec3( 0.0, 0.33, 0.67 ) ) ) );
        spec = 1.2;
        rough = 120.0;
    }
    else
        col = base * ( 0.8 + 0.3 * mid );
    if ( role == 2 )
    {
        // The land: larger patches, a darker line along the track's edge where the wall stands.
        col *= 0.88 + 0.24 * big;
        // Its own life, by venue (landStyle): tyre tracks wandering off, specks of stone, worn patches, and what each
        // place leaves on the ground.
        float speck = noise( w * 1.9 + 13.0 );
        col *= 1.0 - 0.16 * smoothstep( 0.86, 0.93, speck ) + 0.10 * smoothstep( 0.10, 0.04, speck );
        float ruts = abs( fbm( w * 0.021 + 17.0 ) - 0.5 );
        float rut = smoothstep( 0.005, 0.0, abs( ruts - 0.013 ) ) + smoothstep( 0.005, 0.0, abs( ruts - 0.026 ) );
        float rutsOn = smoothstep( 0.45, 0.6, noise( w * 0.012 + 3.0 ) );
        col *= 1.0 - 0.2 * rut * rutsOn * ( st == 2 || st == 4 || st == 7 || st == 8 ? 0.4 : 1.0 );
        if ( st == 1 )   // junkyard: oil pools with a sheen, bits of metal glinting
        {
            float depth = fbm( w * 0.07 + 31.0 );
            float oil = smoothstep( 0.66, 0.72, depth );
            if ( oil > 0.0 )
            {
                // The sheen as a thin film: its colours run in soft bands along the pool's outline, gently warped,
                // and fade towards the deep middle (a grid of coloured dots read as a picture fault).
                float film = ( depth - 0.66 ) * 14.0 + 0.8 * fbm( w * 0.3 + 5.0 );
                vec3  sheen = 0.5 + 0.5 * cos( 6.2831 * ( film + vec3( 0.0, 0.33, 0.67 ) ) );
                float rim = 1.0 - 0.7 * smoothstep( 0.72, 0.8, depth );
                col = mix( col, vec3( 0.03, 0.025, 0.02 ) + 0.06 * sheen * rim, oil * 0.9 );
            }
            spec = max( spec, oil * 0.6 );
            rough = mix( rough, 90.0, oil );
            col += vec3( 0.25 ) * step( 0.992, hash( floor( w * 5.0 ) + 7.0 ) );
        }
        else if ( st == 2 )   // desert: cracked hardpan in the hollows
        {
            float pan = smoothstep( 0.55, 0.65, fbm( w * 0.03 + 5.0 ) );
            col = mix( col, col * vec3( 1.08, 1.0, 0.9 ), pan );
            if ( pan > 0.0 )
            {
                vec2 c = cells( w * 0.55 );
                col *= 1.0 - 0.35 * pan * smoothstep( 0.06, 0.0, c.y - c.x );
            }
        }
        else if ( st == 3 || st == 11 )   // cemetery, estate: gravel paths between the graves; the estate's lawn mown in stripes
        {
            float path = smoothstep( 0.012, 0.004, abs( fbm( w * 0.016 + 9.0 ) - 0.5 ) );
            if ( path > 0.0 )
            {
                vec4 g = relief( 3, w, swap );
                vec3 gravel = vec3( 0.42, 0.4, 0.37 ) * ( 0.6 + 0.5 * g.w ) * ( 0.5 + 0.8 * g.z );
                col = mix( col, gravel, path * 0.85 );
                rel.xy = mix( rel.xy, g.xy, path );
            }
            if ( st == 11 ) col *= 0.93 + 0.1 * step( 0.5, fract( ( w.x + w.y ) * 0.125 ) ) * ( 1.0 - path );
        }
        else if ( st == 4 || st == 7 )   // docks, refinery: concrete slabs, oil stains, faded yellow lines
        {
            vec2  g = abs( fract( w / 4.0 ) - 0.5 );
            float joint = smoothstep( 0.49, 0.5, max( g.x, g.y ) );
            float slab = hash( floor( w / 4.0 ) );
            vec3  conc = vec3( 0.36, 0.36, 0.35 ) * ( 0.85 + 0.25 * slab ) * ( 0.85 + 0.2 * mid );
            float paved = smoothstep( 0.35, 0.45, noise( w * 0.02 + 11.0 ) );
            col = mix( col, conc * ( 1.0 - 0.35 * joint ), paved );
            float stain = smoothstep( 0.7, 0.76, fbm( w * 0.11 + 13.0 ) );
            col *= 1.0 - 0.55 * stain;
            float line = smoothstep( 0.06, 0.0, abs( fract( w.x / 12.0 + 0.5 * noise( w * 0.01 ) ) - 0.5 ) - 0.47 ) * paved;
            col = mix( col, vec3( 0.55, 0.45, 0.12 ), line * 0.6 * step( 0.5, noise( w * 0.03 ) ) );
        }
        else if ( st == 5 )   // pass: snow drifts, blue in the hollows, sparkling
        {
            col *= 0.94 + 0.1 * smoothstep( 0.4, 0.6, fbm( w * 0.08 ) );
            col = mix( col, col * vec3( 0.86, 0.92, 1.05 ), smoothstep( 0.55, 0.3, mid ) * 0.6 );
            col += vec3( 0.4 ) * step( 0.996, hash( floor( w * 9.0 ) ) );
        }
        else if ( st == 6 )   // swamp: black water in the mud, shining
        {
            float depth = fbm( w * 0.05 + 21.0 ), pool = smoothstep( 0.600, 0.625, depth );
            col *= 1.0 - 0.45 * smoothstep( 0.56, 0.60, depth );   // the bank is wet
            // Duckweed drifts at the edges.
            float weed = smoothstep( 0.50, 0.56, fbm( w * 0.7 + vec2( time * 0.02, 3.0 ) ) ) * ( 1.0 - smoothstep( 0.645, 0.70, depth ) ) * pool;
            col = mix( col, vec3( 0.15, 0.21, 0.05 ) * ( 0.65 + 0.7 * fine ), weed );
            pond = pool * ( 1.0 - weed );
            deep = vec3( 0.020, 0.034, 0.024 );
            lean *= 1.0 - pool;
        }
        else if ( st == 8 )   // downtown: pavement tiles, kerbs, a manhole now and then
        {
            vec2  g = abs( fract( w / 1.2 ) - 0.5 );
            float joint = smoothstep( 0.47, 0.5, max( g.x, g.y ) );
            col = mix( col, vec3( 0.3, 0.3, 0.32 ) * ( 0.9 + 0.2 * hash( floor( w / 1.2 ) ) ), 0.8 );
            col *= 1.0 - 0.3 * joint;
            vec2 m = fract( w / 9.0 ) - 0.5;
            float hole = step( length( m * 9.0 ), 0.35 ) * step( 0.7, hash( floor( w / 9.0 ) ) );
            col = mix( col, vec3( 0.12, 0.12, 0.13 ), hole );
        }
        else if ( st == 9 )   // fairground: sawdust paths, trampled grass, confetti
        {
            float path = smoothstep( 0.02, 0.008, abs( fbm( w * 0.02 + 4.0 ) - 0.5 ) );
            col = mix( col, vec3( 0.55, 0.42, 0.26 ) * ( 0.85 + 0.3 * fine ), path * 0.9 );
            float h = hash( floor( w * 6.0 ) + 3.0 );
            vec3  conf = h > 0.995 ? vec3( 0.9, 0.2, 0.3 ) : h > 0.99 ? vec3( 0.2, 0.5, 0.9 ) : h > 0.985 ? vec3( 0.95, 0.85, 0.2 ) : col;
            col = conf;
        }
        else if ( st == 10 )   // proving ground: shell craters, scorched
        {
            vec2  c = cells( w * 0.06 );
            float crater = smoothstep( 0.22, 0.12, c.x ) * step( 0.6, hash( floor( w * 0.06 ) ) );
            float rim = smoothstep( 0.04, 0.0, abs( c.x - 0.24 ) ) * step( 0.6, hash( floor( w * 0.06 ) ) );
            col *= 1.0 - 0.45 * crater;
            col *= 1.0 + 0.15 * rim;
        }
        else if ( st == 12 )   // underground: bands of ballast with rails, bands of platform tiles, a yellow line between
        {
            float band = floor( w.y / 11.0 ), q = w.y - band * 11.0;
            float rails = step( 0.45, hash( vec2( band, 3.0 ) ) );
            vec3  stones = vec3( 0.16, 0.15, 0.14 ) * ( 0.5 + 0.9 * hash( floor( w * 5.0 ) ) ) * ( 0.75 + 0.5 * mid );
            for ( int k = 0; k < 2; ++k )
            {
                float c = abs( q - ( k == 0 ? 3.0 : 8.0 ) );
                float sleeper = step( c, 1.35 ) * step( fract( w.x / 0.72 ), 0.36 );
                stones = mix( stones, vec3( 0.20, 0.15, 0.10 ) * ( 0.7 + 0.5 * fine ), sleeper );
                float rail = smoothstep( 0.075, 0.045, abs( c - 0.75 ) );
                stones = mix( stones, vec3( 0.45, 0.42, 0.40 ), rail );
                spec = max( spec, rail * rails * 0.9 );
            }
            vec2  g = abs( fract( w / 0.5 ) - 0.5 );
            vec3  tiles = vec3( 0.40, 0.41, 0.38 ) * ( 0.8 + 0.25 * hash( floor( w / 0.5 ) ) ) * ( 1.0 - 0.4 * smoothstep( 0.45, 0.5, max( g.x, g.y ) ) );
            tiles *= 1.0 - 0.45 * smoothstep( 0.55, 0.7, fbm( w * 0.13 + 3.0 ) );
            float rim = min( q, 11.0 - q );
            tiles = mix( tiles, vec3( 0.62, 0.50, 0.08 ), step( abs( rim - 0.9 ), 0.12 ) );
            tiles *= 1.0 - 0.6 * step( rim, 0.25 );
            col = mix( tiles, stones, rails );
            float damp = smoothstep( 0.6, 0.68, fbm( w * 0.06 + 14.0 ) );
            col *= 1.0 - 0.35 * damp;
            spec = max( spec, 0.7 * damp );
            rough = mix( rough, 130.0, damp );
        }
        else if ( st == 13 )   // the lake: black ice with long white cracks, snow blown over it
        {
            vec2  c = cells( w * 0.085 + 0.35 * vec2( noise( w * 0.3 ), noise( w * 0.3 + 9.0 ) ) );
            float crack = smoothstep( 0.022, 0.0, c.y - c.x ) + 0.45 * smoothstep( 0.10, 0.0, c.y - c.x );
            vec3  deep = mix( vec3( 0.10, 0.20, 0.27 ), vec3( 0.20, 0.36, 0.44 ), mid );
            deep += vec3( 0.25, 0.30, 0.32 ) * step( 0.985, hash( floor( w * 4.0 ) ) ) * step( 0.5, big );   // bubbles in it
            deep = mix( deep, vec3( 0.74, 0.86, 0.92 ), min( crack, 1.0 ) * 0.7 );
            float snow = smoothstep( 0.44, 0.60, fbm( w * 0.045 + 6.0 ) + 0.12 * ( fine - 0.5 ) );
            vec3  drift = groundB * ( 0.86 + 0.2 * mid );
            col = mix( deep, drift, snow );
            spec = mix( 0.95, 0.08, snow );
            rough = mix( 170.0, 40.0, snow );
        }
        else if ( st == 14 )   // the airport: concrete in slabs, taxiway lines, rubber, grass between
        {
            float grass = smoothstep( 0.60, 0.64, fbm( w * 0.022 + 8.0 ) );
            vec2  g = abs( fract( w / 6.0 ) - 0.5 );
            float joint = smoothstep( 0.485, 0.5, max( g.x, g.y ) );
            vec3  conc = groundA * ( 0.82 + 0.22 * hash( floor( w / 6.0 ) ) ) * ( 0.88 + 0.2 * mid ) * ( 1.0 - 0.35 * joint );
            float black = smoothstep( 0.62, 0.75, noise( vec2( w.x * 0.045, w.y * 0.9 ) ) ) * smoothstep( 0.5, 0.7, noise( w * 0.02 + 4.0 ) );
            conc *= 1.0 - 0.45 * black;
            float at = w.y - 34.0 * floor( w.y / 34.0 ) - 17.0 + 3.0 * ( noise( vec2( w.x * 0.02, floor( w.y / 34.0 ) * 5.0 ) ) - 0.5 );
            conc = mix( conc, vec3( 0.05 ), smoothstep( 0.42, 0.34, abs( at ) ) * 0.7 );
            conc = mix( conc, vec3( 0.80, 0.60, 0.06 ), smoothstep( 0.17, 0.11, abs( at ) ) * ( 0.7 + 0.3 * fine ) );
            vec3  lawn = groundB * ( 0.7 + 0.45 * mid ) * ( 0.8 + 0.35 * fine );
            vec4  gr = relief( 5, w, swap );
            lawn *= 0.5 + 0.9 * gr.z;
            conc *= 0.76 + 0.46 * rel.z;
            rel.xy = mix( rel.xy, gr.xy, grass );
            col = mix( conc, lawn, grass );
        }
    }
    if ( role == 4 )
    {
        // A side way: a track beaten into the ground, darker than what lies beside it, two ruts and the marks of tyres
        // in it; its edges fray out.
        float fray = halfW - abs( lat ) + ( noise( w * 1.3 ) - 0.5 ) * 1.5 + ( fine - 0.5 ) * 0.5;
        if ( fray < 0.25 ) discard;
        float rut = smoothstep( 0.62, 0.15, abs( abs( lat ) - 0.95 ) ), tread = step( 0.45, fract( s * 2.6 + abs( lat ) * 0.7 ) );
        vec3  earth = mix( col, vec3( dot( col, vec3( 0.34 ) ) ) * vec3( 1.05, 0.88, 0.68 ), 0.6 );
        col = mix( col, earth * ( 0.62 + 0.25 * mid ), smoothstep( 0.2, 1.4, fray ) );
        col *= 1.0 - 0.34 * rut - 0.12 * rut * tread;
        col *= 0.85 + 0.35 * step( 0.95, hash( floor( w * 7.0 ) ) );
    }
    if ( role == 5 )
    {
        // Kerbs (their blocks lie along the way): stone, or red and white with ridges (halfW: 0 or 1).
        float id = floor( s / ( halfW > 0.5 ? 1.2 : 1.0 ) ), at = fract( s / ( halfW > 0.5 ? 1.2 : 1.0 ) );
        if ( halfW > 0.5 )
        {
            col = mod( id, 2.0 ) < 0.5 ? vec3( 0.58, 0.055, 0.04 ) : vec3( 0.68, 0.67, 0.63 );
            col *= 0.62 + 0.34 * mid + 0.3 * rel.z;
            rise += 0.018 * sin( s * 21.0 );
        }
        else
        {
            col = base * ( 0.72 + 0.4 * hash( vec2( id, 7.0 ) ) ) * ( 0.7 + 0.6 * rel.z );
            col *= 1.0 - 0.5 * smoothstep( 0.472, 0.492, abs( at - 0.5 ) );
        }
        col *= 1.0 - 0.5 * smoothstep( 0.55, 0.75, noise( vec2( s * 0.21, 3.0 ) ) ) * ( 0.5 + 0.5 * fine );   // tyres rubbed along
    }
    if ( role == 0 && kind <= 2 && roadK.z > 0.0 && reliefOn > 0.5 )
    {
        // The road grows old: cracks, holes, broken edges, what the shoulders shed onto it, covers and drains.
        float e = halfW - abs( lat );
        if ( kind <= 1 && worn > 0.0 )
        {
            vec4  cr = relief( 1, w, swap );
            float where = noise( w * 0.055 + 4.0 );
            // A crack finer than a pixel would break into specks that flicker as the road runs by: the coarser the picture,
            // the softer its edge and the paler its middle, so that the line holds together.
            float soft = clamp( 6.0 * max( length( dFdx( w ) ), length( dFdy( w ) ) ), 0.0, 0.45 );
            float longs = ( 1.0 - soft ) * smoothstep( 0.76 - 1.3 * soft, 0.94, cr.w ) * smoothstep( 0.72 - 0.4 * worn, 0.80 - 0.4 * worn, where );
            // Some were closed with tar: a wide black band, shining, where the crew had been.
            float seal = ( 1.0 - 0.8 * soft ) * smoothstep( 0.58 - 1.1 * soft, 0.70, cr.w - 0.10 * noise( w * 5.0 ) ) * smoothstep( 0.60, 0.66, noise( w * 0.36 + 70.0 ) )
                         * smoothstep( 0.80 - 0.4 * drains.z, 0.84 - 0.4 * drains.z, noise( w * 0.045 + 70.0 ) );
            float tired = smoothstep( 0.80 - 0.25 * worn, 0.90 - 0.25 * worn, noise( w * 0.10 + 40.0 ) + 0.16 * smoothstep( 1.5, 0.2, e ) );
            if ( kind == 1 ) tired *= 0.5;
            col *= 1.0 - 0.55 * longs;
            col *= mix( 1.0, 0.55 + 0.62 * cr.z, tired );
            n.xz -= cr.xy * tired;
            col = mix( col, vec3( 0.022, 0.021, 0.022 ), seal * 0.8 );
            spec = mix( spec, 0.4, seal );
            rough = mix( rough, 60.0, seal );
            lean *= 1.0 - 0.7 * seal;
        }
        float id = floor( s / 23.0 );
        if ( kind == 0 && hash( vec2( id, 31.0 ) ) < worn * 0.55 )
        {
            // A hole: its rim broken in steps, stones and dirt in it.
            vec2  q = vec2( s, lat ) - vec2( ( id + 0.3 + 0.4 * hash( vec2( id, 33.0 ) ) ) * 23.0, ( hash( vec2( id, 35.0 ) ) - 0.5 ) * halfW * 1.5 );
            q.x *= 0.75;
            float r = 0.35 + 0.45 * hash( vec2( id, 37.0 ) ), d = length( q ) + 0.30 * ( noise( w * 3.1 ) - 0.5 ) + 0.10 * ( noise( w * 9.0 ) - 0.5 );
            float hole = smoothstep( r, r - 0.09, d ), deep = smoothstep( r, r - 0.4, d );
            if ( hole > 0.0 )
            {
                vec4 g = relief( 3, w, swap );
                col = mix( col, edgeCol * ( 0.35 + 0.5 * g.z ) * ( 0.75 - 0.25 * deep ), hole );
                rel = mix( rel, g, hole );
            }
            col *= 1.0 - 0.35 * smoothstep( 0.05, 0.0, abs( d - r + 0.04 ) );
            rise -= 0.05 * ( 0.6 * hole + 0.4 * deep );
        }
        float ci = floor( s / 19.0 );
        if ( hash( vec2( ci, 51.0 ) ) < drains.x * 0.6 )
        {
            // A manhole: an iron lid with a waffle pattern in its ring, set in a square of newer tar.
            vec2  q = vec2( s, lat ) - vec2( ( ci + 0.5 ) * 19.0, ( hash( vec2( ci, 53.0 ) ) - 0.5 ) * halfW * 1.1 );
            float d = length( q ), sq = max( abs( q.x ), abs( q.y ) ) + 0.05 * ( noise( w * 4.0 ) - 0.5 );
            col *= 1.0 - 0.25 * smoothstep( 0.72, 0.68, sq );
            float lid = smoothstep( 0.42, 0.40, d );
            if ( lid > 0.0 )
            {
                vec2  g = abs( fract( q * 7.0 ) - 0.5 );
                float knob = smoothstep( 0.34, 0.22, max( g.x, g.y ) ) * step( d, 0.31 );
                vec3  iron = vec3( 0.13, 0.12, 0.115 ) * ( 0.7 + 0.5 * mid ) + vec3( 0.07, 0.03, 0.01 ) * noise( w * 3.0 );
                iron *= 0.6 + 0.6 * knob + 0.5 * step( 0.345, d );
                iron *= 1.0 - 0.8 * smoothstep( 0.02, 0.005, abs( d - 0.335 ) );
                col = mix( col, iron, lid );
                spec = mix( spec, 0.55, lid );
                rough = mix( rough, 40.0, lid );
                lean *= 1.0 - lid;
                rise += lid * ( 0.012 * knob + 0.01 * step( 0.345, d ) );
            }
        }
        if ( edgeK.z > 0.5 )
        {
            // The gutter: a row of pale stones, dirt washed into it, a drain now and then.
            float g = smoothstep( 0.42, 0.40, e );
            vec3  stone = mix( base, vec3( 0.30, 0.30, 0.30 ), 0.45 ) * ( 0.72 + 0.35 * hash( vec2( floor( s / 0.5 ), 9.0 ) ) ) * ( 0.7 + 0.55 * rel.z );
            stone *= 1.0 - 0.5 * smoothstep( 0.46, 0.485, abs( fract( s / 0.5 ) - 0.5 ) );
            col = mix( col, stone, g * 0.8 );
            col *= 1.0 - 0.45 * smoothstep( 0.30, 0.0, e ) * ( 0.5 + 0.5 * noise( vec2( s * 0.6, 2.0 ) ) );
            float gi = floor( s / 21.0 );
            vec2  q = vec2( s - ( gi + 0.5 ) * 21.0, e - 0.25 );
            if ( hash( vec2( gi, 61.0 + sign( lat ) ) ) < drains.y * 0.7 && abs( q.x ) < 0.36 && abs( q.y ) < 0.21 )
            {
                float bar = smoothstep( 0.30, 0.20, abs( fract( q.x * 9.0 ) - 0.5 ) ), frame = step( 0.32, abs( q.x ) ) + step( 0.17, abs( q.y ) );
                float iron = max( bar, min( frame, 1.0 ) );
                col = mix( vec3( 0.006 ), vec3( 0.13, 0.12, 0.115 ), iron );
                spec = 0.5 * iron;
                rough = 40.0;
                lean *= 0.3;
                rise += 0.01 * iron;
            }
        }
        else if ( edgeK.y > 0.0 || worn > 0.0 )
        {
            // The edge crumbles; sand, gravel or dirt from beside it lies on the road in tongues.
            float ragged = worn * ( 0.55 * noise( w * 1.1 + 9.0 ) + 0.22 * noise( w * 4.3 ) );
            float off = kind == 2 ? 0.0 : smoothstep( 0.05, 0.0, e - ragged );
            float tongue = noise( vec2( s * 0.16, lat * 0.45 + 90.0 ) ) + 0.35 * ( noise( w * 0.9 + 50.0 ) - 0.5 ) + 0.15 * ( fine - 0.5 );
            float lies = edgeK.y * smoothstep( 0.62, 0.85, tongue + 0.5 * smoothstep( 2.6 * edgeK.y, 0.0, e ) - 0.12 ) * smoothstep( 2.4 * edgeK.y + 0.3, 1.2 * edgeK.y, e );
            lies = max( lies * 0.85, off );
            if ( lies > 0.01 )
            {
                int  ek = int( edgeK.x + 0.5 );
                vec4 g = relief( max( reliefOf( ek ), 0 ), w, swap );
                vec3 loose = edgeCol * ( ek == 5 ? 0.80 + 0.32 * g.z : 0.45 + 0.75 * g.z ) * ( ek == 4 ? 0.7 + 0.5 * g.w : 1.0 );
                // Thin where it ends: the hollows fill first.
                float fill = max( smoothstep( 0.0, 0.5, lies - 0.55 * rel.z + 0.1 ), off );
                col = mix( col, loose, fill );
                rel.xy = mix( rel.xy, g.xy, fill );
                spec *= 1.0 - 0.8 * fill;
            }
            rise -= 0.04 * off;
        }
    }
    if ( reliefOn > 0.5 )
    {
        // The slope of all that, from the picture's own neighbours; then the relief on top.
        vec2  px = dFdx( w ), py = dFdy( w ), dr = vec2( dFdx( rise ), dFdy( rise ) );
        float det = px.x * py.y - px.y * py.x;
        vec2  up2 = abs( det ) > 1e-9 ? vec2( dr.x * py.y - dr.y * px.y, dr.y * px.x - dr.x * py.x ) / det : vec2( 0.0 );
        n.xz -= clamp( up2, vec2( -0.8 ), vec2( 0.8 ) ) + rel.xy * lean;
        n = normalize( n );
    }
    if ( ( kind >= 3 && kind <= 7 ) || kind == 12 )
    {
        // Wheel tracks: pressed into the ground, their edges thrown up; the light falls into them.
        vec2  q = vec2( ( w.x - rutK.x ) * rutK.z, 1.0 - ( w.y - rutK.y ) * rutK.z );
        float dug = texture( rutMap, q ).r;
        float dx = texture( rutMap, q + vec2( rutK.w, 0.0 ) ).r - dug, dz = texture( rutMap, q - vec2( 0.0, rutK.w ) ).r - dug;
        float edge = min( abs( dx ) + abs( dz ), 0.6 );
        if ( dug + edge > 0.004 )
        {
            n = normalize( n + vec3( dx, 0.0, dz ) * ( kind == 7 || kind == 5 ? 2.6 : kind == 12 ? 1.0 : 1.9 ) );
            float d = ( 1.0 - ( 1.0 - dug ) * ( 1.0 - dug ) ) * ( 0.8 + 0.3 * fine );   // the first car shows most
            if ( kind == 7 )       // snow: pressed and grey-blue, slush where many drove
            {
                col = mix( col, base * vec3( 0.60, 0.66, 0.76 ), d * 0.8 );
                col = mix( col, vec3( 0.40, 0.39, 0.39 ), smoothstep( 0.6, 1.0, d ) * 0.55 );
                spec += 0.12 * d;
            }
            else if ( kind == 6 )  // mud: water stands in them
            {
                col *= 1.0 - 0.45 * d;
                spec = mix( spec, 1.0, d * 0.75 );
                rough = mix( rough, 100.0, d );
            }
            else if ( kind == 12 ) // grass: torn up, the earth shows
                col = mix( col, vec3( 0.21, 0.16, 0.10 ) * ( 0.7 + 0.5 * mid ), d * 0.85 );
            else
                col *= 1.0 - ( kind == 5 ? 0.30 : 0.42 ) * d;
            col *= 1.0 + 0.35 * edge * ( 1.0 - dug );
        }
    }
    float bare = 0.0;   // 1: no centre line here
    if ( role == 0 && kind <= 2 && roadK.z > 0.0 )
    {
        // The road lives: repairs with their tar seams, rubber laid down along the racing line, what is painted on it.
        float id = floor( s / 13.0 ), h1 = hash( vec2( id, 5.0 ) );
        if ( kind == 0 && h1 < roadK.w )
        {
            vec2  mid = vec2( ( id + 0.5 ) * 13.0 + ( hash( vec2( id, 7.0 ) ) - 0.5 ) * 5.0, ( hash( vec2( id, 9.0 ) ) - 0.5 ) * halfW * 1.3 );
            vec2  half2 = vec2( 1.2 + 2.6 * hash( vec2( id, 11.0 ) ), 0.7 + 1.5 * hash( vec2( id, 13.0 ) ) );
            vec2  d2 = abs( vec2( s, lat ) - mid ) - half2 + ( noise( w * 2.3 ) - 0.5 ) * 0.12;
            float in2 = max( d2.x, d2.y );
            col *= 1.0 - 0.26 * smoothstep( 0.02, -0.04, in2 );
            col *= 1.0 - 0.45 * smoothstep( 0.07, 0.02, abs( in2 ) );
        }
        float line = ( fragUV2.y / 0.45 * 2.0 - 1.0 ) * halfW, off = abs( lat - line );
        float tracks = smoothstep( 0.6, 0.12, abs( off - 0.8 ) ) + 0.55 * smoothstep( 2.1, 0.4, off );
        float rub = min( tracks, 1.0 ) * ( 0.55 + 0.45 * noise( vec2( s * 0.06, lat * 0.7 ) ) ) * ( 0.8 + 0.4 * noise( vec2( s * 0.9, lat * 5.0 ) ) );
        col *= 1.0 - roadK.z * rub * ( kind == 0 ? 1.0 : 0.6 );
        spec += 0.10 * rub;
        for ( int i = 0; i < 4; ++i )
        {
            if ( adRow[i].w < 0.5 ) continue;
            vec2 a = vec2( ( s - adAt[i].x ) / adAt[i].y, ( lat - adAt[i].z ) / adAt[i].w + 0.5 );
            if ( a.x < 0.0 || a.x > 1.0 || a.y < 0.0 || a.y > 1.0 ) continue;
            int up = int( adRow[i].z + 0.5 );
            vec2 t = up == 0 ? vec2( a.x, a.y ) : up == 1 ? vec2( 1.0 - a.x, 1.0 - a.y ) : up == 2 ? vec2( a.y, 1.0 - a.x ) : vec2( 1.0 - a.y, a.x );
            bare = max( bare, step( abs( lat ), 0.3 ) );
            float ink = texture( paintMap, vec2( t.x, 1.0 - ( adRow[i].x + t.y * adRow[i].y ) ) ).r;
            float wear = smoothstep( 0.25, 0.6, noise( w * 1.7 ) + 0.35 ) * ( 0.75 + 0.25 * fine ) * ( 1.0 - 0.6 * rub );
            col = mix( col, lineColor * 0.85, ink * wear * 0.8 );
        }
        if ( roadK.y > 0.0 )
        {
            // The starting places before the line, and the line itself, chequered.
            float back = roadK.x - s;
            if ( back < 46.0 )
                for ( int k = 0; k < int( roadK.y ); ++k )
                {
                    float at = 4.2 + float( k / 2 ) * 9.0 + float( k % 2 ) * 4.5, side = ( k % 2 == 0 ? -0.42 : 0.42 ) * halfW;
                    float dl = abs( lat - side ), nose = smoothstep( 0.11, 0.07, abs( back - at ) ) * step( dl, 1.35 );
                    float legs = smoothstep( 0.1, 0.06, abs( dl - 1.35 ) ) * step( at - 0.1, back ) * step( back, at + 1.7 );
                    col = mix( col, lineColor, max( nose, legs ) * ( 0.6 + 0.4 * mid ) );
                }
            if ( s < 1.6 && abs( lat ) < halfW - 0.4 )
            {
                float sq = mod( floor( s / 0.8 ) + floor( ( lat + 40.0 ) / 0.8 ), 2.0 );
                col = mix( col, sq > 0.5 ? vec3( 0.78 ) : vec3( 0.05 ), 0.85 * ( 0.75 + 0.25 * mid ) );
            }
        }
    }
    if ( role == 0 && ( kind == 0 || kind == 1 ) )
    {
        float worn = 0.65 + 0.35 * noise( w * 0.9 );
        float edge = smoothstep( 0.04, 0.0, abs( abs( lat ) - ( halfW - 0.55 ) ) - 0.11 );
        for ( int i = 0; i < 2; ++i )   // the edge line opens where a side way leaves: short dashes
            if ( mouth[i].w > 0.5 && s > mouth[i].x && s < mouth[i].y && lat * mouth[i].z > 0.0 ) edge *= step( fract( s / 1.6 ), 0.4 );
        float centre = smoothstep( 0.04, 0.0, abs( lat ) - 0.09 ) * step( fract( s / 9.0 ), 0.42 ) * ( 1.0 - bare );
        col = mix( col, lineColor * 0.9, max( edge, centre ) * worn );
    }
    if ( role == 1 )
    {
        float e = clamp( ( abs( lat ) - halfW ) / 0.8, 0.0, 1.0 );
        col *= 0.8 + 0.2 * e;
    }
    if ( role == 3 ) col *= 0.82 + 0.18 * rim;   // thin and damp at the edge
    // Rain: hard ground darkens and shines, puddles gather in the hollows.
    float wetHere = wet;
    if ( dryK > 0.0 && role == 0 )
    {
        float d = textureLod( dryMap, vec2( lat / halfW * 0.5 + 0.5, s / roadK.x ), 0.0 ).r;
        wetHere *= 1.0 - smoothstep( 0.12, 0.70, d + ( noise( w * 0.9 ) - 0.5 ) * 0.34 + ( fine - 0.5 ) * 0.12 );
    }
    float wetness = wetHere * hard;
    if ( wet > 0.0 && role != 2 )
    {
        float pud = smoothstep( 0.6, 0.7, fbm( w * 0.11 + 3.0 ) + 0.10 * ( 0.45 - rel.z ) ) * smoothstep( 0.0, 0.5, wetHere );   // they stay longest
        if ( role == 5 ) pud = 0.0;
        n = normalize( mix( n, vec3( 0.0, 1.0, 0.0 ), 0.45 * wetness ) );   // the water fills the grain
        col *= 1.0 - ( 0.3 + 0.18 * dryK ) * wetness - 0.2 * pud;
        spec = max( spec, 0.35 * wetness + 1.3 * pud );
        rough = mix( rough, 150.0, max( wetness * 0.6, pud ) );
        if ( pud > 0.1 )
        {
            // Rain rings: the gradient of a smooth, slowly moving field (a gentle tilt, no grid of cells).
            vec2  q = w * 1.1 + vec2( time * 0.7, time * 0.4 );
            float e = 0.15;
            float gx = fbm( q + vec2( e, 0.0 ) ) - fbm( q - vec2( e, 0.0 ) );
            float gz = fbm( q + vec2( 0.0, e ) ) - fbm( q - vec2( 0.0, e ) );
            n = normalize( vec3( -gx * 0.35 * pud, 1.0, -gz * 0.35 * pud ) );
        }
    }
    else if ( wet > 0.0 )
        col *= 1.0 - 0.15 * wet;
    for ( int i = 0; i < iceCount; ++i )
    {
        // Thin ice: dark, then white cracks that run outwards, then a hole with a broken edge and black water.
        vec2  d = w - iceAt[i].xy;
        float q = length( d ), r = iceAt[i].z, state = iceAt[i].w;
        if ( q > r * 1.75 ) continue;
        vec2  way = d / max( q, 0.001 );
        float edge = r * ( 0.80 + 0.36 * noise( way * 1.9 + iceAt[i].xy ) + 0.10 * noise( way * 7.0 + iceAt[i].yx ) );
        float thin = smoothstep( edge * 1.12, edge * 0.7, q ), load = min( state, 1.0 );
        col = mix( col, vec3( 0.13, 0.27, 0.35 ) * ( 0.8 + 0.4 * mid ), thin * 0.72 );
        spec = max( spec, thin * 0.8 );
        rough = mix( rough, 150.0, thin );
        float a = ( atan( d.y, d.x ) / 6.2832 + 0.5 ) * 9.0 + ( noise( w * 1.4 ) - 0.5 ) * 0.7 + hash( iceAt[i].xy );
        float ray = abs( fract( a ) - 0.5 ) * q * 0.70, far = r * ( 0.35 + 1.35 * load ) * ( 0.6 + 0.4 * hash( vec2( floor( a ), iceAt[i].x ) ) );
        float crack = smoothstep( 0.05, 0.012, ray ) * smoothstep( far, far * 0.7, q ) * step( 0.02, load );
        for ( int k = 1; k < 4; ++k )
            crack = max( crack, smoothstep( 0.05, 0.012, abs( q - r * 0.3 * float( k ) - ( noise( way * 3.0 + float( k ) * 7.0 ) - 0.5 ) * 0.7 ) ) * step( 0.24 * float( k ), load )
                                * step( 0.35, noise( way * 4.0 + float( k ) * 3.0 ) ) );
        col = mix( col, vec3( 0.86, 0.95, 1.0 ), crack * 0.85 );
        if ( state > 1.5 )
        {
            float hole = smoothstep( edge + 0.05, edge - 0.05, q );
            // The edge is as thick as a hand: seen on the far side, where one looks into the hole.
            float thick = smoothstep( edge - 0.38, edge - 0.30, q ) * smoothstep( 0.15, -0.35, way.y );
            vec2  p = w * 1.3 + vec2( time * 0.35, time * 0.22 );
            vec3  water = vec3( 0.010, 0.040, 0.055 ) * ( 0.7 + 0.6 * mid );
            col = mix( col, mix( water, vec3( 0.36, 0.62, 0.72 ), thick ), hole );
            vec3  wave = normalize( vec3( ( noise( p + vec2( 0.2, 0.0 ) ) - noise( p - vec2( 0.2, 0.0 ) ) ) * 0.7, 1.0,
                                          ( noise( p + vec2( 0.0, 0.2 ) ) - noise( p - vec2( 0.0, 0.2 ) ) ) * 0.7 ) );
            n = normalize( mix( n, wave, hole * ( 1.0 - thick ) ) );
            spec = mix( spec, 1.5, hole );
            rough = mix( rough, 190.0, hole );
            col = mix( col, vec3( 0.93, 0.97, 1.0 ), smoothstep( 0.35, 0.0, abs( q - edge - 0.16 ) ) * 0.55 );
        }
    }
    vec3 lit = pond < 0.99 ? lighting( fragPos, n, col, spec, rough ) : vec3( 0.0 );
    if ( pond > 0.01 ) lit = mix( lit, water( fragPos, deep, kind == 11 ? 0.10 : 0.0, shore ), min( pond, 1.0 ) );
    if ( reflK.x > 0.0 && role != 2 && hard > 0.0 )
    {
        // The wet road mirrors what shines, strongly in the puddles, broken by the rain.
        float pud = smoothstep( 0.6, 0.7, fbm( w * 0.11 + 3.0 ) );
        lit += streaks( ( noise( w * 2.1 + vec2( time * 0.6, 0.0 ) ) - 0.5 ) * 0.014 ) * reflK.x * hard * mix( 0.45, 1.0, pud ) * ( wetHere / max( wet, 0.001 ) );
    }
    finalColor = vec4( fogged( lit, fragPos ), 1.0 );
}
)";

// Four octaves of smooth noise over 64 x 64 cells that repeat without a seam, drawn once into a float texture.
const char *FbmFs = R"(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
float hash( vec2 p )
{
    vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
    p3 += dot( p3, p3.yzx + 33.33 );
    return fract( ( p3.x + p3.y ) * p3.z );
}
float octave( vec2 p, float period, float seed )
{
    vec2 i = floor( p ), f = fract( p );
    f = f * f * ( 3.0 - 2.0 * f );
    vec2 a = mod( i, period ) + seed, b = mod( i + 1.0, period ) + seed;
    return mix( mix( hash( a ), hash( vec2( b.x, a.y ) ), f.x ), mix( hash( vec2( a.x, b.y ) ), hash( b ), f.x ), f.y );
}
void main()
{
    vec2  p = fragTexCoord * 64.0;
    float s = 0.0, a = 0.5, k = 1.0;
    for ( int i = 0; i < 4; ++i )
    {
        s += a * octave( p * k + 0.37 * float( i ), 64.0 * k, 131.0 * float( i ) );
        a *= 0.5;
        k *= 2.0;
    }
    finalColor = vec4( s, 0.0, 0.0, 1.0 );
}
)";

const char *DepthVsHead = R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
uniform mat4 mvp;
)";

const char *DepthVsMain = R"(
void main()
{
    vec3 p = vertexPosition, n = vertexNormal;
    animate( p, n );
    gl_Position = mvp * vec4( p, 1.0 );
}
)";

const char *DepthFs = R"(#version 330
out vec4 finalColor;
void main() { finalColor = vec4( 1.0 ); }
)";

const char *SpriteFs = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform float boost;
out vec4 finalColor;
void main()
{
    vec4 t = texture( texture0, fragTexCoord );
    finalColor = vec4( t.rgb * fragColor.rgb * boost, t.a * fragColor.a );
}
)";

// Smoke, dust, steam (docs/DESIGN.md "Smoke with a body"): each puff a ball, its corners lit by the sun, the lamps and
// the fires about it, so that a headlight stands in it and an explosion glows through it from inside.
const char *PrefilterFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 texel;
uniform float threshold;
out vec4 finalColor;
void main()
{
    vec3 c = texture( texture0, fragTexCoord + texel * vec2( -1, -1 ) ).rgb + texture( texture0, fragTexCoord + texel * vec2( 1, -1 ) ).rgb
           + texture( texture0, fragTexCoord + texel * vec2( -1, 1 ) ).rgb + texture( texture0, fragTexCoord + texel * vec2( 1, 1 ) ).rgb;
    c *= 0.25;
    float b = max( c.r, max( c.g, c.b ) );
    float knee = 0.5;
    float soft = clamp( b - threshold + knee, 0.0, 2.0 * knee );
    soft = soft * soft / ( 4.0 * knee + 1e-4 );
    float w = max( soft, b - threshold ) / max( b, 1e-4 );
    finalColor = vec4( min( c * w, vec3( 40.0 ) ), 1.0 );
}
)";

const char *DownFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 texel;
out vec4 finalColor;
void main()
{
    vec3 c = texture( texture0, fragTexCoord ).rgb * 4.0;
    c += texture( texture0, fragTexCoord + texel * vec2( -1, -1 ) ).rgb;
    c += texture( texture0, fragTexCoord + texel * vec2( 1, -1 ) ).rgb;
    c += texture( texture0, fragTexCoord + texel * vec2( -1, 1 ) ).rgb;
    c += texture( texture0, fragTexCoord + texel * vec2( 1, 1 ) ).rgb;
    finalColor = vec4( c / 8.0, 1.0 );
}
)";

const char *UpFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 texel;
out vec4 finalColor;
void main()
{
    vec3 c = vec3( 0.0 );
    c += texture( texture0, fragTexCoord + texel * vec2( -1, 0 ) ).rgb * 2.0;
    c += texture( texture0, fragTexCoord + texel * vec2( 1, 0 ) ).rgb * 2.0;
    c += texture( texture0, fragTexCoord + texel * vec2( 0, -1 ) ).rgb * 2.0;
    c += texture( texture0, fragTexCoord + texel * vec2( 0, 1 ) ).rgb * 2.0;
    c += texture( texture0, fragTexCoord + texel * vec2( -1, -1 ) ).rgb;
    c += texture( texture0, fragTexCoord + texel * vec2( 1, -1 ) ).rgb;
    c += texture( texture0, fragTexCoord + texel * vec2( -1, 1 ) ).rgb;
    c += texture( texture0, fragTexCoord + texel * vec2( 1, 1 ) ).rgb;
    finalColor = vec4( c / 12.0 * 0.85, 1.0 );
}
)";

const char *FinalFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform sampler2D bloomTex;
uniform float exposure;
uniform float bloom;
uniform float hurt;
uniform float fade;
// The miniature look (RenderLook.cpp): the picture blurred towards its top and bottom, sharp in a band round the
// player's car (a tilt-shift lens), and the venue's colour grade.
uniform sampler2D blurTex;    // the picture at half its size
uniform sampler2D blurTex2;   // at a quarter
uniform vec2 blurTexel;       // a texel of blurTex2
uniform vec3 tilt;            // strength (0 off), the sharp band's middle and its half height (texture v)
uniform vec3 gradeLo;         // the tint of the darks
uniform vec3 gradeHi;         // of the lights
uniform vec4 gradeK;          // how much of the tints, saturation, contrast, vignette
// What bends the picture: shock waves (where, radius, strength in picture heights) and hot air over fires.
uniform vec4 waves[4];
uniform int waveCount;
uniform vec4 heat[8];
uniform int heatCount;
uniform vec2 warpK;           // the picture's width over its height, the time
out vec4 finalColor;
vec2 bend( vec2 uv )
{
    vec2 off = vec2( 0.0 );
    for ( int i = 0; i < waveCount; ++i )
    {
        vec2  d = ( uv - waves[i].xy ) * vec2( warpK.x, 1.0 );
        float r = length( d ), w = 0.02 + waves[i].z * 0.3;
        float x = 1.0 - min( abs( r - waves[i].z ) / w, 1.0 );
        off -= d / max( r, 0.001 ) * x * x * ( 3.0 - 2.0 * x ) * waves[i].w;
    }
    for ( int i = 0; i < heatCount; ++i )
    {
        vec2  d = ( uv - heat[i].xy ) * vec2( warpK.x, 1.0 );
        d.y = d.y > 0.0 ? d.y * 0.6 : d.y * 1.4;   // hot air rises: up the picture
        float k = max( 1.0 - dot( d, d ) / ( heat[i].z * heat[i].z ), 0.0 );
        if ( k <= 0.0 ) continue;
        float f = 34.0 / heat[i].z * 0.1;
        off += vec2( sin( uv.y * f * 3.1 - warpK.y * 9.0 + sin( uv.x * f * 2.3 ) ), cos( uv.x * f * 2.7 - warpK.y * 6.0 + uv.y * f * 1.9 ) ) *
               k * k * heat[i].w;
    }
    return clamp( uv + off / vec2( warpK.x, 1.0 ), 0.001, 0.999 );
}
vec3 aces( vec3 x )
{
    return clamp( ( x * ( 2.51 * x + 0.03 ) ) / ( x * ( 2.43 * x + 0.59 ) + 0.14 ), 0.0, 1.0 );
}
void main()
{
    vec2 uv = waveCount + heatCount > 0 ? bend( fragTexCoord ) : fragTexCoord;
    vec3 c = texture( texture0, uv ).rgb;
    float a = clamp( ( abs( uv.y - tilt.y ) - tilt.z ) / 0.3, 0.0, 1.0 ) * tilt.x;
    if ( a > 0.0 )
    {
        vec3 h1 = texture( blurTex, uv ).rgb;
        vec3 h2 = 0.25 * ( texture( blurTex2, uv + blurTexel * vec2( -0.7, -0.7 ) ).rgb +
                           texture( blurTex2, uv + blurTexel * vec2( 0.7, -0.7 ) ).rgb +
                           texture( blurTex2, uv + blurTexel * vec2( -0.7, 0.7 ) ).rgb +
                           texture( blurTex2, uv + blurTexel * vec2( 0.7, 0.7 ) ).rgb );
        a = a * a * ( 3.0 - 2.0 * a );
        c = a < 0.5 ? mix( c, h1, a * 2.0 ) : mix( h1, h2, a * 2.0 - 1.0 );
    }
    c = c * exposure + texture( bloomTex, uv ).rgb * bloom;
    c = aces( c * 1.05 );
    // The venue's grade: the darks and the lights tinted, then saturation and contrast.
    float l = dot( c, vec3( 0.3, 0.55, 0.15 ) );
    c = mix( c, c * mix( gradeLo, gradeHi, smoothstep( 0.15, 0.7, l ) ), gradeK.x );
    l = dot( c, vec3( 0.3, 0.55, 0.15 ) );
    c = max( mix( vec3( l ), c, gradeK.y ), 0.0 );
    c = max( ( c - 0.3 ) * gradeK.z + 0.3, 0.0 );   // round a dark grey: night venues keep their darks
    vec2 q = fragTexCoord - 0.5;
    c *= 1.0 - dot( q, q ) * gradeK.w;
    float r = smoothstep( 0.25, 0.75, length( q ) ) * hurt;
    c = mix( c, vec3( 0.75, 0.04, 0.03 ), r * 0.6 );
    c *= 1.0 - fade;
    finalColor = vec4( c, 1.0 );
}
)";

// ---------------------------------------------------------------------------------------------------- shared

/** @brief Where the animation's uniforms sit in a shader (the lit one and the shadow's). */
struct AnimLoc
{
    int m_on = -1, m_time = -1, m_wind = -1;
};

struct Shared
{
    AnimLoc   m_anim[2];   ///< the lit shader's, the depth shader's
    int       m_users = 0;
    Shader    m_lit = {}, m_surface = {}, m_depth = {}, m_sprite = {}, m_smoke = {}, m_prefilter = {}, m_down = {}, m_up = {}, m_final = {}, m_crowd = {}, m_crowdDepth = {};
    Shader          m_plants = {};   ///< what grows beside the road (Growth.cpp)
    Material  m_litMat = {}, m_surfMat = {}, m_depthMat = {};
    Texture2D m_tex[T_COUNT] = {};
    Texture2D       m_noise = {};   ///< the ground shader's random values
    RenderTexture2D m_fbm = {};     ///< and their four octaves
    unsigned        m_relief = 0;   ///< the stack of relief pictures (GroundArt.h)
    RenderTexture2D m_fire = {};    ///< the book of fire and smoke (Fire.h)
    Forge     m_forge;
    std::map<std::string, ModelDef> m_builtin;
};
Shared g;

void fullscreen( Shader s, Texture2D src, int w, int h );
void setInt( Shader s, const char *name, int v );
void setFloat( Shader s, const char *name, float v );

float noise2( float x, float y )
{
    auto h = []( int i, int j ) {
        uint32_t k = (uint32_t)i * 374761393u + (uint32_t)j * 668265263u;
        k = ( k ^ ( k >> 13 ) ) * 1274126177u;
        return ( ( k ^ ( k >> 16 ) ) & 0xffff ) / 65535.0f;
    };
    int   ix = (int)std::floor( x ), iy = (int)std::floor( y );
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * ( 3 - 2 * fx );
    fy = fy * fy * ( 3 - 2 * fy );
    return lerpf( lerpf( h( ix, iy ), h( ix + 1, iy ), fx ), lerpf( h( ix, iy + 1 ), h( ix + 1, iy + 1 ), fx ), fy );
}

Texture2D makeTex( int size, float ( *f )( float x, float y ) )
{
    Image  img = GenImageColor( size, size, BLANK );
    Color *px = (Color *)img.data;
    for ( int y = 0; y < size; ++y )
        for ( int x = 0; x < size; ++x )
        {
            float u = ( x + 0.5f ) / size * 2 - 1, v = ( y + 0.5f ) / size * 2 - 1;
            px[y * size + x] = { 255, 255, 255, (unsigned char)( clampf( f( u, v ), 0, 1 ) * 255 ) };
        }
    Texture2D t = LoadTextureFromImage( img );
    GenTextureMipmaps( &t );
    SetTextureFilter( t, TEXTURE_FILTER_TRILINEAR );
    UnloadImage( img );
    return t;
}

Shader loadLit( const char *body, const char *more = "" )
{
    std::string fs = std::string( "#version 330\n" ) + LightGlsl + more + body;
    std::string vs = std::string( LitVsHead ) + AnimGlsl + LitVsMain;
    Shader      s = LoadShaderFromMemory( vs.c_str(), fs.c_str() );
    s.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation( s, "matModel" );
    s.locs[SHADER_LOC_MATRIX_NORMAL] = GetShaderLocation( s, "matNormal" );
    return s;
}

/** @return whether front gear stands on a car's roof */
bool carriesPod( const Car &c )
{
    if ( c.m_stage >= 0 || c.m_setup.m_gunner > 0 ) return false;   // a champion's monster has it built in, a gunner in the hands
    for ( int n : c.m_front )
        if ( n > 0 ) return true;
    return false;
}

/** @brief How strongly the things by the road mirror the sky where their parts say what they are made of (mat=). */
constexpr float PropGloss = -0.8f;
constexpr float ChunkCell = 32.0f;   // the scene is cut into pieces of this size (m)

/** @brief The models the engine needs itself (hats and what the figures hold; guns and gear: data/models/gear.txt). */
void builtins()
{
    const char *defs[][9] = {
        { "_p3_tophat", "disc r=0.165 h=0.018 y=-0.045 seg=12 color=#101012", "disc r=0.098 h=0.2 y=0.06 seg=12 color=#121214", "disc r=0.1 h=0.03 y=-0.02 seg=12 color=#3a1414", nullptr },
        { "_p3_cap", "dome r=0.104 ry=0.075 y=-0.07 seg=10 color=#e06a10", "box w=0.15 h=0.012 d=0.09 y=-0.066 z=0.12 color=#c05a0c", nullptr },
        { "_p3_cap_red", "dome r=0.104 ry=0.075 y=-0.07 seg=10 color=#c02020", "box w=0.15 h=0.012 d=0.09 y=-0.066 z=0.12 color=#a01818", nullptr },
        { "_p3_hardhat", "dome r=0.122 ry=0.1 y=-0.075 seg=10 color=#e8b820", "disc r=0.14 h=0.012 y=-0.074 seg=12 color=#d8a818", nullptr },
        { "_p3_beanie", "dome r=0.108 ry=0.105 y=-0.085 seg=10 color=#5a4a32", "disc r=0.11 h=0.03 y=-0.07 seg=10 color=#4a3c28", nullptr },
        { "_p3_widowhat", "disc r=0.2 h=0.012 y=-0.05 seg=14 color=#0e0e10", "disc r=0.1 h=0.08 y=-0.005 seg=12 color=#121214", "cone r=0.2 len=0.16 pitch=90 y=-0.05 seg=14 color=#1a1a1e", nullptr },
        { "_p3_mic", "disc r=0.017 h=0.17 y=0.06 seg=6 color=#1c1c1e", "sphere r=0.036 y=0.16 color=#3a3a3e", "disc r=0.022 h=0.025 y=0.13 seg=6 color=#d8b040 emit=0.2", nullptr },
        { "_p3_umbrella", "box w=0.022 h=1.3 d=0.022 y=0.43 color=#202020", "cone r=0.62 len=0.3 pitch=-90 seg=10 y=1.07 color=#0e0e10", nullptr },
    };
    for ( auto &d : defs )
    {
        ModelDef m;
        m.m_name = d[0];
        for ( int k = 1; k < 9 && d[k]; ++k ) m.m_parts.push_back( parseLine( d[k] ) );
        g.m_builtin[m.m_name] = m;
    }
}

void makeShared()
{
    g.m_lit = loadLit( LitFsBody, WaterGlsl );
    g.m_surface = loadLit( SurfaceFsBody, ( std::string( reliefGlsl() ) + WaterGlsl ).c_str() );
    std::string depthVs = std::string( DepthVsHead ) + AnimGlsl + DepthVsMain;
    g.m_depth = LoadShaderFromMemory( depthVs.c_str(), DepthFs );
    g.m_crowd = LoadShaderFromMemory( CrowdVs, ( std::string( "#version 330\n" ) + LightGlsl + CrowdFsBody ).c_str() );
    g.m_crowdDepth = LoadShaderFromMemory( CrowdVs, DepthFs );
    for ( int k = 0; k < 2; ++k )
    {
        Shader   s = k == 0 ? g.m_lit : g.m_depth;
        AnimLoc &l = g.m_anim[k];
        l.m_on = GetShaderLocation( s, "anim" );
        l.m_time = GetShaderLocation( s, "animTime" );
        l.m_wind = GetShaderLocation( s, "wind" );
    }
    g.m_sprite = LoadShaderFromMemory( nullptr, SpriteFs );
    g.m_smoke = LoadShaderFromMemory( ( std::string( VertexHead ) + LightGlsl + fireVs() ).c_str(), fireFs() );
    g.m_plants = LoadShaderFromMemory( ( std::string( VertexHead ) + LightGlsl + Growth::vs() ).c_str(), Growth::fs() );
    g.m_prefilter = LoadShaderFromMemory( nullptr, PrefilterFs );
    g.m_down = LoadShaderFromMemory( nullptr, DownFs );
    g.m_up = LoadShaderFromMemory( nullptr, UpFs );
    g.m_final = LoadShaderFromMemory( nullptr, FinalFs );
    // The ground's noise: random values, and four octaves of them drawn once.
    {
        Image  img = GenImageColor( 256, 256, BLACK );
        Color *px = (Color *)img.data;
        Rng    rng;
        rng.seed( 2027 );
        for ( int k = 0; k < 256 * 256; ++k )
        {
            unsigned char v = (unsigned char)std::min( 255, (int)( rng.range( 0.0f, 256.0f ) ) );
            px[k] = { v, v, v, 255 };
        }
        ImageFormat( &img, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE );
        g.m_noise = LoadTextureFromImage( img );
        UnloadImage( img );
        SetTextureFilter( g.m_noise, TEXTURE_FILTER_BILINEAR );
        SetTextureWrap( g.m_noise, TEXTURE_WRAP_REPEAT );
        g.m_fbm = floatTarget( 2048, 2048 );
        Shader s = LoadShaderFromMemory( nullptr, FbmFs );
        BeginTextureMode( g.m_fbm );
        rlDisableColorBlend();
        fullscreen( s, g.m_noise, 2048, 2048 );
        rlEnableColorBlend();
        EndTextureMode();
        UnloadShader( s );
        for ( Shader q : { g.m_lit, g.m_surface, g.m_smoke, g.m_crowd, g.m_plants } ) {
            setInt( q, "shadowMap", 10 );
            setInt( q, "lampMap", 9 );
            setInt( q, "rutMap", 8 );
        }
        for ( Shader q : { g.m_surface, g.m_plants } )
        {
            setInt( q, "noiseMap", 14 );
            setInt( q, "fbmMap", 15 );
        }
        setInt( g.m_lit, "fbmMap", 15 );
        setInt( g.m_surface, "reliefMap", ReliefSlot );
        g.m_relief = makeRelief( softwareCard() ? 512 : 1024 );
        g.m_fire = makeFireBook( softwareCard() ? 1024 : 2048, g.m_noise );
        setFloat( g.m_surface, "reliefOn", g.m_relief ? 1.0f : 0.0f );
        setInt( g.m_surface, "dryMap", 7 );
        setInt( g.m_lit, "decalMap", 6 );
    }
    g.m_litMat = LoadMaterialDefault();
    g.m_litMat.shader = g.m_lit;
    g.m_surfMat = LoadMaterialDefault();
    g.m_surfMat.shader = g.m_surface;
    g.m_depthMat = LoadMaterialDefault();
    g.m_depthMat.shader = g.m_depth;
    g.m_tex[T_SOFT] = makeTex( 64, []( float x, float y ) { return std::exp( -( x * x + y * y ) * 4.5f ); } );
    g.m_tex[T_SPARK] = makeTex( 64, []( float x, float y ) {
        float d = std::sqrt( x * x + y * y );
        return std::exp( -std::fabs( x ) * 22 ) * std::exp( -std::fabs( y ) * 2.5f ) +
               std::exp( -std::fabs( y ) * 22 ) * std::exp( -std::fabs( x ) * 2.5f ) + std::exp( -d * d * 18 );
    } );
    g.m_tex[T_FLARE] = makeTex( 128, []( float x, float y ) {
        float d = std::sqrt( x * x + y * y );
        return std::exp( -d * d * 30 ) + std::exp( -std::fabs( y ) * 40 ) * ( 1 - std::fabs( x ) ) * 0.6f;
    } );
    g.m_tex[T_STREAK] = makeTex( 64, []( float x, float y ) { return std::exp( -x * x * 1.6f - y * y * 26.0f ); } );
    g.m_tex[T_RING] = makeTex( 128, []( float x, float y ) {
        float d = std::sqrt( x * x + y * y );
        return std::exp( -( d - 0.8f ) * ( d - 0.8f ) * 160.0f );
    } );
    g.m_tex[T_DROP] = makeTex( 32, []( float x, float y ) { return std::exp( -x * x * 30.0f ) * clampf( 1 - std::fabs( y ), 0, 1 ); } );
    g.m_tex[T_CHIP] = makeTex( 16, []( float x, float y ) {   // confetti
        return std::fabs( x ) < 0.9f && std::fabs( y ) < 0.5f ? 1.0f : 0.0f;
    } );
    builtins();
}

RenderTexture2D hdrTarget( int w, int h, bool depth )
{
    RenderTexture2D t = {};
    t.id = rlLoadFramebuffer();
    rlEnableFramebuffer( t.id );
    t.texture.id = rlLoadTexture( nullptr, w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1 );
    t.texture.width = w;
    t.texture.height = h;
    t.texture.format = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    t.texture.mipmaps = 1;
    rlFramebufferAttach( t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0 );
    if ( depth )
    {
        t.depth.id = rlLoadTextureDepth( w, h, true );
        t.depth.width = w;
        t.depth.height = h;
        rlFramebufferAttach( t.id, t.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0 );
    }
    if ( !rlFramebufferComplete( t.id ) ) TraceLog( LOG_ERROR, "GFX: HDR target %dx%d incomplete", w, h );
    rlDisableFramebuffer();
    rlTextureParameters( t.texture.id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_LINEAR );
    rlTextureParameters( t.texture.id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_LINEAR );
    rlTextureParameters( t.texture.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_CLAMP );
    rlTextureParameters( t.texture.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP );
    return t;
}

RenderTexture2D depthTarget( int w, int h )
{
    RenderTexture2D t = {};
    t.id = rlLoadFramebuffer();
    t.texture.width = w;
    t.texture.height = h;
    rlEnableFramebuffer( t.id );
    t.depth.id = rlLoadTextureDepth( w, h, false );
    t.depth.width = w;
    t.depth.height = h;
    t.depth.format = 19;
    t.depth.mipmaps = 1;
    compareDepth( t.depth.id );
    rlFramebufferAttach( t.id, t.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0 );
    if ( !rlFramebufferComplete( t.id ) ) TraceLog( LOG_ERROR, "GFX: shadow target incomplete" );
    rlDisableFramebuffer();
    return t;
}

void fullscreen( Shader s, Texture2D src, int w, int h )
{
    BeginShaderMode( s );
    DrawTexturePro( src, { 0, 0, (float)src.width, (float)-src.height }, { 0, 0, (float)w, (float)h }, { 0, 0 }, 0, WHITE );
    EndShaderMode();
}

Vector3 v3( Color c, float s = 1.0f ) { return { c.r / 255.0f * s, c.g / 255.0f * s, c.b / 255.0f * s }; }

void setVec3( Shader s, const char *name, Vector3 v ) { SetShaderValue( s, uniformAt( s, name ), &v, SHADER_UNIFORM_VEC3 ); }
void setFloat( Shader s, const char *name, float v ) { SetShaderValue( s, uniformAt( s, name ), &v, SHADER_UNIFORM_FLOAT ); }
void setInt( Shader s, const char *name, int v ) { SetShaderValue( s, uniformAt( s, name ), &v, SHADER_UNIFORM_INT ); }
void setVec2( Shader s, const char *name, Vector2 v ) { SetShaderValue( s, uniformAt( s, name ), &v, SHADER_UNIFORM_VEC2 ); }
void setVec4( Shader s, const char *name, Vector4 v ) { SetShaderValue( s, uniformAt( s, name ), &v, SHADER_UNIFORM_VEC4 ); }

/** @brief A modelled car's windows and lamp covers, over what stands behind them (its body must be drawn before). */
void drawPanes( const ModelMesh &m, Matrix xf )
{
    if ( !m.m_hasPanes ) return;
    setFloat( g.m_lit, "panes", 1.0f );
    drawMesh( m.m_panes, g.m_litMat, xf );
    setFloat( g.m_lit, "panes", 0.0f );
}

/** @return a model: the data's, else a built-in one */
/** @brief A wheel at its spot, turned by how far it has rolled and steered; the left ones show their outer side too. */
void drawWheel( const WheelSpot &ws, const Material &mat, Matrix body, float roll = 0.0f, float steer = 0.0f )
{
    Matrix wm = MatrixMultiply( MatrixScale( ws.m_pos.x < 0 ? -ws.m_w : ws.m_w, ws.m_r, ws.m_r ), MatrixRotateX( roll ) );
    wm = MatrixMultiply( wm, MatrixRotateY( steer ) );
    wm = MatrixMultiply( wm, MatrixTranslate( ws.m_pos.x, ws.m_pos.y, ws.m_pos.z ) );
    drawMesh( g.m_forge.wheel( ws.m_style ), mat, MatrixMultiply( wm, body ) );
}

const ModelMesh &modelOf( const std::string &name, const Paint &paint = Paint() )
{
    if ( !g_data.model( name ) )
    {
        auto it = g.m_builtin.find( name );
        if ( it != g.m_builtin.end() )
        {
            static std::map<std::string, ModelMesh> cache;
            auto c = cache.find( name );
            if ( c != cache.end() ) return c->second;
            return cache[name] = Forge::build( it->second, true, paint );
        }
    }
    return g.m_forge.get( g_data, name, paint );
}

/** @return the skinned outfit for one of the Forge's single figures ("" none: it stays a Forge model) */
std::string outfitFor( const std::string &model )
{
    static const std::map<std::string, std::string> m = { { "fig_marshal", "marshal" },       { "fig_mechanic", "mechanic" },
                                                           { "fig_worker", "worker" },         { "fig_undertaker", "undertaker" },
                                                           { "fig_tramp", "tramp" },           { "fig_widow", "widow" },
                                                           { "fig_graves", "graves" },         { "fig_ricky", "ricky" } };
    auto it = m.find( model );
    return it == m.end() ? std::string() : it->second;
}

/**
 * @brief Draws a skinned person (People.h) with its hat and what it holds.
 * @param[in] slot    the figure's own mesh
 * @param[in] o       the outfit (People::outfit)
 * @param[in] act     what it does
 * @param[in] t       seconds (into a dive, else a clock)
 * @param[in] seed    0..1
 * @param[in] xf      where (feet at 0, facing -z as the Forge's people)
 * @param[in] mat     the lit or the shadow's material
 * @param[in] hand    a model in the hand instead of the outfit's own (nullptr: that; "" empty hands)
 * @return false if there are no skinned people (draw the Forge's figure instead)
 */
bool drawPersonAt( int slot, int o, PersonAct act, float t, float seed, const Matrix &xf, Material &mat, const char *hand = nullptr )
{
    People &pp = people();
    if ( !pp.ready() || o < 0 ) return false;
    PersonPose  pose;
    const Mesh *m = pp.pose( slot, o, act, t, seed, pose );
    if ( !m ) return false;
    DrawMesh( *m, mat, xf );   // (its vertices change with every pose)
    const Outfit &of = pp.outfitAt( o );
    if ( !of.m_hat.empty() )
    {
        const ModelMesh &h = modelOf( of.m_hat );
        if ( h.m_hasBase ) drawMesh( h.m_base, mat, MatrixMultiply( pose.m_hat, xf ) );
    }
    if ( !of.m_face.empty() )
    {
        const ModelMesh &h = modelOf( of.m_face );
        if ( h.m_hasBase ) drawMesh( h.m_base, mat, MatrixMultiply( pose.m_face, xf ) );
    }
    if ( hand ? *hand != 0 : !of.m_hand.empty() )
    {
        const ModelMesh &h = modelOf( hand ? hand : of.m_hand );
        if ( h.m_hasBase ) drawMesh( h.m_base, mat, MatrixMultiply( pose.m_hand, xf ) );
    }
    return true;
}

/** @return a clock that ticks 30 times a second, each figure on its own beat: a figure 30 pixels tall moves as
 *          smoothly so, and only every other picture skins it (half the cost, spread over the pictures) */
float tick30( float t, float seed ) { return std::floor( t * 30.0f + seed ) / 30.0f; }

/** @brief drawPersonAt() with the outfit by its name. @return false if there are no skinned people */
bool drawPerson( int slot, const std::string &outfit, PersonAct act, float t, float seed, const Matrix &xf, Material &mat )
{
    return people().ready() && drawPersonAt( slot, people().outfit( outfit ), act, t, seed, xf, mat );
}

/** @return a ground matrix: at (x, z), turned by heading (radians), raised by y */
Matrix place( Vector2 p, float head, float y = 0.0f, float scale = 1.0f )
{
    return MatrixMultiply( MatrixMultiply( MatrixScale( scale, scale, scale ), MatrixRotateY( -head ) ), MatrixTranslate( p.x, y, p.y ) );
}

/** @return the base colour of a surface kind (the road's own when it is the venue's road) */
Color surfaceColor( SurfaceE s, const VenueDef *v, int role )
{
    if ( v )
    {
        if ( role == 0 && s == v->m_road ) return v->m_roadColor;
        if ( role == 1 && s == v->m_shoulder ) return v->m_shoulderColor;
        if ( role == 2 && s == v->m_ground ) return v->m_groundColor;
    }
    switch ( s )
    {
    case SurfaceE::ASPHALT: return { 58, 58, 62, 255 };
    case SurfaceE::CONCRETE: return { 120, 118, 112, 255 };
    case SurfaceE::COBBLE: return { 96, 90, 84, 255 };
    case SurfaceE::DIRT: return { 112, 86, 60, 255 };
    case SurfaceE::GRAVEL: return { 124, 116, 104, 255 };
    case SurfaceE::SAND: return { 200, 172, 120, 255 };
    case SurfaceE::MUD: return { 70, 56, 38, 255 };
    case SurfaceE::SNOW: return { 230, 236, 244, 255 };
    case SurfaceE::ICE: return { 176, 210, 236, 255 };
    case SurfaceE::METAL: return { 110, 114, 122, 255 };
    case SurfaceE::WOOD: return { 112, 78, 50, 255 };
    case SurfaceE::WATER: return { 26, 40, 52, 255 };
    case SurfaceE::GRASS: return { 62, 92, 44, 255 };
    case SurfaceE::OIL: return { 10, 10, 12, 255 };
    default: return GRAY;
    }
}

/**
 * @brief Where the side way's strip crosses the road's edge, at either end.
 * @param[in] t  the track (or nullptr)
 * @return for each end: from, to (along the lap), which side (-1 left, 1 right), whether there is one
 */
std::array<Vector4, 2> mouthsOf( const Track *t )
{
    std::array<Vector4, 2> mouths = {};
    if ( t && !t->m_cuts.empty() )
    {
        const Shortcut &c = t->m_cuts[0];
        float           lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f }, on[2] = { 0, 0 };   // on: which side it is on
        for ( size_t i = 0; i < c.m_p.size(); ++i )
        {
            int                end = c.m_u[i] < c.m_len * 0.5f ? 0 : 1;
            TrackPos           tp = t->locate( c.m_p[i], t->indexAt( end ? c.m_s1 : c.m_s0 ) );
            const TrackSample &ts = t->m_s[(size_t)tp.m_i];
            if ( std::fabs( tp.m_lat ) + c.m_half < ts.m_half || std::fabs( tp.m_lat ) - c.m_half > ts.m_half ) continue;
            on[end] += tp.m_lat;
            lo[end] = std::min( lo[end], tp.m_s );
            hi[end] = std::max( hi[end], tp.m_s );
        }
        for ( int k = 0; k < 2; ++k )
            if ( hi[k] > lo[k] && hi[k] - lo[k] < 90.0f ) mouths[k] = { lo[k] - 1.0f, hi[k] + 1.0f, on[k] < 0 ? -1.0f : 1.0f, 1.0f };
    }
    return mouths;
}

}   // namespace

Forge &Renderer::forge() { return g.m_forge; }

// ---------------------------------------------------------------------------------------------------- setup

void Renderer::init( int w, int h, int quality )
{
    if ( g.m_users++ == 0 ) makeShared();
    m_quality = std::clamp( quality, 0, 3 );
    m_w = std::max( 64, w );
    m_h = std::max( 64, h );
    makeSized();
    m_shadowSize = m_quality == 0 ? 1024 : m_quality == 1 ? 2048 : m_quality == 2 ? 3072 : 4096;
    m_shadow = depthTarget( m_shadowSize, m_shadowSize );
    static const int tile[] = { 512, 768, 1024, 1536 }, cols[] = { 2, 2, 4, 4 }, rows[] = { 1, 2, 3, 3 };
    m_lampTile = tile[m_quality];
    m_lampCols = cols[m_quality];
    m_lampSpots = m_quality == 0 ? 2 : m_quality == 1 ? 4 : MaxSpots;
    m_lampFire = m_quality >= 2;
    m_lampMap = depthTarget( m_lampTile * cols[m_quality], m_lampTile * rows[m_quality] );
    m_cam.up = { 0, 1, 0 };
    m_cam.fovy = 45.0f;
    m_cam.projection = CAMERA_PERSPECTIVE;
    m_rng.seed( 1234 );
    lookInit();
}

void Renderer::makeSized()
{
    m_hdr = hdrTarget( m_w, m_h, true );
    static const int samples[] = { 2, 4, 4, 2 };   // ultra shrinks a larger picture as well
    if ( !softwareCard() ) m_smooth = smoothTarget( m_w, m_h, samples[m_quality] );
    m_out = LoadRenderTexture( m_w, m_h );
    SetTextureFilter( m_out.texture, TEXTURE_FILTER_BILINEAR );
    int bw = m_w / 2, bh = m_h / 2;
    for ( int i = 0; i < ( m_quality == 0 ? 4 : 6 ) && bw >= 4 && bh >= 4; ++i )
    {
        m_bloom.push_back( hdrTarget( bw, bh, false ) );
        bw /= 2;
        bh /= 2;
    }
    blurTargets();
}

void Renderer::swapSized( Sizes &s )
{
    std::swap( m_w, s.m_w );
    std::swap( m_h, s.m_h );
    std::swap( m_hdr, s.m_hdr );
    std::swap( m_out, s.m_out );
    std::swap( m_smooth, s.m_smooth );
    std::swap( m_bloom, s.m_bloom );
    for ( int k = 0; k < 2; ++k ) std::swap( m_blur[k], s.m_blur[k] );
}

void Renderer::freeSized( Sizes &s )
{
    if ( s.m_out.id ) UnloadRenderTexture( s.m_out );
    dropSmooth( s.m_smooth );
    s.m_bloom.push_back( s.m_hdr );
    for ( RenderTexture2D &b : s.m_blur ) s.m_bloom.push_back( b );
    for ( RenderTexture2D &t : s.m_bloom )
    {
        if ( !t.id ) continue;
        rlUnloadFramebuffer( t.id );
        rlUnloadTexture( t.texture.id );
        if ( t.depth.id ) rlUnloadTexture( t.depth.id );
    }
    s = Sizes();
}

void Renderer::resize( int w, int h )
{
    w = std::max( 64, w );
    h = std::max( 64, h );
    if ( m_w == 0 || ( w == m_w && h == m_h ) ) return;
    Sizes next;
    for ( size_t k = 0; k < m_spare.size(); ++k )
        if ( m_spare[k].m_w == w && m_spare[k].m_h == h )
        {
            next = std::move( m_spare[k] );
            m_spare.erase( m_spare.begin() + (long)k );
            break;
        }
    bool made = next.m_w == 0;
    swapSized( next );
    m_spare.push_back( std::move( next ) );
    if ( !made ) return;
    m_w = w;
    m_h = h;
    makeSized();
}

void Renderer::shutdown()
{
    crowd().forget( this );
    crowd().forget( &m_podiumTime );
    if ( m_decals.id ) UnloadRenderTexture( m_decals );
    if ( m_emblems.id ) UnloadTexture( m_emblems );
    m_decals = {};
    m_emblems = {};
    m_liveryKey.clear();
    if ( m_w == 0 ) return;
    clearTrack();
    m_growth.clear( true );
    lookShutdown();
    if ( m_bannerTex.id ) UnloadRenderTexture( m_bannerTex );
    m_bannerTex = {};
    m_bannerDirty = true;
    if ( m_paintTex.id ) UnloadRenderTexture( m_paintTex );
    m_paintTex = {};
    for ( auto &[key, p] : m_panelMeshes )
        if ( p.m_ok ) dropMesh( p.m_mesh );
    m_panelMeshes.clear();
    for ( RenderTexture2D *t : { &m_shadow, &m_lampMap } )
    {
        rlUnloadFramebuffer( t->id );
        rlUnloadTexture( t->depth.id );
        *t = {};
    }
    Sizes now;
    swapSized( now );   // (leaves m_w 0)
    freeSized( now );
    for ( Sizes &s : m_spare ) freeSized( s );
    m_spare.clear();
    m_timer.clear();
    if ( --g.m_users == 0 )
    {
        g.m_forge.clear();
        people().unload();
        crowd().unload();
        for ( Shader s : { g.m_lit, g.m_surface, g.m_depth, g.m_sprite, g.m_smoke, g.m_prefilter, g.m_down, g.m_up, g.m_final, g.m_crowd, g.m_crowdDepth, g.m_plants } ) UnloadShader( s );
        for ( Texture2D &t : g.m_tex )
            if ( t.id ) UnloadTexture( t );
        UnloadTexture( g.m_noise );
        UnloadRenderTexture( g.m_fbm );
        dropRelief( g.m_relief );
        UnloadRenderTexture( g.m_fire );
        g.m_relief = 0;
        forgetUniforms();
    }
}

void Renderer::clearTrack()
{
    if ( m_hasScene )
    {
        dropMesh( m_ground );
        dropMesh( m_road );
        for ( Chunk &c : m_chunks ) dropMesh( c.m_mesh );
        for ( Mesh &m : m_spills )
            if ( m.vertexCount ) dropMesh( m );
        m_spills.clear();
    }
    if ( m_contact.id ) UnloadRenderTexture( m_contact );
    if ( m_ruts.id ) UnloadRenderTexture( m_ruts );
    m_ruts = {};
    if ( m_dryTex.id ) UnloadTexture( m_dryTex );
    m_dryTex = {};
    m_dryTimer = 0.0f;
    m_grime.clear();
    m_digs.clear();
    m_contact = {};
    m_contactRect = { 0, 0, 0, 0 };
    if ( m_glowMap.id ) UnloadTexture( m_glowMap );
    m_glowMap = {};
    m_glowing.clear();
    m_growth.clear( false );
    m_chunks.clear();
    m_lamps.clear();
    m_parts.clear();
    m_glows.clear();
    m_brands.clear();
    m_blazes.clear();
    m_waves.clear();
    m_marks.clear();
    m_stuck.clear();
    m_swarms.clear();
    m_markNext = 0;
    m_hasScene = false;
    m_track = nullptr;
}

void Renderer::setTrack( const Track &t, bool dayRuns )
{
    m_debris.clear();
    clearTrack();
    m_track = &t;
    m_venue = t.m_venue;
    const VenueDef *v = m_venue;
    m_dark = v && ( v->m_time == "night" || v->m_time == "dusk" || v->m_time == "dawn" || v->m_weather == "storm" );
    m_night = m_dark ? 1.0f : 0.0f;
    m_dayRuns = dayRuns && v && !v->m_indoor;
    m_lightsOut = 0.0f;
    m_iceAt.clear();
    m_dayAt = -1.0f;
    if ( m_dayRuns )
    {
        m_now = *v;
        m_venue = &m_now;
    }
    m_wet = v && ( v->m_weather == "rain" || v->m_weather == "storm" ) ? 1.0f : 0.0f;
    float az = ( v ? v->m_sunDir : 40.0f ) * Deg, el = ( v ? v->m_sunHeight : 45.0f ) * Deg;
    Vector3 toSun = { std::sin( az ) * std::cos( el ), std::sin( el ), -std::cos( az ) * std::cos( el ) };
    m_sunDir = Vector3Negate( Vector3Normalize( toSun ) );
    // The wind by the weather: a breeze, gusts in the rain and on the pass, the estate's storm.
    {
        std::string we = v ? v->m_weather : "clear";
        m_windBase = we == "storm" ? 1.0f : we == "rain" || we == "dust" ? 0.65f : we == "snow" ? 0.5f : we == "fog" ? 0.12f : 0.3f;
        if ( v && v->m_name == "pass" ) m_windBase = std::min( 1.0f, m_windBase + 0.15f );
        if ( v && v->m_indoor ) m_windBase = 0.0f;
    }
    m_shells.clear();
    m_joy = 0.0f;
    buildGround();
    buildRoad();
    buildWalls();
    buildProps();
    buildLife();
    placeRoadAds();
    lookTrack();
    bakeContact();
    bakeSpill();
    static const float lush[] = { 0.45f, 0.75f, 1.0f, 1.25f };
    if ( m_venue ) m_growth.scatter( t, *m_venue, lush[m_quality] );
    {
        // A tenth of a metre a point where the map can be that large.
        Rectangle b = t.m_bounds;
        float     size = std::max( b.width, b.height ) + 40.0f;
        static const int most[] = { 3072, 4096, 6144, 8192 };
        int       res = std::clamp( (int)std::ceil( size / 0.1f ), 512, most[m_quality] );
        m_rutRect = { b.x + ( b.width - size ) * 0.5f, b.y + ( b.height - size ) * 0.5f, size, size };
        m_ruts = byteTarget( res, res );
        BeginTextureMode( m_ruts );
        ClearBackground( BLANK );
        EndTextureMode();
    }
    m_marks.assign( m_quality == 0 ? 3000 : 6000, Mark{ { 0, 0 }, { 0, 0 }, 0, 0, BLANK } );
    m_markNext = 0;
    m_hasScene = true;
    m_fieldBuilt = false;
    // What would else hold up the race when it first comes into view: the passers-by's bodies are read, and the driver
    // finishes the plants' shader at its first use (0.15 s each on the Steam Deck).
    if ( !m_people.empty() || !m_track->m_walk.empty() ) people().ready();
    buildFuneral();
    BeginTextureMode( m_hdr );
    sight().off();
    m_growth.draw( g.m_plants, {} );
    EndTextureMode();
}

void Renderer::buildGround()
{
    const Track &t = *m_track;
    MeshBuilder  mb;
    mb.m_withUv = true;
    mb.m_noise = 0;
    float     margin = 220.0f;
    Rectangle r = { t.m_bounds.x - margin, t.m_bounds.y - margin, t.m_bounds.width + 2 * margin, t.m_bounds.height + 2 * margin };
    int       nx = std::max( 4, (int)( r.width / 24.0f ) ), nz = std::max( 4, (int)( r.height / 24.0f ) );
    SurfaceE  kind = m_venue ? m_venue->m_ground : SurfaceE::GRASS;
    Color     c = surfaceColor( kind, m_venue, 2 );
    c.a = (unsigned char)kind;
    for ( int z = 0; z < nz; ++z )
        for ( int x = 0; x < nx; ++x )
        {
            float   x0 = r.x + r.width * x / nx, x1 = r.x + r.width * ( x + 1 ) / nx;
            float   z0 = r.y + r.height * z / nz, z1 = r.y + r.height * ( z + 1 ) / nz;
            Vector3 n = { 0, 1, 0 };
            Vector2 u2 = { 0, 2 };
            Vector3 a = { x0, 0, z0 }, b = { x1, 0, z0 }, cc = { x1, 0, z1 }, d = { x0, 0, z1 };
            for ( Vector3 p : { a, d, cc, a, cc, b } ) mb.vert( p, n, c, { p.x, p.z }, u2 );
        }
    m_ground = mb.mesh( true );
}

void Renderer::buildRoad()
{
    const Track &t = *m_track;
    MeshBuilder  mb;
    mb.m_withUv = true;
    mb.m_noise = 0;
    int     n = (int)t.m_s.size();
    Vector3 up = { 0, 1, 0 };
    auto strip = [&]( int i, float lat0, float lat1, int role, SurfaceE kind, float y ) {
        const TrackSample &a = t.m_s[i], &b = t.m_s[( i + 1 ) % n];
        float sa = a.m_s, sb = i + 1 == n ? t.m_length : b.m_s;
        // A crossing: the later road lies on the earlier one, but its shoulders lie under both.
        float over = role == 0 ? 0.05f : 0.004f, ya = y + ( a.m_bridge ? over : 0.0f ), yb = y + ( b.m_bridge ? over : 0.0f );
        auto  P = [&]( const TrackSample &q, float lat, float yy ) {
            Vector2 p = add( q.m_pos, mul( q.m_right, lat ) );
            return Vector3{ p.x, yy, p.y };
        };
        float la0 = lat0 < -50 ? -( a.m_half + a.m_shoulder + 0.8f ) : lat0 > 50 ? a.m_half + a.m_shoulder + 0.8f : lat0;
        float la1 = lat1 < -50 ? -( a.m_half + a.m_shoulder + 0.8f ) : lat1 > 50 ? a.m_half + a.m_shoulder + 0.8f : lat1;
        float lb0 = lat0 < -50 ? -( b.m_half + b.m_shoulder + 0.8f ) : lat0 > 50 ? b.m_half + b.m_shoulder + 0.8f : lat0;
        float lb1 = lat1 < -50 ? -( b.m_half + b.m_shoulder + 0.8f ) : lat1 > 50 ? b.m_half + b.m_shoulder + 0.8f : lat1;
        // Road edges follow each sample's own width.
        if ( role == 0 )
        {
            la0 = -a.m_half;
            la1 = a.m_half;
            lb0 = -b.m_half;
            lb1 = b.m_half;
        }
        else if ( role == 1 && lat0 < 0 )
        {
            la1 = -a.m_half;
            lb1 = -b.m_half;
        }
        else if ( role == 1 )
        {
            la0 = a.m_half;
            lb0 = b.m_half;
        }
        Color ca = surfaceColor( kind, m_venue, role );
        ca.a = (unsigned char)kind;
        Vector3 p00 = P( a, la0, ya ), p01 = P( a, la1, ya ), p10 = P( b, lb0, yb ), p11 = P( b, lb1, yb );
        Vector2 ua0 = { sa, la0 }, ua1 = { sa, la1 }, ub0 = { sb, lb0 }, ub1 = { sb, lb1 };
        Vector2 qa = { a.m_half, (float)role }, qb = { b.m_half, (float)role };
        if ( role == 0 )   // where the racing line runs, for the rubber on it (the shader rounds the role)
        {
            qa.y += 0.45f * clampf( a.m_line / std::max( 1.0f, a.m_half ) * 0.5f + 0.5f, 0, 1 );
            qb.y += 0.45f * clampf( b.m_line / std::max( 1.0f, b.m_half ) * 0.5f + 0.5f, 0, 1 );
        }
        mb.vert( p00, up, ca, ua0, qa );
        mb.vert( p10, up, ca, ub0, qb );
        mb.vert( p11, up, ca, ub1, qb );
        mb.vert( p00, up, ca, ua0, qa );
        mb.vert( p11, up, ca, ub1, qb );
        mb.vert( p01, up, ca, ua1, qa );
    };
    SurfaceE sh = m_venue ? m_venue->m_shoulder : SurfaceE::GRAVEL;
    for ( int i = 0; i < n; ++i )
    {
        strip( i, -100, 0, 1, sh, 0.02f );
        strip( i, 0, 100, 1, sh, 0.02f );
        strip( i, 0, 0, 0, t.m_s[i].m_surface, 0.035f );
    }
    if ( m_venue && m_venue->m_wear.m_kerb && !t.m_arena ) buildKerbs( mb );
    // The side ways: a strip of their own ground, above the shoulders and under the road (role 4).
    for ( const Shortcut &c : t.m_cuts )
        for ( size_t i = 0; i + 1 < c.m_p.size(); ++i )
        {
            auto way = [&]( size_t k ) { return perp( norm( sub( c.m_p[std::min( k + 1, c.m_p.size() - 1 )], c.m_p[k > 0 ? k - 1 : 0] ) ) ); };
            Vector2 ra = mul( way( i ), c.m_half + 0.7f ), rb = mul( way( i + 1 ), c.m_half + 0.7f );
            Vector2 A = sub( c.m_p[i], ra ), B = add( c.m_p[i], ra ), C = add( c.m_p[i + 1], rb ), D = sub( c.m_p[i + 1], rb );
            Color   col = surfaceColor( c.m_look, m_venue, 1 );
            col.a = (unsigned char)c.m_look;
            float   w = c.m_half + 0.7f, y = 0.028f, u0 = c.m_u[i], u1 = c.m_u[i + 1];
            Vector2 q = { w, 4 };
            mb.vert( { A.x, y, A.y }, up, col, { u0, -w }, q );
            mb.vert( { D.x, y, D.y }, up, col, { u1, -w }, q );
            mb.vert( { C.x, y, C.y }, up, col, { u1, w }, q );
            mb.vert( { A.x, y, A.y }, up, col, { u0, -w }, q );
            mb.vert( { C.x, y, C.y }, up, col, { u1, w }, q );
            mb.vert( { B.x, y, B.y }, up, col, { u0, w }, q );
        }
    // Patches: quads over the road.
    for ( const PatchSpot &pa : t.m_patches )
    {
        float span = pa.m_s1 >= pa.m_s0 ? pa.m_s1 - pa.m_s0 : pa.m_s1 + t.m_length - pa.m_s0;
        for ( float d = 0; d < span; d += t.m_step )
        {
            float              s0 = t.wrap( pa.m_s0 + d ), s1 = t.wrap( pa.m_s0 + std::min( span, d + t.m_step ) );
            const TrackSample &a = t.sampleAt( s0 ), &b = t.sampleAt( s1 );
            float lo0 = std::max( pa.m_lat0, -a.m_half ), hi0 = std::min( pa.m_lat1, a.m_half );
            float lo1 = std::max( pa.m_lat0, -b.m_half ), hi1 = std::min( pa.m_lat1, b.m_half );
            Vector2 A = t.pointAt( s0, lo0 ), B = t.pointAt( s0, hi0 ), C = t.pointAt( s1, hi1 ), D = t.pointAt( s1, lo1 );
            Color   c = surfaceColor( pa.m_surface, m_venue, 3 );
            c.a = (unsigned char)pa.m_surface;
            float y = 0.045f + ( a.m_bridge ? 0.05f : 0.0f );
            // For its ragged edge: across it (-1 .. 1) and how far from its nearer end.
            float   e = std::min( span, d + t.m_step );
            auto    end = [&]( float at ) { return 3.0f + 0.13f * std::min( 3.0f, std::min( at, span - at ) ); };
            Vector2 lo_a = { -1, end( d ) }, hi_a = { 1, end( d ) }, lo_b = { -1, end( e ) }, hi_b = { 1, end( e ) };
            float   ss0 = pa.m_s0 + d, ss1 = ss0 + t.m_step;
            mb.vert( { A.x, y, A.y }, up, c, { ss0, lo0 }, lo_a );
            mb.vert( { D.x, y, D.y }, up, c, { ss1, lo1 }, lo_b );
            mb.vert( { C.x, y, C.y }, up, c, { ss1, hi1 }, hi_b );
            mb.vert( { A.x, y, A.y }, up, c, { ss0, lo0 }, lo_a );
            mb.vert( { C.x, y, C.y }, up, c, { ss1, hi1 }, hi_b );
            mb.vert( { B.x, y, B.y }, up, c, { ss0, hi0 }, hi_a );
        }
    }
    m_road = mb.mesh( true );
    // What runs over the road when something breaks: a round patch, drawn growing.
    for ( const PieceSpot &p : t.m_pieces )
    {
        MeshBuilder pool;
        pool.m_withUv = true;
        if ( p.m_spill == SurfaceE::COUNT )
        {
            m_spills.push_back( {} );
            continue;
        }
        Color c = surfaceColor( p.m_spill, m_venue, t.sampleAt( p.m_s ).m_surface == p.m_spill ? 0 : 3 );
        c.a = (unsigned char)p.m_spill;
        float r1 = p.m_spillR, r0 = std::max( 0.5f, r1 - 3.0f );
        auto  v = [&]( Vector2 d, float r ) { pool.vert( { d.x * r, 0, d.y * r }, up, c, { d.x * r, d.y * r }, { 0, 3.0f + 0.13f * std::min( 3.0f, r1 - r ) } ); };
        for ( int k = 0; k < 32; ++k )
        {
            Vector2 a = headingDir( k * PI / 16 ), b = headingDir( ( k + 1 ) * PI / 16 );
            v( a, 0 ), v( b, r0 ), v( a, r0 );
            v( a, r0 ), v( b, r0 ), v( b, r1 );
            v( a, r0 ), v( b, r1 ), v( a, r1 );
        }
        m_spills.push_back( pool.mesh( true ) );
    }
}

void Renderer::buildKerbs( MeshBuilder &mb )
{
    // Kerbstones along the road, or red and white strips in its bends (role 5): real height, only a few centimetres
    // (nothing the cars feel). They leave out side ways, crossings and whatever lies across the road.
    const Track           &t = *m_track;
    int                    n = (int)t.m_s.size(), style = m_venue->m_wear.m_kerb;
    std::array<Vector4, 2> mouths = mouthsOf( &t );
    bool                   crosses = false;
    for ( const TrackSample &q : t.m_s ) crosses = crosses || q.m_bridge;
    Color c = style == 1 ? Color{ 116, 115, 112, (unsigned char)SurfaceE::CONCRETE } : Color{ 160, 156, 148, (unsigned char)SurfaceE::CONCRETE };
    auto  bend = [&]( int i, float sg ) {
        // In the inside of a bend and a little before and after it.
        for ( int k = -8; k <= 8; k += 4 )
        {
            float cv = t.m_s[(size_t)( ( i + k + n ) % n )].m_curv;
            if ( cv * sg > 0.013f ) return true;
        }
        return false;
    };
    for ( int side = 0; side < 2; ++side )
    {
        float sg = side == 0 ? -1.0f : 1.0f;
        std::vector<char> on( (size_t)n, 1 );
        for ( int i = 0; i < n; ++i )
        {
            const TrackSample &q = t.m_s[(size_t)i];
            bool               ok = q.m_shoulder > 0.6f && (int)q.m_surface <= 2 && !q.m_bridge;
            for ( const Vector4 &m : mouths ) ok = ok && !( m.w > 0.5f && m.z * sg > 0 && q.m_s > m.x && q.m_s < m.y );
            for ( const MoverSpot &mv : t.m_movers )
                ok = ok && ( mv.m_kind == "blackout" || std::fabs( t.delta( mv.m_s, q.m_s ) ) > mv.m_len * 0.5f + 3.0f );
            if ( ok && style == 2 ) ok = bend( i, sg );
            if ( ok && crosses )
            {
                Vector2 p = add( q.m_pos, mul( q.m_right, sg * ( q.m_half + 0.15f ) ) );
                for ( int k = 0; k < n && ok; ++k )
                    if ( std::min( std::abs( k - i ), n - std::abs( k - i ) ) * t.m_step > 30.0f )
                        ok = dist2( t.m_s[(size_t)k].m_pos, p ) > ( t.m_s[(size_t)k].m_half + 1.0f ) * ( t.m_s[(size_t)k].m_half + 1.0f );
            }
            on[(size_t)i] = ok;
        }
        // Across: out of the road, up the face, over the top, down behind.
        struct Rib
        {
            float   m_lat, m_y;
            Vector2 m_n;   // outwards, up
        };
        static const Rib stone[] = { { -0.02f, 0.03f, { -0.94f, 0.34f } }, { 0.02f, 0.105f, { -0.55f, 0.84f } }, { 0.06f, 0.12f, { 0, 1 } },
                                     { 0.26f, 0.12f, { 0, 1 } },            { 0.28f, 0.02f, { 0.9f, 0.43f } } };
        static const Rib strip[] = { { -0.55f, 0.038f, { 0, 1 } }, { -0.45f, 0.058f, { -0.16f, 0.98f } }, { 0.20f, 0.085f, { -0.04f, 1 } },
                                     { 0.45f, 0.075f, { 0.1f, 0.99f } }, { 0.55f, 0.02f, { 0.5f, 0.86f } } };
        const Rib *rib = style == 1 ? stone : strip;
        for ( int i = 0; i < n; ++i )
        {
            int j = ( i + 1 ) % n;
            if ( !on[(size_t)i] || !on[(size_t)j] ) continue;
            const TrackSample &a = t.m_s[(size_t)i], &b = t.m_s[(size_t)j];
            float              sa = a.m_s, sb = j == 0 ? t.m_length : b.m_s;
            for ( int k = 0; k < 4; ++k )
            {
                auto put = [&]( const TrackSample &q, float s, const Rib &r ) {
                    Vector2 p = add( q.m_pos, mul( q.m_right, sg * ( q.m_half + r.m_lat ) ) ), o = mul( q.m_right, sg * r.m_n.x );
                    mb.vert( { p.x, r.m_y, p.y }, { o.x, r.m_n.y, o.y }, c, { s, sg * ( q.m_half + r.m_lat ) }, { style == 2 ? 1.0f : 0.0f, 5.0f } );
                };
                put( a, sa, rib[k] ), put( b, sb, rib[k] ), put( b, sb, rib[k + 1] );
                put( a, sa, rib[k] ), put( b, sb, rib[k + 1] ), put( a, sa, rib[k + 1] );
            }
        }
    }
}

void Renderer::buildWalls()
{
    const Track &t = *m_track;
    MeshBuilder  mb;
    mb.m_noise = 0.05f;
    mb.m_rng.seed( 77 );
    Rng rng;
    rng.seed( 4242 );
    int n = (int)t.m_s.size();
    for ( int side = 0; side < 2; ++side )
    {
        float sg = side == 0 ? -1.0f : 1.0f;
        // Runs of samples with a wall of one style.
        int start = 0;
        for ( int k = 0; k < n; ++k )
        {
            bool on = side == 0 ? t.m_s[k].m_wallL : t.m_s[k].m_wallR;
            if ( !on )
            {
                start = k + 1;
                break;
            }
        }
        std::vector<int> run;
        auto flush = [&]() {
            if ( run.size() < 2 ) return;
            int                styleIx = side == 0 ? t.m_s[run[0]].m_wall : t.m_s[run[0]].m_wall2;
            const std::string &style = t.m_wallStyles.empty() ? std::string( "concrete" ) : t.m_wallStyles[styleIx];
            // The wall line, and the way outwards.
            std::vector<Vector2> p, o;
            for ( int i : run )
            {
                const TrackSample &q = t.m_s[i];
                p.push_back( add( q.m_pos, mul( q.m_right, sg * ( q.m_half + q.m_shoulder + 0.6f ) ) ) );
                o.push_back( mul( q.m_right, sg ) );
            }
            auto extrude = [&]( const std::vector<Vector2> &prof, Color c, float vary ) {
                // prof: (outwards, height) points; quads between neighbouring points along the run.
                for ( size_t i = 0; i + 1 < p.size(); ++i )
                {
                    Color cc = vary > 0 ? scaleColor( c, 1.0f + rng.range( -vary, vary ) ) : c;
                    cc.a = c.a;
                    Vector3 mid = { ( p[i].x + p[i + 1].x ) * 0.5f, 0.4f, ( p[i].y + p[i + 1].y ) * 0.5f };
                    for ( size_t k = 0; k + 1 < prof.size(); ++k )
                    {
                        auto P = [&]( size_t a, size_t b ) {
                            Vector2 q = add( p[a], mul( o[a], prof[b].x ) );
                            return Vector3{ q.x, prof[b].y, q.y };
                        };
                        Vector3 inside = mid;
                        inside.x += ( o[i].x ) * ( prof[0].x + prof.back().x ) * 0.5f;
                        inside.z += ( o[i].y ) * ( prof[0].x + prof.back().x ) * 0.5f;
                        inside.y = 0.3f;
                        mb.quad( P( i, k ), P( i + 1, k ), P( i + 1, k + 1 ), P( i, k + 1 ), cc, inside );
                    }
                }
            };
            // Things set along the run every 'every' metres.
            auto along = [&]( float every, auto fn ) {
                float acc = 0;
                for ( size_t i = 0; i + 1 < p.size(); ++i )
                {
                    Vector2 d = sub( p[i + 1], p[i] );
                    float   l = len( d );
                    while ( acc <= l )
                    {
                        Vector2 at = add( p[i], mul( d, acc / std::max( l, 1e-4f ) ) );
                        fn( at, o[i], headingOf( d ) );
                        acc += every;
                    }
                    acc -= l;
                }
            };
            if ( style == "concrete" || style == "neon" || style == "none" )
            {
                Color c = { 168, 166, 158, 0 };
                if ( style == "none" )
                    extrude( { { -0.15f, 0 }, { -0.15f, 0.15f }, { 0.15f, 0.15f }, { 0.15f, 0 } }, { 150, 40, 36, 0 }, 0.0f );
                else
                    extrude( { { -0.3f, 0 }, { -0.3f, 0.22f }, { -0.12f, 0.42f }, { -0.1f, 0.85f }, { 0.1f, 0.85f }, { 0.12f, 0.42f }, { 0.3f, 0.22f }, { 0.3f, 0 } }, c, 0.08f );
                if ( style == "neon" )
                {
                    int k = 0;
                    along( 8.0f, [&]( Vector2 at, Vector2, float hd ) {
                        static const Color cols[] = { { 255, 40, 200, 255 }, { 40, 220, 255, 255 }, { 255, 200, 40, 255 } };
                        mb.box( { at.x, 0.92f, at.y }, { 0.05f, 0.05f, 3.6f }, hd, cols[( k++ / 3 ) % 3] );
                    } );
                }
                else if ( style == "concrete" )
                {
                    int k = 0;
                    along( 3.0f, [&]( Vector2 at, Vector2 out, float hd ) {
                        if ( ( k++ % 2 ) == 0 )
                        {
                            Vector2 q = sub( at, mul( out, 0.11f ) );
                            mb.box( { q.x, 0.6f, q.y }, { 0.02f, 0.18f, 1.4f }, hd, { 190, 40, 30, 0 } );
                        }
                    } );
                }
            }
            else if ( style == "tile" )
            {
                // The underground's wall: a dark plinth, tiles, a coloured band, tiles, the concrete above; posters.
                extrude( { { -0.30f, 0 }, { -0.30f, 0.4f } }, { 52, 54, 52, 0 }, 0.05f );
                extrude( { { -0.25f, 0.4f }, { -0.25f, 1.35f } }, { 196, 202, 190, 0 }, 0.10f );
                extrude( { { -0.27f, 1.35f }, { -0.27f, 1.65f } }, { 34, 112, 92, 0 }, 0.05f );
                extrude( { { -0.25f, 1.65f }, { -0.25f, 2.3f } }, { 196, 202, 190, 0 }, 0.10f );
                extrude( { { -0.34f, 2.3f }, { -0.34f, 2.5f }, { 1.5f, 2.6f }, { 1.5f, 0 } }, { 58, 57, 54, 0 }, 0.10f );
                static const Color cols[] = { { 170, 60, 44, 0 }, { 200, 160, 60, 0 }, { 60, 90, 150, 0 }, { 90, 60, 110, 0 }, { 210, 200, 180, 0 } };
                int k = 0;
                along( 9.0f, [&]( Vector2 at, Vector2 out, float hd ) {
                    Vector2 q = sub( at, mul( out, 0.30f ) );
                    if ( k++ % 3 == 2 )
                    {
                        mb.box( { q.x, 2.05f, q.y }, { 0.06f, 0.05f, 0.9f }, hd, { 214, 236, 255, 255 } );   // a tube
                        return;
                    }
                    Color c = cols[rng.below( 5 )];
                    mb.box( { q.x, 1.25f, q.y }, { 0.03f, 0.62f, 1.05f }, hd, { 40, 40, 42, 0 } );
                    q = sub( q, mul( out, 0.03f ) );
                    mb.box( { q.x, 1.25f, q.y }, { 0.02f, 0.55f, 0.97f }, hd, c, 0.05f );
                    mb.box( { q.x, 1.05f + rng.range( 0.0f, 0.5f ), q.y }, { 0.03f, 0.10f, 0.8f }, hd, scaleColor( c, 1.5f ) );
                } );
            }
            else if ( style == "platform" )
            {
                // A platform's edge: a kerb with a yellow line, open behind.
                extrude( { { -0.35f, 0 }, { -0.35f, 0.62f }, { 1.3f, 0.62f }, { 1.3f, 0 } }, { 120, 121, 114, 0 }, 0.08f );
                extrude( { { 0.0f, 0.63f }, { 0.25f, 0.63f } }, { 220, 176, 30, 0 }, 0.05f );
                along( 12.0f, [&]( Vector2 at, Vector2 out, float hd ) {
                    Vector2 q = add( at, mul( out, 0.95f ) );
                    mb.box( { q.x, 1.1f, q.y }, { 0.05f, 0.5f, 0.05f }, hd, { 70, 74, 78, 0 } );
                } );
            }
            else if ( style == "barrier" )
            {
                // Plastic barriers, red and white in turn, filled with water: a broad foot, a groove along the side, a lug at the end.
                static const Line body = parseLine( "plate pts=-0.30,0;-0.30,0.14;-0.27,0.24;-0.18,0.40;-0.16,0.50;-0.13,0.53;-0.13,0.66;-0.16,0.69;-0.155,0.88;-0.11,0.95;0.11,0.95;0.155,0.88;0.16,0.69;0.13,0.66;0.13,0.53;0.16,0.50;0.18,0.40;0.27,0.24;0.30,0.14;0.30,0 thick=1.94 round=0.03 pitch=-90" );
                static const Line lug = parseLine( "disc r=0.05 h=0.78 seg=8" );
                int k = 0;
                along( 2.06f, [&]( Vector2 at, Vector2, float hd ) {
                    Color   c = ( k++ % 2 ) == 0 ? Color{ 196, 44, 34, 0 } : Color{ 220, 220, 214, 0 };
                    Vector2 d = headingDir( hd );
                    Xf      xf;
                    xf.m_yaw = hd / Deg;
                    xf.m_at = { at.x, 0, at.y };
                    buildShape( mb, body, xf, scaleColor( c, rng.range( 0.9f, 1.06f ) ), 1.0f, true );
                    for ( float z : { -0.45f, 0.45f } )
                    {
                        xf.m_at = { at.x + d.x * z, 0.055f, at.y + d.y * z };
                        mb.box( xf.m_at, { 0.303f, 0.055f, 0.13f }, hd, { 26, 26, 28, 0 } );
                    }
                    xf.m_at = { at.x + d.x * 1.02f, 0.5f, at.y + d.y * 1.02f };
                    buildShape( mb, lug, xf, scaleColor( c, 0.7f ), 1.0f, false );
                } );
            }
            else if ( style == "stone" )
                extrude( { { -0.35f, 0 }, { -0.35f, 1.3f }, { -0.42f, 1.36f }, { 0.42f, 1.36f }, { 0.35f, 1.3f }, { 0.35f, 0 } }, { 112, 108, 98, 0 }, 0.12f );
            else if ( style == "hedge" )
            {
                // A clipped hedge: a dark core, leaves on the side to the road and on top.
                extrude( { { -0.55f, 0 }, { -0.62f, 1.2f }, { -0.5f, 1.8f }, { 0.5f, 1.8f }, { 0.62f, 1.2f }, { 0.6f, 0 } }, { 26, 42, 22, 0 }, 0.10f );
                Line leaf;
                leaf.m_key = "leaves";
                leaf.m_kv = { { "w", "1.3" }, { "h", "1.86" }, { "d", "2.06" }, { "n", "210" }, { "size", "0.2" }, { "core", "0" }, { "flat", "0.7" }, { "col2", "#5c8a3e" } };
                along( 2.0f, [&]( Vector2 at, Vector2, float hd ) {
                    Xf xf;
                    xf.m_at = { at.x, 0.95f, at.y };
                    xf.m_yaw = hd / Deg;
                    leaf.m_kv["seed"] = std::to_string( rng.below( 900 ) );
                    buildShape( mb, leaf, xf, { 46, 76, 36, 0 }, 1.0f, false );
                } );
            }
            else if ( style == "snowbank" )
            {
                // What the plough threw up: a bank of lumps grown together, grey grit on the side to the road.
                extrude( { { -1.0f, 0 }, { -0.7f, 0.45f }, { -0.2f, 0.85f }, { 0.4f, 0.95f }, { 1.1f, 0.6f }, { 1.7f, 0 } }, { 208, 215, 226, 0 }, 0.04f );
                Line lump;
                lump.m_key = "rock";
                along( 1.5f, [&]( Vector2 at, Vector2 out, float hd ) {
                    float   h = rng.range( 0.95f, 1.45f );
                    Vector2 q = add( at, mul( out, rng.range( 0.1f, 0.5f ) ) );
                    Xf      xf;
                    xf.m_at = { q.x, 0.05f, q.y };
                    xf.m_yaw = hd / Deg + rng.range( -25.0f, 25.0f );
                    auto num = []( float v ) { char b[16]; snprintf( b, sizeof b, "%.2f", v ); return std::string( b ); };
                    lump.m_kv = { { "rx", num( rng.range( 0.85f, 1.35f ) ) }, { "ry", num( h ) }, { "rz", num( rng.range( 1.1f, 1.7f ) ) }, { "rough", "0.2" }, { "cuts", "5" },
                                  { "split", "2" }, { "sink", num( h * 0.95f ) }, { "top", "#eef3fa" }, { "cover", "0.25" }, { "seed", std::to_string( rng.below( 900 ) ) } };
                    buildShape( mb, lump, xf, { 176, 182, 192, 0 }, 1.0f, false );
                } );
            }
            else if ( style == "wood" )
            {
                extrude( { { -0.04f, 0 }, { -0.04f, 1.2f }, { 0.04f, 1.2f }, { 0.04f, 0 } }, { 104, 74, 46, 0 }, 0.2f );
                along( 2.5f, [&]( Vector2 at, Vector2 out, float hd ) {
                    Vector2 q = add( at, mul( out, 0.12f ) );
                    mb.box( { q.x, 0.7f, q.y }, { 0.08f, 0.7f, 0.08f }, hd, { 80, 56, 36, 0 } );
                } );
            }
            else if ( style == "rail" )
            {
                extrude( { { -0.05f, 0.42f }, { -0.1f, 0.55f }, { -0.05f, 0.68f }, { -0.1f, 0.78f }, { 0.02f, 0.78f }, { 0.02f, 0.42f } }, { 180, 184, 190, 0 }, 0.03f );
                along( 2.0f, [&]( Vector2 at, Vector2 out, float hd ) {
                    Vector2 q = add( at, mul( out, 0.12f ) );
                    mb.box( { q.x, 0.4f, q.y }, { 0.06f, 0.4f, 0.06f }, hd, { 120, 124, 130, 0 } );
                } );
            }
            else if ( style == "iron" )
            {
                extrude( { { -0.25f, 0 }, { -0.25f, 0.5f }, { 0.25f, 0.5f }, { 0.25f, 0 } }, { 90, 86, 80, 0 }, 0.08f );
                extrude( { { -0.03f, 1.75f }, { -0.03f, 1.82f }, { 0.03f, 1.82f }, { 0.03f, 1.75f } }, { 24, 24, 28, 0 }, 0.0f );
                along( 0.25f, [&]( Vector2 at, Vector2, float hd ) {
                    mb.box( { at.x, 1.2f, at.y }, { 0.025f, 0.7f, 0.025f }, hd, { 26, 26, 30, 0 } );
                    mb.box( { at.x, 1.95f, at.y }, { 0.04f, 0.08f, 0.04f }, hd, { 30, 30, 34, 0 }, 0.9f );
                } );
                along( 6.0f, [&]( Vector2 at, Vector2, float hd ) { mb.box( { at.x, 1.0f, at.y }, { 0.22f, 1.0f, 0.22f }, hd, { 96, 92, 86, 0 } ); } );
            }
            else if ( style == "fence" )
            {
                for ( float y : { 0.3f, 1.0f, 1.7f } )
                    extrude( { { -0.02f, y }, { -0.02f, y + 0.04f }, { 0.02f, y + 0.04f }, { 0.02f, y } }, { 140, 144, 148, 0 }, 0.0f );
                extrude( { { -0.01f, 0.3f }, { -0.01f, 1.72f }, { 0.01f, 1.72f }, { 0.01f, 0.3f } }, { 70, 74, 78, 0 }, 0.1f );
                along( 3.0f, [&]( Vector2 at, Vector2, float hd ) { mb.box( { at.x, 0.95f, at.y }, { 0.05f, 0.95f, 0.05f }, hd, { 120, 124, 128, 0 } ); } );
            }
            else if ( style == "tires" )
            {
                int k = 0;
                along( 0.78f, [&]( Vector2 at, Vector2, float hd ) {
                    int  stack = 2 + ( k % 3 == 0 ? 1 : 0 );
                    bool paint = ( k / 3 ) % 4 == 0;
                    static const Line one = parseLine( "tyre r=0.375 w=0.255 tread=0 under=0 seg=12" );
                    for ( int h = 0; h < stack; ++h )
                    {
                        // Each a hand's breadth off the one below, none exactly level.
                        Xf xf;
                        xf.m_at = { at.x + rng.range( -0.03f, 0.03f ), 0.13f + h * 0.255f, at.y + rng.range( -0.03f, 0.03f ) };
                        xf.m_yaw = rng.range( 0, 360 );
                        xf.m_pitch = rng.range( -1.6f, 1.6f );
                        buildShape( mb, one, xf, paint && h == stack - 1 ? Color{ 200, 40, 30, 0 } : scaleColor( { 34, 34, 36, 0 }, rng.range( 0.8f, 1.25f ) ), 1.0f, false );
                    }
                    ++k;
                    (void)hd;
                } );
            }
            else if ( style == "sandbags" )
            {
                int k = 0;
                along( 0.62f, [&]( Vector2 at, Vector2 out, float hd ) {
                    for ( int h = 0; h < 3; ++h )
                    {
                        Vector2 q = add( at, mul( out, h * 0.04f ) );
                        float   shift = ( h % 2 ) * 0.3f;
                        Vector2 dir = headingDir( hd );
                        q = add( q, mul( dir, shift ) );
                        static const Line one = parseLine( "bag w=0.66 h=0.29 d=0.62 full=0.55 seg=10 creases=0.12" );
                        Xf                xf;
                        xf.m_at = { q.x, 0.145f + h * 0.27f, q.y };
                        xf.m_yaw = hd / Deg + 90.0f + rng.range( -5, 5 );
                        buildShape( mb, one, xf, scaleColor( { 150, 132, 96, 0 }, rng.range( 0.85f, 1.1f ) ), 1.0f, false );
                    }
                    ++k;
                } );
            }
            else if ( style == "containers" )
            {
                static const Color cols[] = { { 150, 50, 36, 0 }, { 40, 80, 130, 0 }, { 50, 110, 70, 0 }, { 190, 120, 40, 0 }, { 110, 110, 116, 0 } };
                along( 6.2f, [&]( Vector2 at, Vector2 out, float hd ) {
                    Vector2 q = add( at, mul( out, 1.25f ) );
                    Color   c = cols[rng.below( 5 )];
                    float   hgt = rng.chance( 0.25f ) ? 5.2f : 2.6f;
                    mb.box( { q.x, hgt * 0.5f, q.y }, { 1.2f, hgt * 0.5f, 3.0f }, hd, c );
                    for ( int r = -2; r <= 2; ++r )
                    {
                        Vector2 rr = add( q, mul( headingDir( hd ), r * 1.1f ) );
                        Vector2 face = sub( rr, mul( out, 1.22f ) );
                        mb.box( { face.x, hgt * 0.5f, face.y }, { 0.05f, hgt * 0.47f, 0.08f }, hd, scaleColor( c, 0.8f ) );
                    }
                } );
            }
            else if ( style == "pipes" )
            {
                for ( float y : { 0.5f, 1.25f } )
                {
                    std::vector<Vector2> prof;
                    for ( int k = 0; k <= 8; ++k )
                    {
                        float a = k * Pi * 2 / 8;
                        prof.push_back( { 0.35f + std::cos( a ) * 0.3f, y + std::sin( a ) * 0.3f } );
                    }
                    extrude( prof, { 130, 92, 60, 0 }, 0.12f );
                }
                along( 4.0f, [&]( Vector2 at, Vector2 out, float hd ) {
                    Vector2 q = add( at, mul( out, 0.35f ) );
                    mb.box( { q.x, 0.8f, q.y }, { 0.5f, 0.8f, 0.12f }, hd, { 60, 60, 64, 0 } );
                } );
            }
            else   // scrap: flattened cars stacked two to four high, as in every junkyard
            {
                static const Color cols[] = { { 132, 46, 38, 0 },  { 46, 76, 120, 0 }, { 176, 170, 156, 0 }, { 60, 92, 62, 0 },
                                              { 150, 120, 60, 0 }, { 40, 40, 44, 0 }, { 120, 70, 40, 0 },  { 96, 96, 104, 0 } };
                // A car under the press: its lower body, the roof pushed down onto it, what is left of the windows.
                static const Line low = parseLine( "loft pts=-0.80,-2.0;-0.45,-2.12;0.45,-2.12;0.80,-2.0;0.88,-1.2;0.90,0.2;0.87,1.4;0.78,1.98;0.4,2.06;-0.4,2.06;-0.78,1.98;-0.87,1.4;-0.90,0.2;-0.88,-1.2 prof=-0.10,0.02;-0.02,0.07;0,0.16;-0.02,0.24;-0.07,0.29" ),
                                  roof = parseLine( "loft pts=-0.62,-0.85;0,-0.95;0.62,-0.85;0.70,0.2;0.62,1.15;0,1.22;-0.62,1.15;-0.70,0.2 prof=0.10,0.27;0.02,0.37;-0.06,0.43;-0.26,0.45" ),
                                  gaps = parseLine( "loft pts=-0.66,-0.98;0,-1.12;0.66,-0.98;0.75,0.2;0.66,1.28;0,1.38;-0.66,1.28;-0.75,0.2 prof=0.06,0.27;0,0.36" ),
                                  bump = parseLine( "loft pts=-0.86,-1.98;-0.5,-2.17;0.5,-2.17;0.86,-1.98;0.86,2.0;0.5,2.12;-0.5,2.12;-0.86,2.0 prof=0,0.05;0.02,0.09;0,0.13" ), tyre = parseLine( "tyre r=0.34 w=0.2 tread=0 under=0 seg=12 roll=78" );
                along( 4.3f, [&]( Vector2 at, Vector2 out, float hd ) {
                    int pile = 2 + rng.below( 3 );
                    for ( int h = 0; h < pile; ++h )
                    {
                        Vector2 q = add( at, mul( out, 1.0f + rng.range( -0.15f, 0.25f ) ) );
                        Xf      xf;
                        xf.m_at = { q.x, 0.02f + h * 0.46f, q.y };
                        xf.m_yaw = ( hd + rng.range( -0.12f, 0.12f ) ) / Deg + ( rng.chance( 0.5f ) ? 180.0f : 0.0f );
                        xf.m_pitch = rng.range( -1.6f, 1.6f );
                        xf.m_roll = rng.range( -2.5f, 2.5f );
                        Color c = scaleColor( cols[rng.below( 8 )], rng.range( 0.85f, 1.1f ) );
                        Color rust = { 104, 62, 38, 0 };
                        size_t from = mb.m_pos.size();
                        buildShape( mb, low, xf, c, 1.0f, false );
                        buildShape( mb, gaps, xf, { 20, 23, 28, 0 }, 1.0f, false );
                        buildShape( mb, roof, xf, rng.chance( 0.4f ) ? rust : scaleColor( c, 0.92f ), 1.0f, false );
                        buildShape( mb, bump, xf, rng.chance( 0.5f ) ? Color{ 150, 150, 150, 0 } : Color{ 40, 40, 42, 0 }, 1.0f, false );
                        // Lamps at both ends, then the whole of it crumpled and rusted by one noise that runs through all its parts.
                        for ( int e = 0; e < 4; ++e )
                        {
                            bool    rear = e > 1;
                            Vector3 l = xf( { ( e % 2 ) ? 0.62f : -0.62f, 0.17f, rear ? 2.04f : -2.06f } );
                            mb.box( l, { 0.13f, 0.05f, 0.05f }, xf.m_yaw * Deg, rear ? Color{ 150, 24, 20, 0 } : Color{ 168, 170, 166, 0 } );
                        }
                        float    shift = rng.range( 0.0f, 90.0f );
                        uint32_t seed = 40 + rng.below( 900 );
                        for ( size_t i = from; i + 2 < mb.m_pos.size(); i += 3 )
                        {
                            Vector3 p = { mb.m_pos[i] + shift, mb.m_pos[i + 1], mb.m_pos[i + 2] };
                            for ( int k = 0; k < 3; ++k ) mb.m_pos[i + k] += ( smoothNoise( Vector3Scale( p, 1.5f ), seed + k ) - 0.5f ) * ( k == 1 ? 0.20f : 0.26f );
                            float r = clampf( ( smoothNoise( Vector3Scale( p, 1.9f ), seed + 7 ) - 0.52f ) * 6.0f, 0, 1 ) * 0.85f;
                            unsigned char *rgb = &mb.m_col[i / 3 * 4];
                            rgb[0] = (unsigned char)( rgb[0] + ( 96 - rgb[0] ) * r ), rgb[1] = (unsigned char)( rgb[1] + ( 54 - rgb[1] ) * r ), rgb[2] = (unsigned char)( rgb[2] + ( 32 - rgb[2] ) * r );
                        }
                    }
                    // Now and then a tyre leaning against the stack.
                    if ( rng.chance( 0.35f ) )
                    {
                        Vector2 q = add( add( at, mul( out, -0.02f ) ), mul( perp( out ), rng.range( -1.2f, 1.2f ) ) );
                        Xf      xf;
                        xf.m_at = { q.x, 0.33f, q.y };
                        xf.m_yaw = hd / Deg;
                        buildShape( mb, tyre, xf, { 26, 26, 28, 0 }, 1.0f, false );
                    }
                } );
            }
            run.clear();
        };
        for ( int k = 0; k <= n; ++k )
        {
            int  i = ( start + k ) % n;
            bool on = side == 0 ? t.m_s[i].m_wallL : t.m_s[i].m_wallR;
            auto styleOf = [&]( int j ) { return side == 0 ? t.m_s[j].m_wall : t.m_s[j].m_wall2; };
            if ( k < n && on && ( run.empty() || styleOf( i ) == styleOf( run.back() ) ) )
            {
                run.push_back( i );
                continue;
            }
            if ( k < n && on )
            {
                run.push_back( i );   // the joint belongs to both styles
                flush();
                run.push_back( i );
                continue;
            }
            if ( k == n && on && !run.empty() ) run.push_back( ( start + n ) % n );
            flush();
            if ( on && k < n ) run.push_back( i );
        }
    }
    buildWays( mb );
    // In pieces like the props: only those near the view, or near a lamp, are drawn.
    for ( auto &[key, mesh] : mb.pieces( ChunkCell ) ) addChunk( mesh, false );
}

void Renderer::addChunk( const Mesh &m, bool anim )
{
    Chunk c;
    c.m_mesh = m;
    c.m_anim = anim;
    c.m_lo = c.m_hi = { m.vertices[0], m.vertices[1], m.vertices[2] };
    for ( int i = 1; i < m.vertexCount; ++i )
    {
        Vector3 p = { m.vertices[i * 3], m.vertices[i * 3 + 1], m.vertices[i * 3 + 2] };
        c.m_lo = Vector3Min( c.m_lo, p ), c.m_hi = Vector3Max( c.m_hi, p );
    }
    // The wind bends trees and flags out of it.
    float far = anim ? 1.5f : 0.05f;
    c.m_lo = Vector3Subtract( c.m_lo, { far, far, far } ), c.m_hi = Vector3Add( c.m_hi, { far, far, far } );
    gatherGlow( m );
    m_chunks.push_back( c );
}

void Renderer::buildWays( MeshBuilder &mb )
{
    // A side way's sides: a low fence of rough planks on posts, where it runs outside the road's own walls.
    const Track &t = *m_track;
    Rng          rng;
    rng.seed( 99 );
    Color wood = { 118, 84, 54, 0 }, post = { 74, 54, 38, 0 };
    for ( const Shortcut &c : t.m_cuts )
        for ( int side = -1; side <= 1; side += 2 )
            for ( size_t i = 1; i + 2 < c.m_p.size(); ++i )
            {
                Vector2 d = sub( c.m_p[i + 1], c.m_p[i] );
                float   l = len( d );
                if ( l < 0.2f ) continue;
                Vector2 f = mul( d, 1.0f / l ), r = perp( f );
                Vector2 m = add( mul( add( c.m_p[i], c.m_p[i + 1] ), 0.5f ), mul( r, side * ( c.m_half + 0.55f ) ) );
                // Only where neither the road nor its shoulder is.
                TrackPos           tp = t.locate( m, t.indexAt( c.m_s0 + ( c.m_s1 - c.m_s0 ) * c.m_u[i] / c.m_len ) );
                const TrackSample &ts = t.m_s[(size_t)tp.m_i];
                if ( tp.m_cut < 0 && std::fabs( tp.m_lat ) < ts.m_half + ts.m_shoulder + 0.9f ) continue;
                float h = headingOf( f );
                mb.box( { m.x, 0.34f, m.y }, { 0.05f, 0.11f, l * 0.55f }, h, scaleColor( wood, rng.range( 0.75f, 1.15f ) ) );
                mb.box( { m.x, 0.66f, m.y }, { 0.05f, 0.11f, l * 0.55f }, h + rng.range( -0.03f, 0.03f ), scaleColor( wood, rng.range( 0.75f, 1.15f ) ) );
                if ( i % 2 == 0 ) mb.box( { m.x, 0.45f, m.y }, { 0.09f, 0.45f, 0.09f }, h, post );
            }
    // The ramps: a wedge of planks on beams, yellow arrows up it, its edge striped.
    for ( const RampSpot &rp : t.m_ramps )
    {
        float   yaw = headingOf( rp.m_dir );
        auto    P = [&]( float v, float y, float u ) {
            Vector2 q = add( rp.m_pos, add( mul( rp.m_right, v ), mul( rp.m_dir, u ) ) );
            return Vector3{ q.x, y, q.y };
        };
        float    w = rp.m_w * 0.5f, k = rp.m_h / rp.m_len;
        Vector3  in = P( 0, 0.1f, rp.m_len * 0.6f );
        int      planks = (int)( rp.m_len / 0.5f );
        for ( int i = 0; i < planks; ++i )
        {
            float u0 = rp.m_len * i / planks, u1 = rp.m_len * ( i + 1 ) / planks - 0.03f;
            Color col = scaleColor( { 134, 96, 60, 0 }, rng.range( 0.8f, 1.15f ) );
            if ( i == planks - 1 ) col = { 226, 180, 40, 0 };
            mb.quad( P( -w, u0 * k + 0.05f, u0 ), P( w, u0 * k + 0.05f, u0 ), P( w, u1 * k + 0.05f, u1 ), P( -w, u1 * k + 0.05f, u1 ), col, in );
            // The arrows: two chevrons painted across the planks.
            float mid = std::fmod( ( u0 + u1 ) * 0.5f, 3.0f );
            if ( i < planks - 1 && mid < 1.5f )
                for ( int s = -1; s <= 1; s += 2 )
                {
                    float a = w * 0.72f * ( 1.0f - mid / 1.5f ), b = std::max( 0.0f, a - 0.55f );
                    float y0 = u0 * k + 0.065f, y1 = u1 * k + 0.065f;
                    mb.quad( P( s * b, y0, u0 ), P( s * a, y0, u0 ), P( s * a, y1, u1 ), P( s * b, y1, u1 ), { 232, 190, 48, 0 }, in );
                }
        }
        // Its sides and the open back with two beams, black and yellow.
        for ( int s = -1; s <= 1; s += 2 )
            for ( int i = 0; i < 7; ++i )
            {
                float u0 = rp.m_len * i / 7.0f, u1 = rp.m_len * ( i + 1 ) / 7.0f;
                mb.quad( P( s * w, 0, u0 ), P( s * w, 0, u1 ), P( s * w, u1 * k + 0.05f, u1 ), P( s * w, u0 * k + 0.05f, u0 ),
                         i % 2 ? Color{ 226, 180, 40, 0 } : Color{ 26, 24, 24, 0 }, in );
            }
        mb.quad( P( -w, 0, rp.m_len ), P( w, 0, rp.m_len ), P( w, rp.m_h, rp.m_len ), P( -w, rp.m_h, rp.m_len ), { 40, 30, 24, 0 }, in );
        for ( int s = -1; s <= 1; s += 2 )
        {
            Vector3 b = P( s * w * 0.6f, rp.m_h * 0.5f, rp.m_len + 0.06f );
            mb.box( b, { 0.12f, rp.m_h * 0.5f, 0.06f }, yaw, { 90, 66, 44, 0 } );
        }
        // A flag at its high end on either side, so it is seen from afar.
        for ( int s = -1; s <= 1; s += 2 )
        {
            Vector3 b = P( s * ( w + 0.25f ), 1.3f, rp.m_len - 0.3f );
            mb.box( b, { 0.05f, 1.3f, 0.05f }, yaw, { 60, 56, 54, 0 } );
            mb.box( { b.x, 2.4f, b.z }, { 0.05f, 0.22f, 0.45f }, yaw, s < 0 ? Color{ 200, 40, 34, 0 } : Color{ 236, 232, 224, 0 } );
        }
    }
}

void Renderer::setSticker( const std::string &text, Color back, Color ink, int car )
{
    m_stickerCar = text.empty() ? -1 : car;
    if ( text == m_sticker && back.r == m_stickerBack.r && ink.r == m_stickerInk.r && m_stickerTex.id ) return;
    m_sticker = text;
    m_stickerBack = back;
    m_stickerInk = ink;
    m_stickerDirty = !text.empty();
    m_bannerDirty = true;   // the stands advertise the same sponsor
}

void Renderer::buildSticker()
{
    m_stickerDirty = false;
    if ( m_stickerTex.id ) UnloadRenderTexture( m_stickerTex );
    m_stickerTex = LoadRenderTexture( 512, 128 );
    BeginTextureMode( m_stickerTex );
    ClearBackground( m_stickerBack );
    DrawRectangleLinesEx( { 6, 6, 500, 116 }, 7, m_stickerInk );
    const Font &f = ui::font();
    float       size = 72;
    Vector2     m = MeasureTextEx( f, m_sticker.c_str(), size, 0 );
    while ( m.x > 468 && size > 18 )
    {
        size -= 3;
        m = MeasureTextEx( f, m_sticker.c_str(), size, 0 );
    }
    DrawTextEx( f, m_sticker.c_str(), { 256 - m.x * 0.5f, 64 - m.y * 0.5f }, size, 0, m_stickerInk );
    EndTextureMode();
    SetTextureFilter( m_stickerTex.texture, TEXTURE_FILTER_BILINEAR );
}

void Renderer::dropCoffin( const World &w, int car )
{
    if ( car < 0 || car >= (int)w.m_cars.size() ) return;
    const Car &c = w.m_cars[car];
    Debris     d;
    d.m_model = "_coffin";
    d.m_pos = { c.m_pos.x, 1.6f, c.m_pos.y };
    Vector2 r = c.right();
    float   side = m_rng.chance( 0.5f ) ? 1.0f : -1.0f;
    d.m_vel = { c.m_vel.x * 0.4f + r.x * side * 3.0f, 3.5f, c.m_vel.y * 0.4f + r.y * side * 3.0f };
    d.m_rot = c.m_head;
    d.m_spin = m_rng.range( -4.0f, 4.0f );
    d.m_paint = { 182, 182, 182, 255 };
    m_debris.push_back( d );
    m_roofCoffin = -1;
}

// ---------------------------------------------------------------------------------------------------- the stands

void Renderer::setSlogan( const std::string &text )
{
    if ( text == m_slogan ) return;
    m_slogan = text;
    m_bannerDirty = true;
}

void Renderer::setAnimUniforms()
{
    // The venue's wind, stronger when rain came during the race; it blows the way the rain falls.
    float   strength = clampf( m_windBase + m_rainRace * 0.35f, 0.0f, 1.0f );
    Vector4 wind = { 0.447f, 0.894f, strength, 0.0f };
    float   off = 0.0f;
    for ( int k = 0; k < 2; ++k )
    {
        Shader         s = k == 0 ? g.m_lit : g.m_depth;
        const AnimLoc &l = g.m_anim[k];
        SetShaderValue( s, l.m_on, &off, SHADER_UNIFORM_FLOAT );
        SetShaderValue( s, l.m_time, &m_time, SHADER_UNIFORM_FLOAT );
        SetShaderValue( s, l.m_wind, &wind, SHADER_UNIFORM_VEC4 );
        setFloat( k == 0 ? g.m_crowd : g.m_crowdDepth, "crowdWind", strength );
    }
}

void Renderer::drawCrowd( bool shadow, Vector2 focus, float reach )
{
    crowd().use( this );
    crowd().draw( shadow ? g.m_crowdDepth : g.m_crowd, shadow, m_cam.position, m_hdr.texture.height / ( 2.0f * std::tan( m_cam.fovy * 0.5f * Deg ) ), focus, reach );
}

void Renderer::setAnimOn( bool shadow, bool on )
{
    float v = on ? 1.0f : 0.0f;
    SetShaderValue( shadow ? g.m_depth : g.m_lit, g.m_anim[shadow ? 1 : 0].m_on, &v, SHADER_UNIFORM_FLOAT );
}

void Renderer::crowdLife( const World &w, float dt )
{
    m_joy = std::max( 0.0f, m_joy - dt / 8.0f );
    crowd().use( this );
    crowd().update( &w, std::min( 1.0f, m_joy * 1.5f ), dt, m_view.m_focus, m_view.m_height * 1.4f + 30.0f );
    ageShells( dt );
    if ( !m_dark ) return;
    // At night the fans take pictures: now and then anywhere, a storm of flashes where a fast car comes by. A few
    // sprites a second per stand, never per fan.
    Vector2 f = m_view.m_focus;
    float   reach = m_view.m_height * 1.2f + 20.0f;
    for ( const Stand &st : m_stands )
    {
        if ( st.m_heads.empty() || dist2( st.m_at, f ) > ( reach + st.m_r ) * ( reach + st.m_r ) ) continue;
        float near = m_joy * 0.6f;
        for ( const Car &c : w.m_cars )
            if ( !c.m_wrecked )
                near = std::max( near, clampf( 1.0f - ( len( sub( c.m_pos, st.m_at ) ) - st.m_r ) / 30.0f, 0.0f, 1.0f ) *
                                           clampf( len( c.m_vel ) / 20.0f, 0.0f, 1.0f ) );
        for ( float left = ( 0.6f + near * 16.0f ) * dt; left > 0; left -= 1.0f )
        {
            if ( !m_rng.chance( std::min( 1.0f, left ) ) ) break;
            const Vector3 &h = st.m_heads[(size_t)m_rng.below( (int)st.m_heads.size() )];
            Particle p;
            p.m_pos = { h.x, h.y + 0.35f, h.z };
            p.m_size0 = 1.1f;
            p.m_size1 = 0.3f;
            p.m_c0 = { 235, 242, 255, 255 };
            p.m_c1 = { 200, 220, 255, 0 };
            p.m_life = 0.08f;
            p.m_tex = T_FLARE;
            p.m_boost = 5.0f;
            spawn( p );
        }
    }
}

void Renderer::celebrate()
{
    if ( !m_track ) return;
    m_joy = 1.0f;
    // Confetti cannons on both sides of the line, fireworks from behind them.
    const TrackSample &ts = m_track->sampleAt( 0.0f );
    static const Color confetti[] = { { 230, 190, 60, 255 }, { 240, 236, 226, 255 }, { 200, 40, 40, 255 }, { 60, 120, 220, 255 },
                                      { 80, 190, 90, 255 },  { 230, 120, 200, 255 } };
    int n = m_quality == 0 ? 90 : 160;
    for ( int k = 0; k < n; ++k )
    {
        float   sd = k % 2 ? 1.0f : -1.0f;
        Vector2 at = m_track->pointAt( m_rng.range( -3.0f, 3.0f ), sd * ( ts.m_half + 0.5f ) );
        Vector2 in = mul( ts.m_right, -sd * m_rng.range( 2.0f, 6.0f ) );
        Particle p;
        p.m_pos = { at.x, 1.2f, at.y };
        p.m_vel = { in.x + m_rng.range( -2.0f, 2.0f ), m_rng.range( 9.0f, 15.0f ), in.y + m_rng.range( -2.0f, 2.0f ) };
        p.m_size0 = p.m_size1 = m_rng.range( 0.1f, 0.15f );
        p.m_c0 = confetti[m_rng.below( 6 )];
        p.m_c1 = { p.m_c0.r, p.m_c0.g, p.m_c0.b, 0 };
        p.m_life = m_rng.range( 7.0f, 10.0f );
        p.m_tex = T_CHIP;
        p.m_add = false;
        p.m_drag = 2.4f;
        p.m_rise = -2.0f;   // with the drag: falls at 0.8 m/s, fluttering
        p.m_rot = m_rng.range( 0.0f, 6.28f );
        p.m_spin = m_rng.range( -9.0f, 9.0f );
        spawn( p );
    }
    static const Color colours[] = { { 255, 200, 90, 255 }, { 255, 90, 70, 255 }, { 120, 200, 255, 255 }, { 200, 255, 140, 255 },
                                     { 255, 140, 230, 255 } };
    for ( int k = 0; k < 8; ++k )
    {
        float   sd = k % 2 ? 1.0f : -1.0f;
        Vector2 at = m_track->pointAt( m_rng.range( -8.0f, 8.0f ), sd * ( ts.m_half + ts.m_shoulder + 6.0f ) );
        Shell   s;
        s.m_pos = { at.x, 0.5f, at.y };
        s.m_vel = { m_rng.range( -2.0f, 2.0f ), m_rng.range( 20.0f, 25.0f ), m_rng.range( -2.0f, 2.0f ) };
        s.m_wait = k * 0.45f + m_rng.range( 0.0f, 0.3f );
        s.m_fuse = m_rng.range( 1.0f, 1.3f );
        s.m_color = colours[m_rng.below( 5 )];
        m_shells.push_back( s );
    }
}

void Renderer::ageShells( float dt )
{
    for ( Shell &s : m_shells )
    {
        if ( s.m_wait > 0 )
        {
            s.m_wait -= dt;
            continue;
        }
        s.m_fuse -= dt;
        s.m_vel.y -= 9.0f * dt;
        s.m_pos = Vector3Add( s.m_pos, Vector3Scale( s.m_vel, dt ) );
        Particle t;   // the trail
        t.m_pos = s.m_pos;
        t.m_size0 = 0.35f;
        t.m_size1 = 0.05f;
        t.m_c0 = { 255, 220, 160, 255 };
        t.m_c1 = { 255, 120, 40, 0 };
        t.m_life = 0.35f;
        t.m_tex = T_SPARK;
        t.m_boost = 2.0f;
        spawn( t );
        if ( s.m_fuse > 0 ) continue;
        // The burst: a ball of sparks falling slowly, a flash of light.
        Color c = s.m_color;
        int   n = m_quality == 0 ? 36 : 64;
        for ( int k = 0; k < n; ++k )
        {
            Vector3 d = Vector3Normalize( { m_rng.range( -1.0f, 1.0f ), m_rng.range( -1.0f, 1.0f ), m_rng.range( -1.0f, 1.0f ) } );
            Particle p;
            p.m_pos = s.m_pos;
            p.m_vel = Vector3Scale( d, m_rng.range( 8.0f, 12.0f ) );
            p.m_drag = 1.3f;
            p.m_rise = -3.0f;
            p.m_size0 = 0.5f;
            p.m_size1 = 0.1f;
            p.m_c0 = c;
            p.m_c1 = { c.r, c.g, (unsigned char)( c.b / 2 ), 0 };
            p.m_life = m_rng.range( 1.0f, 1.6f );
            p.m_tex = T_SPARK;
            p.m_boost = 3.0f;
            spawn( p );
        }
        Particle glow;
        glow.m_pos = s.m_pos;
        glow.m_size0 = 6.0f;
        glow.m_size1 = 2.0f;
        glow.m_c0 = c;
        glow.m_c1 = { c.r, c.g, c.b, 0 };
        glow.m_life = 0.3f;
        glow.m_tex = T_SOFT;
        glow.m_boost = 2.5f;
        spawn( glow );
        m_glows.push_back( { s.m_pos, c, 40.0f, 3.5f, 0, 0.5f } );
    }
    m_shells.erase( std::remove_if( m_shells.begin(), m_shells.end(), []( const Shell &s ) { return s.m_wait <= 0 && s.m_fuse <= 0; } ),
                    m_shells.end() );
}

/** @return a track's name in capitals in the chosen language, GRAVE PRIX without one @param[in] t the track */
static std::string titleOf( const Track *t )
{
    if ( !t || !t->m_def || t->m_def->m_title.empty() ) return "GRAVE PRIX";
    // In capitals, the umlauts too (UTF-8: C3 A0..BE, a sharp s as SS).
    std::string out;
    for ( const std::string &s = t->m_def->m_title.get(); unsigned char c : s )
    {
        const bool after = !out.empty() && (unsigned char)out.back() == 0xC3;
        if ( after && c == 0x9F ) out.replace( out.size() - 1, 1, "SS" );
        else out += (char)( after && c >= 0xA0 && c != 0xB7 ? c - 0x20 : c < 0x80 ? std::toupper( c ) : c );
    }
    return out;
}

/** @return what the place has to say, painted on the road: the track's own words, else its venue's @param[in] t the track @param[in] v its venue */
static std::string sayOf( const Track *t, const VenueDef *v )
{
    static const std::map<std::string, const char *> local = {
        { "junkyard", "SCRAP HAPPENS" }, { "cemetery", "ONE WAY" },      { "docks", "LOADING ZONE" },     { "desert", "LAST GAS" },
        { "refinery", "NO SMOKING" },    { "swamp", "SINKING FAST" },    { "downtown", "NO MERCY" },      { "pass", "NO BRAKES" },
        { "fairground", "LAST RIDE" },   { "proving", "IMPACT ZONE" },   { "estate", "NOT AT HOME" },     { "metro", "MIND THE GAP" },
        { "lake", "THIN ICE" },          { "airport", "DEPARTURES" } };
    if ( t && t->m_def && !t->m_def->m_say.empty() ) return t->m_def->m_say;
    auto at = v ? local.find( v->m_name ) : local.end();
    return at != local.end() ? at->second : "R.I.P.";
}

void Renderer::buildBanners()
{
    // Rows of 1024 x 128: the player's sponsor (or Graves & Sons when there is none), Graves & Sons' slogan, the track's
    // name for the arch over the line, what the place says.
    m_bannerDirty = false;
    if ( m_bannerTex.id ) UnloadRenderTexture( m_bannerTex );
    m_bannerTex = LoadRenderTexture( 1024, 512 );
    bool        sponsor = !m_sticker.empty();
    const Color plain = { 230, 222, 200, 255 }, black = { 24, 20, 22, 255 };
    std::string texts[4] = { sponsor ? m_sticker : "GRAVES & SONS", m_slogan.empty() ? "GRAVES & SONS" : m_slogan, titleOf( m_track ), sayOf( m_track, m_venue ) };
    Color       backs[4] = { sponsor ? m_stickerBack : Color{ 18, 18, 20, 255 }, plain, m_venue ? m_venue->m_gantryBack : plain, plain };
    Color       inks[4] = { sponsor ? m_stickerInk : Color{ 216, 176, 64, 255 }, black, m_venue ? m_venue->m_gantryInk : black, black };
    BeginTextureMode( m_bannerTex );
    ClearBackground( BLACK );
    Font f = ui::font();
    if ( !f.texture.id ) f = GetFontDefault();   // the tools (--shot, --deckcheck) load no interface font
    for ( int k = 0; k < 4; ++k )
    {
        float y0 = k * 128.0f;
        DrawRectangle( 0, (int)y0, 1024, 128, backs[k] );
        DrawRectangleLinesEx( { 10, y0 + 10, 1004, 108 }, 6, inks[k] );
        float   size = k == 2 ? 108.0f : 84.0f;   // the name on the arch as large as it goes
        Vector2 m = MeasureTextEx( f, texts[k].c_str(), size, 0 );
        while ( m.x > 950 && size > 20 )
        {
            size -= 3;
            m = MeasureTextEx( f, texts[k].c_str(), size, 0 );
        }
        DrawTextEx( f, texts[k].c_str(), { 512 - m.x * 0.5f, y0 + 64 - m.y * 0.5f }, size, 0, inks[k] );
    }
    EndTextureMode();
    GenTextureMipmaps( &m_bannerTex.texture );
    SetTextureFilter( m_bannerTex.texture, TEXTURE_FILTER_TRILINEAR );
}

void Renderer::drawBanners()
{
    if ( m_banners.empty() || !m_bannerTex.id ) return;
    // Printed boards: unlit (the stands' floodlights), the text turned to read from the camera's side (north is up);
    // then the fog laid over them as over the rest (the lit shader's fogged()).
    Vector2 f = m_view.m_focus;
    float   reach = m_view.m_height * 1.3f + 40.0f;
    float   density = ( m_venue ? m_venue->m_fogDensity : 0.004f ) + m_fogRace;
    float   lum = lerpf( 0.95f, 0.62f, m_night ) + m_flash * 0.5f;
    Color   fogColor = m_venue ? m_venue->m_fog : Color{ 120, 130, 140, 255 };
    std::vector<std::pair<const BannerSpot *, float>> near;
    for ( const BannerSpot &b : m_banners )
    {
        Vector2 mid = { ( b.m_c[0].x + b.m_c[2].x ) * 0.5f, ( b.m_c[0].z + b.m_c[2].z ) * 0.5f };
        if ( dist2( mid, f ) <= reach * reach )
            near.push_back( { &b, clampf( 1.0f - std::exp( -len( sub( mid, f ) ) * density ), 0.0f, 0.97f ) } );
    }
    if ( near.empty() ) return;
    rlDrawRenderBatchActive();
    BeginBlendMode( BLEND_ALPHA );
    for ( int pass = 0; pass < 2; ++pass )
    {
        if ( pass == 0 ) rlDisableColorBlend();   // the print is opaque (its glyphs' edges carry alpha)
        else rlEnableColorBlend();
        rlSetTexture( pass == 0 ? m_bannerTex.texture.id : g.m_tex[T_SOFT].id );
        rlBegin( RL_QUADS );
        for ( const auto &[b, fog] : near )
        {
            // A render texture stands on its head: the drawn row's top is the larger v.
            float   top = 0.9975f - 0.25f * b->m_ad, bottom = top - 0.245f;
            bool    turn = b->m_c[3].z - b->m_c[0].z > 0.0f;   // the text's top points down the screen
            Vector2 uv[4] = { { 0, bottom }, { 1, bottom }, { 1, top }, { 0, top } };
            if ( pass == 0 )
                rlColor4f( lum, lum, lum, 1.0f );
            else
                rlColor4ub( fogColor.r, fogColor.g, fogColor.b, (unsigned char)( fog * 255 ) );
            for ( int k = 0; k < 4; ++k )
            {
                Vector2 t = pass == 0 ? uv[turn ? ( k + 2 ) % 4 : k] : Vector2{ 0.5f, 0.5f };   // the soft dot's middle: plain
                rlTexCoord2f( t.x, t.y );
                rlVertex3f( b->m_c[k].x, b->m_c[k].y + pass * 0.005f, b->m_c[k].z );
            }
        }
        rlEnd();
        rlDrawRenderBatchActive();
    }
    rlSetTexture( 0 );
    EndBlendMode();
}

void Renderer::podium( const std::vector<PodiumCar> &cars, float dt )
{
    dt = clampf( dt, 0.0f, 0.05f );
    m_time += dt;
    m_podiumTime += dt;
    m_view.m_focus = { 0, 0 };
    m_view.m_height = 30.0f;
    // Confetti from above all the time, a firework from behind the crowd now and then.
    static const Color confetti[] = { { 230, 190, 60, 255 }, { 240, 236, 226, 255 }, { 200, 40, 40, 255 }, { 60, 120, 220, 255 },
                                      { 80, 190, 90, 255 },  { 230, 120, 200, 255 } };
    // (The first picture starts with it already in the air.)
    for ( float left = m_parts.empty() ? 220.0f : dt * 45.0f; left > 0; left -= 1.0f )
    {
        if ( !m_rng.chance( std::min( 1.0f, left ) ) ) break;
        Particle p;
        p.m_pos = { m_rng.range( -11.0f, 11.0f ), m_rng.range( left > 100.0f ? 0.2f : 4.5f, 6.0f ), m_rng.range( -7.0f, 5.0f ) };
        p.m_vel = { m_rng.range( -0.5f, 0.5f ), -0.5f, m_rng.range( -0.5f, 0.5f ) };
        p.m_size0 = p.m_size1 = m_rng.range( 0.06f, 0.09f );
        p.m_c0 = confetti[m_rng.below( 6 )];
        p.m_c1 = { p.m_c0.r, p.m_c0.g, p.m_c0.b, 0 };
        p.m_life = m_rng.range( 8.0f, 11.0f );
        p.m_tex = T_CHIP;
        p.m_add = false;
        p.m_drag = 2.4f;
        p.m_rise = -2.0f;
        p.m_rot = m_rng.range( 0.0f, 6.28f );
        p.m_spin = m_rng.range( -9.0f, 9.0f );
        spawn( p );
    }
    if ( m_shells.size() < 3 && m_rng.chance( dt * 1.2f ) )
    {
        static const Color colours[] = { { 255, 200, 90, 255 }, { 255, 90, 70, 255 }, { 120, 200, 255, 255 }, { 200, 255, 140, 255 } };
        Shell s;
        s.m_pos = { m_rng.range( -11.0f, 11.0f ), 0.0f, m_rng.range( -18.0f, -14.0f ) };
        s.m_vel = { m_rng.range( -1.5f, 1.5f ), m_rng.range( 11.0f, 13.0f ), 0.0f };
        s.m_fuse = m_rng.range( 0.75f, 0.9f );
        s.m_color = colours[m_rng.below( 4 )];
        m_shells.push_back( s );
    }
    for ( GlowLight &l : m_glows ) l.m_age += dt;
    m_glows.erase( std::remove_if( m_glows.begin(), m_glows.end(), []( const GlowLight &l ) { return l.m_age >= l.m_life; } ),
                   m_glows.end() );
    ageShells( dt );
    for ( Particle &p : m_parts )
    {
        p.m_age += dt;
        p.m_vel = Vector3Scale( p.m_vel, std::max( 0.0f, 1.0f - p.m_drag * dt ) );
        p.m_vel.y += p.m_rise * dt;
        p.m_pos = Vector3Add( p.m_pos, Vector3Scale( p.m_vel, dt ) );
        p.m_rot += p.m_spin * dt;
        if ( p.m_tex == T_CHIP && p.m_pos.y < 0.03f )
        {
            p.m_pos.y = 0.03f;
            p.m_vel = { 0, 0, 0 };
            p.m_spin = 0;
        }
    }
    m_parts.erase( std::remove_if( m_parts.begin(), m_parts.end(), []( const Particle &p ) { return p.m_age >= p.m_life; } ), m_parts.end() );
    // The light: a spot on every step, a warm key from the front, a cold one behind, the fireworks' flashes.
    m_frameLights.clear();
    m_frameColors.clear();
    m_spotPos.clear();
    m_spotDir.clear();
    m_spotCol.clear();
    m_frameLights.push_back( { -6, 4, 8, 22 } );
    m_frameColors.push_back( { 1.0f, 0.8f, 0.6f, 1.2f } );
    m_frameLights.push_back( { 5, 6, -8, 20 } );
    m_frameColors.push_back( { 0.5f, 0.6f, 1.0f, 1.0f } );
    for ( const GlowLight &l : m_glows )
    {
        m_frameLights.push_back( { l.m_pos.x, l.m_pos.y, l.m_pos.z, l.m_radius } );
        m_frameColors.push_back( { l.m_color.r / 255.0f, l.m_color.g / 255.0f, l.m_color.b / 255.0f, l.m_power * ( 1.0f - l.m_age / l.m_life ) } );
        if ( m_frameLights.size() >= 8 ) break;
    }
    const float stepX[3] = { 0.0f, -4.4f, 4.4f };
    for ( int i = 0; i < 3; ++i )
    {
        Vector3 at = { stepX[i] * 0.6f, 11.0f, 7.0f }, to = { stepX[i], 1.5f, 0.0f };
        Vector3 d = Vector3Normalize( Vector3Subtract( to, at ) );
        m_spotPos.push_back( { at.x, at.y, at.z, 30.0f } );
        m_spotDir.push_back( { d.x, d.y, d.z, std::cos( 13.0f * Deg ) } );
        m_spotCol.push_back( { 1.0f, 0.95f, 0.85f, i == 0 ? 4.0f : 3.0f } );
    }
    const VenueDef *keep = m_venue;
    m_venue = nullptr;
    m_dark = true;
    m_night = 1.0f;
    m_sunDir = Vector3Normalize( { -0.3f, -0.8f, -0.5f } );
    m_cam.target = { 1.2f, 1.9f, 0 };
    m_cam.position = { 1.2f, 3.1f, 12.0f };
    m_cam.up = { 0, 1, 0 };
    m_cam.fovy = 19.0f;
    BeginTextureMode( m_hdr );
    smoothBegin( m_smooth );
    ClearBackground( { 10, 10, 18, 255 } );
    rlSetClipPlanes( 0.5, 300.0 );
    BeginMode3D( m_cam );
    setLookUniforms();
    for ( Shader s : { g.m_lit, g.m_surface, g.m_crowd } )
    {
        setFloat( s, "shadowOn", 0.0f );
        setFloat( s, "fogDensity", 0.012f );
        setVec3( s, "fogColor", { 0.04f, 0.04f, 0.07f } );
        setVec3( s, "ambient", { 0.22f, 0.22f, 0.3f } );
        setVec3( s, "sunColor", { 0.5f, 0.48f, 0.55f } );
    }
    setAnimUniforms();
    rlDisableBackfaceCulling();
    // The floor: a pool of light on the dark.
    rlDrawRenderBatchActive();
    BeginBlendMode( BLEND_ALPHA );
    rlSetTexture( g.m_tex[T_SOFT].id );
    rlBegin( RL_QUADS );
    rlColor4ub( 70, 62, 58, 255 );
    rlTexCoord2f( 0, 0 ); rlVertex3f( -16, 0.0f, -14 );
    rlTexCoord2f( 0, 1 ); rlVertex3f( -16, 0.0f, 10 );
    rlTexCoord2f( 1, 1 ); rlVertex3f( 16, 0.0f, 10 );
    rlTexCoord2f( 1, 0 ); rlVertex3f( 16, 0.0f, -14 );
    rlEnd();
    rlSetTexture( 0 );
    rlDrawRenderBatchActive();
    EndBlendMode();
    // The steps: Graves & Sons' coffins, three, two and one high, the top ones gilded, silvered and bronzed.
    const ModelMesh &coffin = modelOf( "_coffin" );
    const int        layers[3] = { 3, 2, 1 };
    const Vector4    lids[3] = { { 1.7f, 1.3f, 0.45f, 0.06f }, { 1.35f, 1.35f, 1.45f, 0.03f }, { 1.4f, 0.9f, 0.55f, 0.02f } };
    const float      layerH = 0.52f;
    for ( int i = 0; i < 3; ++i )
        for ( int l = 0; l < layers[i]; ++l )
        {
            setVec4( g.m_lit, "tint", l == layers[i] - 1 ? lids[i] : Vector4{ 0.8f, 0.72f, 0.66f, 0.0f } );
            for ( int a = -1; a <= 1; ++a )
                for ( int b = -1; b <= 1; b += 2 )
                    if ( coffin.m_hasBase )
                        drawMesh( coffin.m_base, g.m_litMat, MatrixTranslate( stepX[i] + a * 0.84f, l * layerH, b * 0.97f ) );
        }
    setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    // The cars on top, turned a little towards the camera; a wreck sooty and dented, smoking.
    for ( size_t i = 0; i < cars.size() && i < 3; ++i )
    {
        const PodiumCar &pc = cars[i];
        if ( pc.m_model.empty() ) continue;
        const ModelMesh &m = g.m_forge.get( g_data, pc.m_model, pc.m_paint );
        float  top = layers[i] * layerH;
        float  yaw = ( i == 1 ? 0.5f : i == 2 ? -0.5f : 0.25f ) + 0.06f * std::sin( m_podiumTime * 0.7f + i );
        Matrix xf = MatrixMultiply( MatrixRotateY( Pi + yaw ), MatrixTranslate( stepX[i], top + ( pc.m_wreck ? -0.06f : 0.0f ), 0 ) );
        float  k = pc.m_wreck ? 0.3f : 1.0f;
        setVec4( g.m_lit, "tint", { k, k * 0.92f, k * 0.86f, 0 } );
        setFloat( g.m_lit, "specular", pc.m_wreck ? 0.05f : 0.6f );
        setFloat( g.m_lit, "dent", pc.m_wreck ? 1.0f : 0.0f );
        setVec3( g.m_lit, "envTop", { 0.10f, 0.10f, 0.16f } );
        setVec3( g.m_lit, "envSide", { 0.06f, 0.05f, 0.06f } );
        setVec3( g.m_lit, "envLampA", { 1.3f, 1.1f, 0.85f } );
        setVec3( g.m_lit, "envLampB", { 0.5f, 0.6f, 1.0f } );
        setVec4( g.m_lit, "envWay", { 0.3f, 0.95f, 9.0f, 40.0f } );
        setFloat( g.m_lit, "gloss", pc.m_wreck ? 0.0f : 0.9f );
        if ( m.m_hasBase ) drawMesh( m.m_base, g.m_litMat, xf );
        if ( m.m_hasHead ) drawMesh( m.m_head, g.m_litMat, xf );
        if ( m.m_hasSpin ) drawMesh( m.m_spin, g.m_litMat, xf );
        if ( !pc.m_wreck ) drawPanes( m, xf );
        setFloat( g.m_lit, "dent", 0.0f );
        for ( const WheelSpot &ws : m.m_wheels )
        {
            setVec4( g.m_lit, "tint", { ws.m_hub.r / 255.0f * k, ws.m_hub.g / 255.0f * k, ws.m_hub.b / 255.0f * k, 0 } );
            drawWheel( ws, g.m_litMat, xf );
        }
        setFloat( g.m_lit, "gloss", PropGloss );
        if ( pc.m_wreck && m_rng.chance( dt * 6.0f ) )
            puff( { stepX[i], top + 1.2f, 0.3f }, 1, 0.6f, 0.8f, { 40, 38, 36, 200 }, { 50, 48, 46, 0 }, 2.5f, T_SMOKE, false );
    }
    setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    setFloat( g.m_lit, "specular", 0.25f );
    // The crowd behind, all cheering; Graves beside his winner, Ricky Rattle at the microphone.
    const ModelMesh &steps = modelOf( "podium_crowd" );
    if ( steps.m_hasBase ) drawMesh( steps.m_base, g.m_litMat, MatrixIdentity() );
    if ( crowd().ready() )
    {
        crowd().use( &m_podiumTime );
        if ( crowd().count() == 0 ) crowd().add( steps.m_crowd, MatrixIdentity(), false );
        crowd().update( nullptr, 1.0f, dt, { 0, 0 }, 60.0f );
        crowd().draw( g.m_crowd, false, m_cam.position, m_hdr.texture.height / ( 2.0f * std::tan( m_cam.fovy * 0.5f * Deg ) ), { 0, 0 }, 60.0f );
        rlDisableBackfaceCulling();
    }
    const ModelMesh &graves = modelOf( "fig_graves" ), &ricky = modelOf( "fig_ricky" );
    const Matrix     gx = MatrixMultiply( MatrixRotateY( Pi - 0.5f ), MatrixTranslate( -2.2f, 0, 2.2f ) );
    const Matrix     rx = MatrixMultiply( MatrixRotateY( Pi + 0.6f + 0.15f * std::sin( m_podiumTime * 1.3f ) ), MatrixTranslate( 7.3f, 0, 2.0f ) );
    if ( !drawPerson( 2000, "graves", PersonAct::CLAP, m_podiumTime, 0.1f, gx, g.m_litMat ) && graves.m_hasBase )
        drawMesh( graves.m_base, g.m_litMat, gx );
    // Ricky: a wave to the crowd with the microphone, then a few words into it, over and over.
    PersonAct rickyAct = std::fmod( m_podiumTime, 7.0f ) < 3.0f ? PersonAct::WAVE : PersonAct::TALK;
    if ( !drawPerson( 2001, "ricky", rickyAct, m_podiumTime, 0.3f, rx, g.m_litMat ) && ricky.m_hasBase ) drawMesh( ricky.m_base, g.m_litMat, rx );
    // --podium FILE --lineup: every outfit and act in a row in front (to look at them).
    if ( m_peopleLineup && people().ready() )
    {
        struct Show
        {
            const char *m_outfit;
            PersonAct   m_act;
            float       m_t;
        };
        const Show shows[] = { { "marshal", PersonAct::FLAG, m_podiumTime },    { "mechanic", PersonAct::CHEER, m_podiumTime },
                               { "worker", PersonAct::CLAP, m_podiumTime },     { "undertaker", PersonAct::IDLE, m_podiumTime },
                               { "tramp", PersonAct::WAVE, m_podiumTime },      { "widow", PersonAct::IDLE, m_podiumTime },
                               { "marshal", PersonAct::DIVE, 0.3f },            { "mechanic", PersonAct::DIVE, 1.2f },
                               { "worker", PersonAct::DIVE, 2.2f },             { "ricky", PersonAct::TALK, m_podiumTime } };
        for ( int i = 0; i < 10; ++i )
        {
            // Raised off the floor, so that the camera sees the feet and the ones lying down.
            Matrix fx = MatrixMultiply( MatrixRotateY( Pi + 0.25f ), MatrixTranslate( -4.6f + i * 1.3f, 0.9f, 3.0f ) );
            drawPerson( 2100 + i, shows[i].m_outfit, shows[i].m_act, shows[i].m_t, 0.2f, fx, g.m_litMat );
        }
    }
    drawParticles();
    rlEnableBackfaceCulling();
    EndMode3D();
    rlSetClipPlanes( RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR );
    smoothEnd( m_smooth, m_hdr.id );
    EndTextureMode();
    m_venue = keep;
    post();
}

void Renderer::buildLife()
{
    // Flocks every 120 to 220 metres beyond the shoulders, the venue's birds; a dog at every kennel and at the
    // estate's gates.
    m_flocks.clear();
    m_dogs.clear();
    m_cues.clear();
    const Track &t = *m_track;
    std::string  v = m_venue ? m_venue->m_name : "";
    m_birdTint = { 40, 38, 42, 255 };
    m_birdSize = 1.0f;
    m_birdFlap = 14.0f;
    if ( v == "docks" || v == "airport" ) m_birdTint = { 235, 235, 228, 255 };
    else if ( v == "refinery" || v == "downtown" || v == "fairground" ) m_birdTint = { 120, 124, 136, 255 };
    else if ( v == "desert" )
    {
        m_birdTint = { 74, 56, 44, 255 };
        m_birdSize = 1.8f;
        m_birdFlap = 7.0f;
    }
    else if ( v == "estate" )
    {
        m_birdTint = { 26, 22, 24, 255 };   // bats
        m_birdSize = 0.8f;
        m_birdFlap = 22.0f;
    }
    Rng rng;
    rng.seed( (uint32_t)t.m_length * 7919u + 17u );
    for ( float s = rng.range( 40.0f, 120.0f ); s < t.m_length - 20.0f && !( m_venue && m_venue->m_indoor ); s += rng.range( 120.0f, 220.0f ) )
    {
        const TrackSample &ts = t.sampleAt( s );
        float              side = rng.chance( 0.5f ) ? 1.0f : -1.0f;
        Flock              f;
        f.m_home = t.pointAt( s, side * ( ts.m_half + ts.m_shoulder + rng.range( 2.5f, 8.0f ) ) );
        Vector2 push;
        if ( t.outside( f.m_home, push ) < 1.0f ) continue;   // not on another part of the road
        int n = 4 + rng.below( 5 );
        for ( int k = 0; k < n; ++k )
        {
            Bird b;
            b.m_pos = { f.m_home.x + rng.range( -2.5f, 2.5f ), 0.0f, f.m_home.y + rng.range( -2.5f, 2.5f ) };
            b.m_head = rng.range( 0, 6.28f );
            b.m_phase = rng.range( 0, 6.28f );
            f.m_birds.push_back( b );
        }
        m_flocks.push_back( f );
    }
    for ( const PropSpot &p : t.m_props )
    {
        bool kennel = p.m_model == "dog_kennel", gate = p.m_model == "iron_gate";
        if ( ( !kennel && !gate ) || m_dogs.size() >= 4 ) continue;
        TrackPos           tp = t.locate( p.m_pos, -1 );
        const TrackSample &ts = t.m_s[tp.m_i];
        Dog                d;
        Vector2            toRoad = mul( ts.m_right, tp.m_lat >= 0 ? -1.0f : 1.0f );
        d.m_home = add( p.m_pos, mul( toRoad, 2.5f ) );
        d.m_pos = d.m_home;
        d.m_along = ts.m_dir;
        d.m_head = headingOf( toRoad );
        d.m_tint = gate ? Color{ 52, 44, 44, 255 } : Color{ 255, 255, 255, 255 };   // the estate keeps a black one
        m_dogs.push_back( d );
    }
}

void Renderer::life( const World &w, float dt )
{
    if ( !m_track || dt <= 0 ) return;
    dt = std::min( dt, 0.05f );
    auto nearest = [&]( Vector2 p, float &speed, Vector2 &from ) {
        float best = 1e9f;
        for ( const Car &c : w.m_cars )
        {
            if ( c.m_wrecked ) continue;
            float d = len( sub( c.m_pos, p ) );
            if ( d < best )
            {
                best = d;
                speed = len( c.m_vel );
                from = c.m_pos;
            }
        }
        return best;
    };
    // People: a car close and fast, and they throw themselves aside (or the crowd steps back); then up again.
    crowd().use( this );
    for ( Person &p : m_people )
    {
        p.m_cheer = std::max( 0.0f, p.m_cheer - dt );
        if ( p.m_t < 0 )
        {
            float   sp = 0;
            Vector2 from = { 0, 0 };
            if ( nearest( p.m_pos, sp, from ) < 34.0f && sp > 4.0f ) p.m_cheer = 2.5f;
        }
        if ( p.m_t >= 0 )
        {
            p.m_t += dt;
            if ( p.m_t > ( p.m_crowd ? 1.4f : 2.6f ) ) p.m_t = -1.0f;
            if ( p.m_crowd )
            {
                // A step back all together, and forward again.
                float back = p.m_t < 0 ? 0.0f : std::sin( std::min( 1.0f, p.m_t / 1.4f ) * Pi ) * 1.1f;
                crowd().setGroup( p.m_group, { p.m_away.x * back, 0.0f, p.m_away.y * back }, p.m_t >= 0 );
            }
            continue;
        }
        float   sp = 0;
        Vector2 from = { 0, 0 };
        if ( nearest( p.m_pos, sp, from ) < ( p.m_crowd ? 11.0f : 13.0f ) && sp > 10.0f ) p.m_t = m_rng.range( 0.0f, 0.12f );
    }
    // Birds: up when a car comes, away and out of sight, back after a while when it is quiet.
    for ( Flock &f : m_flocks )
    {
        float   sp = 0;
        Vector2 from = { 0, 0 };
        float   d = nearest( f.m_home, sp, from );
        if ( f.m_t < 0 )
        {
            for ( Bird &b : f.m_birds )
            {
                b.m_phase += dt * 3.0f;   // pecking
                if ( m_rng.chance( dt * 0.3f ) ) b.m_head += m_rng.range( -1.5f, 1.5f );
            }
            if ( d < 22.0f && sp > 4.0f )
            {
                f.m_t = 0;
                Vector2 away = norm( sub( f.m_home, from ) );
                for ( Bird &b : f.m_birds )
                {
                    float sideways = m_rng.range( -0.6f, 0.6f );
                    Vector2 dir = norm( add( away, mul( perp( away ), sideways ) ) );
                    float   v = m_rng.range( 6.0f, 10.0f );
                    b.m_vel = { dir.x * v, m_rng.range( 3.0f, 5.5f ), dir.y * v };
                    b.m_head = headingOf( dir );
                }
                m_cues.push_back( { 0, f.m_home } );
            }
            continue;
        }
        f.m_t += dt;
        for ( Bird &b : f.m_birds )
        {
            b.m_vel.y = std::min( 6.0f, b.m_vel.y + dt * 1.2f );
            float turn = std::sin( f.m_t * 0.7f + b.m_phase ) * 0.4f * dt;
            float c = std::cos( turn ), s = std::sin( turn );
            b.m_vel = { b.m_vel.x * c - b.m_vel.z * s, b.m_vel.y, b.m_vel.x * s + b.m_vel.z * c };
            b.m_pos = Vector3Add( b.m_pos, Vector3Scale( b.m_vel, dt ) );
            b.m_head = headingOf( { b.m_vel.x, b.m_vel.z } );
            b.m_phase += dt * m_birdFlap;
        }
        if ( f.m_t > 40.0f && d > 50.0f )
        {
            // Back on the ground, as if they had never left.
            f.m_t = -1.0f;
            for ( Bird &b : f.m_birds ) b.m_pos = { f.m_home.x + m_rng.range( -2.5f, 2.5f ), 0.0f, f.m_home.y + m_rng.range( -2.5f, 2.5f ) };
        }
    }
    // Dogs: after the cars along the road, as far as the chain or the fence lets them, barking; then home.
    for ( Dog &dg : m_dogs )
    {
        float   sp = 0;
        Vector2 from = { 0, 0 };
        float   d = nearest( dg.m_home, sp, from );
        Vector2 goal = dg.m_home;
        if ( d < 40.0f && sp > 6.0f )
        {
            float along = clampf( dot( sub( from, dg.m_home ), dg.m_along ), -26.0f, 26.0f );
            goal = add( dg.m_home, mul( dg.m_along, along ) );
            dg.m_calm = 0;
            dg.m_bark -= dt;
            if ( dg.m_bark <= 0 )
            {
                dg.m_bark = m_rng.range( 0.7f, 1.4f );
                m_cues.push_back( { 1, dg.m_pos } );
            }
        }
        else
            dg.m_calm += dt;
        Vector2 to = sub( goal, dg.m_pos );
        float   dist = len( to );
        float   want = dist < 0.4f ? 0.0f : std::min( dg.m_calm > 1.0f ? 4.0f : 11.0f, dist * 3.0f );
        dg.m_speed += clampf( want - dg.m_speed, -20.0f * dt, 14.0f * dt );
        if ( dist > 0.05f )
        {
            dg.m_pos = add( dg.m_pos, mul( to, std::min( 1.0f, dg.m_speed * dt / dist ) ) );
            if ( dg.m_speed > 0.5f ) dg.m_head = headingOf( to );
        }
        dg.m_phase += dt * ( 2.0f + dg.m_speed * 1.6f );
    }
}

void Renderer::drawLife( bool shadow )
{
    Material &lit = shadow ? g.m_depthMat : g.m_litMat;
    Vector2   f = m_view.m_focus;
    float     near = m_view.m_height * 1.3f + 30.0f;
    int skinned = drawFuneral( shadow, lit );   // the skinned figures this picture (the rest stay the Forge's, far ones first)
    for ( size_t pi = 0; pi < m_people.size(); ++pi )
    {
        const Person &p = m_people[pi];
        if ( dist2( p.m_pos, f ) > near * near ) continue;
        if ( p.m_crowd ) continue;   // a group: the crowd draws it (Crowd.h)
        std::string outfit = outfitFor( p.m_model );
        if ( !outfit.empty() && people().ready() )
        {
            float     seed = std::fmod( std::fabs( p.m_pos.x * 0.137f + p.m_pos.y * 0.291f ), 1.0f );
            PersonAct act = PersonAct::IDLE;
            float     t = m_time, shift = 0;
            if ( p.m_t >= 0 )
            {
                act = PersonAct::DIVE;
                t = p.m_t;
                shift = std::min( 1.0f, p.m_t / 0.35f ) * 1.2f;
            }
            else if ( p.m_cheer > 0 )
            {
                int o = people().outfit( outfit );
                act = o >= 0 ? people().outfitAt( o ).m_excited : PersonAct::CHEER;
            }
            if ( act == PersonAct::IDLE && people().outfitAt( people().outfit( outfit ) ).m_hand == "flag_yellow" ) act = PersonAct::FLAG;
            Vector2 at = add( p.m_pos, mul( p.m_away, shift ) );
            Matrix  xf = MatrixMultiply( MatrixMultiply( MatrixScale( p.m_scale, p.m_scale, p.m_scale ), MatrixRotateY( -p.m_rot ) ),
                                         MatrixTranslate( at.x, 0, at.y ) );
            if ( skinned < 24 && drawPerson( (int)pi, outfit, act, tick30( t, seed ), seed, xf, lit ) )
            {
                ++skinned;
                continue;
            }
        }
        const ModelMesh &m = modelOf( p.m_model );
        if ( !m.m_hasBase ) continue;
        float tilt = 0, shift = 0, hop = 0;
        if ( p.m_t >= 0 )
        {
            // Down in a quarter second, a second and a half flat on the ground, then up again.
            float down = p.m_t < 0.25f ? p.m_t / 0.25f : p.m_t < 1.8f ? 1.0f : std::max( 0.0f, 1.0f - ( p.m_t - 1.8f ) / 0.8f );
            tilt = down * 1.45f;
            shift = std::min( 1.0f, p.m_t / 0.25f ) * 1.4f;
            hop = p.m_t < 0.25f ? std::sin( p.m_t / 0.25f * Pi ) * 0.4f : 0.0f;
        }
        Vector3 axis = { p.m_away.y, 0, -p.m_away.x };
        Matrix  xf = MatrixMultiply( MatrixMultiply( MatrixScale( p.m_scale, p.m_scale, p.m_scale ), MatrixRotateY( -p.m_rot ) ),
                                     MatrixRotate( axis, tilt ) );
        Vector2 at = add( p.m_pos, mul( p.m_away, shift ) );
        xf = MatrixMultiply( xf, MatrixTranslate( at.x, hop + std::sin( tilt ) * 0.25f, at.y ) );
        drawMesh( m.m_base, lit, xf );
        if ( m.m_hasHead ) drawMesh( m.m_head, lit, xf );
    }
    const ModelMesh &body = modelOf( "bird_body" ), &wing = modelOf( "bird_wing" );
    if ( !shadow ) setVec4( g.m_lit, "tint", { m_birdTint.r / 255.0f, m_birdTint.g / 255.0f, m_birdTint.b / 255.0f, 0 } );
    for ( const Flock &fl : m_flocks )
    {
        if ( dist2( fl.m_home, f ) > ( near + 60.0f ) * ( near + 60.0f ) ) continue;
        if ( fl.m_t > 14.0f ) continue;   // out of sight
        for ( const Bird &b : fl.m_birds )
        {
            const float size = m_birdSize * fl.m_size;
            Matrix at = MatrixMultiply( MatrixMultiply( MatrixScale( size, size, size ), MatrixRotateY( -b.m_head ) ),
                                        MatrixTranslate( b.m_pos.x, b.m_pos.y + ( fl.m_t < 0 ? std::max( 0.0f, std::sin( b.m_phase ) ) * 0.04f : 0.0f ),
                                                         b.m_pos.z ) );
            if ( body.m_hasBase ) drawMesh( body.m_base, lit, at );
            float flap = fl.m_t < 0 ? -0.15f : std::sin( b.m_phase ) * 0.9f;
            Matrix right = MatrixMultiply( MatrixMultiply( MatrixRotateZ( flap ), MatrixTranslate( 0.07f, 0.2f, 0 ) ), at );
            Matrix left = MatrixMultiply( MatrixMultiply( MatrixMultiply( MatrixRotateZ( flap ), MatrixRotateY( Pi ) ), MatrixTranslate( -0.07f, 0.2f, 0 ) ), at );
            if ( wing.m_hasBase )
            {
                drawMesh( wing.m_base, lit, right );
                drawMesh( wing.m_base, lit, left );
            }
        }
    }
    const ModelMesh &dogBody = modelOf( "dog_body" ), &leg = modelOf( "dog_leg" );
    for ( const Dog &d : m_dogs )
    {
        if ( dist2( d.m_pos, f ) > near * near ) continue;
        if ( !shadow ) setVec4( g.m_lit, "tint", { d.m_tint.r / 255.0f, d.m_tint.g / 255.0f, d.m_tint.b / 255.0f, 0 } );
        float  bob = std::fabs( std::sin( d.m_phase ) ) * 0.06f * std::min( 1.0f, d.m_speed / 4.0f );
        Matrix at = MatrixMultiply( MatrixRotateY( -d.m_head ), MatrixTranslate( d.m_pos.x, bob, d.m_pos.y ) );
        if ( dogBody.m_hasBase ) drawMesh( dogBody.m_base, lit, at );
        const float sc = 1.35f;
        const Vector3 hips[4] = { { 0.1f, 0.42f, -0.28f }, { -0.1f, 0.42f, -0.28f }, { 0.1f, 0.42f, 0.28f }, { -0.1f, 0.42f, 0.28f } };
        for ( int k = 0; k < 4; ++k )
        {
            float  swing = std::sin( d.m_phase + ( k == 0 || k == 3 ? 0.0f : Pi ) ) * 0.6f * std::min( 1.0f, d.m_speed / 3.0f );
            Matrix lm = MatrixMultiply( MatrixRotateX( swing ), MatrixTranslate( hips[k].x * sc, hips[k].y * sc, hips[k].z * sc ) );
            if ( leg.m_hasBase ) drawMesh( leg.m_base, lit, MatrixMultiply( lm, at ) );
        }
    }
    if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
}

const ModelMesh &Renderer::propMesh( const std::string &name ) { return modelOf( name ); }

void Renderer::buildProps()
{
    m_turning.clear();
    m_moving.clear();
    m_vents.clear();
    const Track &t = *m_track;
    const float  cell = ChunkCell;
    std::map<std::pair<int, int>, MeshBuilder> cells;
    std::map<std::string, ModelMesh>           cpu;
    m_people.clear();
    m_stands.clear();
    crowd().ready();
    crowd().use( this );
    crowd().clear();
    m_banners.clear();
    m_bannerDirty = true;   // the arch carries this track's name
    for ( const PropSpot &p : t.m_props )
    {
        // People near the road are drawn apart: they throw themselves aside when a car comes.
        if ( !p.m_car && ( p.m_model.rfind( "fig_", 0 ) == 0 || p.m_model.rfind( "crowd_", 0 ) == 0 ) )
        {
            TrackPos           tp = t.locate( p.m_pos, -1 );
            const TrackSample &ts = t.m_s[tp.m_i];
            if ( std::fabs( tp.m_lat ) - ts.m_half < 22.0f && m_people.size() < 160 )
            {
                Person pe;
                pe.m_model = p.m_model;
                pe.m_pos = p.m_pos;
                pe.m_rot = p.m_rot * Deg;
                pe.m_scale = p.m_scale;
                pe.m_away = mul( ts.m_right, tp.m_lat >= 0 ? 1.0f : -1.0f );
                pe.m_crowd = p.m_model.rfind( "crowd_", 0 ) == 0;
                if ( pe.m_crowd )
                    if ( const ModelDef *d = g_data.model( p.m_model ) )
                        pe.m_group = crowd().add( Forge::build( *d, false ).m_crowd, place( p.m_pos, p.m_rot * Deg, 0, p.m_scale ), true );
                m_people.push_back( pe );
                continue;
            }
        }
        // Cars by the road: a car's own model in a paint of its own; wrecks rusted, sunk on their rims, sometimes
        // on their side.
        std::string meshKey = p.m_model;
        Paint       paint;
        if ( p.m_car )
        {
            static const Color parked[] = { { 150, 40, 36, 255 }, { 40, 70, 120, 255 }, { 200, 196, 184, 255 }, { 30, 32, 36, 255 },
                                            { 60, 96, 60, 255 },  { 170, 140, 70, 255 }, { 110, 110, 116, 255 }, { 120, 60, 110, 255 } };
            static const Color rust[] = { { 112, 58, 34, 255 }, { 92, 70, 52, 255 }, { 70, 60, 54, 255 }, { 128, 82, 44, 255 },
                                          { 84, 54, 40, 255 }, { 66, 72, 70, 255 } };
            uint32_t r = p.m_seed;
            if ( p.m_car == 1 )
            {
                paint.m_c[0] = parked[r % 8];
            }
            else
            {
                paint.m_c[0] = rust[r % 6];
            }
            // Everyday cars, not the racers' own: a body picked by the spot, in that paint (a wreck rusted and dented).
            static const char *bodies[] = { "shell_sedan", "shell_hatch", "shell_wagon", "shell_sedan", "shell_van" };
            meshKey = "#" + std::to_string( p.m_car ) + "_" + std::to_string( r % 240 );
            if ( !cpu.count( meshKey ) )
            {
                auto hex = []( Color c ) { char h[8]; snprintf( h, sizeof h, "#%02x%02x%02x", c.r, c.g, c.b ); return std::string( h ); };
                Line body;
                body.m_key = "shell";
                body.m_kv = { { "of", bodies[r % 5] }, { "color", hex( paint.m_c[0] ) } };
                if ( p.m_car == 2 )
                    for ( const auto &[k, v] : { std::pair{ "rust", "0.55" }, { "dent", "0.09" }, { "glass", "0" } } ) body.m_kv[k] = v;
                body.m_kv["seed"] = std::to_string( r % 97 );
                ModelDef d;
                d.m_name = meshKey;
                d.m_parts.push_back( body );
                cpu.emplace( meshKey, Forge::build( d, false ) );
            }
        }
        auto it = cpu.find( meshKey );
        if ( it == cpu.end() )
        {
            const ModelDef *d = g_data.model( p.m_model );
            ModelMesh       m;
            if ( d ) m = Forge::build( *d, false );
            it = cpu.emplace( p.m_model, m ).first;
        }
        const ModelMesh &m = it->second;
        float  sink = p.m_car == 2 ? -0.22f : 0.0f;
        Matrix xf = place( p.m_pos, p.m_rot * Deg, sink, p.m_scale );
        if ( p.m_tilt != 0.0f || p.m_car == 2 )
        {
            float roll = p.m_tilt * Deg + ( p.m_car == 2 ? ( ( p.m_seed >> 8 ) % 9 - 4 ) * 0.025f : 0.0f );
            float pitch = p.m_car == 2 ? ( ( p.m_seed >> 12 ) % 7 - 3 ) * 0.03f : 0.0f;
            xf = MatrixMultiply( MatrixMultiply( MatrixRotateZ( roll ), MatrixRotateX( pitch ) ), xf );
        }
        std::pair<int, int> key = { (int)std::floor( p.m_pos.x / cell ), (int)std::floor( p.m_pos.y / cell ) };
        // A big one is cut up like the walls: a stand's far end needs no drawing when only its near end shows.
        const bool   big = m.m_radius * p.m_scale > ChunkCell * 0.4f;
        MeshBuilder  whole;
        MeshBuilder &mb = big ? whole : cells[key];
        mb.m_noise = 0;
        mb.m_withUv = true;   // the marks of crowds, trees and flags (dropped below for chunks without any)
        // A stand: its people (the crowd's), where their heads are (camera flashes), its banners.
        if ( !m.m_crowd.empty() )
        {
            Stand st;
            crowd().heads( crowd().add( m.m_crowd, xf, false ), st.m_heads );
            st.m_at = p.m_pos;
            st.m_r = m.m_radius * p.m_scale;
            m_stands.push_back( st );
        }
        for ( const BannerSpot &b : m.m_banners )
        {
            BannerSpot w = b;
            for ( Vector3 &c : w.m_c ) c = Vector3Transform( c, xf );
            if ( b.m_ad == 0 && m_stands.size() % 2 == 0 ) w.m_ad = 1;   // every other stand Graves & Sons' slogan
            m_banners.push_back( w );
        }
        for ( const Mesh *mesh : { &m.m_base, &m.m_head, &m.m_spin, &m.m_panes } )
            if ( mesh->vertexCount && !( mesh == &m.m_spin && !p.m_car ) ) mb.append( *mesh, xf );
        if ( big ) whole.split( cell, cells );
        if ( m.m_hasSpin && !p.m_car ) m_turning.push_back( { p.m_model, xf } );   // drawn turning every frame
        if ( !p.m_car && ( !m.m_moves.empty() || !m.m_vents.empty() ) ) addMoving( p, m, xf );
        if ( m.m_lamp && !p.m_car )
            for ( const LightSpot &l : m.m_lights )
            {
                Vector3 w = Vector3Transform( l.m_pos, xf );
                m_lamps.push_back( { w, l.m_color, 16.0f, 2.2f } );
            }
    }
    for ( auto &[key, mb] : cells )
    {
        if ( mb.count() == 0 ) continue;
        const bool anim = mb.marked();
        mb.m_withUv = anim;
        for ( const Mesh &piece : mb.welded() ) addChunk( piece, anim );
    }
    for ( auto &[n, m] : cpu )
    {
        for ( Mesh *mesh : { &m.m_base, &m.m_head, &m.m_spin } )
            if ( mesh->vertexCount )
            {
                MemFree( mesh->vertices );
                MemFree( mesh->normals );
                MemFree( mesh->colors );
                MemFree( mesh->texcoords );
                MemFree( mesh->texcoords2 );
            }
        m.freeMoves();
    }
    for ( const Moving &q : m_moving ) modelOf( q.m_model );   // built now, not at first sight
}

// ---------------------------------------------------------------------------------------------------- effects

void Renderer::spawn( const Particle &p )
{
    size_t cap = m_quality == 0 ? 1500 : 4000;
    if ( m_parts.size() >= cap ) m_parts.erase( m_parts.begin(), m_parts.begin() + (long)( cap / 10 ) );
    m_parts.push_back( p );
}

void Renderer::puff( Vector3 at, int n, float speed, float size, Color c0, Color c1, float life, int tex, bool add )
{
    for ( int k = 0; k < n; ++k )
    {
        Particle p;
        p.m_pos = at;
        float a = m_rng.range( 0, 2 * Pi ), up = m_rng.range( 0.2f, 1.0f );
        float sp = speed * m_rng.range( 0.3f, 1.0f );
        p.m_vel = { std::cos( a ) * sp, up * sp * 0.6f, std::sin( a ) * sp };
        p.m_size0 = size * m_rng.range( 0.6f, 1.2f );
        p.m_size1 = add ? size * 0.2f : size * 2.2f;
        p.m_c0 = c0;
        p.m_c1 = c1;
        p.m_life = life * m_rng.range( 0.6f, 1.2f );
        p.m_tex = tex;
        p.m_add = add;
        p.m_drag = add ? 2.5f : 1.5f;
        p.m_rise = add ? -6.0f : 1.5f;
        p.m_rot = m_rng.range( 0, 6.28f );
        p.m_spin = m_rng.range( -2, 2 );
        if ( tex == T_FLAME )
        {
            // A tongue: its tip away from the ground (up the picture), and it climbs.
            p.m_size1 = p.m_size0 * 0.65f;
            p.m_rise = 2.0f;
            p.m_rot = m_rng.range( -0.6f, 0.6f );
            p.m_spin = m_rng.range( -1.0f, 1.0f );
        }
        spawn( p );
    }
}

const Renderer::PanelBoxes &Renderer::panelBoxes( const CarDef &d )
{
    auto it = m_panelBoxes.find( d.m_model );
    if ( it != m_panelBoxes.end() ) return it->second;
    PanelBoxes &p = m_panelBoxes[d.m_model];
    // A box from half widths in front and behind, the lowest and highest, front and rear point; up: how far the panes
    // over it go with it.
    auto box = [&]( int k, float w0, float w1, float y0, float y1, float z0, float z1, float up ) {
        for ( int pane = 0; pane < 2; ++pane )
        {
            float a = y1 + ( pane ? up : 0.0f ), f = z0 - ( pane && k == 5 ? up : 0.0f );
            p.m_mid[pane][k] = { 0, ( y0 + a ) * 0.5f, ( f + z1 ) * 0.5f, ( w1 - w0 ) / std::max( 0.01f, z1 - z0 ) };
            p.m_half[pane][k] = { ( w0 + w1 ) * 0.5f, ( a - y0 ) * 0.5f, ( z1 - f ) * 0.5f };
        }
    };
    auto door = [&]( float inner, float y0, float y1, float z0, float z1, float up ) {
        for ( int k = 3; k < 5; ++k )
        {
            box( k, 2.0f, 2.0f, y0, y1, z0, z1, up );
            for ( int pane = 0; pane < 2; ++pane ) p.m_mid[pane][k].x = ( k == 3 ? -1.0f : 1.0f ) * ( 2.0f + inner );
        }
    };
    for ( int k = 0; k < Panels; ++k ) box( k, -1, -1, 0, 0, 0, 0, 0 );   // none
    std::ifstream in( Forge::assetDir() + "/cars/" + d.m_model + ".panels" );
    std::string   line;
    while ( std::getline( in, line ) )
    {
        // front, rear, bonnet, door, boot: along the modelled car's shut lines (tools/cars3d/detail.py, losses).
        std::istringstream ls( line );
        std::string        name;
        float              v[8] = {};
        ls >> name;
        for ( float &x : v ) ls >> x;
        if ( ls.fail() ) continue;
        int k = name == "front" ? 0 : name == "rear" ? 1 : name == "bonnet" ? 2 : name == "door" ? 3 : name == "boot" ? 5 : -1;
        if ( k < 0 ) continue;
        p.m_own = true;
        if ( k == 3 ) door( v[6], v[2], v[3], v[4], v[5], v[7] );
        else box( k, v[0], v[1], v[2], v[3], v[4], v[5], v[7] );
    }
    if ( p.m_own ) return p;
    // Any other vehicle: shares of its size.
    constexpr float Far = 9.0f;
    Vector4         c = carBox( d );
    box( 0, Far, Far, -Far, 0.5f * c.y, -Far, -0.85f * c.z, 0 );
    box( 1, Far, Far, -Far, 0.5f * c.y, 0.87f * c.z, Far, 0 );
    if ( c.w > -1e5f ) box( 2, 0.8f * c.x, 0.8f * c.x, 0.34f * c.y, Far, -Far, c.w, 0 );
    door( 0.7f * c.x, 0.2f * c.y, 0.6f * c.y, -0.27f * c.z, 0.14f * c.z, 0 );
    box( 5, Far, Far, 0.52f * c.y, 0.92f * c.y, 0.66f * c.z, Far, 0 );
    return p;
}

int Renderer::panelAt( Vector3 l, const PanelBoxes &box )
{
    // As the lit shader's panelOf().
    for ( int k = 0; k < Panels; ++k )
    {
        const Vector4 &m = box.m_mid[0][k];
        const Vector3 &h = box.m_half[0][k];
        float          dz = l.z - m.z;
        if ( std::fabs( l.x - m.x ) < h.x + m.w * dz && std::fabs( l.y - m.y ) < h.y && std::fabs( dz ) < h.z ) return k;
    }
    return -1;
}

void Renderer::setPanels( const CarDef &d, bool panes )
{
    const PanelBoxes &p = panelBoxes( d );
    SetShaderValueV( g.m_lit, uniformAt( g.m_lit, "panelC" ), p.m_mid[panes], SHADER_UNIFORM_VEC4, Panels );
    SetShaderValueV( g.m_lit, uniformAt( g.m_lit, "panelH" ), p.m_half[panes], SHADER_UNIFORM_VEC3, Panels );
}

void Renderer::drawKit( const CarDef &d, const ModelMesh &m, const CarSetup &s, int lost, const Material &mat, const Matrix &base )
{
    // What its upgrades look like (Kits.cpp); a group whose panel is gone went with it.
    KitLook look = kitLook( s );
    if ( !look.any() ) return;
    static std::map<std::string, ModelMesh> made;
    char                                    trim[16];
    snprintf( trim, sizeof trim, "#%02x%02x%02x%02x%02x%02x", s.m_paint.m_c[0].r, s.m_paint.m_c[0].g, s.m_paint.m_c[0].b, s.m_paint.m_c[2].r, s.m_paint.m_c[2].g, s.m_paint.m_c[2].b );
    for ( int k = 0; k < (int)KitE::COUNT; ++k )
    {
        int panel = kitPanel( (KitE)k );
        if ( panel >= 0 && ( lost & ( 1 << panel ) ) ) continue;
        std::string name = kitName( d, look, (KitE)k ) + ( k == (int)KitE::FIX || k == (int)KitE::BONNET ? trim : "" );
        auto        it = made.find( name );
        if ( it == made.end() )
        {
            ModelDef def = kitModel( d, m, carBox( d ), look, (KitE)k );
            it = made.emplace( name, def.m_parts.empty() ? ModelMesh() : Forge::build( def, true, s.m_paint ) ).first;
        }
        if ( it->second.m_hasBase ) drawMesh( it->second.m_base, mat, base );
    }
}

float Renderer::floorOf( const std::string &model, const ModelMesh &m, const Vector4 &box )
{
    // The lowest its body comes down between the wheels.
    auto it = m_floors.find( model );
    if ( it != m_floors.end() ) return it->second;
    float low = 1.0f;
    for ( int v = 0; m.m_hasBase && m.m_base.vertices && v < m.m_base.vertexCount; ++v )
    {
        const float *p = m.m_base.vertices + 3 * v;
        if ( std::fabs( p[0] ) < box.x * 0.6f && std::fabs( p[2] ) < box.z * 0.6f ) low = std::min( low, p[1] );
    }
    return m_floors[model] = low > 0.9f ? 0.2f : low;
}

Vector4 Renderer::carBox( const CarDef &d )
{
    // The bonnet ends a little behind the gun standing on it; a gun on the roof means there is no bonnet to lose.
    float roof = std::max( 1.0f, d.m_mountRoof.y );
    bool  bonnet = d.m_mountFront.y < roof * 0.85f && d.m_mountFront.z < -0.2f * d.m_length;
    return { d.m_width * 0.5f, roof, d.m_length * 0.5f, bonnet ? d.m_mountFront.z + 0.3f : -1e6f };
}

void Renderer::wearLivery( int slot, const CarDef &d, const Paint &p, float gloss )
{
    // What the paint's shader needs for the next body; slot -1 takes it off again.
    if ( slot < 0 || slot >= LiveryCells || !m_decals.id )
    {
        setVec4( g.m_lit, "decal", { 0, 0, 0, 0 } );
        setVec4( g.m_lit, "coat", { 0.12f, 0, 0, 0 } );
        return;
    }
    static const float mirror[] = { 0.16f, 0.42f, 0.02f, 0.80f }, flake[] = { 0, 1, 0, 0 };
    setFloat( g.m_lit, "gloss", p.m_coat == 2 ? gloss * 0.25f : gloss );
    setVec4( g.m_lit, "coat", { mirror[p.m_coat], flake[p.m_coat], p.m_coat == 3 ? 1.0f : 0.0f, 0 } );
    setVec4( g.m_lit, "decal", { ( slot % 4 ) / 4.0f, ( slot / 4 ) / (float)( LiveryCells / 4 ), 512.0f / ( 2.0f * carBox( d ).z ), 1.0f } );
    rlActiveTextureSlot( 6 );
    rlEnableTexture( m_decals.texture.id );
    rlActiveTextureSlot( 0 );
}

const Renderer::Panel &Renderer::panelMesh( const CarDef &d, const Paint &paint, int panel )
{
    // The car's own triangles that reach into the panel, in the car's space (the shader cuts them at its outline).
    char key[96];
    snprintf( key, sizeof key, "%s/%d/%02x%02x%02x%02x%02x%02x%02x%02x%02x", d.m_model.c_str(), panel, paint.m_c[0].r, paint.m_c[0].g,
              paint.m_c[0].b, paint.m_c[1].r, paint.m_c[1].g, paint.m_c[1].b, paint.m_c[2].r, paint.m_c[2].g, paint.m_c[2].b );
    auto it = m_panelMeshes.find( key );
    if ( it != m_panelMeshes.end() ) return it->second;
    Panel           &p = m_panelMeshes[key];
    const ModelMesh &m = g.m_forge.get( g_data, d.m_model, paint );
    const PanelBoxes &box = panelBoxes( d );
    MeshBuilder       mb;
    Vector3          sum = { 0, 0, 0 };
    int              n = 0;
    const Mesh      &b = m.m_base;
    auto             at = [&]( int v ) { return b.indices ? (int)b.indices[v] : v; };
    for ( int v = 0, corners = b.indices ? b.triangleCount * 3 : b.vertexCount; m.m_hasBase && b.vertices && v + 2 < corners; v += 3 )
    {
        bool in = false;
        for ( int k = 0; k < 3; ++k )
        {
            const float *u = b.vertices + at( v + k ) * 3;
            Vector3      q = { u[0], u[1], u[2] };
            if ( ( b.colors && b.colors[at( v + k ) * 4 + 3] == 6 ) || panelAt( q, box ) != panel ) continue;   // (6: inside the car)
            in = true;
            sum = Vector3Add( sum, q );
            ++n;
        }
        if ( !in ) continue;
        for ( int k = 0; k < 3; ++k )
        {
            int i = at( v + k );
            mb.vert( { b.vertices[i * 3], b.vertices[i * 3 + 1], b.vertices[i * 3 + 2] },
                     { b.normals[i * 3], b.normals[i * 3 + 1], b.normals[i * 3 + 2] },
                     { b.colors[i * 4], b.colors[i * 4 + 1], b.colors[i * 4 + 2], b.colors[i * 4 + 3] } );
        }
    }
    if ( n < 6 ) return p;
    p.m_mid = Vector3Scale( sum, 1.0f / n );
    p.m_mesh = mb.mesh( true );
    p.m_ok = true;
    return p;
}

void Renderer::throwPanel( const Car &c, int panel )
{
    // A bumper, a door, the bonnet, the boot lid: the car's own, torn off to its side and tumbling, then lying where
    // it fell until a car drives into it.
    const Panel &p = panelMesh( *c.m_def, c.m_setup.m_paint, panel );
    if ( !p.m_ok ) return;
    static const Vector2 away[Panels] = { { 0.2f, 1.0f }, { 0.2f, -1.0f }, { 0.0f, -0.3f }, { -1.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, -1.0f } };
    Vector2 f = c.fwd(), r = c.right(), a = away[panel];
    a.x += m_rng.range( -0.5f, 0.5f );
    Debris d;
    d.m_model = "";
    d.m_car = c.m_def;
    d.m_paints = c.m_setup.m_paint;
    d.m_panel = panel;
    Vector2 at = add( c.m_pos, add( mul( r, p.m_mid.x ), mul( f, -p.m_mid.z ) ) );
    d.m_pos = { at.x, p.m_mid.y, at.y };
    float up = panel == 2 ? 7.5f : m_rng.range( 3.5f, 5.5f );
    d.m_vel = { c.m_vel.x * 0.65f + ( r.x * a.x + f.x * a.y ) * 5.0f, up, c.m_vel.y * 0.65f + ( r.y * a.x + f.y * a.y ) * 5.0f };
    d.m_rot = c.m_head;
    d.m_spin = m_rng.range( -5.0f, 5.0f );
    d.m_air = 2.0f * up / 18.0f;
    d.m_flips = ( m_rng.chance( 0.5f ) ? 1.0f : -1.0f ) * ( panel == 2 ? 2.0f : 1.0f );
    d.m_rest = panel == 3 ? -1.5708f : panel == 4 ? 1.5708f : 0.0f;   // a door ends up on its flat side
    trimDebris();
    m_debris.push_back( d );
    puff( { at.x, 0.9f, at.y }, 7, 6.0f, 0.3f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.4f, T_SPARK, true );
}

void Renderer::throwWheel( const Car &c, int corner )
{
    // The wheel that came off (Car::m_wheelOff's corners) rolls on by itself, wobbles and falls over.
    float side = corner & 1 ? 1.0f : -1.0f;
    const ModelMesh &m = g.m_forge.get( g_data, c.model(), c.m_setup.m_paint );
    for ( const WheelSpot &ws : m.m_wheels )
    {
        if ( ws.m_front != ( corner < 2 ) || ws.m_pos.x * side <= 0 ) continue;
        Vector2 f = c.fwd(), r = c.right(), at = add( c.m_pos, add( mul( r, ws.m_pos.x + 0.3f * side ), mul( f, -ws.m_pos.z ) ) );
        Debris  d;
        d.m_model = ws.m_style;
        d.m_panel = Panels;
        d.m_wheel = { ws.m_w, ws.m_r };
        d.m_paint = ws.m_hub;
        d.m_pos = { at.x, ws.m_r, at.y };
        float h = c.m_head + side * m_rng.range( -0.2f, 0.5f ), v = std::max( 7.0f, len( c.m_vel ) * 1.1f );
        d.m_rot = h;
        d.m_vel = { headingDir( h ).x * v, 2.5f, headingDir( h ).y * v };
        d.m_spin = m_rng.range( -0.5f, 0.5f );
        trimDebris();
        m_debris.push_back( d );
        return;
    }
}

void Renderer::ageDebris( const World &w, float dt )
{
    for ( Debris &d : m_debris )
    {
        d.m_age += dt;
        bool  wheel = d.m_panel == Panels;
        float floor = wheel ? lerpf( d.m_wheel.y, d.m_wheel.x * 0.5f, std::min( 1.0f, d.m_fall ) ) : 0.05f;
        if ( wheel )
        {
            float v = len( { d.m_vel.x, d.m_vel.z } );
            d.m_roll += v * dt / std::max( 0.1f, d.m_wheel.y );
            d.m_rot += d.m_spin * dt;
            Vector2 way = headingDir( d.m_rot );
            v *= std::max( 0.0f, 1.0f - 0.55f * dt );
            d.m_vel.x = way.x * v;
            d.m_vel.z = way.y * v;
            if ( v < 2.2f ) d.m_fall += dt * 1.6f;
            if ( d.m_fall >= 1.0f ) d.m_vel.x = d.m_vel.z = 0.0f;
            // The track's walls send it back.
            Vector2 push;
            if ( m_track && v > 0.5f && m_track->outside( { d.m_pos.x, d.m_pos.z }, push ) > -0.3f )
            {
                float vn = d.m_vel.x * push.x + d.m_vel.z * push.y;
                if ( vn < 0 )
                {
                    Vector2 nv = { d.m_vel.x - 1.7f * vn * push.x, d.m_vel.z - 1.7f * vn * push.y };
                    d.m_rot = headingOf( nv );
                    d.m_vel.x = nv.x * 0.7f;
                    d.m_vel.z = nv.y * 0.7f;
                }
            }
        }
        // Cars kick what lies about.
        if ( d.m_age > 0.8f && d.m_pos.y < floor + 0.15f )
            for ( const Car &c : w.m_cars )
            {
                if ( c.m_gone || len( c.m_vel ) < 5.0f || dist2( c.m_pos, { d.m_pos.x, d.m_pos.z } ) > 16.0f ) continue;
                Vector2 q = { d.m_pos.x - c.m_pos.x, d.m_pos.z - c.m_pos.y };
                if ( std::fabs( dot( q, c.right() ) ) > c.m_wid * 0.5f + 0.2f || std::fabs( dot( q, c.fwd() ) ) > c.m_len * 0.5f + 0.3f ) continue;
                float side = dot( q, c.right() ) >= 0 ? 1.0f : -1.0f;
                d.m_vel = { c.m_vel.x * 0.8f + c.right().x * side * m_rng.range( 2.0f, 5.0f ), m_rng.range( 2.0f, 4.5f ),
                            c.m_vel.y * 0.8f + c.right().y * side * m_rng.range( 2.0f, 5.0f ) };
                d.m_spin = m_rng.range( -7.0f, 7.0f );
                d.m_age = 0.5f;
                d.m_kicked = true;
                if ( wheel )
                {
                    d.m_fall = 0.0f;
                    d.m_rot = headingOf( { d.m_vel.x, d.m_vel.z } );
                    d.m_spin *= 0.2f;
                }
                if ( !d.m_tumble ) puff( { d.m_pos.x, 0.3f, d.m_pos.z }, 3, 4.0f, 0.25f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.3f, T_SPARK, true );
                break;
            }
        if ( d.m_pos.y > floor || d.m_vel.y > 0 || wheel )
        {
            d.m_vel.y -= 18.0f * dt;
            d.m_pos = Vector3Add( d.m_pos, Vector3Scale( d.m_vel, dt ) );
            if ( !wheel ) d.m_rot += d.m_spin * dt;
            if ( d.m_pos.y <= floor )
            {
                d.m_pos.y = floor;
                if ( wheel ) d.m_vel.y = d.m_vel.y < -1.5f ? -d.m_vel.y * 0.45f : 0.0f;
                else
                {
                    // It slides a little further, throwing sparks.
                    d.m_vel = { d.m_vel.x * ( d.m_ball > 0 ? 0.85f : 0.45f ), 0, d.m_vel.z * ( d.m_ball > 0 ? 0.85f : 0.45f ) };
                    d.m_slide = true;
                    d.m_spin *= 0.5f;
                }
            }
        }
        if ( d.m_slide && !wheel )
        {
            float v = len( { d.m_vel.x, d.m_vel.z } );
            d.m_pos.x += d.m_vel.x * dt;
            d.m_pos.z += d.m_vel.z * dt;
            d.m_rot += d.m_spin * dt;
            float k = std::max( 0.0f, 1.0f - ( d.m_ball > 0 ? 0.8f : 3.2f ) * dt );
            if ( d.m_ball > 0 ) d.m_rolled += v * dt / d.m_ball;
            d.m_vel.x *= k;
            d.m_vel.z *= k;
            d.m_spin *= k;
            if ( v > 4.0f && !d.m_model.size() && m_rng.chance( std::min( 1.0f, dt * 25.0f ) ) )
                puff( { d.m_pos.x, 0.1f, d.m_pos.z }, 1, 3.0f, 0.2f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.25f, T_SPARK, true );
            if ( v < 0.4f || d.m_vel.y != 0.0f ) d.m_slide = false;
        }
    }
}

void Renderer::drawDebris( bool shadow )
{
    Material &lit = shadow ? g.m_depthMat : g.m_litMat;
    for ( const Debris &d : m_debris )
    {
        if ( dist2( { d.m_pos.x, d.m_pos.z }, m_view.m_focus ) > 90.0f * 90.0f ) continue;
        if ( d.m_panel == Panels )
        {
            // A wheel: rolling upright, then tipping onto its side.
            Matrix xf = MatrixMultiply( MatrixScale( d.m_wheel.x, d.m_wheel.y, d.m_wheel.y ), MatrixRotateX( -d.m_roll ) );
            xf = MatrixMultiply( MatrixMultiply( xf, MatrixRotateZ( std::min( 1.0f, d.m_fall ) * 1.5708f ) ),
                                 MatrixMultiply( MatrixRotateY( -d.m_rot ), MatrixTranslate( d.m_pos.x, d.m_pos.y, d.m_pos.z ) ) );
            if ( !shadow ) setVec4( g.m_lit, "tint", { d.m_paint.r / 255.0f * 0.6f, d.m_paint.g / 255.0f * 0.6f, d.m_paint.b / 255.0f * 0.6f, 0 } );
            drawMesh( g.m_forge.wheel( d.m_model ), lit, xf );
            continue;
        }
        if ( d.m_panel >= 0 && d.m_car )
        {
            const Panel &p = panelMesh( *d.m_car, d.m_paints, d.m_panel );
            if ( !p.m_ok ) continue;
            float t = d.m_kicked ? 1.0f : clampf( d.m_age / std::max( 0.1f, d.m_air ), 0, 1 );
            Matrix xf = MatrixMultiply( MatrixTranslate( -p.m_mid.x, -p.m_mid.y, -p.m_mid.z ),
                                        MatrixMultiply( MatrixRotateZ( d.m_rest * t ), MatrixRotateX( d.m_flips * 2.0f * Pi * t ) ) );
            float y = d.m_pos.y + ( d.m_rest != 0.0f ? 0.05f : d.m_panel <= 1 ? 0.16f : 0.05f ) * t;
            xf = MatrixMultiply( xf, MatrixMultiply( MatrixRotateY( -d.m_rot ), MatrixTranslate( d.m_pos.x, y, d.m_pos.z ) ) );
            if ( !shadow )
            {
                setVec4( g.m_lit, "tint", { 0.8f, 0.78f, 0.76f, 0 } );
                setVec4( g.m_lit, "carBox", carBox( *d.m_car ) );
                setPanels( *d.m_car );
                setInt( g.m_lit, "partOnly", d.m_panel + 1 );
                setFloat( g.m_lit, "gloss", 0.5f );
                setFloat( g.m_lit, "dent", 0.35f );
            }
            drawMesh( p.m_mesh, lit, xf );
            if ( !shadow )
            {
                setInt( g.m_lit, "partOnly", 0 );
                setFloat( g.m_lit, "gloss", PropGloss );
                setFloat( g.m_lit, "dent", 0.0f );
            }
            continue;
        }
        const ModelMesh &dm = d.m_car ? g.m_forge.get( g_data, d.m_model, d.m_paints ) : modelOf( d.m_model );   // a monster's part: its paint
        if ( !shadow ) setVec4( g.m_lit, "tint", { d.m_paint.r / 255.0f * 1.4f, d.m_paint.g / 255.0f * 1.4f, d.m_paint.b / 255.0f * 1.4f, 0 } );
        if ( !dm.m_hasBase ) continue;
        Matrix xf = place( { d.m_pos.x, d.m_pos.z }, d.m_rot, d.m_pos.y - 0.04f );
        if ( d.m_ball > 0 )
            xf = MatrixMultiply( MatrixMultiply( MatrixMultiply( MatrixTranslate( 0, -d.m_ball, 0 ), MatrixRotateX( d.m_rolled ) ), MatrixTranslate( 0, d.m_ball, 0 ) ), xf );
        else if ( d.m_tumble && d.m_age < d.m_air && !d.m_kicked ) xf = MatrixMultiply( MatrixRotateX( d.m_flips * 2.0f * Pi * d.m_age / d.m_air ), xf );
        drawMesh( dm.m_base, lit, xf );
    }
    if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
}

void Renderer::events( const World &w )
{
    for ( const Event &e : w.m_events )
    {
        Vector3 at = { e.m_pos.x, 0.8f, e.m_pos.y };
        switch ( e.m_type )
        {
        case EvE::SHOT:
        {
            const Car &c = w.m_cars[e.m_car];
            Vector3    m = { e.m_pos.x, 1.0f, e.m_pos.y };
            Particle   p;
            p.m_pos = m;
            p.m_vel = { c.m_vel.x, 0, c.m_vel.y };
            p.m_size0 = e.m_kind == 2 ? 1.6f : 0.9f;
            p.m_size1 = 0.2f;
            p.m_c0 = { 255, 220, 140, 255 };
            p.m_c1 = { 255, 120, 30, 0 };
            p.m_life = 0.06f;
            p.m_tex = T_FLARE;
            p.m_boost = 3.0f;
            spawn( p );
            m_glows.push_back( { m, { 255, 200, 120, 255 }, 9.0f, 1.6f, 0, 0.06f } );
            break;
        }
        case EvE::FLAME:
            m_glows.push_back( { at, { 255, 130, 40, 255 }, 12.0f, 2.0f, 0, 0.12f } );
            break;
        case EvE::HIT:
            puff( at, e.m_kind == 1 ? 2 : 5, 9.0f, 0.35f, { 255, 230, 160, 255 }, { 255, 100, 20, 0 }, 0.25f, T_SPARK, true );
            break;
        case EvE::RICOCHET:
            puff( { at.x, 0.5f, at.z }, 3, 7.0f, 0.3f, { 255, 220, 150, 255 }, { 255, 90, 20, 0 }, 0.2f, T_SPARK, true );
            puff( { at.x, 0.3f, at.z }, 1, 1.0f, 0.6f, { 120, 110, 100, 120 }, { 120, 110, 100, 0 }, 0.6f, T_SMOKE, false );
            break;
        case EvE::CRASH:
        case EvE::WALL:
        {
            int n = (int)clampf( e.m_power * 0.6f, 2, 14 );
            for ( int who : { e.m_car, e.m_other } ) scratch( w, who, e.m_pos, clampf( e.m_power * 0.022f, 0.05f, 0.5f ) );
            puff( at, n, 6.0f + e.m_power * 0.3f, 0.35f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.4f, T_SPARK, true );
            if ( e.m_power > 12 ) puff( at, 3, 2.0f, 1.2f, { 90, 86, 80, 150 }, { 90, 86, 80, 0 }, 1.2f, T_SMOKE, false );
            // Chips of paint from both cars and a spray of glass.
            if ( e.m_power > 10 && e.m_car >= 0 && e.m_car < (int)w.m_cars.size() )
            {
                int chips = (int)clampf( e.m_power * 0.25f, 2, 8 );
                for ( int who : { e.m_car, e.m_other } )
                    if ( who >= 0 && who < (int)w.m_cars.size() )
                    {
                        Color p = w.m_cars[who].m_setup.m_paint.m_c[0];
                        puff( { at.x, 0.9f, at.z }, chips, 7.0f, 0.22f, p, { p.r, p.g, p.b, 0 }, 0.9f, T_SOFT, false );
                    }
                puff( { at.x, 1.0f, at.z }, chips, 5.0f, 0.12f, { 220, 240, 255, 220 }, { 220, 240, 255, 0 }, 0.6f, T_SPARK, true );
            }
            break;
        }
        case EvE::SCRAPE:
            scratch( w, e.m_car, e.m_pos, 0.10f );
            puff( at, 2, 6.0f, 0.3f, { 255, 220, 140, 255 }, { 255, 90, 10, 0 }, 0.3f, T_SPARK, true );
            break;
        case EvE::PART:
            if ( e.m_car >= 0 && e.m_car < (int)w.m_cars.size() ) throwPanel( w.m_cars[e.m_car], std::clamp( e.m_kind, 0, Panels - 1 ) );
            break;
        case EvE::LOOSE:
        {
            // Snow, water, dust or splinters, by what it was.
            if ( const ModelDef *md = g_data.model( e.m_text ); md && md->m_smash.m_on )
                smashEvent( e, w );
            else if ( e.m_kind == 2 )
                puff( { at.x, 0.9f, at.z }, 18, 4.0f, 0.7f, { 240, 246, 255, 235 }, { 240, 246, 255, 0 }, 1.2f, T_SOFT, false );
            else if ( e.m_kind == 3 )
            {
                if ( m_fountains.size() > 8 ) m_fountains.erase( m_fountains.begin() );
                m_fountains.push_back( { { at.x, 0.4f, at.z }, 14.0f } );
            }
            else
                puff( { at.x, 0.4f, at.z }, 4, 2.5f, 0.6f, { 120, 110, 95, 160 }, { 120, 110, 95, 0 }, 0.8f, T_SMOKE, false );
            break;
        }
        case EvE::PIECE:
        {
            const PieceSpot *p = m_track && !m_track->m_pieces.empty() ? &m_track->m_pieces[0] : nullptr;
            if ( !p ) break;
            // The old tree: lightning strikes it.
            if ( e.m_kind == 0 && p->m_fire && p->m_spill == SurfaceE::COUNT ) strike( true, &p->m_foot );
            if ( e.m_kind != 2 ) break;
            bool  snow = p->m_spill == SurfaceE::SNOW, wet = p->m_spill == SurfaceE::MUD || p->m_spill == SurfaceE::WATER;
            Color c = snow ? Color{ 240, 245, 255, 240 } : wet ? Color{ 190, 205, 220, 220 } : Color{ 150, 140, 125, 220 };
            Color c1 = { c.r, c.g, c.b, 0 };
            for ( auto &[q, r] : p->m_blocks ) puff( { q.x, 0.8f, q.y }, 7, 6.5f, 1.7f, { c.r, c.g, c.b, (unsigned char)( wet ? 130 : 190 ) }, c1, 1.9f, T_SMOKE, false );
            puff( { p->m_land.x, 1.0f, p->m_land.y }, 22, 11.0f, wet || snow ? 0.35f : 0.3f, c, c1, 1.0f, wet || snow ? T_SOFT : T_CHIP, false );
            if ( !snow && !wet ) puff( { p->m_land.x, 0.6f, p->m_land.y }, 20, 10.0f, 0.35f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.6f, T_SPARK, true );
            m_waves.push_back( { { p->m_land.x, 0.5f, p->m_land.y }, 5.0f, 0.0f, 0.5f } );
            break;
        }
        case EvE::ICE:
            iceEvent( e, w );
            break;
        case EvE::BREAK:
            breakEvent( e, w );
            break;
        case EvE::ROCK:
            if ( e.m_kind == 1 )
                puff( { at.x, 0.8f, at.z }, 16, 5.0f, 2.2f, { 150, 140, 125, 230 }, { 170, 160, 145, 0 }, 2.2f, T_SMOKE, false );
            break;
        case EvE::STAGE: stageEvent( e, w ); break;
        case EvE::EXPLODE:
        {
            float r = e.m_power;
            for ( size_t k = 0; k < w.m_cars.size() && k < m_grime.size(); ++k )   // soot on whoever is near
                if ( float d = std::sqrt( dist2( w.m_cars[k].m_pos, e.m_pos ) ); d < r * 1.6f ) m_grime[k].add( { 0.022f, 0.020f, 0.018f }, 0.45f * ( 1.0f - d / ( r * 1.6f ) ) );
            blast( { at.x, 0, at.z }, r );
            m_waves.push_back( { { at.x, 0.6f, at.z }, r, 0.0f, 0.38f + r * 0.03f } );
            Mark mk;
            mk.m_a = mk.m_b = e.m_pos;
            mk.m_w = r * 0.9f;
            mk.m_alpha = 0.7f;
            mk.m_color = { 6, 5, 4, 255 };
            m_marks[m_markNext] = mk;
            m_markNext = ( m_markNext + 1 ) % m_marks.size();
            if ( r >= 4 ) m_digs.push_back( { e.m_pos, e.m_pos, r * 0.32f, 0.9f } );   // a hole where the ground is soft
            break;
        }
        case EvE::WRECK:
            puff( { at.x, 1.2f, at.z }, 14, 8.0f, 1.0f, { 140, 130, 120, 255 }, { 60, 60, 60, 0 }, 0.8f, T_SPARK, true );
            if ( e.m_car >= 0 && e.m_car < (int)w.m_cars.size() )
            {
                Color p = w.m_cars[e.m_car].m_setup.m_paint.m_c[0];
                puff( { at.x, 1.2f, at.z }, 10, 9.0f, 0.35f, p, { p.r, p.g, p.b, 0 }, 1.4f, T_SOFT, false );   // splinters of paint
                if ( w.m_cars[e.m_car].m_wheelOff != 0 ) throwWheel( w.m_cars[e.m_car], 0 );
            }
            break;
        case EvE::PICKUP:
        {
            Color c = e.m_text.rfind( "cash", 0 ) == 0 ? Color{ 120, 255, 120, 255 } : Color{ 255, 220, 120, 255 };
            puff( { at.x, 1.0f, at.z }, 10, 6.0f, 0.4f, c, { c.r, c.g, c.b, 0 }, 0.5f, T_SPARK, true );
            Particle ring;
            ring.m_pos = { at.x, 0.4f, at.z };
            ring.m_size0 = 0.5f;
            ring.m_size1 = 4.0f;
            ring.m_c0 = c;
            ring.m_c1 = { c.r, c.g, c.b, 0 };
            ring.m_life = 0.4f;
            ring.m_tex = T_RING;
            spawn( ring );
            break;
        }
        case EvE::NITRO:
            m_glows.push_back( { at, { 80, 140, 255, 255 }, 10.0f, 2.5f, 0, 0.3f } );
            break;
        case EvE::OIL:
            if ( e.m_kind == 0 ) puff( { at.x, 0.3f, at.z }, 6, 3.0f, 0.4f, { 20, 20, 20, 220 }, { 20, 20, 20, 0 }, 0.5f, T_SOFT, false );
            break;
        case EvE::WHEEL:
            if ( e.m_kind < 0 ) puff( { at.x, 0.8f, at.z }, 10, 5.0f, 0.3f, { 160, 220, 255, 255 }, { 80, 140, 255, 0 }, 0.5f, T_SPARK, true );
            else if ( e.m_car >= 0 )
            {
                throwWheel( w.m_cars[e.m_car], e.m_kind );
                puff( { at.x, 0.5f, at.z }, 18, 8.0f, 0.3f, { 255, 220, 140, 255 }, { 255, 90, 10, 0 }, 0.6f, T_SPARK, true );
            }
            break;
        case EvE::TIRE_BURST:
            puff( at, 8, 5.0f, 0.3f, { 30, 30, 30, 255 }, { 30, 30, 30, 0 }, 0.6f, T_SOFT, false );
            puff( at, 3, 2.0f, 1.0f, { 200, 200, 200, 120 }, { 200, 200, 200, 0 }, 1.0f, T_SMOKE, false );
            break;
        case EvE::TUMBLE:
            // Each time it touches the ground: dust, sparks, glass, and at the first hard one a panel.
            if ( e.m_kind == 0 ) puff( { at.x, 0.4f, at.z }, 10, 6.0f, 0.9f, { 120, 110, 95, 170 }, { 120, 110, 95, 0 }, 0.9f, T_SMOKE, false );
            else
            {
                Color d = m_venue ? m_venue->m_shoulderColor : Color{ 140, 130, 115, 255 };
                int   n = 3 + (int)std::min( 9.0f, e.m_power * 1.3f );
                puff( { at.x, 0.3f, at.z }, n, 5.0f, 1.0f, { d.r, d.g, d.b, 160 }, { d.r, d.g, d.b, 0 }, 0.9f, T_SMOKE, false );
                puff( { at.x, 0.3f, at.z }, n * 2, 9.0f, 0.28f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.45f, T_SPARK, true );
                puff( { at.x, 0.9f, at.z }, n, 6.5f, 0.12f, { 200, 226, 235, 235 }, { 170, 200, 215, 0 }, 0.8f, T_CHIP, false );
            }
            break;
        case EvE::JUMP:
            // Down again: dust all round and sparks from the floor pan.
            if ( e.m_kind == 1 )
            {
                Color d = m_venue ? m_venue->m_shoulderColor : Color{ 140, 130, 115, 255 };
                puff( { at.x, 0.3f, at.z }, 8, 5.0f, 1.0f, { d.r, d.g, d.b, 150 }, { d.r, d.g, d.b, 0 }, 0.9f, T_SMOKE, false );
                if ( e.m_power > 4.0f )
                    puff( { at.x, 0.25f, at.z }, 9, 7.0f, 0.3f, { 255, 220, 140, 255 }, { 255, 80, 10, 0 }, 0.4f, T_SPARK, true );
            }
            break;
        case EvE::FINISH:
            // The winner, and the player whatever their place: confetti and fireworks at the line, the stands cheer.
            if ( e.m_kind == 1 || ( e.m_car >= 0 && e.m_car < (int)w.m_cars.size() && w.m_cars[e.m_car].m_setup.m_player ) )
                celebrate();
            break;
        case EvE::COFFIN:
            if ( e.m_kind == 1 && !e.m_text.empty() )
            {
                // Not a coffin, but what a monster threw: foam and glass, rubber, scrap.
                bool  bottle = e.m_text == "haz_bottle", tyre = e.m_text == "haz_tyre";
                Color bit = bottle ? Color{ 60, 120, 70, 255 } : tyre ? Color{ 30, 29, 28, 255 } : Color{ 168, 160, 150, 255 };
                puff( { at.x, 0.8f, at.z }, 16, 8.0f, 0.26f, bit, { bit.r, bit.g, bit.b, 0 }, 1.1f, T_CHIP, false );
                if ( bottle ) puff( { at.x, 0.8f, at.z }, 26, 7.0f, 0.7f, { 255, 246, 220, 230 }, { 255, 246, 220, 0 }, 1.0f, T_SOFT, false );
                else if ( !tyre ) puff( { at.x, 0.8f, at.z }, 14, 9.0f, 0.22f, { 255, 225, 150, 255 }, { 255, 90, 10, 0 }, 0.5f, T_SPARK, true );
                break;
            }
            if ( e.m_kind == 1 )
            {
                // Oak in splinters, a brass handle, lilies.
                puff( { at.x, 0.8f, at.z }, 22, 9.0f, 0.34f, { 122, 72, 38, 255 }, { 90, 52, 30, 0 }, 1.1f, T_CHIP, false );
                puff( { at.x, 0.8f, at.z }, 8, 6.0f, 0.2f, { 236, 232, 222, 255 }, { 236, 232, 222, 0 }, 1.4f, T_CHIP, false );
                puff( { at.x, 0.5f, at.z }, 6, 3.0f, 1.0f, { 170, 160, 146, 170 }, { 170, 160, 146, 0 }, 1.2f, T_SMOKE, false );
                break;
            }
            puff( { at.x, 0.4f, at.z }, 3, 1.5f, 0.7f, { 180, 176, 170, 140 }, { 180, 176, 170, 0 }, 0.8f, T_SMOKE, false );
            break;
        case EvE::LOOT:
            // Notes in the air.
            if ( e.m_kind != 3 )
                puff( { at.x, 1.2f, at.z }, e.m_kind == 2 ? 60 : e.m_kind == 0 ? 14 : 6, e.m_kind == 2 ? 9.0f : 4.0f, 0.22f, { 110, 190, 120, 255 },
                      { 150, 210, 150, 0 }, 1.8f, T_CHIP, false );
            break;
        case EvE::HARPOON:
            if ( e.m_kind == 1 ) puff( { at.x, 0.9f, at.z }, 10, 8.0f, 0.18f, { 255, 220, 140, 255 }, { 255, 90, 10, 0 }, 0.35f, T_SPARK, true );
            break;
        case EvE::WREATH:
            if ( e.m_kind == 1 || e.m_kind == 3 )
                puff( { at.x, 1.4f, at.z }, 12, 4.0f, 0.2f, { 232, 228, 216, 255 }, { 232, 228, 216, 0 }, 1.0f, T_CHIP, false );   // petals
            break;
        case EvE::ROCKET:
        case EvE::MINE_DROP:
        case EvE::SMOKE:
            puff( { at.x, 0.6f, at.z }, 3, 1.5f, 0.8f, { 180, 176, 170, 160 }, { 180, 176, 170, 0 }, 1.0f, T_SMOKE, false );
            break;
        default: break;
        }
    }
}

void Renderer::Grime::add( Vector3 col, float by )
{
    by *= 1.0f - m_amt;
    m_amt += by;
    float k = clampf( by / std::max( m_amt, 0.02f ) + by * 0.6f, 0.0f, 1.0f );   // the newest lies on top
    m_col = { lerpf( m_col.x, col.x, k ), lerpf( m_col.y, col.y, k ), lerpf( m_col.z, col.z, k ) };
}

void Renderer::grime( const World &w, float dt )
{
    if ( m_grime.size() != w.m_cars.size() ) m_grime.assign( w.m_cars.size(), Grime() );
    if ( !m_venue || w.m_phase == World::PhaseE::COUNTDOWN ) return;
    Vector3 earth = v3( m_venue->m_groundColor );
    float   rain = std::max( m_rainRace, m_venue->m_weather == "rain" || m_venue->m_weather == "storm" ? 1.0f : 0.0f );
    for ( size_t i = 0; i < w.m_cars.size(); ++i )
    {
        const Car &c = w.m_cars[i];
        Grime     &q = m_grime[i];
        if ( c.m_gone || c.m_wrecked || c.m_tow >= 0 ) continue;
        float sp = len( c.m_vel ), go = dt * clampf( sp / 25.0f, 0.0f, 1.5f ) * ( 1.0f + 1.5f * clampf( c.m_skid, 0, 1 ) );
        if ( !c.m_air )
            switch ( c.m_surface )
            {
            case SurfaceE::MUD: q.add( { 0.085f, 0.055f, 0.030f }, go * 0.15f ); break;
            case SurfaceE::SNOW: q.add( { 0.80f, 0.85f, 0.92f }, go * 0.05f ); break;
            case SurfaceE::DIRT:
            case SurfaceE::GRASS: q.add( { earth.x * 0.45f + 0.05f, earth.y * 0.42f + 0.03f, earth.z * 0.38f + 0.015f }, go * ( 0.04f + 0.05f * rain ) ); break;
            case SurfaceE::SAND:
            case SurfaceE::GRAVEL: q.add( { earth.x * 0.75f, earth.y * 0.72f, earth.z * 0.66f }, go * 0.035f ); break;
            case SurfaceE::WATER: q.m_amt = std::max( 0.0f, q.m_amt - go * 0.25f ); break;
            default: break;
            }
        // Water from above washes it off, and what the wheels throw up on a wet road.
        q.m_amt = std::max( 0.0f, q.m_amt - dt * ( 0.022f * rain + ( surfaceLoose( c.m_surface ) ? 0.0f : 0.012f * std::max( m_wet, m_wetRace ) ) ) );
        // Fire on the bonnet blackens it.
        if ( c.m_hp < 0.25f * c.m_maxHp ) q.add( { 0.02f, 0.018f, 0.016f }, dt * 0.05f );
    }
}

void Renderer::scratch( const World &w, int car, Vector2 at, float by )
{
    if ( car < 0 || car >= (int)m_grime.size() || car >= (int)w.m_cars.size() ) return;
    const Car &c = w.m_cars[(size_t)car];
    Vector2    d = sub( at, c.m_pos );
    float      u = dot( d, c.fwd() ) / ( c.m_len * 0.5f ), v = dot( d, c.right() ) / ( c.m_wid * 0.5f );
    int        side = std::fabs( u ) > std::fabs( v ) ? ( u > 0 ? 0 : 2 ) : v > 0 ? 1 : 3;
    float     &s = m_grime[(size_t)car].m_scar[side];
    s = std::min( 1.0f, s + by * ( 1.0f - 0.7f * s ) );
}

void Renderer::dryLine( const World &w, float dt )
{
    m_dryTimer -= dt;
    if ( !m_track || w.m_dried.empty() || m_dryTimer > 0 ) return;
    m_dryTimer = 0.25f;
    // From the ground's lanes (road and shoulders) to the road alone.
    constexpr int        Wide = 24;
    int                  n = (int)m_track->m_s.size();
    std::vector<uint8_t> px( (size_t)( n * Wide ) );
    for ( int i = 0; i < n; ++i )
    {
        const TrackSample &s = m_track->m_s[(size_t)i];
        for ( int k = 0; k < Wide; ++k )
        {
            float lat = ( ( k + 0.5f ) / Wide * 2.0f - 1.0f ) * s.m_half, at = ( lat / ( s.m_half + s.m_shoulder ) * 0.5f + 0.5f ) * World::RutLanes - 0.5f;
            int   a = std::clamp( (int)std::floor( at ), 0, World::RutLanes - 1 ), b = std::min( a + 1, World::RutLanes - 1 );
            float t = clampf( at - a, 0, 1 );
            px[(size_t)( i * Wide + k )] = (uint8_t)lerpf( w.m_dried[(size_t)( i * World::RutLanes + a )], w.m_dried[(size_t)( i * World::RutLanes + b )], t );
        }
    }
    if ( m_dryTex.id )
    {
        UpdateTexture( m_dryTex, px.data() );
        return;
    }
    Image img = { px.data(), Wide, n, 1, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE };
    m_dryTex = LoadTextureFromImage( img );
    SetTextureFilter( m_dryTex, TEXTURE_FILTER_BILINEAR );
    rlTextureParameters( m_dryTex.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_CLAMP );
    rlTextureParameters( m_dryTex.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_REPEAT );
}

void Renderer::update( const World &w, float dt )
{
    m_time += dt;
    ageDebris( w, dt );
    if ( m_track ) pieceEffects( w, dt );
    m_wetRace = w.m_wetness;
    m_rainRace = w.m_rain;
    grime( w, dt );
    dryLine( w, dt );
    m_fogRace = w.m_fogAdd;
    life( w, dt );
    crowdLife( w, dt );
    ventLife( dt );
    smashLife( w, dt );
    funeralLife( w, dt );
    // The ghosts leave a pale mist behind.
    for ( const Ghost &s : m_spirits )
        if ( s.m_on && m_rng.chance( std::min( 1.0f, dt * 24.0f ) ) )
        {
            Particle p;
            p.m_pos = { s.m_pos.x + m_rng.range( -1.0f, 1.0f ), 0.6f, s.m_pos.y + m_rng.range( -1.0f, 1.0f ) };
            p.m_vel = { 0, 1.2f, 0 };
            p.m_size0 = 0.9f;
            p.m_size1 = 1.8f;
            p.m_c0 = { 120, 255, 170, 110 };
            p.m_c1 = { 120, 255, 170, 0 };
            p.m_life = 1.0f;
            p.m_tex = T_SOFT;
            p.m_add = true;
            spawn( p );
        }
    // Broken hydrants spout for a while.
    for ( auto &[at, left] : m_fountains )
    {
        left -= dt;
        if ( left <= 0 ) continue;
        int n = (int)( dt * 60.0f * std::min( 1.0f, left / 3.0f ) ) + 1;
        for ( int k = 0; k < n; ++k )
        {
            Particle p;
            p.m_pos = at;
            p.m_vel = { m_rng.range( -0.8f, 0.8f ), m_rng.range( 7.0f, 10.0f ), m_rng.range( -0.8f, 0.8f ) };
            p.m_rise = -14.0f;
            p.m_size0 = 0.35f;
            p.m_size1 = 0.8f;
            p.m_c0 = { 200, 225, 255, 200 };
            p.m_c1 = { 200, 225, 255, 0 };
            p.m_life = 1.3f;
            p.m_tex = T_SOFT;
            p.m_add = false;
            spawn( p );
        }
    }
    m_fountains.erase( std::remove_if( m_fountains.begin(), m_fountains.end(), []( const auto &f ) { return f.second <= 0; } ),
                       m_fountains.end() );
    bossParticles( w, dt );    // the champions' monsters: fires, fuses (RenderPlaces.cpp)
    placeParticles( w, dt );   // jets, planes' lights, drops from the tunnel's roof (RenderPlaces.cpp)
    // The bells of crossings and bridges, and where a rock is about to land: blinking lights.
    bool blink = std::fmod( w.m_time, 0.9f ) < 0.45f;
    if ( m_track )
        for ( const MoverSpot &mv : m_track->m_movers )
        {
            float amount = 0.0f;
            int   st = mv.m_kind == "rockfall" ? 0 : w.moverState( mv, amount );
            if ( st == 0 || mv.m_kind == "plane" || mv.m_kind == "blast" || mv.m_kind == "blackout" ) continue;
            Color c = mv.m_kind == "train" ? Color{ 255, 40, 30, 255 } : Color{ 255, 160, 30, 255 };
            for ( int side = -1; side <= 1; side += 2 )
            {
                Vector2 p = add( add( mv.m_pos, mul( mv.m_right, side * ( mv.m_half + 1.2f ) ) ),
                                 mul( mv.m_dir, -side * ( mv.m_kind == "train" ? 4.0f : mv.m_len * 0.5f + 3.0f ) ) );
                if ( blink == ( side < 0 ) ) m_glows.push_back( { { p.x, 2.8f, p.y }, c, 9.0f, 3.0f, 0, dt * 1.5f } );
            }
        }
    for ( const Rock &r : w.m_rocks )
        if ( r.m_age < 0 && blink ) m_glows.push_back( { { r.m_pos.x, 0.5f, r.m_pos.y }, { 255, 120, 30, 255 }, 5.0f, 2.0f, 0, dt * 1.5f } );
    // Cars drive through the smoke: it parts before them and is drawn into the wake, curling to both sides.
    struct Stirrer
    {
        Vector2 m_at, m_dir, m_right;
        float   m_speed;
    };
    std::vector<Stirrer> stirrers;
    for ( const Car &c : w.m_cars )
        if ( float sp = len( c.m_vel ); sp > 5.0f && dist2( c.m_pos, m_view.m_focus ) < 6400.0f )
        {
            Vector2 d = mul( c.m_vel, 1.0f / sp );
            stirrers.push_back( { c.m_pos, d, { -d.y, d.x }, std::min( sp, 40.0f ) } );
        }
    for ( Particle &p : m_parts )
    {
        p.m_age += dt;
        if ( p.m_age < 0 ) continue;   // yet to begin
        if ( !p.m_add && p.m_tex == T_SMOKE && p.m_pos.y < 3.0f )
            for ( const Stirrer &q : stirrers )
            {
                Vector2 o = { p.m_pos.x - q.m_at.x, p.m_pos.z - q.m_at.y };
                float   along = o.x * q.m_dir.x + o.y * q.m_dir.y;
                if ( along > 4.0f || along < -6.5f ) continue;
                float   side = o.x * q.m_right.x + o.y * q.m_right.y;
                if ( std::fabs( side ) > 3.2f ) continue;
                float   k = ( 1.0f - std::fabs( side ) / 3.2f ) * dt * q.m_speed, s = side < 0 ? -1.0f : 1.0f;
                float   out = along > 0 ? 1.1f : -0.5f, with = along > 0 ? 0.35f : 0.75f;   // parted in front, drawn in behind
                p.m_vel.x += ( q.m_right.x * s * out + q.m_dir.x * with ) * k;
                p.m_vel.z += ( q.m_right.y * s * out + q.m_dir.y * with ) * k;
                p.m_vel.y += 0.25f * k;
                p.m_spin = clampf( p.m_spin - s * k * 1.4f, -6.0f, 6.0f );
            }
        p.m_vel = Vector3Scale( p.m_vel, std::max( 0.0f, 1.0f - p.m_drag * dt ) );
        p.m_vel.y += p.m_rise * dt;
        p.m_pos = Vector3Add( p.m_pos, Vector3Scale( p.m_vel, dt ) );
        if ( p.m_pos.y < 0.05f && p.m_add )
        {
            p.m_pos.y = 0.05f;
            p.m_vel.y = -p.m_vel.y * 0.3f;
        }
        p.m_rot += p.m_spin * dt;
        if ( p.m_tex == T_CHIP && p.m_pos.y < 0.03f )   // confetti lies where it lands
        {
            p.m_pos.y = 0.03f;
            p.m_vel = { 0, 0, 0 };
            p.m_spin = 0;
        }
    }
    m_parts.erase( std::remove_if( m_parts.begin(), m_parts.end(), []( const Particle &p ) { return p.m_age >= p.m_life; } ), m_parts.end() );
    ageFires( dt );
    for ( GlowLight &l : m_glows ) l.m_age += dt;
    m_glows.erase( std::remove_if( m_glows.begin(), m_glows.end(), []( const GlowLight &l ) { return l.m_age >= l.m_life; } ), m_glows.end() );
    for ( Wave &v : m_waves ) v.m_age += dt;
    m_waves.erase( std::remove_if( m_waves.begin(), m_waves.end(), []( const Wave &v ) { return v.m_age >= v.m_life; } ), m_waves.end() );
    if ( !m_track ) return;
    if ( m_lastWheel.size() != w.m_cars.size() * 2 ) m_lastWheel.assign( w.m_cars.size() * 2, { 1e9f, 1e9f } );
    if ( m_smokeTimer.size() != w.m_cars.size() ) m_smokeTimer.assign( w.m_cars.size(), 0.0f );
    for ( size_t i = 0; i < w.m_cars.size(); ++i )
    {
        const Car &c = w.m_cars[i];
        Vector2    f = c.fwd(), r = c.right();
        bool       loose = surfaceLoose( c.m_surface );
        float      sp = len( c.m_vel );
        // Skid marks and tracks in loose ground.
        for ( int k = 0; k < 2; ++k )
        {
            Vector2 wheel = add( c.m_pos, add( mul( f, -c.m_len * 0.32f ), mul( r, ( k ? 1.0f : -1.0f ) * c.m_wid * 0.4f ) ) );
            Vector2 &last = m_lastWheel[i * 2 + k];
            float    mark = c.m_wrecked || c.m_gone || c.m_y > 0.1f ? 0.0f : std::max( c.m_skid, loose && sp > 1 ? 0.35f : 0.0f );
            if ( mark > 0.12f && last.x < 1e8f )
            {
                float moved = dist2( last, wheel );
                if ( loose && moved > 0.3f * 0.3f )
                {
                    // Into the ground's memory: a stroke, deeper where the wheel slides or spins.
                    if ( moved < 36.0f ) m_digs.push_back( { last, wheel, 0.3f + c.m_wid * 0.05f, 0.16f + 0.3f * clampf( c.m_skid, 0, 1 ) } );
                    last = wheel;
                }
                else if ( !loose && moved > 0.35f * 0.35f )
                {
                    Mark mk;
                    mk.m_a = last;
                    mk.m_b = wheel;
                    mk.m_w = 0.26f;
                    mk.m_alpha = clampf( mark, 0, 1 ) * 0.55f;
                    mk.m_color = { 8, 8, 8, 255 };
                    m_marks[m_markNext] = mk;
                    m_markNext = ( m_markNext + 1 ) % m_marks.size();
                    last = wheel;
                }
            }
            else
                last = mark > 0.12f ? wheel : Vector2{ 1e9f, 1e9f };
        }
        // The slipstream: thin streaks of air rushing past the car in the tow.
        if ( c.m_draft > 0.3f && !c.m_wrecked && m_rng.chance( std::min( 1.0f, dt * 34.0f * c.m_draft ) ) )
        {
            float    side = ( m_rng.chance( 0.5f ) ? 1.0f : -1.0f ) * c.m_wid * m_rng.range( 0.55f, 0.95f );
            Vector2  at = add( c.m_pos, add( mul( f, c.m_len * m_rng.range( 0.2f, 1.1f ) ), mul( r, side ) ) );
            Particle p;
            p.m_pos = { at.x, m_rng.range( 0.7f, 1.4f ), at.y };
            p.m_vel = { c.m_vel.x * 0.45f, 0, c.m_vel.y * 0.45f };
            p.m_size0 = 1.5f;
            p.m_size1 = 1.1f;
            p.m_c0 = { 215, 230, 255, (unsigned char)( 90 * c.m_draft ) };
            p.m_c1 = { 215, 230, 255, 0 };
            p.m_life = 0.28f;
            p.m_tex = T_STREAK;
            // The streak lies along the way it goes, seen from above (the picture's right is the world's x).
            p.m_rot = std::atan2( -c.m_vel.y, c.m_vel.x );
            p.m_boost = 1.0f;
            spawn( p );
        }
        // Smoke from tyres, dust from loose ground, smoke and fire from damage.
        float &st = m_smokeTimer[i];
        st -= dt;
        if ( st > 0 ) continue;
        st = m_quality == 0 ? 0.07f : 0.04f;
        float hp = c.m_maxHp > 0 ? c.m_hp / c.m_maxHp : 1.0f;
        Vector3 rear = { c.m_pos.x - f.x * c.m_len * 0.4f, 0.4f, c.m_pos.y - f.y * c.m_len * 0.4f };
        // A trail, not a string of beads: anywhere on the way since the last one, under one wheel or the other.
        auto behind = [&]() {
            float back = m_rng.range( 0.0f, sp * st ), side = m_rng.range( -0.7f, 0.7f );
            return Vector3{ rear.x - c.m_vel.x / std::max( sp, 1.0f ) * back - f.y * side, m_rng.range( 0.3f, 0.7f ), rear.z - c.m_vel.y / std::max( sp, 1.0f ) * back + f.x * side };
        };
        int thick = m_quality > 0 && sp > 18.0f ? 2 : 1;
        if ( c.m_skid > 0.4f && !loose && sp > 5 )
            for ( int n = 0; n < thick; ++n ) puff( behind(), 1, 1.5f, 1.0f, { 200, 200, 200, 110 }, { 220, 220, 220, 0 }, 1.2f, T_SMOKE, false );
        if ( loose && sp > 8 )
        {
            Color d = c.m_surface == SurfaceE::SNOW ? Color{ 240, 244, 255, 130 } : m_venue ? m_venue->m_groundColor : Color{ 140, 120, 90, 130 };
            d.a = 120;
            for ( int n = 0; n < thick; ++n ) puff( behind(), 1, 2.0f, 1.2f, d, { d.r, d.g, d.b, 0 }, 1.0f, T_SMOKE, false );
        }
        // A wet road: the wheels throw a mist up behind them (none on the line that has dried).
        float water = loose || c.m_air || m_track->m_arena ? 0.0f : std::max( m_wet, w.wetAt( c.m_hint, c.m_lat ) );
        if ( water > 0.3f && sp > 12.0f )
        {
            unsigned char a = (unsigned char)( 95 * water * clampf( ( sp - 12.0f ) / 25.0f, 0.2f, 1.0f ) );
            for ( int n = 0; n < thick; ++n ) puff( behind(), 1, 1.6f, 1.3f, { 196, 208, 222, a }, { 210, 220, 232, 0 }, 0.7f, T_SMOKE, false );
        }
        Vector3 hood = { c.m_pos.x + f.x * c.m_len * 0.25f, 1.0f, c.m_pos.y + f.y * c.m_len * 0.25f };
        float   since = m_rng.range( 0.0f, st );
        Vector3 plume = { hood.x - c.m_vel.x * since, 1.0f + since * 2.0f, hood.z - c.m_vel.y * since };
        if ( c.m_wrecked )
        {
            if ( c.m_wreckTime < 25.0f )
            {
                // Tongues of flame, yellow at the foot and red where they tear off, a column of smoke over them.
                float ox = m_rng.range( -0.7f, 0.7f ), oz = m_rng.range( -0.7f, 0.7f );
                puff( { c.m_pos.x + ox, 0.9f, c.m_pos.y + oz }, 1, 1.2f, 1.0f, { 255, 190, 90, 255 }, { 255, 50, 8, 0 }, 0.55f, T_FLAME, true );
                puff( { c.m_pos.x + ox, 2.0f, c.m_pos.y + oz }, 1, 0.9f, 1.5f, { 46, 42, 39, 210 }, { 74, 70, 66, 0 }, m_quality == 0 ? 2.4f : 3.4f, T_SMOKE, false );
            }
        }
        else if ( hp < 0.25f )
        {
            puff( hood, 1, 1.0f, 0.75f, { 255, 170, 70, 255 }, { 255, 60, 10, 0 }, 0.35f, T_FLAME, true );
            Vector3 &fv = m_parts.back().m_vel;   // the flames stay with the car, torn back by the wind
            fv = { fv.x + c.m_vel.x * 0.8f, fv.y + 1.0f, fv.z + c.m_vel.y * 0.8f };
            puff( plume, thick, 1.0f, 1.0f, { 40, 37, 34, 180 }, { 60, 57, 54, 0 }, 1.8f, T_SMOKE, false );
        }
        else if ( hp < 0.5f )
            puff( plume, thick, 1.0f, 1.0f, { 120, 120, 120, 110 }, { 140, 140, 140, 0 }, 1.4f, T_SMOKE, false );
        if ( c.m_nitroTime > 0 )
        {
            Particle p;
            p.m_pos = { rear.x - f.x * 0.6f, 0.5f, rear.z - f.y * 0.6f };
            p.m_vel = { -f.x * 6 + c.m_vel.x, 0, -f.y * 6 + c.m_vel.y };
            p.m_size0 = 0.8f;
            p.m_size1 = 0.2f;
            p.m_c0 = { 140, 190, 255, 255 };
            p.m_c1 = { 60, 80, 255, 0 };
            p.m_life = 0.15f;
            p.m_tex = T_FLAME;
            p.m_rot = std::atan2( f.x, f.y ) + m_rng.range( -0.12f, 0.12f );   // backwards
            p.m_boost = 3.0f;
            spawn( p );
        }
        if ( c.m_wheelOff >= 0 && !c.m_wrecked && !c.m_air && sp > 3.0f )
        {
            // The bare hub grinds over the road.
            Vector2 hub = add( c.m_pos, add( mul( f, c.m_len * ( c.m_wheelOff < 2 ? 0.32f : -0.32f ) ), mul( c.right(), c.m_wid * ( c.m_wheelOff & 1 ? 0.42f : -0.42f ) ) ) );
            if ( surfaceLoose( c.m_surface ) ) m_digs.push_back( { sub( hub, mul( c.m_vel, st ) ), hub, 0.35f, 0.5f } );
            else
            {
                size_t from = m_parts.size();
                puff( { hub.x, 0.15f, hub.y }, m_quality == 0 ? 3 : 6, 5.0f, 0.3f, { 255, 225, 150, 255 }, { 255, 90, 10, 0 }, 0.4f, T_SPARK, true );
                for ( size_t k = std::min( from, m_parts.size() ); k < m_parts.size(); ++k )
                {
                    m_parts[k].m_vel.x += c.m_vel.x * 0.45f;
                    m_parts[k].m_vel.z += c.m_vel.y * 0.45f;
                }
                if ( m_rng.chance( 0.3f ) ) m_glows.push_back( { { hub.x, 0.4f, hub.y }, { 255, 180, 90, 255 }, 5.0f, 1.6f, 0, 0.08f } );
            }
        }
        if ( c.m_scrape > 0.5f )
            puff( { c.m_pos.x, 0.6f, c.m_pos.y }, 2, 6.0f, 0.25f, { 255, 220, 140, 255 }, { 255, 90, 10, 0 }, 0.3f, T_SPARK, true );
    }
    // Flames from the flamethrowers.
    for ( const Bullet &b : w.m_bullets )
        if ( b.m_kind == 1 && m_rng.chance( 0.5f ) )
        {
            Particle p;
            p.m_pos = { b.m_pos.x, 0.9f, b.m_pos.y };
            p.m_vel = { b.m_vel.x * 0.3f, 1.0f, b.m_vel.y * 0.3f };
            p.m_size0 = 0.5f + b.m_age * 3.0f;
            p.m_size1 = 1.5f;
            p.m_c0 = { 255, 200, 90, 255 };
            p.m_c1 = { 255, 50, 10, 0 };
            p.m_life = 0.25f;
            p.m_tex = T_FLAME;
            p.m_rot = std::atan2( -b.m_vel.x, -b.m_vel.y ) + m_rng.range( -0.3f, 0.3f );
            p.m_boost = 2.5f;
            spawn( p );
        }
    // Rocket trails.
    for ( const Rocket &r : w.m_rockets )
    {
        if ( r.m_kind != FrontE::ROCKET ) continue;
        Vector2 back = sub( r.m_pos, mul( headingDir( r.m_head ), 0.6f + m_rng.range( 0.0f, 1.0f ) ) );
        puff( { back.x, 0.9f, back.y }, 1, 0.5f, 0.5f, { 200, 196, 190, 160 }, { 200, 196, 190, 0 }, 0.9f, T_SMOKE, false );
        puff( { back.x, 0.9f, back.y }, 1, 0.5f, 0.4f, { 255, 200, 100, 255 }, { 255, 80, 10, 0 }, 0.1f, T_FLARE, true );
    }
    // Smoke clouds.
    for ( const Hazard &h : w.m_hazards )
        if ( h.m_kind == Hazard::SMOKE && m_rng.chance( 0.25f ) )
        {
            float   a = m_rng.range( 0, 6.28f ), d = m_rng.range( 0, h.m_r * 0.8f );
            Vector3 p = { h.m_pos.x + std::cos( a ) * d, 0.8f, h.m_pos.y + std::sin( a ) * d };
            puff( p, 1, 0.6f, 2.5f, { 190, 190, 196, 200 }, { 200, 200, 206, 0 }, 3.0f, T_SMOKE, false );
        }
    // Weather.
    if ( m_venue )
    {
        std::string we = m_venue->m_weather;
        if ( m_rainRace > 0.02f && we != "storm" ) we = "rain";
        Vector2 f = m_view.m_focus;
        float   area = m_view.m_height * 0.9f;
        int     n = 0;
        if ( we == "rain" || we == "storm" )
            n = (int)std::ceil( ( m_quality == 0 ? 6 : 14 ) * ( m_venue->m_weather == "rain" || m_venue->m_weather == "storm" ? 1.0f : m_rainRace ) );
        else if ( we == "snow" ) n = m_quality == 0 ? 3 : 6;
        else if ( we == "dust" || we == "fog" ) n = m_rng.chance( 0.3f ) ? 1 : 0;
        for ( int k = 0; k < n; ++k )
        {
            Particle p;
            p.m_pos = { f.x + m_rng.range( -area, area ), m_rng.range( 8, 20 ), f.y + m_rng.range( -area, area * 0.6f ) };
            if ( we == "rain" || we == "storm" )
            {
                p.m_vel = { 2.0f, -28.0f, 4.0f };
                p.m_size0 = p.m_size1 = 0.35f;
                p.m_c0 = p.m_c1 = { 170, 190, 220, 110 };
                p.m_life = p.m_pos.y / 28.0f;
                p.m_tex = T_DROP;
                p.m_add = true;
                p.m_boost = 0.8f;
            }
            else if ( we == "snow" )
            {
                p.m_vel = { m_rng.range( -1.5f, 1.5f ), -3.0f, m_rng.range( -1.0f, 1.0f ) };
                p.m_size0 = p.m_size1 = 0.18f;
                p.m_c0 = p.m_c1 = { 250, 252, 255, 230 };
                p.m_life = p.m_pos.y / 3.0f;
                p.m_tex = T_SOFT;
                p.m_add = false;
            }
            else
            {
                p.m_pos.y = m_rng.range( 0.5f, 3.0f );
                p.m_vel = { m_rng.range( 1.0f, 3.0f ), 0.1f, m_rng.range( -0.5f, 0.5f ) };
                p.m_size0 = 6.0f;
                p.m_size1 = 9.0f;
                Color fc = mixColor( m_venue->m_fog, WHITE, 0.6f );   // the lamps light it (Fire.cpp)
                p.m_c0 = { fc.r, fc.g, fc.b, 0 };
                p.m_c1 = { fc.r, fc.g, fc.b, 0 };
                p.m_c0.a = 60;
                p.m_life = 5.0f;
                p.m_tex = T_SMOKE;
                p.m_add = false;
            }
            spawn( p );
        }
    }
    sky( w, dt );   // lightning and what flies over the track (RenderLook.cpp)
}

// ---------------------------------------------------------------------------------------------------- drawing

void Renderer::lights( const World &w )
{
    m_frameLights.clear();
    m_frameColors.clear();
    m_spotPos.clear();
    m_spotDir.clear();
    m_spotCol.clear();
    m_spotCar.clear();
    m_fireLight = -1;
    float strongest = 5.0f;   // a lamp's worth is none: only explosions and burning wrecks throw shadows
    int  maxLights = m_quality == 0 ? 10 : m_quality == 1 ? 18 : MaxLights;
    auto light = [&]( Vector3 p, Color c, float r, float power ) {
        if ( (int)m_frameLights.size() >= maxLights ) return;
        m_frameLights.push_back( { p.x, p.y, p.z, r } );
        m_frameColors.push_back( { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, power } );
    };
    for ( const GlowLight &l : m_glows )
    {
        float f = 1.0f - l.m_age / l.m_life;
        float worth = l.m_radius * l.m_power * f;
        if ( m_lampFire && m_dark && worth > strongest * 4.0f && dist2( { l.m_pos.x, l.m_pos.z }, m_view.m_focus ) < 90.0f * 90.0f )
        {
            strongest = worth * 0.25f;
            m_fireLight = (int)m_frameLights.size();
        }
        light( l.m_pos, l.m_color, l.m_radius, l.m_power * f );
    }
    // Burning wrecks.
    float burning = 1e9f;
    for ( const Car &c : w.m_cars )
        if ( c.m_wrecked && c.m_wreckTime < 25.0f )
        {
            // The nearest burning wreck throws shadows when nothing just blew up.
            float d2 = dist2( c.m_pos, m_view.m_focus );
            if ( m_lampFire && m_dark && strongest <= 5.0f && ( m_fireLight < 0 || d2 < burning ) && d2 < 70.0f * 70.0f )
            {
                burning = d2;
                m_fireLight = (int)m_frameLights.size();
            }
            light( { c.m_pos.x, 2.0f, c.m_pos.y }, { 255, 130, 40, 255 }, 14.0f, 1.6f + 0.5f * std::sin( m_time * 17 + c.m_pos.x ) );
        }
    // At night the cars' own lights (beacons, light bars, candles) shine, blinking now and then.
    if ( m_dark )
        for ( const Car &c : w.m_cars )
        {
            if ( c.m_wrecked || dist2( c.m_pos, m_view.m_focus ) > 70.0f * 70.0f ) continue;
            const ModelMesh &m = g.m_forge.get( g_data, c.model(), c.m_setup.m_paint );
            Matrix           xf = place( c.m_pos, c.m_head );
            int              n = 0;
            for ( const LightSpot &l : m.m_lights )
            {
                if ( n++ >= 2 ) break;
                float blink = 0.6f + 0.4f * std::sin( m_time * 9.0f + l.m_pos.x * 3.0f );
                light( Vector3Transform( l.m_pos, xf ), l.m_color, 7.0f, 1.3f * blink * m_night );
            }
        }
    placeLights( w );   // planes, trains in the tunnel, the power cut, the ice (RenderPlaces.cpp)
    // The lamps nearest to where the camera looks.
    if ( m_dark )
    {
        Vector2 f = m_view.m_focus;
        float   reach = m_view.m_height * 1.1f;
        std::vector<std::pair<float, int>> near;
        for ( size_t i = 0; i < m_lamps.size(); ++i )
        {
            float d = dist2( { m_lamps[i].m_pos.x, m_lamps[i].m_pos.z }, f );
            if ( d < reach * reach ) near.push_back( { d, (int)i } );
        }
        std::sort( near.begin(), near.end() );
        for ( auto &[d, i] : near )
            if ( float on = lampOn( 0.3f + 0.35f * std::fmod( std::fabs( m_lamps[i].m_pos.x * 0.37f + m_lamps[i].m_pos.z * 0.71f ), 1.0f ) ); on > 0 )
                if ( m_lightsOut < 0.97f ) light( m_lamps[i].m_pos, m_lamps[i].m_color, m_lamps[i].m_radius, m_lamps[i].m_power * on * ( 1.0f - m_lightsOut ) );
        // Headlights: those near the view first, whoever drives there (the nearest throw shadows).
        std::vector<std::pair<float, int>> lit;
        for ( size_t i = 0; i < w.m_cars.size(); ++i )
            lit.push_back( { w.m_cars[i].m_setup.m_human ? -1.0f : dist2( w.m_cars[i].m_pos, m_view.m_focus ), (int)i } );
        std::sort( lit.begin(), lit.end() );
        for ( auto &[away, who] : lit )
        {
            const Car &c = w.m_cars[(size_t)who];
            float on = lampOn( 0.2f + 0.04f * (float)( who % 5 ) );
            if ( c.m_wrecked || c.m_tip || on <= 0 || (int)m_spotPos.size() >= MaxSpots ) continue;
            Vector2 fw = c.fwd();
            Vector2 at = add( c.m_pos, mul( fw, c.m_len * 0.45f ) );
            Vector3 dir = Vector3Normalize( { fw.x, -0.22f, fw.y } );
            m_spotPos.push_back( { at.x, 1.0f + c.m_y, at.y, 48.0f } );
            m_spotDir.push_back( { dir.x, dir.y, dir.z, std::cos( 26.0f * Deg ) } );
            m_spotCol.push_back( { 1.0f, 0.93f, 0.8f, 3.5f * on * ( 0.55f + 0.45f * m_night ) } );
            m_spotCar.push_back( who );
        }
    }
    // The pickups glow a little.
    for ( const Pickup &p : w.m_pickups )
        if ( p.m_respawn <= 0 && dist2( p.m_pos, m_view.m_focus ) < 2500 )
            light( { p.m_pos.x, 1.2f, p.m_pos.y }, p.m_kind == "cash" ? Color{ 90, 255, 120, 255 } : Color{ 255, 200, 90, 255 }, 5.0f, 0.8f );
    if ( m_fireLight >= (int)m_frameLights.size() ) m_fireLight = -1;
    skyLights( w );   // the news helicopter's searchlight at night (RenderLook.cpp)
}

void Renderer::setLookUniforms()
{
    const VenueDef *v = m_venue;
    Color sun = v ? v->m_sunColor : Color{ 255, 244, 220, 255 };
    float sunP = v ? v->m_sunPower : 1.0f;
    Color amb = v ? v->m_ambient : Color{ 90, 100, 120, 255 };
    float ambP = ( v ? v->m_ambientPower : 0.6f ) * ( 1.0f - 0.6f * m_lightsOut );
    Color fog = v ? v->m_fog : Color{ 120, 130, 140, 255 };
    float fogD = v ? v->m_fogDensity : 0.004f;
    for ( Shader s : { g.m_lit, g.m_surface, g.m_smoke, g.m_crowd, g.m_plants } )
    {
        setVec3( s, "sunDir", m_sunDir );
        setVec3( s, "sunColor", v3( sun, sunP * 1.6f ) );
        setVec3( s, "ambient", v3( amb, ambP * 1.3f ) );
        setVec3( s, "camPos", m_cam.position );
        // A lightning flash lights the haze as well: the sky over the track.
        setVec3( s, "fogColor", Vector3Add( v3( fog ), Vector3Scale( { 0.45f, 0.5f, 0.65f }, m_flash ) ) );
        setFloat( s, "fogDensity", fogD + m_fogRace );
        setVec2( s, "focus", m_view.m_focus );
        int lc = (int)m_frameLights.size(), sc = (int)m_spotPos.size();
        setInt( s, "lightCount", lc );
        if ( lc )
        {
            SetShaderValueV( s, uniformAt( s, "lightPos" ), m_frameLights.data(), SHADER_UNIFORM_VEC4, lc );
            SetShaderValueV( s, uniformAt( s, "lightCol" ), m_frameColors.data(), SHADER_UNIFORM_VEC4, lc );
        }
        setInt( s, "spotCount", sc );
        if ( sc )
        {
            SetShaderValueV( s, uniformAt( s, "spotPos" ), m_spotPos.data(), SHADER_UNIFORM_VEC4, sc );
            SetShaderValueV( s, uniformAt( s, "spotDir" ), m_spotDir.data(), SHADER_UNIFORM_VEC4, sc );
            SetShaderValueV( s, uniformAt( s, "spotCol" ), m_spotCol.data(), SHADER_UNIFORM_VEC4, sc );
        }
        SetShaderValueMatrix( s, uniformAt( s, "lightVP" ), m_lightVP );
        setFloat( s, "shadowOn", 1.0f );
        setFloat( s, "flash", m_flash );
        rlEnableShader( s.id );
        rlSetUniformMatrices( uniformAt( s, "lampVP" ), m_lampVP, LampTiles );
        SetShaderValueV( s, uniformAt( s, "lampOn" ), m_lampOn, SHADER_UNIFORM_FLOAT, LampTiles );
        setInt( s, "fireLight", m_fireLight >= 0 && m_lampOn[8] > 0 ? m_fireLight : -1 );
        setFloat( s, "lampTexel", 1.0f / ( m_lampTile * m_lampCols ) );
        float rk[4] = { m_rutRect.x, m_rutRect.y, 1.0f / m_rutRect.width, 1.0f / std::max( 1, m_ruts.texture.width ) };
        SetShaderValue( s, uniformAt( s, "rutK" ), rk, SHADER_UNIFORM_VEC4 );
        int slot = 10;
        SetShaderValue( s, uniformAt( s, "shadowMap" ), &slot, SHADER_UNIFORM_INT );
        setContactUniforms( s, s.id == g.m_lit.id ? 0.8f : 0.0f );
        setSpillUniforms( s );
    }
    setVec3( g.m_surface, "lineColor", v3( v ? v->m_lineColor : Color{ 210, 210, 190, 255 } ) );
    setVec3( g.m_surface, "groundA", v3( v ? v->m_groundColor : Color{ 60, 80, 50, 255 } ) );
    setVec3( g.m_surface, "groundB", v3( v ? v->m_groundColor2 : Color{ 80, 70, 50, 255 } ) );
    setFloat( g.m_surface, "wet", std::max( m_wet, m_wetRace ) );
    setFloat( g.m_surface, "dryK", m_dryTex.id && m_wetRace > m_wet ? 1.0f : 0.0f );
    setFloat( g.m_surface, "time", m_time );
    {
        static const char *styles[] = { "", "junkyard", "desert", "cemetery", "docks", "pass", "swamp", "refinery", "downtown",
                                         "fairground", "proving", "estate", "metro", "lake", "airport" };
        float style = 0;
        for ( int k = 1; k < 15; ++k )
            if ( v && v->m_name == styles[k] ) style = (float)k;
        setFloat( g.m_surface, "landStyle", style );
        setFloat( g.m_plants, "landStyle", style );
        int ic = v ? (int)m_iceAt.size() : 0;
        setInt( g.m_surface, "iceCount", ic );
        if ( ic ) SetShaderValueV( g.m_surface, uniformAt( g.m_surface, "iceAt" ), m_iceAt.data(), SHADER_UNIFORM_VEC4, ic );
    }
    paintUniforms();
    setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    setFloat( g.m_lit, "seconds", std::fmod( m_time, 600.0f ) );
    setFloat( g.m_lit, "emitBoost", ( 2.0f + m_night ) * ( 1.0f - 0.9f * m_lightsOut ) );
    setFloat( g.m_lit, "specular", 0.25f );
}

void Renderer::paintUniforms()
{
    // What paint, glass and the wet road mirror (docs/DESIGN.md "Paint, glass and the wet road").
    const VenueDef *v = m_venue;
    setInt( g.m_lit, "partLost", 0 );
    setInt( g.m_lit, "partOnly", 0 );
    setFloat( g.m_lit, "gloss", PropGloss );
    Vector3 sky = v ? Vector3Scale( v3( v->m_ambient ), 1.1f + v->m_ambientPower ) : Vector3{ 0.5f, 0.55f, 0.65f };
    Vector3 side = v ? Vector3Scale( v3( v->m_groundColor ), lerpf( 0.7f, 0.25f, m_night ) ) : Vector3{ 0.12f, 0.12f, 0.14f };
    Vector3 lampA = { 0.9f, 0.88f, 0.82f }, lampB = lampA;
    Vector4 way = { 0.8f, 0.6f, 24.0f, 14.0f };   // by day: broad soft clouds
    if ( v && m_night > 0.5f )
    {
        // By night: the lamps' own colour in narrow bars; downtown's neon, the fair's coloured bulbs.
        Color c = m_lamps.empty() ? Color{ 255, 220, 170, 255 } : m_lamps[0].m_color;
        lampA = v3( c, 1.5f );
        lampB = Vector3Scale( lampA, 0.55f );
        way = { 0.8f, 0.6f, 13.0f, 34.0f };
        if ( v->m_name == "downtown" ) lampA = { 1.3f, 0.2f, 1.0f }, lampB = { 0.12f, 0.95f, 1.25f };
        if ( v->m_name == "fairground" ) lampA = { 1.7f, 1.1f, 0.35f }, lampB = { 1.5f, 0.3f, 0.45f };
        if ( v->m_name == "cemetery" || v->m_name == "estate" ) lampA = { 0.75f, 0.85f, 1.15f }, lampB = { 0.3f, 0.35f, 0.5f };
    }
    else if ( v )
    {
        sky = Vector3Scale( sky, 0.62f );
        side = Vector3Scale( side, 0.5f );
        lampA = lampB = Vector3Scale( v3( v->m_sunColor ), 0.35f + 0.25f * v->m_sunPower );
    }
    float rain = clampf( std::max( m_rainRace, m_wet ), 0.0f, 1.0f );
    for ( Shader s : { g.m_lit, g.m_surface } )
    {
        setVec3( s, "envTop", sky );
        setVec3( s, "envSide", side );
        setVec4( s, "waterK", { std::fmod( m_time, 600.0f ), clampf( m_windBase + m_rainRace * 0.35f, 0.0f, 1.0f ), rain, m_bloom.empty() ? 0.0f : lerpf( 0.35f, 0.9f, m_night ) } );
        setInt( s, "wakeCount", 0 );
        setInt( s, "reflMap", 12 );
    }
    setVec3( g.m_lit, "envLampA", lampA );
    setVec3( g.m_lit, "envLampB", lampB );
    setVec4( g.m_lit, "envWay", way );
    // The road: how wet, the last picture's bright parts, what is painted on it.
    float wet = v ? std::max( m_wet, m_wetRace ) : 0.0f;
    for ( Shader s : { g.m_lit, g.m_surface } )
        setVec4( s, "reflK", { m_bloom.empty() ? 0.0f : wet * lerpf( 0.45f, 1.0f, m_night ), 1.0f / std::max( 1, m_hdr.texture.width ),
                               1.0f / std::max( 1, m_hdr.texture.height ), 0.17f } );
    bool race = m_track && !m_track->m_arena && v;
    setVec4( g.m_surface, "roadK", { m_track ? m_track->m_length : 0.0f, race ? 8.0f : 0.0f, v ? 0.34f : 0.0f, 0.4f } );
    Vector4 at[4] = {}, row[4] = {};
    for ( size_t i = 0; i < m_roadAds.size() && i < 4 && v; ++i )
    {
        const RoadAd &a = m_roadAds[i];
        at[i] = { a.m_s, a.m_len, a.m_lat, a.m_wid };
        row[i] = { a.m_row * 0.25f, 0.25f, (float)a.m_up, m_paintTex.id ? 1.0f : 0.0f };
    }
    SetShaderValueV( g.m_surface, uniformAt( g.m_surface, "adAt" ), at, SHADER_UNIFORM_VEC4, 4 );
    SetShaderValueV( g.m_surface, uniformAt( g.m_surface, "adRow" ), row, SHADER_UNIFORM_VEC4, 4 );
    std::array<Vector4, 2> mouths = v ? mouthsOf( m_track ) : std::array<Vector4, 2>{};
    SetShaderValueV( g.m_surface, uniformAt( g.m_surface, "mouth" ), mouths.data(), SHADER_UNIFORM_VEC4, 2 );
    VenueDef::Wear wear = v ? v->m_wear : VenueDef::Wear();
    SurfaceE       sh = v ? v->m_shoulder : SurfaceE::GRAVEL;
    setVec3( g.m_surface, "edgeCol", v3( surfaceColor( sh, v, 1 ) ) );
    setVec4( g.m_surface, "edgeK", { (float)sh, wear.m_drift, wear.m_kerb == 1 && race ? 1.0f : 0.0f, wear.m_worn } );
    setVec4( g.m_surface, "drains", { wear.m_covers, wear.m_gullies, wear.m_seals, 0.0f } );
    int paint = 13;
    SetShaderValue( g.m_surface, uniformAt( g.m_surface, "paintMap" ), &paint, SHADER_UNIFORM_INT );
    if ( !m_bloom.empty() )
    {
        rlActiveTextureSlot( 12 );
        rlEnableTexture( m_bloom[0].texture.id );
    }
    if ( m_paintTex.id )
    {
        rlActiveTextureSlot( 13 );
        rlEnableTexture( m_paintTex.texture.id );
    }
    rlActiveTextureSlot( 0 );
}

void Renderer::placeRoadAds()
{
    // Up to four painted words on the lap's straights, each lying so that it reads upright on the screen: along an
    // east-west road, across a north-south one. The first is the track's name, behind the line.
    m_roadAds.clear();
    if ( !m_track || m_track->m_arena ) return;
    const Track &t = *m_track;
    int          n = (int)t.m_s.size(), wins = (int)( 34.0f / t.m_step );
    float        last = -1e9f, apart = std::max( 120.0f, t.m_length / 4.6f );
    int          row = 0;
    for ( int i = (int)( 9.0f / t.m_step ); i + wins < n - (int)( 60.0f / t.m_step ) && m_roadAds.size() < 4; ++i )
    {
        const TrackSample &a = t.m_s[(size_t)i], &m = t.m_s[(size_t)( i + wins / 2 )];
        if ( a.m_s - last < apart ) continue;
        if ( a.m_s > 24.0f && row == 0 ) row = 1;   // no room behind the line: no name
        if ( a.m_s > 24.0f && a.m_s < 50.0f ) continue;
        bool ok = (int)a.m_surface <= 2 && !a.m_bridge;
        for ( int k = 0; k <= wins && ok; k += 2 )
        {
            const TrackSample &q = t.m_s[(size_t)( i + k )];
            ok = std::fabs( q.m_curv ) < 0.0012f && q.m_surface == a.m_surface && !q.m_bridge;
        }
        for ( const MoverSpot &mv : t.m_movers ) ok = ok && ( mv.m_kind == "blackout" || std::fabs( t.delta( mv.m_s, m.m_s ) ) > mv.m_len * 0.5f + 26.0f );
        for ( const RampSpot &rp : t.m_ramps ) ok = ok && std::fabs( t.delta( rp.m_s, m.m_s ) ) > 26.0f;
        if ( !ok ) continue;
        Vector2 d = m.m_dir;
        RoadAd  ad;
        ad.m_row = row;
        row = row == 3 ? 1 : row + 1;
        if ( std::fabs( d.x ) > std::fabs( d.y ) )
        {
            ad.m_up = d.x > 0 ? 0 : 1;
            ad.m_wid = std::min( 5.6f, m.m_half * 0.9f );
            ad.m_len = ad.m_wid * 5.0f;
        }
        else
        {
            ad.m_up = d.y < 0 ? 2 : 3;
            ad.m_wid = m.m_half * 1.7f;
            ad.m_len = ad.m_wid / 5.0f;
        }
        ad.m_s = m.m_s - ad.m_len * 0.5f;
        ad.m_lat = 0.0f;
        m_roadAds.push_back( ad );
        last = a.m_s;
    }
}

void Renderer::buildPaint()
{
    // Four rows of 1280 x 256, white on black: what is painted on the road.
    if ( m_paintTex.id ) UnloadRenderTexture( m_paintTex );
    m_paintTex = LoadRenderTexture( 1280, 1024 );
    // The track's name (behind the line), what the place says, the player's own, one of the house.
    std::string own = !m_sticker.empty() ? m_sticker : !m_slogan.empty() ? m_slogan : "REST IN SPEED";
    std::string rows[4] = { titleOf( m_track ), sayOf( m_track, m_venue ), own, "GRAVES & SONS" };
    BeginTextureMode( m_paintTex );
    ClearBackground( BLACK );
    Font f = ui::font();
    if ( !f.texture.id ) f = GetFontDefault();
    for ( int k = 0; k < 4; ++k )
    {
        float   y0 = k * 256.0f, size = 190;
        Vector2 m = MeasureTextEx( f, rows[k].c_str(), size, 0 );
        while ( m.x > 1180 && size > 40 )
        {
            size -= 5;
            m = MeasureTextEx( f, rows[k].c_str(), size, 0 );
        }
        DrawTextEx( f, rows[k].c_str(), { 640 - m.x * 0.5f, y0 + 128 - m.y * 0.5f }, size, 0, WHITE );
        // A bar above and below, as wide as the words.
        DrawRectangleRec( { 640 - m.x * 0.5f, y0 + 16, m.x, 9 }, WHITE );
        DrawRectangleRec( { 640 - m.x * 0.5f, y0 + 231, m.x, 9 }, WHITE );
    }
    EndTextureMode();
    GenTextureMipmaps( &m_paintTex.texture );
    SetTextureFilter( m_paintTex.texture, TEXTURE_FILTER_TRILINEAR );
}

void Renderer::shadowPass( const World &w )
{
    Vector3  focus = { m_view.m_focus.x, 0, m_view.m_focus.y };
    float    R = m_view.m_height * 0.95f;
    Camera3D lc = {};
    lc.position = Vector3Subtract( focus, Vector3Scale( m_sunDir, 150.0f ) );
    lc.target = focus;
    lc.up = std::fabs( m_sunDir.y ) > 0.98f ? Vector3{ 0, 0, -1 } : Vector3{ 0, 1, 0 };
    lc.fovy = 2 * R;
    lc.projection = CAMERA_ORTHOGRAPHIC;
    BeginTextureMode( m_shadow );
    rlViewport( 0, 0, m_shadowSize, m_shadowSize );
    ClearBackground( WHITE );
    rlSetClipPlanes( 1.0, 400.0 );   // before BeginMode3D: it builds the projection from them
    BeginMode3D( lc );
    m_lightVP = MatrixMultiply( rlGetMatrixModelview(), rlGetMatrixProjection() );
    // Only what stands in the sun's picture and may throw its shadow into the camera's.
    sight().off();
    sight().add( m_lightVP );
    sight().add( MatrixMultiply( GetCameraMatrix( m_cam ), MatrixPerspective( m_cam.fovy * Deg, (double)m_hdr.texture.width / m_hdr.texture.height, 1.0, 1200.0 ) ), m_sunDir );
    rlDisableBackfaceCulling();
    drawScene( w, true );
    drawFlyer( true );   // the airship's or the helicopter's shadow (RenderLook.cpp)
    sight().off();
    EndMode3D();
    EndTextureMode();
    rlSetClipPlanes( RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR );
}

void Renderer::digRuts()
{
    if ( m_digs.empty() || !m_ruts.id ) return;
    BeginTextureMode( m_ruts );
    BeginBlendMode( BLEND_ADDITIVE );
    rlDisableBackfaceCulling();
    float k = m_ruts.texture.width / m_rutRect.width;
    auto  px = [&]( Vector2 p ) { return Vector2{ ( p.x - m_rutRect.x ) * k, ( p.y - m_rutRect.y ) * k }; };
    rlSetTexture( 0 );
    for ( const Dig &d : m_digs )
    {
        Vector2       a = px( d.m_a ), b = px( d.m_b );
        float         r = std::max( d.m_w * k, 1.4f );   // at least a point and a half, or it would break into dots
        unsigned char deep = (unsigned char)( 255 * clampf( d.m_deep * std::min( 1.0f, d.m_w * k / 1.4f ), 0, 1 ) );
        rlCheckRenderBatchLimit( 60 );
        rlBegin( RL_TRIANGLES );
        auto v = [&]( Vector2 p, unsigned char c ) {
            rlColor4ub( 255, 255, 255, c );
            rlVertex2f( p.x, p.y );
        };
        if ( dist2( a, b ) < 1e-4f )
            for ( int i = 0; i < 16; ++i )
            {
                Vector2 u = headingDir( i * PI / 8 ), w = headingDir( ( i + 1 ) * PI / 8 );
                v( a, deep );
                v( add( a, mul( u, r ) ), 0 );
                v( add( a, mul( w, r ) ), 0 );
            }
        else
        {
            // Two strips: deep along the middle, nothing at the edges.
            Vector2 along = sub( b, a ), side = mul( Vector2{ -along.y, along.x }, r / len( along ) );
            for ( float s : { -1.0f, 1.0f } )
            {
                Vector2 a2 = add( a, mul( side, s ) ), b2 = add( b, mul( side, s ) );
                v( a, deep ), v( b, deep ), v( b2, 0 );
                v( a, deep ), v( b2, 0 ), v( a2, 0 );
            }
        }
        rlEnd();
    }
    EndBlendMode();
    rlEnableBackfaceCulling();
    EndTextureMode();
    m_digs.clear();
}

void Renderer::lampShadows( const World &w )
{
    int spots = std::min( (int)m_spotPos.size(), m_lampSpots );
    if ( spots == 0 && m_fireLight < 0 ) return;
    int width = m_lampMap.texture.width, height = m_lampMap.texture.height;
    BeginTextureMode( m_lampMap );
    ClearBackground( WHITE );
    rlEnableDepthTest();
    rlDisableBackfaceCulling();
    Matrix keepP = rlGetMatrixProjection(), keepV = rlGetMatrixModelview();
    auto   tile = [&]( int slot, Vector3 at, Vector3 dir, float cosHalf, float reach, int skip ) {
        // A lamp's own picture: what stands in its cone, without the car that carries it.
        int     x = ( slot % m_lampCols ) * m_lampTile, y = ( slot / m_lampCols ) * m_lampTile;
        double  half = std::tan( std::acos( cosHalf ) ) * 0.4;
        Vector3 up = std::fabs( dir.y ) > 0.95f ? Vector3{ 0, 0, -1 } : Vector3{ 0, 1, 0 };
        Matrix  p = MatrixFrustum( -half, half, -half, half, 0.4, reach ), v = MatrixLookAt( at, Vector3Add( at, dir ), up );
        rlDrawRenderBatchActive();
        rlViewport( x, y, m_lampTile, m_lampTile );
        rlSetMatrixProjection( p );
        rlSetMatrixModelview( v );
        sight().off();
        sight().add( MatrixMultiply( v, p ) );
        Vector2 a = { at.x, at.z }, d = { dir.x, dir.z };
        float   wide = std::sin( std::acos( cosHalf ) );
        auto    seen = [&]( Vector2 q, float r ) {
            Vector2 l = sub( q, a );
            float   along = dot( l, d ), away = len( l );
            if ( away > reach + r || along < -r ) return false;
            return std::fabs( l.x * d.y - l.y * d.x ) < std::max( 0.0f, along ) * wide / std::max( 0.2f, cosHalf ) + r + 1.0f;
        };
        Material &mat = g.m_depthMat;
        for ( const Chunk &c : m_chunks )
        {
            float cx = clampf( a.x, c.m_lo.x, c.m_hi.x ), cz = clampf( a.y, c.m_lo.z, c.m_hi.z );
            if ( dist2( { cx, cz }, a ) > reach * reach || !sight().box( c.m_lo, c.m_hi ) ) continue;
            if ( c.m_anim ) setAnimOn( true, true );
            DrawMesh( c.m_mesh, mat, MatrixIdentity() );
            if ( c.m_anim ) setAnimOn( true, false );
        }
        for ( const ObstacleSpot &o : m_track->m_obstacles )
            if ( !o.m_model.empty() && seen( o.m_pos, 2.0f ) )
            {
                const ModelMesh &m = modelOf( o.m_model );
                if ( m.m_hasBase ) drawMesh( m.m_base, mat, place( o.m_pos, o.m_rot * Deg ) );
            }
        for ( const Barrel &b : w.m_barrels )
            if ( !b.m_gone && seen( b.m_pos, 1.0f ) )
            {
                const ModelMesh &m = modelOf( g_data.model( "barrel_explosive" ) ? "barrel_explosive" : "_barrel" );
                if ( m.m_hasBase ) drawMesh( m.m_base, mat, place( b.m_pos, 0 ) );
            }
        for ( const PieceSpot &broken : m_track->m_pieces )
            if ( seen( broken.m_land, 16.0f ) )
            {
                drawPieces( w, mat );
                break;
            }
        if ( m_quality > 0 )
            for ( const Loose &l : w.m_loose )
            {
                if ( l.m_gone || l.m_fall > 0.5f || !seen( l.m_pos, 1.0f ) ) continue;
                const LooseSpot &sp = m_track->m_loose[l.m_spot];
                const ModelMesh &m = modelOf( sp.m_model );
                if ( m.m_hasBase ) drawMesh( m.m_base, mat, place( l.m_pos, l.m_rot, l.m_y, sp.m_scale ) );
            }
        for ( size_t i = 0; i < w.m_cars.size(); ++i )
            if ( (int)i != skip && !w.m_cars[i].m_gone && seen( w.m_cars[i].m_pos, 3.0f ) ) drawCar( w, (int)i, true );
        drawCrowd( true, a, reach );
        sight().off();
        rlDrawRenderBatchActive();
        // From the world into this tile of the picture (0 .. 1), so the shader needs one product.
        float  sx = 0.5f * m_lampTile / width, sy = 0.5f * m_lampTile / height;
        Matrix fit = { sx, 0, 0, (float)( x + m_lampTile * 0.5f ) / width, 0, sy, 0, (float)( y + m_lampTile * 0.5f ) / height, 0, 0, 0.5f, 0.5f, 0, 0, 0, 1 };
        m_lampVP[slot] = MatrixMultiply( MatrixMultiply( v, p ), fit );
        m_lampOn[slot] = 1.0f;
    };
    float reachView = m_view.m_height * 1.1f + 12.0f;
    for ( int i = 0; i < spots; ++i )
    {
        const Vector4 &p = m_spotPos[(size_t)i], &d = m_spotDir[(size_t)i];
        if ( dist2( { p.x, p.z }, m_view.m_focus ) > ( reachView + p.w ) * ( reachView + p.w ) ) continue;
        tile( i, { p.x, p.y, p.z }, { d.x, d.y, d.z }, std::cos( std::acos( d.w ) + 2.0f * Deg ), p.w, i < (int)m_spotCar.size() ? m_spotCar[(size_t)i] : -1 );
    }
    if ( m_fireLight >= 0 )
    {
        const Vector4 &p = m_frameLights[(size_t)m_fireLight];
        // The flames leap: so do the shadows.
        Vector3 at = { p.x + 0.12f * std::sin( m_time * 21.0f ), std::max( 1.6f, p.y ), p.z + 0.12f * std::sin( m_time * 17.0f + 1.0f ) };
        static const Vector3 ways[] = { { -1, 0, 0 }, { 1, 0, 0 }, { 0, 0, -1 }, { 0, 0, 1 } };   // where L points away from
        int burning = -1;
        for ( size_t i = 0; i < w.m_cars.size(); ++i )
            if ( dist2( w.m_cars[i].m_pos, { p.x, p.z } ) < 9.0f ) burning = (int)i;
        for ( int k = 0; k < 4; ++k ) tile( 8 + k, at, ways[k], std::cos( 45.5f * Deg ), p.w, burning );
    }
    rlSetMatrixProjection( keepP );
    rlSetMatrixModelview( keepV );
    EndTextureMode();
}

void Renderer::drawPieces( const World &w, const Material &mat )
{
    for ( size_t k = 0; k < m_track->m_pieces.size(); ++k )
    {
        const PieceSpot &p = m_track->m_pieces[k];
        if ( dist2( p.m_foot, m_view.m_focus ) > 150.0f * 150.0f ) continue;
        Piece q = k < w.m_pieces.size() ? w.m_pieces[k] : Piece();
        float head = headingOf( p.m_dir ), fall = p.fallTime(), t = q.m_t;
        float shiver = q.m_phase == Piece::WARN ? std::sin( w.m_time * 31.0f ) * t / Piece::Warn : 0.0f;
        if ( !p.m_stand.empty() && g_data.model( p.m_stand ) )
        {
            const ModelMesh &m = modelOf( p.m_stand );
            float            turn = p.m_how == PieceSpot::ROLL ? head - 0.5f * PI : head;
            if ( m.m_hasBase ) drawMesh( m.m_base, mat, place( p.m_foot, turn, 0, p.m_how == PieceSpot::ROLL ? p.m_scale : 1.0f ) );
        }
        const ModelMesh &m = modelOf( p.m_model );
        if ( !m.m_hasBase ) continue;
        Vector3 over = { p.m_dir.y, 0, -p.m_dir.x };   // up turns towards where it goes
        Matrix  size = MatrixScale( p.m_scale, p.m_scale, p.m_scale );
        if ( p.m_how == PieceSpot::TOPPLE )
        {
            // Over the edge of its foot, slowly, then faster and faster; it bounces once and lies.
            float last = 0.5f * PI + 0.09f, a = shiver * 0.02f;
            if ( q.m_phase == Piece::FALL ) a = last * std::pow( clampf( t / fall, 0, 1 ), 2.6f );
            else if ( q.m_phase == Piece::DOWN ) a = last - 0.12f * std::exp( -t * 4.0f ) * std::fabs( std::sin( t * 9.0f ) );
            Matrix xf = MatrixMultiply( MatrixMultiply( size, MatrixRotateY( -head ) ), MatrixTranslate( -p.m_dir.x * p.m_edge, 0, -p.m_dir.y * p.m_edge ) );
            xf = MatrixMultiply( MatrixMultiply( xf, MatrixRotate( over, a ) ),
                                 MatrixTranslate( p.m_foot.x + p.m_dir.x * p.m_edge, 0, p.m_foot.y + p.m_dir.y * p.m_edge ) );
            drawMesh( m.m_base, mat, xf );
        }
        else if ( p.m_how == PieceSpot::DROP )
        {
            float y = p.m_tall, tilt = shiver * 0.05f + 0.03f * std::sin( w.m_time * 1.3f );
            if ( q.m_phase == Piece::FALL ) y = std::max( 0.0f, p.m_tall - 4.9f * t * t ), tilt = 0.16f * t / fall;
            else if ( q.m_phase == Piece::DOWN ) y = 0.5f * std::exp( -t * 5.0f ) * std::fabs( std::sin( t * 10.0f ) ), tilt = 0.04f;
            // Its long side across the road.
            float  turn = p.m_model == "container" ? head - 0.5f * PI : head;
            Matrix xf = MatrixMultiply( MatrixMultiply( size, MatrixRotateY( -turn ) ), MatrixRotate( over, tilt ) );
            drawMesh( m.m_base, mat, MatrixMultiply( xf, MatrixTranslate( p.m_land.x, y, p.m_land.y ) ) );
        }
        else
        {
            float x = q.m_phase == Piece::FALL ? std::min( p.m_way, 0.5f * PieceSpot::RollAccel * t * t ) : q.m_phase == Piece::DOWN ? p.m_way : 0.0f;
            if ( q.m_phase == Piece::DOWN && !p.m_rest.empty() )
            {
                const ModelMesh &rest = modelOf( p.m_rest );
                float            up = std::min( 1.0f, 0.55f + t * 2.5f );
                if ( rest.m_hasBase )
                    drawMesh( rest.m_base, mat, MatrixMultiply( MatrixScale( p.m_scale, p.m_scale * up, p.m_scale ), MatrixTranslate( p.m_land.x, 0, p.m_land.y ) ) );
                continue;
            }
            // Its axle along the road; at the end it falls flat on its side.
            float  flat = q.m_phase == Piece::DOWN ? 0.5f * PI * clampf( t * t / 1.2f, 0, 1 ) : 0.0f, R = p.m_tall;
            float  thick = p.m_model == "piece_ferris_wheel" ? 1.2f * p.m_scale : 1.1f;
            Vector2 at = add( p.m_foot, mul( p.m_dir, x ) );
            Matrix  xf = MatrixMultiply( MatrixMultiply( size, MatrixRotateY( -( head - 0.5f * PI ) ) ), MatrixRotate( over, x / R + shiver * 0.02f ) );
            xf = MatrixMultiply( xf, MatrixTranslate( 0, R, 0 ) );
            xf = MatrixMultiply( xf, MatrixRotate( { p.m_dir.x, 0, p.m_dir.y }, flat ) );
            drawMesh( m.m_base, mat, MatrixMultiply( xf, MatrixTranslate( at.x, thick * std::sin( flat ), at.y ) ) );
            // The ferris wheel sheds gondolas on its way.
            if ( p.m_model == "piece_ferris_wheel" && q.m_phase == Piece::DOWN && g_data.model( "piece_gondola" ) )
            {
                const ModelMesh &gondola = modelOf( "piece_gondola" );
                for ( size_t b = 0; b < p.m_blocks.size(); ++b )
                    drawMesh( gondola.m_base, mat, MatrixMultiply( MatrixRotateX( b ? 1.4f : -1.2f ), place( p.m_blocks[b].first, 0.7f + b * 1.9f, 0.7f ) ) );
            }
        }
    }
}

void Renderer::pieceEffects( const World &w, float dt )
{
    for ( size_t k = 0; k < w.m_pieces.size(); ++k )
    {
        const PieceSpot &p = m_track->m_pieces[k];
        const Piece     &q = w.m_pieces[k];
        if ( q.m_phase == Piece::IDLE ) continue;
        bool blink = std::fmod( w.m_time, 0.5f ) < 0.25f;
        if ( q.m_phase != Piece::DOWN )
        {
            // Red lamps where it will come down, dust trickling from its foot.
            if ( blink )
                for ( float u : { -1.0f, 1.0f } )
                {
                    Vector2 at = add( p.m_land, mul( p.m_along, u * 5.0f ) );
                    m_glows.push_back( { { at.x, 1.2f, at.y }, { 255, 50, 30, 255 }, 11.0f, 3.5f, 0, dt * 1.5f } );
                }
            if ( m_rng.chance( std::min( 1.0f, dt * 26.0f ) ) )
                puff( { p.m_foot.x + m_rng.range( -1.5f, 1.5f ), 0.5f, p.m_foot.y + m_rng.range( -1.5f, 1.5f ) }, 1, 1.2f, 1.0f, { 150, 140, 125, 170 }, { 160, 150, 135, 0 }, 1.4f, T_SMOKE, false );
        }
        if ( p.m_how == PieceSpot::ROLL && q.m_phase == Piece::FALL )
        {
            // It ploughs over the road: dirt flies, on loose ground a furrow stays.
            float   x = 0.5f * PieceSpot::RollAccel * q.m_t * q.m_t;
            Vector2 at = add( p.m_foot, mul( p.m_dir, x ) );
            bool    snow = p.m_spill == SurfaceE::SNOW;
            puff( { at.x, 0.3f, at.y }, 2, 4.0f, 1.0f, snow ? Color{ 236, 242, 255, 210 } : Color{ 150, 140, 125, 170 }, snow ? Color{ 236, 242, 255, 0 } : Color{ 150, 140, 125, 0 }, 1.1f,
                  T_SMOKE, false );
            m_digs.push_back( { at, sub( at, mul( p.m_dir, 1.2f ) ), 0.9f, 0.4f } );
        }
        if ( p.m_fire && ( q.m_phase == Piece::DOWN || ( q.m_phase == Piece::WARN && p.m_spill == SurfaceE::COUNT ) ) )
        {
            // What burns: the fallen flare's mouth, the tree the lightning hit.
            bool    lies = q.m_phase == Piece::DOWN;
            float   back = p.m_spill == SurfaceE::OIL ? -3.2f : m_rng.range( -3.5f, 3.5f );
            Vector2 at = lies ? sub( p.m_land, mul( p.m_dir, back ) ) : p.m_foot;
            float   y = lies ? 0.9f : m_rng.range( 6.0f, 10.0f );
            if ( m_rng.chance( std::min( 1.0f, dt * 30.0f ) ) )
            {
                puff( { at.x, y, at.y }, 1, 1.4f, 1.3f, { 255, 170, 70, 255 }, { 255, 60, 10, 0 }, 0.6f, T_FLAME, true );
                if ( m_rng.chance( 0.5f ) ) puff( { at.x, y + 1.2f, at.y }, 1, 1.1f, 1.6f, { 34, 31, 28, 190 }, { 44, 42, 40, 0 }, 2.6f, T_SMOKE, false );
            }
            m_glows.push_back( { { p.m_land.x, 2.0f, p.m_land.y }, { 255, 135, 45, 255 }, 17.0f, 2.2f + 0.5f * std::sin( m_time * 15.0f ), 0, dt * 1.5f } );
        }
    }
}

void Renderer::drawCar( const World &w, int i, bool shadow )
{
    const Car       &c = w.m_cars[i];
    // Just put back on the track (World::resetCar): it blinks while the others pass through it.
    if ( w.m_time < c.m_ghostUntil && std::fmod( c.m_ghostUntil - w.m_time, 0.25f ) < 0.09f ) return;
    // On Graves & Sons' hook: it hangs still, then rises out of the picture, turning slowly.
    Vector2 spot = c.m_pos;
    float   lift = 0.0f, turn = 0.0f;
    if ( c.m_tow >= 0 )
    {
        float up = std::max( 0.0f, c.m_tow - World::TowLift );
        spot = c.m_towAt;
        lift = 1.8f * up * up + 0.6f * up + ( c.m_tow > World::TowLift - 1.0f ? 0.05f * std::sin( c.m_tow * 23.0f ) : 0.0f );
        turn = up * 0.35f;
        if ( lift > m_view.m_height * 0.6f ) return;
    }
    else if ( c.m_gone )
        return;
    const ModelMesh &m = g.m_forge.get( g_data, c.model(), c.m_setup.m_paint );
    // On a ramp and in the air the nose follows the way it goes.
    lift += c.m_y;
    float sunk = c.m_dunk > 0 ? clampf( ( 1.5f - c.m_dunk ) / 0.9f, 0.0f, 1.0f ) : 0.0f;   // in a hole in the ice, nose first
    lift -= 1.9f * sunk * sunk;
    float nose = sunk > 0 ? -0.55f * std::sin( std::min( 1.0f, sunk * 1.6f ) * Pi * 0.5f ) : c.m_y > 0.02f ? clampf( std::atan2( c.m_vy, std::max( 8.0f, len( c.m_vel ) ) ), -0.4f, 0.5f ) : 0.0f;
    // On three wheels it hangs down on that corner and jolts.
    float sagZ = 0.0f, sagX = 0.0f;
    if ( c.m_wheelOff >= 0 && !c.m_wrecked )
    {
        float jolt = 0.012f * std::sin( w.m_time * 43.0f ) * clampf( len( c.m_vel ) / 15.0f, 0, 1 );
        sagZ = ( c.m_wheelOff & 1 ? -1.0f : 1.0f ) * ( 0.085f + jolt );
        sagX = ( c.m_wheelOff < 2 ? -1.0f : 1.0f ) * ( 0.04f + jolt );
    }
    Vector4 box = carBox( *c.m_def );
    bool    tipped = c.m_tip != 0;
    float   dead = c.m_wrecked && !tipped ? 1.0f : 0.0f;   // (a wreck on its wheels hangs in its springs)
    if ( tipped ) nose = 0.0f;
    Matrix base = MatrixMultiply( MatrixRotateZ( c.m_lean * 0.07f + dead * 0.12f + sagZ ), MatrixRotateX( c.m_pitch * 0.04f + dead * 0.05f + nose + sagX ) );
    if ( tipped )
    {
        // Rolling over: about its middle, and as high as its lowest corner asks (the airship sets it upright again).
        float  a = c.m_tipAngle * ( c.m_tow >= 0 ? clampf( 1.0f - ( c.m_tow - World::TowLift + 1.4f ), 0.0f, 1.0f ) : 1.0f );
        float  mid = box.y * 0.44f, low = 0.0f;
        Matrix round = c.m_tip == 1 ? MatrixRotateZ( -a ) : MatrixRotateX( -a );
        for ( int k = 0; k < 8; ++k )
        {
            // (its corners are rounded off: the roof narrower than the sills)
            bool    top = ( k & 4 ) != 0;
            Vector3 q = { ( k & 1 ? 1.0f : -1.0f ) * box.x * ( top ? 0.8f : 0.97f ), ( top ? box.y : 0.0f ) - mid, ( k & 2 ? 1.0f : -1.0f ) * box.z * ( top ? 0.72f : 0.95f ) };
            low = std::min( low, Vector3Transform( q, round ).y );
        }
        base = MatrixMultiply( MatrixMultiply( base, MatrixMultiply( MatrixTranslate( 0, -mid, 0 ), round ) ), MatrixTranslate( 0, -low, 0 ) );
    }
    base = MatrixMultiply( base, place( spot, c.m_head + turn, dead * -0.08f + lift ) );
    Material &mat = shadow ? g.m_depthMat : g.m_litMat;
    float     hp = c.m_maxHp > 0 ? clampf( c.m_hp / c.m_maxHp, 0, 1 ) : 1.0f;
    if ( !shadow )
    {
        setVec4( g.m_lit, "carBox", box );
        if ( c.m_panels )
        {
            // Where panels are gone the car's insides show: its cabin and bays, or the body once more, a little smaller,
            // nearly black.
            setPanels( *c.m_def );
            setVec4( g.m_lit, "tint", { 0.05f, 0.045f, 0.04f, 0 } );
            setFloat( g.m_lit, "specular", 0.02f );
            Matrix in = MatrixMultiply( MatrixMultiply( MatrixTranslate( 0, -box.y * 0.45f, 0 ), MatrixScale( 0.93f, 0.9f, 0.965f ) ),
                                        MatrixMultiply( MatrixTranslate( 0, box.y * 0.45f, 0 ), base ) );
            if ( m.m_hasBase && !panelBoxes( *c.m_def ).m_own ) drawMesh( m.m_base, mat, in );
            setInt( g.m_lit, "partLost", c.m_panels );
        }
        setFloat( g.m_lit, "gloss", c.m_wrecked ? 0.0f : 0.35f + 0.65f * hp );
        if ( !c.m_st ) wearLivery( i, *c.m_def, c.m_setup.m_paint, c.m_wrecked ? 0.0f : 0.35f + 0.65f * hp );
        float k = c.m_wrecked ? 0.22f : 0.55f + 0.45f * std::sqrt( hp );
        setVec4( g.m_lit, "tint", { k, k * ( c.m_wrecked ? 0.9f : 1.0f ), k * ( c.m_wrecked ? 0.85f : 1.0f ), c.m_hitFlash * 0.35f } );
        setFloat( g.m_lit, "specular", c.m_wrecked ? 0.05f : 0.6f * ( 0.4f + 0.6f * hp ) );
        setFloat( g.m_lit, "dent", c.m_wrecked ? 1.0f : clampf( ( 1.0f - hp ) * 1.15f, 0, 1 ) );
        if ( (size_t)i < m_grime.size() )
        {
            const Grime &q = m_grime[(size_t)i];
            setVec4( g.m_lit, "grime", { q.m_col.x, q.m_col.y, q.m_col.z, q.m_amt } );
            setVec4( g.m_lit, "scars", { q.m_scar[0], q.m_scar[1], q.m_scar[2], q.m_scar[3] } );
        }
    }
    if ( m.m_hasBase ) drawMesh( m.m_base, mat, base );
    if ( m.m_hasHead ) drawMesh( m.m_head, mat, base );
    if ( m.m_hasSpin ) drawMesh( m.m_spin, mat, base );
    if ( !shadow )
    {
        if ( !c.m_wrecked && c.m_panels ) setPanels( *c.m_def, true );   // (a lost door takes its window along)
        if ( !c.m_wrecked ) drawPanes( m, base );   // (a wreck's are shot out)
        setFloat( g.m_lit, "dent", 0.0f );
        setFloat( g.m_lit, "gloss", PropGloss );
        setVec4( g.m_lit, "grime", { 0, 0, 0, 0 } );
        setVec4( g.m_lit, "scars", { 0, 0, 0, 0 } );
        wearLivery( -1, *c.m_def, c.m_setup.m_paint, 0 );
        if ( c.m_panels ) setInt( g.m_lit, "partLost", 0 );
    }
    if ( !shadow ) setFloat( g.m_lit, "gloss", c.m_wrecked ? 0.0f : 0.6f );
    // A wreck has lost its front left wheel (it rolls on by itself: EvE::WRECK), a battered car perhaps another.
    int gone = ( c.m_wrecked ? 1 : 0 ) | ( c.m_wheelOff >= 0 ? 1 << c.m_wheelOff : 0 );
    for ( const WheelSpot &ws : m.m_wheels )
    {
        int corner = ( ws.m_front ? 0 : 2 ) + ( ws.m_pos.x > 0 ? 1 : 0 );
        if ( gone & ( 1 << corner ) )
        {
            gone &= ~( 1 << corner );   // (of a pair on one corner only the first)
            continue;
        }
        float  steer = ws.m_front ? -c.m_steerVis * 0.45f : 0.0f;
        if ( !shadow )
        {
            float k = c.m_wrecked ? 0.3f : 1.0f;
            Grime q = (size_t)i < m_grime.size() ? m_grime[(size_t)i] : Grime();
            float d = 0.8f * std::min( 1.0f, q.m_amt * 1.3f );
            setVec4( g.m_lit, "tint", { lerpf( ws.m_hub.r / 255.0f, q.m_col.x * 1.6f, d ) * k, lerpf( ws.m_hub.g / 255.0f, q.m_col.y * 1.6f, d ) * k, lerpf( ws.m_hub.b / 255.0f, q.m_col.z * 1.6f, d ) * k, 0 } );
        }
        drawWheel( c.m_st ? ws : kitWheel( ws, c.m_setup.m_tires ), mat, base, -c.m_wheelTurn, steer );
    }
    if ( !shadow ) setFloat( g.m_lit, "gloss", PropGloss );
    if ( !c.m_st )
    {
        float k = c.m_wrecked ? 0.32f : 1.0f;
        if ( !shadow ) setVec4( g.m_lit, "tint", { k, k, k, 0 } );
        drawKit( *c.m_def, m, c.m_setup, c.m_panels, mat, base );
    }
    if ( tipped && !shadow )
    {
        // Its underside: axles, shaft, tank and a rusty exhaust.
        float k = c.m_wrecked ? 0.5f : 1.0f;
        setVec4( g.m_lit, "tint", { k, k, k, 0 } );
        const ModelMesh &under = modelOf( "_belly" );
        Matrix           at = MatrixMultiply( MatrixScale( box.x / 0.9f, 1.0f, box.z / 2.2f ), MatrixTranslate( 0, floorOf( c.model(), m, box ), 0 ) );
        if ( under.m_hasBase ) drawMesh( under.m_base, mat, MatrixMultiply( at, base ) );
    }
    // The gun on the bonnet, the rocket pod on the roof, the mine rack at the back.
    if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    std::string gunModel = c.m_gun->m_kind == "flame" ? "_gun_flamer" : c.m_gun->m_kind == "shell" ? "_gun_cannon"
                         : c.m_gun->m_name.find( "twin" ) != std::string::npos ? "_gun_twinmg" : "_gun_mg";
    auto attach = [&]( const std::string &model, Vector3 at ) {
        const ModelMesh &gm = modelOf( model );
        Matrix           xf = MatrixMultiply( MatrixTranslate( at.x, at.y, at.z ), base );
        if ( gm.m_hasBase ) drawMesh( gm.m_base, mat, xf );
    };
    if ( c.m_st && !c.m_st->m_turret.empty() )
    {
        // A turret (or a bodyguard) that aims by itself.
        const ModelMesh &gm = g.m_forge.get( g_data, c.m_st->m_turret, c.m_setup.m_paint );
        Vector3          at = c.roof();
        if ( gm.m_hasBase )
            drawMesh( gm.m_base, mat, MatrixMultiply( MatrixMultiply( MatrixRotateY( -wrapRad( c.m_turret - c.m_head ) ), MatrixTranslate( at.x, at.y, at.z ) ), base ) );
    }
    else if ( c.m_setup.m_gunner > 0 && !c.m_wrecked )
    {
        // Somebody in the hatch on the roof, the car's gun in their hands.
        const ModelMesh &man = g.m_forge.get( g_data, "roof_gunner", c.m_setup.m_paint ), &gun = modelOf( gunModel );
        Vector3          at = c.roof();
        Matrix           xf = MatrixMultiply( MatrixMultiply( MatrixRotateY( -wrapRad( c.m_turret - c.m_head ) ), MatrixTranslate( at.x, at.y, at.z ) ), base );
        if ( man.m_hasBase ) drawMesh( man.m_base, mat, xf );
        if ( gun.m_hasBase ) drawMesh( gun.m_base, mat, MatrixMultiply( MatrixTranslate( 0, 0.3f, -0.62f ), xf ) );
    }
    else if ( !c.m_st || c.m_st->m_gun != "-" )
        attach( gunModel, c.m_st && c.m_st->m_hasFront ? c.m_st->m_mountFront : c.m_def->m_mountFront );
    if ( carriesPod( c ) )
        attach( c.m_front[c.m_frontSel] <= 0 || c.m_frontSel == (int)FrontE::ROCKET ? "_pod" : c.m_frontSel == (int)FrontE::HARPOON ? "_harpoon_gun" : "_wreath",
                c.m_def->m_mountRoof );
    if ( c.m_bomb > 0 )
    {
        // Somebody's sympathy, on the roof: it glows with every tick of its fuse.
        float beat = c.m_bomb > 2.0f ? 0.5f : c.m_bomb > 1.0f ? 0.25f : 0.125f;
        if ( !shadow ) setVec4( g.m_lit, "tint", std::fmod( c.m_bomb, beat ) > beat * 0.55f ? Vector4{ 2.4f, 0.65f, 0.5f, 0.02f } : Vector4{ 1, 1, 1, 0 } );
        Vector3 at = c.m_def->m_mountRoof;
        attach( "_wreath", { at.x, at.y + ( carriesPod( c ) ? 0.32f : 0.05f ), at.z } );
        if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    }
    if ( i == m_stickerCar && !shadow && m_stickerTex.id && !c.m_wrecked )
    {
        // The sponsor on the roof (on the bonnet when a coffin or a rocket pod takes the roof): a textured quad just above
        // it, the text across the car, its top to the nose.
        rlDrawRenderBatchActive();
        bool    bonnet = i == m_roofCoffin || carriesPod( c ) || c.m_setup.m_gunner > 0;
        Vector3 at = bonnet ? c.m_def->m_mountFront : c.m_def->m_mountRoof;
        float   hw = c.m_wid * 0.4f, hl = bonnet ? 0.3f : 0.38f, y = at.y + 0.04f, z = at.z + ( bonnet ? 0.8f : 0.0f );
        Vector3 q[4] = { { -hw, y, z + hl }, { hw, y, z + hl }, { hw, y, z - hl }, { -hw, y, z - hl } };
        for ( Vector3 &v : q ) v = Vector3Transform( v, base );
        float lum = lerpf( 0.95f, 0.55f, m_night );
        rlDisableBackfaceCulling();
        rlSetTexture( m_stickerTex.texture.id );
        rlBegin( RL_QUADS );
        rlColor4f( lum, lum, lum, 1.0f );
        rlTexCoord2f( 0, 0 );
        rlVertex3f( q[0].x, q[0].y, q[0].z );
        rlTexCoord2f( 1, 0 );
        rlVertex3f( q[1].x, q[1].y, q[1].z );
        rlTexCoord2f( 1, 1 );
        rlVertex3f( q[2].x, q[2].y, q[2].z );
        rlTexCoord2f( 0, 1 );
        rlVertex3f( q[3].x, q[3].y, q[3].z );
        rlEnd();
        rlSetTexture( 0 );
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
    }
    if ( i == m_roofCoffin ) attach( "_coffin", { c.m_def->m_mountRoof.x, c.m_def->m_mountRoof.y + 0.05f, c.m_def->m_mountRoof.z + 0.3f } );
    int rear = 0;
    for ( int r = 0; r < (int)RearE::COUNT; ++r ) rear += c.m_rear[r];
    if ( rear > 0 && c.m_stage < 0 ) attach( "_rack", c.m_def->m_mountRear );
}

namespace
{
/** @brief Binds the noise the ground, the plants and the water read (slots 14, 15). */
void noiseBound()
{
    for ( int slot = 14; slot < 16; ++slot )
    {
        rlActiveTextureSlot( slot );
        rlEnableTexture( slot == 14 ? g.m_noise.id : g.m_fbm.texture.id );
    }
    rlActiveTextureSlot( 0 );
}
}   // namespace

void Renderer::wakes( const World &w )
{
    // The cars nearest to the picture's middle throw up the water they drive through.
    std::vector<std::pair<float, Vector4>> near;
    for ( const Car &c : w.m_cars )
        if ( !c.m_gone && c.m_tow < 0 && c.m_y < 0.3f )
        {
            Vector2 at = sub( c.m_pos, mul( c.m_vel, 0.05f ) );
            near.push_back( { dist2( c.m_pos, m_view.m_focus ), { at.x, at.y, 0, clampf( len( c.m_vel ) / 28.0f, 0.0f, 1.0f ) } } );
        }
    std::sort( near.begin(), near.end(), []( const auto &a, const auto &b ) { return a.first < b.first; } );
    Vector4 at[Growth::Pushes];
    int     n = std::min( Growth::Pushes, (int)near.size() );
    for ( int k = 0; k < n; ++k ) at[k] = near[(size_t)k].second;
    setInt( g.m_surface, "wakeCount", n );
    if ( n ) SetShaderValueV( g.m_surface, uniformAt( g.m_surface, "wakeAt" ), at, SHADER_UNIFORM_VEC4, n );
}

void Renderer::drawGrowth( const World &w )
{
    if ( !m_growth.any() ) return;
    gpuClock().mark( "growth" );
    std::vector<GrowthPush> push;
    std::vector<std::pair<float, const Car *>> near;
    for ( const Car &c : w.m_cars )
        if ( !c.m_gone && c.m_tow < 0 && c.m_y < 1.2f ) near.push_back( { dist2( c.m_pos, m_view.m_focus ), &c } );
    std::sort( near.begin(), near.end() );
    for ( const auto &[d, c] : near )
    {
        // The car itself lays it flat, its draught drags it along behind.
        float   sp = len( c->m_vel ), gale = clampf( sp / 45.0f, 0.0f, 1.0f );
        Vector2 at = sub( c->m_pos, mul( c->m_vel, 0.04f ) ), way = mul( c->m_vel, 0.016f );
        if ( (int)push.size() < Growth::Pushes - 2 ) push.push_back( { { at.x, at.y, 2.3f + 2.6f * gale, 0.5f + 0.6f * gale }, { way.x, way.y, c->m_y < 0.2f ? 1.0f : 0.0f, 0 } } );
    }
    for ( const Wave &v : m_waves )
        if ( (int)push.size() < Growth::Pushes )
        {
            float t = clampf( v.m_age / std::max( 0.05f, v.m_life ), 0.0f, 1.0f );
            push.push_back( { { v.m_pos.x, v.m_pos.z, 6.0f + 12.0f * t, 2.6f * ( 1.0f - t ) }, { 0, 0, 0, 0 } } );
        }
    float   strength = clampf( m_windBase + m_rainRace * 0.35f, 0.0f, 1.0f );
    Vector4 breeze = { 0.447f, 0.894f, strength, std::fmod( m_time, 600.0f ) };
    setVec4( g.m_plants, "breeze", breeze );
    float pixel = 2.0f * std::tan( m_cam.fovy * 0.5f * DEG2RAD ) / m_h;
    SetShaderValue( g.m_plants, uniformAt( g.m_plants, "pixel" ), &pixel, SHADER_UNIFORM_FLOAT );
    m_growth.draw( g.m_plants, push );
}

void Renderer::drawScene( const World &w, bool shadow )
{
    if ( !shadow ) noiseBound();   // the water of the models reads it as well
    Material &lit = shadow ? g.m_depthMat : g.m_litMat;
    // A harpoon's rope: from the reel on the roof, slack or taut.
    auto ropeEnd = [&]( const Car &c ) {
        Vector2 q = add( c.m_pos, mul( c.fwd(), 0.6f ) );
        return Vector3{ q.x, 1.5f + c.m_y, q.y };
    };
    auto rope = [&]( Vector3 a, Vector3 b, float sag ) {
        const ModelMesh &m = modelOf( "_rope" );
        if ( !m.m_hasBase ) return;
        Vector3 last = a;
        for ( int k = 1; k <= 8; ++k )
        {
            float   t = k / 8.0f;
            Vector3 p = Vector3Lerp( a, b, t );
            p.y = std::max( 0.08f, p.y - sag * 4.0f * t * ( 1.0f - t ) );
            Vector3 d = Vector3Subtract( p, last );
            float   l = Vector3Length( d );
            if ( l > 1e-3f )
            {
                Matrix xf = MatrixMultiply( MatrixScale( 1, 1, l ), MatrixRotateX( -std::asin( clampf( d.y / l, -1, 1 ) ) ) );
                xf = MatrixMultiply( MatrixMultiply( xf, MatrixRotateY( std::atan2( d.x, d.z ) ) ), MatrixTranslate( last.x, last.y, last.z ) );
                drawMesh( m.m_base, lit, xf );
            }
            last = p;
        }
    };
    // Walls and props: only the chunks near the view.
    Vector2 f = m_view.m_focus;
    float   reach = m_view.m_height * 1.3f + 40.0f;
    for ( const Chunk &c : m_chunks )
    {
        float cx = clampf( f.x, c.m_lo.x, c.m_hi.x ), cz = clampf( f.y, c.m_lo.z, c.m_hi.z );
        if ( dist2( { cx, cz }, f ) > ( reach + 28.0f ) * ( reach + 28.0f ) || !sight().box( c.m_lo, c.m_hi ) ) continue;
        if ( c.m_anim ) setAnimOn( shadow, true );
        DrawMesh( c.m_mesh, lit, MatrixIdentity() );
        if ( c.m_anim ) setAnimOn( shadow, false );
    }
    if ( !shadow ) drawBanners();
    drawDebris( shadow );   // parts that came off the cars
    drawSmash( w, shadow ? g.m_depthMat : g.m_litMat );
    // Obstacles, barrels, pickups, mines, spikes.
    for ( const ObstacleSpot &o : m_track->m_obstacles )
        if ( !o.m_model.empty() )
        {
            const ModelMesh &m = modelOf( o.m_model );
            if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( o.m_pos, o.m_rot * Deg ) );
        }
    drawLife( shadow );
    drawCrowd( shadow, f, shadow ? m_view.m_height * 1.1f + 30.0f : reach );
    // The shoulders' small things: standing, tipping over, rolling, lying where they came to rest.
    {
        float near = m_view.m_height * 1.3f + 30.0f;
        for ( const Loose &l : w.m_loose )
        {
            if ( l.m_gone || dist2( l.m_pos, f ) > near * near ) continue;
            const LooseSpot &sp = m_track->m_loose[l.m_spot];
            const ModelMesh &m = modelOf( l.m_hit && sp.m_smash && !sp.m_smash->m_left.empty() ? sp.m_smash->m_left : sp.m_model );
            if ( !m.m_hasBase ) continue;
            Vector3 axis = { l.m_fallDir.y, 0, -l.m_fallDir.x };   // up turns towards where it falls
            float   tilt = sp.m_kind == 1 ? l.m_roll : l.m_fall * 1.5708f;
            float   lift = sp.m_kind == 1 ? 0.0f : std::sin( l.m_fall * 1.5708f ) * std::min( sp.m_r, sp.m_h ) * 0.55f;
            Matrix  xf = MatrixMultiply( MatrixMultiply( MatrixScale( sp.m_scale, sp.m_scale, sp.m_scale ), MatrixRotateY( -l.m_rot ) ),
                                         MatrixRotate( axis, tilt ) );
            if ( sp.m_kind == 1 )   // a ball rolls round its middle
                xf = MatrixMultiply( MatrixMultiply( MatrixMultiply( MatrixTranslate( 0, -sp.m_h * 0.5f, 0 ), MatrixRotateY( -l.m_rot ) ),
                                                     MatrixRotate( axis, tilt ) ),
                                     MatrixMultiply( MatrixScale( sp.m_scale, sp.m_scale, sp.m_scale ), MatrixTranslate( 0, sp.m_h * 0.5f, 0 ) ) );
            drawMesh( m.m_base, lit, MatrixMultiply( xf, MatrixTranslate( l.m_pos.x, lift + l.m_y, l.m_pos.y ) ) );
        }
    }
    // What turns: Ferris wheels, carousels, radar dishes.
    for ( const auto &[name, xf] : m_turning )
    {
        const ModelMesh &tm = modelOf( name );
        if ( !tm.m_hasSpin ) continue;
        Matrix spin = MatrixMultiply( MatrixMultiply( MatrixTranslate( -tm.m_spinAt.x, -tm.m_spinAt.y, -tm.m_spinAt.z ),
                                                      MatrixRotate( tm.m_spinAxis, m_time * tm.m_spinSpeed * Deg ) ),
                                      MatrixTranslate( tm.m_spinAt.x, tm.m_spinAt.y, tm.m_spinAt.z ) );
        drawMesh( tm.m_spin, lit, MatrixMultiply( spin, xf ) );
    }
    drawMoving( lit, f, reach );   // cranes, coasters, cable cars
    // The track's clockwork: rails and posts, a passing train, drawbridge leaves, rocks.
    for ( const MoverSpot &mv : m_track->m_movers )
    {
        float head = std::atan2( mv.m_dir.x, -mv.m_dir.y ), back = std::atan2( -mv.m_dir.x, mv.m_dir.y );
        float amount = 0.0f;
        int   st = mv.m_kind == "rockfall" ? 0 : w.moverState( mv, amount );
        if ( mv.m_kind == "train" )
        {
            const ModelMesh &rail = modelOf( "rail_piece" );
            for ( float v = -( mv.m_half + 30.0f ); v <= mv.m_half + 30.0f; v += 10.0f )
                if ( rail.m_hasBase ) drawMesh( rail.m_base, lit, place( add( mv.m_pos, mul( mv.m_right, v ) ), head ) );
            const ModelMesh &post = modelOf( "crossing_post" );
            if ( post.m_hasBase )
            {
                drawMesh( post.m_base, lit, place( add( add( mv.m_pos, mul( mv.m_right, mv.m_half + 1.2f ) ), mul( mv.m_dir, -4.0f ) ), back ) );
                drawMesh( post.m_base, lit, place( add( add( mv.m_pos, mul( mv.m_right, -mv.m_half - 1.2f ) ), mul( mv.m_dir, 4.0f ) ), head ) );
            }
            if ( st == 2 )
            {
                float            across = std::atan2( mv.m_right.x, -mv.m_right.y ), front = w.trainFront( mv );
                bool             tube = m_venue && m_venue->m_name == "metro";
                const ModelMesh &loco = modelOf( tube ? "metro_train" : "train_loco" ), &wagon = modelOf( tube ? "metro_wagon" : "train_wagon" );
                if ( loco.m_hasBase ) drawMesh( loco.m_base, lit, place( add( mv.m_pos, mul( mv.m_right, front - 7.5f ) ), across ) );
                for ( int k = 0; k < 3; ++k )
                    if ( wagon.m_hasBase )
                        drawMesh( wagon.m_base, lit, place( add( mv.m_pos, mul( mv.m_right, front - 22.5f - 14.5f * k ) ), across ) );
            }
        }
        else if ( mv.m_kind == "plane" || mv.m_kind == "blast" )
            drawPlane( w, mv, lit );   // RenderPlaces.cpp
        else if ( mv.m_kind == "drawbridge" )
        {
            const ModelMesh &leaf = modelOf( "bridge_leaf" ), &gap = modelOf( "bridge_gap" );
            float            sx = ( 2.0f * mv.m_half + 2.0f ) / 20.0f, sz = mv.m_len / 24.0f, ang = ( st == 2 ? amount : 0.0f ) * 70.0f * Deg;
            if ( ang > 0.01f && gap.m_hasBase && !shadow )
                drawMesh( gap.m_base, lit, MatrixMultiply( MatrixScale( ( 2.0f * mv.m_half + 4.0f ) / 24.0f, 1, sz ), place( mv.m_pos, head ) ) );
            for ( int side = -1; side <= 1; side += 2 )
            {
                Vector2 hinge = add( mv.m_pos, mul( mv.m_dir, side * mv.m_len * 0.5f ) );
                Matrix  m = MatrixMultiply( MatrixMultiply( MatrixScale( sx, 1, sz ), MatrixRotateX( ang ) ),
                                            place( hinge, side < 0 ? head : back, 0.02f ) );
                if ( leaf.m_hasBase ) drawMesh( leaf.m_base, lit, m );
            }
        }
    }
    {
        std::string rockModel = g_data.model( "rock_snow" ) && m_venue && ( m_venue->m_name == "pass" || m_venue->m_name == "lake" ) ? "rock_snow"
                                : g_data.model( "rock_red" ) ? "rock_red" : "_barrel";
        const ModelMesh &rm = modelOf( rockModel );
        for ( const Rock &r : w.m_rocks )
        {
            if ( r.m_piece ) continue;
            float y = r.m_age < 0 ? 30.0f * ( r.m_age / -1.8f ) * ( r.m_age / -1.8f ) : 0.0f;
            if ( rm.m_hasBase ) drawMesh( rm.m_base, lit, place( r.m_pos, r.m_r * 2.3f, y, r.m_r / 1.3f ) );
        }
    }
    drawFloes( w, lit );
    drawBreaks( w, lit, shadow );
    for ( const Lost &l : w.m_lost )
    {
        // What a monster lost, before it blows up (Boss.cpp).
        const ModelMesh &m = g.m_forge.get( g_data, l.m_model, l.m_car >= 0 ? w.m_cars[(size_t)l.m_car].m_setup.m_paint : Paint() );
        if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( l.m_pos, l.m_head, l.m_y ) );
    }
    for ( const Barrel &b : w.m_barrels )
        if ( !b.m_gone )
        {
            const ModelMesh &m = modelOf( g_data.model( "barrel_explosive" ) ? "barrel_explosive" : "_barrel" );
            if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( b.m_pos, 0 ) );
        }
    for ( const Pickup &p : w.m_pickups )
    {
        if ( p.m_respawn > 0 ) continue;
        std::string name = "pickup_" + ( p.m_kind == "cash3" ? std::string( "cash" ) : p.m_kind );
        if ( !g_data.model( name ) ) name = p.m_kind == "mystery" ? "_coffin" : "_pickup";
        const ModelMesh &m = modelOf( name );
        float bob = ( p.m_air ? 2.3f : 0.35f ) + 0.25f * std::sin( p.m_spin * 3.0f );
        if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0.12f + 0.1f * std::sin( p.m_spin * 6.0f ) } );
        if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( p.m_pos, p.m_spin * 1.6f, bob, p.m_kind == "loot" ? 1.5f : 1.0f ) );
    }
    if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    for ( const Hazard &h : w.m_hazards )
    {
        if ( h.m_kind == Hazard::COFFIN )
        {
            const ModelMesh &m = modelOf( h.m_look.empty() ? "_bier" : h.m_look );
            float            sway = 0.05f * std::sin( h.m_age * 9.0f );
            Matrix           xf = place( h.m_pos, headingOf( h.m_dir ) + sway, 0.0f );
            if ( h.m_look == "haz_tyre" || h.m_look == "haz_bottle" )
            {
                // They roll, about their own middle.
                float r = h.m_look == "haz_tyre" ? 0.62f : 0.42f;
                xf = MatrixMultiply( MatrixMultiply( MatrixTranslate( 0, -r, 0 ), MatrixRotateX( -h.m_roll / r ) ), MatrixMultiply( MatrixTranslate( 0, r, 0 ), xf ) );
            }
            if ( m.m_hasBase ) drawMesh( m.m_base, lit, xf );
        }
        else if ( h.m_kind == Hazard::MINE )
        {
            const ModelMesh &m = modelOf( h.m_wreath ? "_wreath" : g_data.model( "mine_live" ) ? "mine_live" : "_mine" );
            if ( !shadow )
            {
                bool  armed = h.m_age >= h.m_arm;
                float blink = armed && std::fmod( m_time + h.m_pos.x, 0.8f ) < 0.15f ? 0.6f : 0.0f;
                setVec4( g.m_lit, "tint", { 1, 1, 1, blink } );
            }
            if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( h.m_pos, h.m_pos.x ) );
        }
        else if ( h.m_kind == Hazard::SPIKES )
        {
            const ModelMesh &m = modelOf( "_spikes" );
            if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( h.m_pos, headingOf( h.m_dir ) + Pi * 0.5f ) );
        }
    }
    if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    for ( const Rocket &r : w.m_rockets )
    {
        const ModelMesh &m = modelOf( r.m_kind == FrontE::HARPOON ? "_harpoon" : r.m_kind == FrontE::WREATH ? "_wreath" : "_rocket" );
        // The wreath spins as it is thrown, in an arc.
        bool  wreath = r.m_kind == FrontE::WREATH;
        float y = wreath ? 1.2f + 2.2f * std::sin( Pi * clampf( 1.0f - r.m_life / 1.2f, 0, 1 ) ) : 0.9f;
        if ( m.m_hasBase ) drawMesh( m.m_base, lit, place( r.m_pos, wreath ? r.m_life * 14.0f : r.m_head, y ) );
        if ( r.m_kind == FrontE::HARPOON && r.m_owner >= 0 ) rope( ropeEnd( w.m_cars[r.m_owner] ), { r.m_pos.x, 0.9f, r.m_pos.y }, 0.0f );
    }
    for ( const Rope &r : w.m_ropes )
    {
        const Car &a = w.m_cars[r.m_from], &b = w.m_cars[r.m_to];
        if ( b.m_gone ) continue;
        float l = len( sub( b.m_pos, a.m_pos ) );
        rope( ropeEnd( a ), { b.m_pos.x, 0.8f + b.m_y, b.m_pos.y }, clampf( ( r.m_rest + 0.5f - l ) * 0.25f, 0.0f, 0.6f ) );
    }
    for ( size_t i = 0; i < w.m_cars.size(); ++i )
        if ( sight().ball( { w.m_cars[i].m_pos.x, w.m_cars[i].m_y + 1.0f, w.m_cars[i].m_pos.y }, w.m_cars[i].m_len + 4.0f ) ) drawCar( w, (int)i, shadow );
    drawTow( w, shadow );
    drawPieces( w, lit );
    if ( !shadow )
    {
        // The ground after all that stands on it, the road before the land under it: its shader is the dearest, and what
        // is hidden costs nothing.
        gpuClock().mark( "ground" );
        noiseBound();
        bindRelief( ReliefSlot, g.m_relief );
        for ( size_t k = 0; k < w.m_pieces.size() && k < m_spills.size(); ++k )
            if ( w.m_pieces[k].m_phase == Piece::DOWN && m_spills[k].vertexCount )
            {
                const PieceSpot &p = m_track->m_pieces[k];
                float            s = std::max( 0.05f, World::spillShare( w.m_pieces[k].m_t ) );
                drawMesh( m_spills[k], g.m_surfMat, MatrixMultiply( MatrixScale( s, 1, s ), MatrixTranslate( p.m_land.x, 0.05f, p.m_land.y ) ) );
            }
        drawGrowth( w );
        gpuClock().mark( "ground" );
        wakes( w );
        drawMesh( m_road, g.m_surfMat, MatrixIdentity() );
        drawMesh( m_ground, g.m_surfMat, MatrixIdentity() );
        gpuClock().mark( "decals" );
        drawDecals( w );
    }
    if ( !shadow )
        for ( const Ghost &s : m_spirits )
        {
            if ( !s.m_on ) continue;
            const ModelMesh &m = g.m_forge.get( g_data, s.m_model, s.m_paint );
            // Pale and green, a faint glow that flickers (more glow and the night's bloom turns it into a white block).
            setVec4( g.m_lit, "tint", { 0.35f, 0.85f, 0.55f, 0.14f + 0.06f * std::sin( m_time * 7.0f + s.m_pos.x ) } );
            if ( m.m_hasBase ) drawMesh( m.m_base, g.m_litMat, place( s.m_pos, s.m_head, 0.2f + 0.1f * std::sin( m_time * 2.0f ) ) );
        }
    if ( !shadow && m_ghost.m_on )
    {
        const ModelMesh &m = g.m_forge.get( g_data, m_ghost.m_model, m_ghost.m_paint );
        setVec4( g.m_lit, "tint", { 0.5f, 0.7f, 1.0f, 0.35f + 0.1f * std::sin( m_time * 5.0f ) } );
        if ( m.m_hasBase ) drawMesh( m.m_base, g.m_litMat, place( m_ghost.m_pos, m_ghost.m_head, 0.05f ) );
    }
    if ( !shadow ) setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
}

void Renderer::drawModel( const std::string &name, Matrix xf, const Material &mat )
{
    const ModelMesh &m = modelOf( name );
    if ( m.m_hasBase ) drawMesh( m.m_base, mat, xf );
}

void Renderer::addLight( Vector3 p, Color c, float r, float power )
{
    int maxLights = m_quality == 0 ? 10 : m_quality == 1 ? 18 : MaxLights;
    if ( (int)m_frameLights.size() >= maxLights || power <= 0 ) return;
    m_frameLights.push_back( { p.x, p.y, p.z, r } );
    m_frameColors.push_back( { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, power } );
}

void Renderer::drawLit( const Mesh &m, Matrix xf )
{
    setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    drawMesh( m, g.m_litMat, xf );
}

void Renderer::figureThing( const std::string &model, const Matrix &xf, bool shadow )
{
    const ModelMesh &m = modelOf( model );
    if ( m.m_hasBase ) drawMesh( m.m_base, shadow ? g.m_depthMat : g.m_litMat, xf );
}

bool Renderer::figure( int slot, const std::string &outfit, PersonAct act, float t, float seed, const Matrix &xf, bool shadow, const char *hand )
{
    return people().ready() && drawPersonAt( slot, people().outfit( outfit ), act, t, seed, xf, shadow ? g.m_depthMat : g.m_litMat, hand );
}

void Renderer::indoors( Vector3 ambient, Vector3 key )
{
    for ( Shader s : { g.m_lit, g.m_smoke } )
    {
        setFloat( s, "fogDensity", 0.0f );
        setVec3( s, "ambient", ambient );
        setVec3( s, "sunColor", key );
    }
    // What the paint mirrors: a dark ceiling, the lamps.
    setVec3( g.m_lit, "envTop", { 0.10f, 0.095f, 0.09f } );
    setVec3( g.m_lit, "envSide", { 0.05f, 0.048f, 0.046f } );
    setVec3( g.m_lit, "envLampA", { 1.5f, 1.3f, 1.0f } );
    setVec3( g.m_lit, "envLampB", { 0.9f, 0.6f, 0.42f } );
    setVec4( g.m_lit, "envWay", { 0.3f, 0.95f, 8.0f, 45.0f } );
    setFloat( g.m_lit, "gloss", PropGloss );
    setFloat( g.m_lit, "emitBoost", 1.6f );
}

void Renderer::drawTow( const World &w, bool shadow )
{
    if ( !m_track || w.m_mode == ModeE::DERBY ) return;
    Material &lit = shadow ? g.m_depthMat : g.m_litMat;
    for ( const Car &c : w.m_cars )
    {
        if ( !c.m_wrecked && !c.m_collected ) continue;
        Vector2 at = c.m_tow >= 0 ? c.m_towAt : c.m_pos;
        // The marshals: from the wreck until it is gone, one beside it and one before it, waving yellow.
        if ( c.m_tow < World::TowLift + 1.0f && !( c.m_gone && c.m_tow < 0 ) )
        {
            TrackPos           tp = m_track->locate( at, c.m_hint );
            const TrackSample &ts = m_track->m_s[(size_t)tp.m_i];
            float              side = tp.m_lat >= 0 ? 1.0f : -1.0f;
            float              off = ts.m_shoulder >= 1.4f ? ts.m_half + ts.m_shoulder - 0.6f : ts.m_half + ts.m_shoulder + 1.2f;
            const ModelMesh   &body = modelOf( "fig_marshal" ), &flag = modelOf( "flag_yellow" );
            for ( int k = 0; k < 2; ++k )
            {
                float              s = m_track->wrap( tp.m_s - ( k == 0 ? 2.0f : 30.0f ) );
                const TrackSample &ms = m_track->sampleAt( s );
                Vector2            p = m_track->pointAt( s, side * off );
                float              face = headingOf( mul( ms.m_right, -side ) );
                Matrix             xf = MatrixMultiply( MatrixRotateY( -face ), MatrixTranslate( p.x, 0, p.y ) );
                if ( drawPerson( 1000 + (int)( &c - w.m_cars.data() ) * 2 + k, "marshal", PersonAct::FLAG, tick30( m_time, 0.37f * k ),
                                 0.37f * k + 0.11f, xf, lit ) )
                    continue;
                if ( body.m_hasBase ) drawMesh( body.m_base, lit, xf );
                if ( body.m_hasHead ) drawMesh( body.m_head, lit, xf );
                float  wave = 0.55f * std::sin( m_time * 7.0f + k * 1.7f );
                Matrix fx = MatrixMultiply( MatrixMultiply( MatrixRotateZ( wave ), MatrixTranslate( 0.34f, 1.72f, 0.0f ) ), xf );
                if ( flag.m_hasBase ) drawMesh( flag.m_base, lit, fx );
            }
        }
        if ( c.m_tow < 0 ) continue;
        // The hook: down from Graves & Sons' airship (above the picture) in two and a half seconds, on the roof until
        // the lift, then up with the wreck. The cable goes up out of sight.
        float up = std::max( 0.0f, c.m_tow - World::TowLift );
        float lift = 1.8f * up * up + 0.6f * up;
        float top = std::min( 44.0f, m_view.m_height * 0.6f );
        float d = std::min( 1.0f, c.m_tow / 2.5f );
        float y = c.m_tow < 2.5f ? lerpf( top, 1.9f, d * d * ( 3.0f - 2.0f * d ) ) : 1.9f + lift;
        if ( y > top ) continue;
        const ModelMesh &hook = modelOf( "tow_hook" );
        Matrix           hx = MatrixMultiply( MatrixRotateY( c.m_tow * 0.3f ), MatrixTranslate( at.x, y, at.y ) );
        if ( hook.m_hasBase ) drawMesh( hook.m_base, lit, hx );
        if ( !shadow ) DrawCylinderEx( { at.x, y + 0.9f, at.y }, { at.x, top, at.y }, 0.05f, 0.05f, 5, { 26, 24, 24, 255 } );
    }
}

void Renderer::drawDecals( const World &w )
{
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode( BLEND_ALPHA );
    // Skid marks and scorches: flat quads a hair above the road.
    rlSetTexture( g.m_tex[T_SOFT].id );
    rlBegin( RL_QUADS );
    for ( const Mark &mk : m_marks )
    {
        if ( mk.m_alpha <= 0 ) continue;
        Color c = mk.m_color;
        c.a = (unsigned char)( mk.m_alpha * 255 );
        rlColor4ub( c.r, c.g, c.b, c.a );
        if ( mk.m_a.x == mk.m_b.x && mk.m_a.y == mk.m_b.y )
        {
            float r = mk.m_w;
            rlTexCoord2f( 0, 0 ); rlVertex3f( mk.m_a.x - r, 0.06f, mk.m_a.y - r );
            rlTexCoord2f( 0, 1 ); rlVertex3f( mk.m_a.x - r, 0.06f, mk.m_a.y + r );
            rlTexCoord2f( 1, 1 ); rlVertex3f( mk.m_a.x + r, 0.06f, mk.m_a.y + r );
            rlTexCoord2f( 1, 0 ); rlVertex3f( mk.m_a.x + r, 0.06f, mk.m_a.y - r );
            continue;
        }
        Vector2 d = norm( sub( mk.m_b, mk.m_a ) ), s = mul( perp( d ), mk.m_w * 0.5f );
        // The soft texture's middle row: a line that fades only at its sides.
        rlTexCoord2f( 0.0f, 0.5f ); rlVertex3f( mk.m_a.x - s.x, 0.055f, mk.m_a.y - s.y );
        rlTexCoord2f( 1.0f, 0.5f ); rlVertex3f( mk.m_a.x + s.x, 0.055f, mk.m_a.y + s.y );
        rlTexCoord2f( 1.0f, 0.5f ); rlVertex3f( mk.m_b.x + s.x, 0.055f, mk.m_b.y + s.y );
        rlTexCoord2f( 0.0f, 0.5f ); rlVertex3f( mk.m_b.x - s.x, 0.055f, mk.m_b.y - s.y );
    }
    // The shadow right under a car in the air (and under what hangs behind a ramp): how high it is, at night too.
    auto under = [&]( Vector2 p, Vector2 f, float len2, float wid2, float a ) {
        Vector2 r = perp( f ), x = mul( r, wid2 ), z = mul( f, len2 );
        rlColor4ub( 0, 0, 0, (unsigned char)( 255 * clampf( a, 0, 1 ) ) );
        rlTexCoord2f( 0, 0 ); rlVertex3f( p.x - x.x - z.x, 0.068f, p.y - x.y - z.y );
        rlTexCoord2f( 0, 1 ); rlVertex3f( p.x - x.x + z.x, 0.068f, p.y - x.y + z.y );
        rlTexCoord2f( 1, 1 ); rlVertex3f( p.x + x.x + z.x, 0.068f, p.y + x.y + z.y );
        rlTexCoord2f( 1, 0 ); rlVertex3f( p.x + x.x - z.x, 0.068f, p.y + x.y - z.y );
    };
    // Every car dims the ground round its sills, by day and night: a rounded box that fades over half a metre and more.
    auto skirt = [&]( Vector2 p, Vector2 f, float len2, float wid2, float fade, float a ) {
        Vector2     r = perp( f );
        const float u[4] = { 0.02f, 0.5f, 0.5f, 0.98f }, x[4] = { -wid2 - fade, -wid2 + 0.25f, wid2 - 0.25f, wid2 + fade },
                    z[4] = { -len2 - fade, -len2 + 0.25f, len2 - 0.25f, len2 + fade };
        rlColor4ub( 0, 0, 0, (unsigned char)( 255 * clampf( a, 0, 1 ) ) );
        auto at = [&]( int i, int k ) {
            rlTexCoord2f( u[i], u[k] );
            rlVertex3f( p.x + r.x * x[i] + f.x * z[k], 0.066f, p.y + r.y * x[i] + f.y * z[k] );
        };
        for ( int i = 0; i < 3; ++i )
            for ( int k = 0; k < 3; ++k ) at( i, k ), at( i, k + 1 ), at( i + 1, k + 1 ), at( i + 1, k );
    };
    for ( const Car &c : w.m_cars )
        if ( !c.m_gone && c.m_tow < 0 && c.m_dunk <= 0 && c.m_y < 0.6f && !c.m_tip )
            skirt( c.m_pos, c.fwd(), c.m_len * 0.5f, c.m_wid * 0.5f, 0.75f, lerpf( 0.62f, 0.86f, m_night ) * ( 1.0f - c.m_y / 0.6f ) );
    for ( const Car &c : w.m_cars )
        if ( c.m_y > 0.15f || ( c.m_tip && !c.m_gone && c.m_tow < 0 ) ) under( c.m_pos, c.fwd(), c.m_len * 0.62f, c.m_wid * 0.7f, 0.8f - c.m_y * 0.08f );
    for ( const Pickup &p : w.m_pickups )
        if ( p.m_air && p.m_respawn <= 0 ) under( p.m_pos, { 1, 0 }, 1.1f, 1.1f, 0.5f );
    // Oil slicks.
    for ( const Hazard &h : w.m_hazards )
    {
        if ( h.m_kind != Hazard::OIL ) continue;
        float r = h.m_r * std::min( 1.0f, 0.3f + h.m_age * 3.0f ) * 1.3f;
        float a = h.m_life - h.m_age < 3.0f ? ( h.m_life - h.m_age ) / 3.0f : 1.0f;
        // Lobes round the middle, each laid down three times: the soft blobs close up into a puddle with an edge and
        // splashes round it. The last coat shimmers blue and violet.
        Rng rng;
        rng.seed( (uint32_t)( std::fabs( h.m_pos.x ) * 131.0f + std::fabs( h.m_pos.y ) * 717.0f ) + 5u );
        for ( int k = 0; k < 15; ++k )
        {
            bool    splash = k > 9;
            float   ang = k * 2.399f + rng.range( -0.4f, 0.4f ), d = k == 0 ? 0.0f : splash ? r * rng.range( 0.75f, 1.05f ) : r * rng.range( 0.2f, 0.5f );
            float   q = k == 0 ? r * 0.8f : splash ? r * rng.range( 0.1f, 0.2f ) : r * rng.range( 0.35f, 0.6f );
            Vector2 p = add( h.m_pos, { std::cos( ang ) * d, std::sin( ang ) * d } );
            for ( int coat = 0; coat < 4; ++coat )
            {
                bool  sheen = coat == 3;
                float qq = sheen ? q * 0.55f : q;
                if ( sheen && ( splash || k % 3 == 0 ) ) continue;
                if ( sheen )
                    rlColor4ub( k % 2 ? 70 : 40, k % 2 ? 40 : 66, 92, (unsigned char)( 70 * a ) );
                else
                    rlColor4ub( 5, 5, 8, (unsigned char)( 225 * a ) );
                rlTexCoord2f( 0, 0 ); rlVertex3f( p.x - qq, 0.065f, p.y - qq );
                rlTexCoord2f( 0, 1 ); rlVertex3f( p.x - qq, 0.065f, p.y + qq );
                rlTexCoord2f( 1, 1 ); rlVertex3f( p.x + qq, 0.065f, p.y + qq );
                rlTexCoord2f( 1, 0 ); rlVertex3f( p.x + qq, 0.065f, p.y - qq );
            }
        }
    }
    // The racing line (the option): a soft band along its points, each corner in its own colour, joined at the
    // bisectors so the band bends without gaps.
    for ( size_t i = 0; i + 1 < m_guide.size(); ++i )
    {
        const GuidePoint &a = m_guide[i], &b = m_guide[i + 1];
        Vector2           d = sub( b.m_pos, a.m_pos );
        if ( len( d ) > 6.0f || len( d ) < 1e-3f ) continue;
        auto side = [&]( size_t k ) {
            Vector2 p = m_guide[k > 0 ? k - 1 : k].m_pos, q = m_guide[k + 1 < m_guide.size() ? k + 1 : k].m_pos;
            Vector2 t = sub( q, p );
            return mul( perp( len( t ) > 1e-3f ? norm( t ) : norm( d ) ), 0.7f );
        };
        Vector2 sa = side( i ), sb = side( i + 1 );
        rlColor4ub( a.m_color.r, a.m_color.g, a.m_color.b, a.m_color.a );
        rlTexCoord2f( 0.0f, 0.5f ); rlVertex3f( a.m_pos.x - sa.x, 0.07f, a.m_pos.y - sa.y );
        rlTexCoord2f( 1.0f, 0.5f ); rlVertex3f( a.m_pos.x + sa.x, 0.07f, a.m_pos.y + sa.y );
        rlColor4ub( b.m_color.r, b.m_color.g, b.m_color.b, b.m_color.a );
        rlTexCoord2f( 1.0f, 0.5f ); rlVertex3f( b.m_pos.x + sb.x, 0.07f, b.m_pos.y + sb.y );
        rlTexCoord2f( 0.0f, 0.5f ); rlVertex3f( b.m_pos.x - sb.x, 0.07f, b.m_pos.y - sb.y );
    }
    rlEnd();
    rlSetTexture( 0 );
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableDepthMask();
}

void Renderer::drawParticles()
{
    if ( m_parts.empty() ) return;
    Matrix  view = GetCameraMatrix( m_cam );
    Vector3 right = { view.m0, view.m4, view.m8 }, up = { view.m1, view.m5, view.m9 };
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    drawBodies( g.m_smoke, g.m_fire.texture, right, up, { view.m2, view.m6, view.m10 } );
    for ( int pass = 0; pass < 2; ++pass )
    {
        bool additive = pass == 1;
        BeginBlendMode( additive ? BLEND_ADDITIVE : BLEND_ALPHA );
        Vector3 toCam = { view.m2, view.m6, view.m10 };
        for ( int tex = 0; tex < T_COUNT; ++tex )
        {
            if ( !g.m_tex[tex].id ) continue;   // fire and smoke: drawn above
            bool any = false;
            for ( const Particle &p : m_parts )
                if ( p.m_add == additive && p.m_tex == tex )
                {
                    any = true;
                    break;
                }
            if ( !any ) continue;
            BeginShaderMode( g.m_sprite );
            setFloat( g.m_sprite, "boost", additive ? 1.6f : 1.0f );
            rlSetTexture( g.m_tex[tex].id );
            rlBegin( RL_QUADS );
            for ( const Particle &p : m_parts )
            {
                if ( p.m_add != additive || p.m_tex != tex || p.m_age < 0 ) continue;
                float t = p.m_age / p.m_life;
                float s = lerpf( p.m_size0, p.m_size1, t );
                Color c = mixColor( p.m_c0, p.m_c1, t );
                float k = additive ? p.m_boost / 1.6f : 1.0f;
                rlColor4ub( (unsigned char)clampf( c.r * k, 0, 255 ), (unsigned char)clampf( c.g * k, 0, 255 ),
                            (unsigned char)clampf( c.b * k, 0, 255 ), c.a );
                Vector3 r2, u2;
                if ( tex == T_DROP )
                {
                    r2 = Vector3Scale( right, s * 0.15f );
                    u2 = Vector3Scale( Vector3Normalize( p.m_vel ), s * 4.0f );
                }
                else if ( tex == T_RING )
                {
                    r2 = { s, 0, 0 };
                    u2 = { 0, 0, s };
                }
                else
                {
                    float cs = std::cos( p.m_rot ), sn = std::sin( p.m_rot );
                    r2 = Vector3Add( Vector3Scale( right, cs * s ), Vector3Scale( up, sn * s ) );
                    u2 = Vector3Add( Vector3Scale( right, -sn * s ), Vector3Scale( up, cs * s ) );
                }
                // A big puff or flame comes forward by a good part of its size: a sheet inside a car would cut its body in slices.
                Vector3 at = p.m_pos;
                if ( tex != T_DROP && tex != T_RING && s > 0.35f ) at = Vector3Add( at, Vector3Scale( toCam, std::min( 0.7f * ( s - 0.35f ), additive ? 0.6f : 1.2f ) ) );
                Vector3 a = Vector3Subtract( Vector3Subtract( at, r2 ), u2 );
                Vector3 b = Vector3Add( Vector3Subtract( at, u2 ), r2 );
                Vector3 c2 = Vector3Add( Vector3Add( at, r2 ), u2 );
                Vector3 d = Vector3Subtract( Vector3Add( at, u2 ), r2 );
                auto corner = [&]( float u, float v, Vector3 q ) {
                    rlTexCoord2f( u, v );
                    rlVertex3f( q.x, q.y, q.z );
                };
                corner( 0, 1, a );
                corner( 1, 1, b );
                corner( 1, 0, c2 );
                corner( 0, 0, d );
            }
            rlEnd();
            rlDrawRenderBatchActive();
            EndShaderMode();
        }
        rlSetTexture( 0 );
        EndBlendMode();
    }
    rlEnableDepthMask();
}

void Renderer::drawBullets( const World &w )
{
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode( BLEND_ADDITIVE );
    BeginShaderMode( g.m_sprite );
    setFloat( g.m_sprite, "boost", 2.5f );
    rlSetTexture( g.m_tex[T_STREAK].id );
    rlBegin( RL_QUADS );
    for ( const Bullet &b : w.m_bullets )
    {
        if ( b.m_kind == 1 ) continue;
        Vector2 d = norm( b.m_vel ), s = mul( perp( d ), b.m_kind == 2 ? 0.25f : 0.12f );
        float   l = b.m_kind == 2 ? 1.8f : 2.4f;
        Vector2 a = sub( b.m_pos, mul( d, l ) ), e = b.m_pos;
        rlColor4ub( b.m_color.r, b.m_color.g, b.m_color.b, 255 );
        rlTexCoord2f( 0, 0 ); rlVertex3f( a.x - s.x, 0.95f, a.y - s.y );
        rlTexCoord2f( 0, 1 ); rlVertex3f( a.x + s.x, 0.95f, a.y + s.y );
        rlTexCoord2f( 1, 1 ); rlVertex3f( e.x + s.x, 0.95f, e.y + s.y );
        rlTexCoord2f( 1, 0 ); rlVertex3f( e.x - s.x, 0.95f, e.y - s.y );
    }
    // Brake lights (white backing up) and the headlights' glow seen from above.
    for ( const Car &c : w.m_cars )
    {
        if ( c.m_wrecked || c.m_tip ) continue;
        Vector2 f = c.fwd(), r = c.right();
        float   high = 0.8f + c.m_y;
        for ( float sd : { -1.0f, 1.0f } )
        {
            if ( c.m_brakeLight > 0 || c.m_reverseLight > 0 )
            {
                Vector2 p = add( c.m_pos, add( mul( f, -c.m_len * 0.5f ), mul( r, sd * c.m_wid * 0.33f ) ) );
                if ( c.m_reverseLight > 0 ) rlColor4ub( 255, 250, 235, 255 );
                else rlColor4ub( 255, 40, 20, 255 );
                rlTexCoord2f( 0, 0 ); rlVertex3f( p.x - 0.35f, high, p.y );
                rlTexCoord2f( 0, 1 ); rlVertex3f( p.x, high, p.y + 0.35f );
                rlTexCoord2f( 1, 1 ); rlVertex3f( p.x + 0.35f, high, p.y );
                rlTexCoord2f( 1, 0 ); rlVertex3f( p.x, high, p.y - 0.35f );
            }
            if ( m_dark && lampOn( 0.2f + 0.04f * (float)( &c - w.m_cars.data() ) ) > 0 )
            {
                Vector2 p = add( c.m_pos, add( mul( f, c.m_len * 0.5f ), mul( r, sd * c.m_wid * 0.33f ) ) );
                rlColor4ub( 255, 240, 200, 200 );
                rlTexCoord2f( 0, 0 ); rlVertex3f( p.x - 0.4f, high, p.y );
                rlTexCoord2f( 0, 1 ); rlVertex3f( p.x, high, p.y + 0.4f );
                rlTexCoord2f( 1, 1 ); rlVertex3f( p.x + 0.4f, high, p.y );
                rlTexCoord2f( 1, 0 ); rlVertex3f( p.x, high, p.y - 0.4f );
            }
        }
    }
    rlEnd();
    rlSetTexture( 0 );
    rlDrawRenderBatchActive();
    EndShaderMode();
    EndBlendMode();
    rlEnableDepthMask();
}

void Renderer::render( const World &w, const View &v )
{
    m_timer.begin();
    m_view = v;
    float h = v.m_height;
    float shake = v.m_shake;
    Vector3 jitter = { ( noise2( m_time * 20, 1 ) - 0.5f ) * shake * 1.6f, 0, ( noise2( 3, m_time * 20 ) - 0.5f ) * shake * 1.6f };
    m_cam.target = Vector3Add( { v.m_focus.x, 0, v.m_focus.y - h * 0.06f }, jitter );
    m_cam.position = Vector3Add( { v.m_focus.x, h, v.m_focus.y + h * 0.36f }, jitter );
    m_cam.up = { 0, 1, 0 };
    if ( v.m_free )
    {
        // Round the point on the ground, as far away as the race's camera at this height.
        float   e = clampf( v.m_tilt, 30.0f, 89.0f ) * Deg, far = h * 1.085f;
        Vector2 way = headingDir( v.m_yaw );
        m_cam.target = { v.m_focus.x, 0, v.m_focus.y };
        m_cam.position = { v.m_focus.x - way.x * far * std::cos( e ), far * std::sin( e ), v.m_focus.y - way.y * far * std::cos( e ) };
    }
    m_cam.fovy = 45.0f;
    if ( m_dayRuns ) passDay( w );
    lookFrame( w );
    lights( w );
    if ( m_stickerDirty ) buildSticker();
    for ( size_t i = 0; i < w.m_cars.size(); ++i )
    {
        const Car &c = w.m_cars[i];
        if ( !c.m_st ) livery( (int)i, *c.m_def, c.m_setup.m_paint, c.m_setup.m_paint.m_tally + c.m_wrecks, (int)i == m_stickerCar || (int)i == m_roofCoffin || c.m_setup.m_gunner > 0 );
    }
    if ( !m_fieldBuilt )
        for ( const Car &c : w.m_cars ) g.m_forge.get( g_data, c.model(), c.m_setup.m_paint );
    m_fieldBuilt = true;
    if ( ( m_bannerDirty || !m_paintTex.id ) && !m_roadAds.empty() ) buildPaint();
    if ( m_bannerDirty && !m_banners.empty() ) buildBanners();
    setAnimUniforms();
    gpuClock().mark( "ruts" );
    digRuts();
    gpuClock().mark( "shadow" );
    if ( m_track ) shadowPass( w );
    gpuClock().mark( "lamps" );
    for ( float &on : m_lampOn ) on = 0.0f;
    if ( m_track && m_dark ) lampShadows( w );
    BeginTextureMode( m_hdr );
    smoothBegin( m_smooth );
    gpuClock().mark( "things" );
    Color fog = m_venue ? m_venue->m_fog : Color{ 30, 30, 36, 255 };
    auto lit = [&]( unsigned char c, float add ) { return (unsigned char)std::min( 255.0f, c + add * m_flash ); };
    if ( m_flash > 0 ) fog = { lit( fog.r, 110 ), lit( fog.g, 120 ), lit( fog.b, 150 ), 255 };   // lightning lights the sky
    ClearBackground( fog );
    // The near plane well away from the eye: raylib's 0.01 m left ~3 cm depth steps at 70 m, and the road's layers
    // (road, patches, decals, a centimetre apart) flickered through each other.
    rlSetClipPlanes( std::max( 1.0, h * 0.25 ), 1200.0 );
    BeginMode3D( m_cam );
    setLookUniforms();
    rlActiveTextureSlot( 7 );
    rlEnableTexture( m_dryTex.id );
    rlActiveTextureSlot( 8 );
    rlEnableTexture( m_ruts.texture.id );
    rlActiveTextureSlot( 9 );
    rlEnableTexture( m_lampMap.depth.id );
    rlActiveTextureSlot( 10 );
    rlEnableTexture( m_shadow.depth.id );
    rlActiveTextureSlot( 0 );
    rlDisableBackfaceCulling();
    sight().off();
    sight().add( MatrixMultiply( rlGetMatrixModelview(), rlGetMatrixProjection() ) );
    if ( m_track ) drawScene( w, false );
    sight().off();
    if ( m_track ) drawFlyer( false );   // the helicopter, seen at the picture's edge (RenderLook.cpp)
    gpuClock().mark( "particles" );
    drawBullets( w );
    drawParticles();
    drawBeam();
    drawBolt();
    rlEnableBackfaceCulling();
    EndMode3D();
    rlSetClipPlanes( RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR );
    smoothEnd( m_smooth, m_hdr.id );
    EndTextureMode();
    gpuClock().mark( "bloom" );
    gatherWarp( w );
    post();
    gpuClock().mark( "" );
    m_timer.end();
}

void Renderer::showroom( const std::string &model, const Paint &paint, float yaw, float dist, const CarSetup *own )
{
    m_view.m_focus = { 0, 0 };
    m_view.m_height = dist;
    m_frameLights.clear();
    m_frameColors.clear();
    m_spotPos.clear();
    m_spotDir.clear();
    m_spotCol.clear();
    m_frameLights.push_back( { -4, 3, 4, 14 } );
    m_frameColors.push_back( { 0.6f, 0.7f, 1.0f, 1.2f } );
    m_frameLights.push_back( { 4, 2, -3, 12 } );
    m_frameColors.push_back( { 1.0f, 0.6f, 0.4f, 1.0f } );
    m_fireLight = -1;
    m_waveNow.clear();
    m_heatNow.clear();
    for ( float &on : m_lampOn ) on = 0.0f;
    const CarDef *def = nullptr;
    for ( const auto &[key, d] : g_data.m_cars )
        if ( d.m_model == model ) def = &d;
    if ( def ) livery( 0, *def, paint, std::max( 0, paint.m_tally ), false );
    const VenueDef *keep = m_venue;
    m_venue = nullptr;
    m_dark = false;
    m_night = 0.0f;
    m_sunDir = Vector3Normalize( { -0.4f, -0.8f, -0.45f } );
    m_cam.target = { 0, 0.5f, 0 };
    m_cam.position = { dist * 0.55f, dist * 0.55f, dist * 0.8f };
    m_cam.fovy = 35.0f;
    BeginTextureMode( m_hdr );
    smoothBegin( m_smooth );
    ClearBackground( { 12, 12, 16, 255 } );
    rlSetClipPlanes( 0.3, 200.0 );
    BeginMode3D( m_cam );
    setLookUniforms();
    for ( Shader s : { g.m_lit, g.m_surface } )
    {
        setFloat( s, "shadowOn", 0.0f );
        setFloat( s, "fogDensity", 0.0f );
        setVec3( s, "ambient", { 0.35f, 0.36f, 0.42f } );
        setVec3( s, "sunColor", { 1.3f, 1.25f, 1.15f } );
    }
    setFloat( g.m_lit, "specular", 0.6f );
    rlDisableBackfaceCulling();
    const ModelMesh &m = modelOf( model, paint );
    Matrix           xf = MatrixRotateY( yaw );
    setVec3( g.m_lit, "envTop", { 0.16f, 0.17f, 0.22f } );   // the garage's tubes run over the paint as the car turns
    setVec3( g.m_lit, "envSide", { 0.05f, 0.05f, 0.06f } );
    setVec3( g.m_lit, "envLampA", { 1.2f, 1.15f, 1.05f } );
    setVec3( g.m_lit, "envLampB", { 0.6f, 0.7f, 0.95f } );
    setVec4( g.m_lit, "envWay", { std::cos( yaw * 0.5f ), std::sin( yaw * 0.5f ), 8.0f, 45.0f } );
    setFloat( g.m_lit, "gloss", 0.9f );
    if ( def )
    {
        setVec4( g.m_lit, "carBox", carBox( *def ) );
        wearLivery( 0, *def, paint, 0.9f );
    }
    if ( def && panelBoxes( *def ).m_own ) rlEnableBackfaceCulling();   // a cabin with its lining, as on the road
    if ( m.m_hasBase ) drawMesh( m.m_base, g.m_litMat, xf );
    if ( m.m_hasHead ) drawMesh( m.m_head, g.m_litMat, xf );
    if ( m.m_hasSpin ) drawMesh( m.m_spin, g.m_litMat, xf );
    drawPanes( m, xf );
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    if ( def ) wearLivery( -1, *def, paint, 0 );
    for ( const WheelSpot &ws : m.m_wheels )
    {
        setVec4( g.m_lit, "tint", { ws.m_hub.r / 255.0f, ws.m_hub.g / 255.0f, ws.m_hub.b / 255.0f, 0 } );
        drawWheel( own && def ? kitWheel( ws, own->m_tires ) : ws, g.m_litMat, xf );
    }
    setFloat( g.m_lit, "gloss", PropGloss );
    setVec4( g.m_lit, "tint", { 1, 1, 1, 0 } );
    if ( own && def ) drawKit( *def, m, *own, 0, g.m_litMat, xf );
    // A floor that fades out.
    rlDrawRenderBatchActive();
    BeginBlendMode( BLEND_ALPHA );
    rlSetTexture( g.m_tex[T_SOFT].id );
    rlBegin( RL_QUADS );
    rlColor4ub( 50, 50, 60, 255 );
    float r = std::max( 3.0f, m.m_radius * 1.6f );
    rlTexCoord2f( 0, 0 ); rlVertex3f( -r, 0.0f, -r );
    rlTexCoord2f( 0, 1 ); rlVertex3f( -r, 0.0f, r );
    rlTexCoord2f( 1, 1 ); rlVertex3f( r, 0.0f, r );
    rlTexCoord2f( 1, 0 ); rlVertex3f( r, 0.0f, -r );
    rlEnd();
    rlSetTexture( 0 );
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableBackfaceCulling();
    EndMode3D();
    smoothEnd( m_smooth, m_hdr.id );
    EndTextureMode();
    m_venue = keep;
    // The garage's floor: no miniature's blur, the plain film grade.
    Grade grade = m_grade;
    m_grade = Grade();
    m_tiltNow = false;
    post();
    m_grade = grade;
}

void Renderer::gatherWarp( const World &w )
{
    m_waveNow.clear();
    m_heatNow.clear();
    if ( !m_warp || m_w <= 0 || m_h <= 0 ) return;
    // A point of the race on the picture (texture coordinates) and how many picture heights a metre is there.
    auto at = [&]( Vector3 p, float &metre ) {
        Vector2 a = project( p ), b = project( { p.x + 1.0f, p.y, p.z } );
        metre = len( sub( b, a ) ) / m_h;
        return Vector2{ a.x / m_w, 1.0f - a.y / m_h };
    };
    auto seen = []( Vector2 p, float r ) { return p.x > -r && p.x < 1 + r && p.y > -r && p.y < 1 + r; };
    std::vector<Wave> waves = m_waves;
    std::sort( waves.begin(), waves.end(), []( const Wave &a, const Wave &b ) { return a.m_power * ( 1 - a.m_age / a.m_life ) > b.m_power * ( 1 - b.m_age / b.m_life ); } );
    for ( const Wave &v : waves )
    {
        float   m, t = v.m_age / v.m_life;
        Vector2 p = at( v.m_pos, m );
        // Fast at first, then it spends itself.
        float r = v.m_power * 4.2f * ( 1.0f - ( 1.0f - t ) * ( 1.0f - t ) ) * m;
        if ( seen( p, r ) && (int)m_waveNow.size() < MaxWaves ) m_waveNow.push_back( { p.x, p.y, r, std::min( 0.28f * v.m_power * m, r * 0.32f ) * ( 1.0f - t ) } );
    }
    auto hot = [&]( Vector3 p, float metres, float strength ) {
        float   m;
        Vector2 q = at( p, m );
        if ( seen( q, 0.1f ) && (int)m_heatNow.size() < MaxHeat ) m_heatNow.push_back( { q.x, q.y, metres * m, strength * m } );
    };
    for ( const Wave &v : m_waves )
        if ( v.m_age > 0.1f ) hot( v.m_pos, v.m_power * 1.5f, 0.10f * ( 1.0f - v.m_age / v.m_life ) );
    for ( const Car &c : w.m_cars )
    {
        if ( c.m_gone ) continue;
        Vector2 f = c.fwd();
        if ( c.m_wrecked && c.m_wreckTime < 25.0f )
            hot( { c.m_pos.x, 1.2f, c.m_pos.y }, 4.6f, 0.09f * clampf( ( 25.0f - c.m_wreckTime ) / 6.0f, 0, 1 ) );
        else if ( !c.m_wrecked && c.m_nitroTime > 0 )
            hot( { c.m_pos.x - f.x * c.m_len * 0.9f, 0.6f, c.m_pos.y - f.y * c.m_len * 0.9f }, 2.8f, 0.10f );
        else if ( !c.m_wrecked && c.m_hp < c.m_maxHp * 0.25f )
            hot( { c.m_pos.x, 1.0f, c.m_pos.y }, 2.4f, 0.06f );
    }
}

void Renderer::post()
{
    Texture2D src = m_hdr.texture;
    float     threshold = 1.0f;
    Vector2   texel = { 1.0f / src.width, 1.0f / src.height };
    BeginTextureMode( m_bloom[0] );
    setVec2( g.m_prefilter, "texel", texel );
    setFloat( g.m_prefilter, "threshold", threshold );
    fullscreen( g.m_prefilter, src, m_bloom[0].texture.width, m_bloom[0].texture.height );
    EndTextureMode();
    for ( size_t i = 1; i < m_bloom.size(); ++i )
    {
        Texture2D from = m_bloom[i - 1].texture;
        BeginTextureMode( m_bloom[i] );
        setVec2( g.m_down, "texel", { 1.0f / from.width, 1.0f / from.height } );
        fullscreen( g.m_down, from, m_bloom[i].texture.width, m_bloom[i].texture.height );
        EndTextureMode();
    }
    for ( size_t i = m_bloom.size() - 1; i > 0; --i )
    {
        Texture2D from = m_bloom[i].texture;
        BeginTextureMode( m_bloom[i - 1] );
        BeginBlendMode( BLEND_ADDITIVE );
        setVec2( g.m_up, "texel", { 1.0f / from.width, 1.0f / from.height } );
        fullscreen( g.m_up, from, m_bloom[i - 1].texture.width, m_bloom[i - 1].texture.height );
        EndBlendMode();
        EndTextureMode();
    }
    gpuClock().mark( "blur" );
    miniaturePasses( m_tiltNow );
    gpuClock().mark( "final" );
    BeginTextureMode( m_out );
    Shader &f = g.m_final;
    setFloat( f, "exposure", 1.0f + m_flash * 0.8f );
    setFloat( f, "bloom", 0.5f );
    setFloat( f, "hurt", m_hurt );
    setFloat( f, "fade", m_fade );
    int waves = m_warp ? std::min( (int)m_waveNow.size(), MaxWaves ) : 0, heat = m_warp ? std::min( (int)m_heatNow.size(), MaxHeat ) : 0;
    setInt( f, "waveCount", waves );
    setInt( f, "heatCount", heat );
    if ( waves ) SetShaderValueV( f, uniformAt( f, "waves" ), m_waveNow.data(), SHADER_UNIFORM_VEC4, waves );
    if ( heat ) SetShaderValueV( f, uniformAt( f, "heat" ), m_heatNow.data(), SHADER_UNIFORM_VEC4, heat );
    setVec2( f, "warpK", { (float)m_w / std::max( 1, m_h ), std::fmod( m_time, 600.0f ) } );
    BeginShaderMode( f );
    SetShaderValueTexture( f, uniformAt( f, "bloomTex" ), m_bloom[0].texture );
    setPostUniforms( f, m_tiltNow );
    DrawTexturePro( src, { 0, 0, (float)src.width, (float)-src.height }, { 0, 0, (float)m_w, (float)m_h }, { 0, 0 }, 0, WHITE );
    EndShaderMode();
    EndTextureMode();
}

Vector2 Renderer::project( Vector3 p ) const { return GetWorldToScreenEx( p, m_cam, m_w, m_h ); }

}   // namespace grave
