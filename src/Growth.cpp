/**
 * @file Growth.cpp
 * @brief The plants' meshes, where they stand and how they are drawn; see Growth.h.
 * @author Rene Weller
 */
#include "Growth.h"

#include "Gpu.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace grave
{

namespace
{

// A blade's corner: where it is (in the plant's height), how far along the blade, what it is (0 leaf, 1 cattail, 2 petal),
// its shade, and which way the blade looks. The whole lighting happens here, at the corners.
const char *GrowthVs = R"(
layout( location = 0 ) in vec3 corner;
layout( location = 1 ) in vec3 blade;
layout( location = 2 ) in vec2 look;
layout( location = 5 ) in vec4 plant;      // x, z, how it is turned, how high
uniform mat4 viewProj;
uniform sampler2D rutMap;
uniform vec4 rutK;
uniform sampler2D noiseMap;
uniform sampler2D fbmMap;
uniform float landStyle;
uniform vec4 breeze;          // the way of the wind, how strong, the time
uniform vec4 pushAt[10];
uniform vec4 pushWay[10];
uniform int pushCount;
uniform vec3 rootCol;
uniform vec3 tipCol;
uniform vec3 bloomCol;
uniform float shore;          // 1: it stands where the water begins
uniform float pixel;          // how wide a pixel is, a metre from the eye
out vec3 lit;
float hash( vec2 p )
{
    vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
    p3 += dot( p3, p3.yzx + 33.33 );
    return fract( ( p3.x + p3.y ) * p3.z );
}
float noise( vec2 p )
{
    vec2 i = floor( p ), f = fract( p );
    f = f * f * ( 3.0 - 2.0 * f );
    return textureLod( noiseMap, ( i + f + 0.5 ) / 256.0, 0.0 ).r;
}
float fbm( vec2 p ) { return textureLod( fbmMap, p / 64.0, 0.0 ).r; }
float grows( vec2 w )
{
    // The ground's own patterns (the surface shader draws them by the same sums): nothing grows on paths, in oil, in
    // open water, on concrete.
    int st = int( landStyle + 0.5 );
    if ( st == 1 ) return 1.0 - smoothstep( 0.62, 0.68, fbm( w * 0.07 + 31.0 ) );
    if ( st == 2 ) return 1.0 - 0.8 * smoothstep( 0.55, 0.65, fbm( w * 0.03 + 5.0 ) );
    if ( st == 3 || st == 11 ) return smoothstep( 0.008, 0.020, abs( fbm( w * 0.016 + 9.0 ) - 0.5 ) );
    if ( st == 6 )
    {
        float pool = fbm( w * 0.05 + 21.0 );
        return shore > 0.5 ? smoothstep( 0.52, 0.57, pool ) * ( 1.0 - smoothstep( 0.63, 0.67, pool ) ) : 1.0 - smoothstep( 0.585, 0.61, pool );
    }
    if ( st == 9 ) return smoothstep( 0.012, 0.026, abs( fbm( w * 0.02 + 4.0 ) - 0.5 ) );
    if ( st == 14 ) return smoothstep( 0.615, 0.64, fbm( w * 0.022 + 8.0 ) );
    return 1.0;
}
void main()
{
    vec2  w = plant.xy;
    float lush = fbm( w * 0.11 + 47.0 ), h = plant.w * grows( w ) * ( 0.45 + 1.1 * lush );
    // Under something large (its shadow on the ground says so) there is nothing.
    // The same where a floor is laid.
    if ( contactRect.w > 0.0 )
    {
        vec3 under = texture( contactMap, ( w - contactRect.xy ) * contactRect.z ).rgb;
        h *= ( 1.0 - smoothstep( 0.80, 0.93, under.r ) ) * step( under.b, 0.5 );
    }
    if ( h < 0.07 )
    {
        lit = vec3( 0.0 );
        gl_Position = vec4( 2.0, 2.0, 2.0, 1.0 );
        return;
    }
    float down = smoothstep( 0.03, 0.22, textureLod( rutMap, vec2( ( w.x - rutK.x ) * rutK.z, 1.0 - ( w.y - rutK.y ) * rutK.z ), 0.0 ).r );
    // Gusts run over it as waves, each blade a little out of step.
    float own = hash( w * 3.1 ), run = dot( w, breeze.xy );
    float gust = 0.5 + 0.5 * sin( run * 0.42 - breeze.w * 2.1 + 3.0 * noise( w * 0.06 ) );
    vec2  bend = breeze.xy * breeze.z * ( 0.15 + 0.75 * gust * gust ) + 0.10 * ( 0.3 + breeze.z ) * vec2( sin( breeze.w * ( 2.3 + own ) + own * 40.0 ), cos( breeze.w * ( 1.9 + own ) + own * 31.0 ) );
    for ( int i = 0; i < COUNTED( pushCount ); ++i )
    {
        vec2  d = w - pushAt[i].xy;
        float l = length( d );
        if ( l >= pushAt[i].z ) continue;
        float k = 1.0 - l / pushAt[i].z;
        k = k * k * ( 3.0 - 2.0 * k );
        bend += ( d / max( l, 0.05 ) * pushAt[i].w + pushWay[i].xy ) * k;
        down = max( down, pushWay[i].z * smoothstep( 0.45, 0.75, k ) );
    }
    float t = blade.x, c = cos( plant.z ), s = sin( plant.z );
    // A blade thinner than a pixel would come and go as the picture moves: it is drawn a pixel wide and that much paler.
    float px = pixel * ( viewProj * vec4( w.x, 0.0, w.y, 1.0 ) ).w, full = 1.0;
    vec2  aside = vec2( -look.y, look.x );
    float half2 = dot( corner.xz, aside );
    vec3  from = corner;
    if ( blade.y > 1.5 ) full = min( 1.0, 0.20 * h / px );
    else if ( abs( half2 ) > 1e-4 && t < 0.99 )
    {
        float want = max( abs( half2 ), 0.55 * px / h );
        from.xz += aside * sign( half2 ) * ( want - abs( half2 ) );
        full = abs( half2 ) / want;
    }
    else full = min( 1.0, 0.07 * h / px );
    float much = length( bend );
    if ( much > 1.3 ) bend *= 1.3 / much;
    vec3 p = vec3( from.x * c - from.z * s, from.y, from.x * s + from.z * c );
    p.xz = p.xz * ( 1.0 + 0.35 * down ) + bend * t * t * ( 1.0 - 0.7 * down );
    p.y *= ( 1.0 - 0.86 * down ) / ( 1.0 + 0.55 * dot( bend, bend ) * t );
    p *= h;
    vec3  at = vec3( w.x + p.x, p.y + 0.015, w.y + p.z );
    vec2  face = vec2( look.x * c - look.y * s, look.x * s + look.y * c );
    vec3  n = normalize( vec3( face.x * 0.55, 1.0, face.y * 0.55 ) );
    vec3  col = blade.y > 1.5 ? bloomCol * ( 0.75 + 0.5 * hash( w * 5.0 + 2.0 ) ) : blade.y > 0.5 ? vec3( 0.13, 0.07, 0.035 ) : mix( rootCol, tipCol, t * ( 0.6 + 0.7 * lush ) );
    if ( blade.y > 1.5 && own > 0.6 ) col = col.zyx;
    col *= blade.z * ( 0.82 + 0.36 * own ) * ( blade.y > 0.5 ? 1.0 : mix( 0.55, 1.0, t ) ) * ( 1.0 - 0.25 * down );
    col = mix( mix( rootCol, tipCol, 0.35 ) * 0.85, col, max( full, 0.25 ) );
    lit = fogged( lighting( at, n, col, 0.0, 20.0 ), at );
    gl_Position = viewProj * vec4( at, 1.0 );
}
)";

const char *GrowthFs = R"(#version 330
in vec3 lit;
out vec4 finalColor;
void main() { finalColor = vec4( lit, 1.0 ); }
)";

struct Corner
{
    float m_p[3], m_blade[3], m_look[2];
};

/** @brief Gathers a plant's blades. */
struct Bouquet
{
    std::vector<Corner> m_c;
    Rng                 m_r;

    Corner corner( Vector3 p, float t, float what, float shade, Vector2 look ) { return { { p.x, p.y, p.z }, { t, what, shade }, { look.x, look.y } }; }

    /**
     * @brief A leaf: a ribbon that rises, bends over and ends in a tip.
     * @param[in] yaw   the way it leans
     * @param[in] root  how far from the plant's middle it starts
     * @param[in] out   how far its tip reaches
     * @param[in] top   how high its tip is
     * @param[in] hump  how much higher its middle than halfway
     * @param[in] wide  its width at the middle
     * @param[in] cuts  the pieces it is made of
     */
    void leaf( float yaw, float root, float out, float top, float hump, float wide, int cuts )
    {
        Vector2 d = { std::cos( yaw ), std::sin( yaw ) }, s = { -d.y, d.x };
        float   shade = m_r.range( 0.78f, 1.18f );
        Corner  l0 = {}, r0 = {};
        for ( int k = 0; k <= cuts; ++k )
        {
            float   t = k / (float)cuts, far = root + ( out - root ) * t * ( 0.55f + 0.45f * t ), w = wide * ( k == 0 ? 0.6f : k == cuts ? 0.0f : 1.0f - 0.35f * t );
            Vector3 m = { d.x * far, top * t + hump * 4.0f * t * ( 1.0f - t ), d.y * far };
            Corner  l = corner( { m.x - s.x * w, m.y, m.z - s.y * w }, t, 0, shade, d ), r = corner( { m.x + s.x * w, m.y, m.z + s.y * w }, t, 0, shade, d );
            if ( k > 0 )
            {
                m_c.insert( m_c.end(), { l0, r0, r } );
                if ( k < cuts ) m_c.insert( m_c.end(), { l0, r, l } );
            }
            l0 = l;
            r0 = r;
        }
    }

    /** @brief A feather of leaflets along an arching rib. */
    void frond( float yaw, float out, float top, float hump )
    {
        Vector2 d = { std::cos( yaw ), std::sin( yaw ) }, s = { -d.y, d.x };
        float   shade = m_r.range( 0.82f, 1.15f );
        auto    rib = [&]( float t ) { return Vector3{ d.x * out * t, top * t + hump * 4.0f * t * ( 1.0f - t ), d.y * out * t }; };
        const int N = 7;
        for ( int k = 0; k < N; ++k )
        {
            float   t = 0.14f + 0.80f * k / N, t2 = t + 0.13f, l = 0.27f * std::sin( Pi * std::min( 1.0f, 0.25f + t * 0.78f ) );
            Vector3 a = rib( t ), b = rib( std::min( 1.0f, t2 ) );
            for ( float side : { -1.0f, 1.0f } )
            {
                Vector3 tip = { b.x + s.x * side * l + d.x * 0.06f, b.y - 0.05f, b.z + s.y * side * l + d.y * 0.06f };
                m_c.insert( m_c.end(), { corner( a, t, 0, shade * 0.8f, d ), corner( b, t, 0, shade * 0.9f, d ), corner( tip, std::min( 1.0f, t + 0.15f ), 0, shade * 1.1f, { d.x * 0.5f + s.x * side, d.y * 0.5f + s.y * side } ) } );
            }
        }
    }

    /** @brief A small flat flower or, thin and tall, a cattail (what) on the end of a stalk. */
    void head( Vector3 at, float r, float tall, float what, float t )
    {
        Vector3 p[4] = { { at.x - r, at.y, at.z }, { at.x, at.y, at.z - r }, { at.x + r, at.y, at.z }, { at.x, at.y, at.z + r } };
        if ( what > 1.5f )
        {
            for ( int k = 0; k < 4; ++k )
            {
                Vector3 a = p[k], b = p[( k + 1 ) % 4];
                float   shade = k & 1 ? 0.9f : 1.1f;
                m_c.insert( m_c.end(), { corner( { at.x, at.y - r * 0.3f, at.z }, t, what, 0.8f, { 0, 0 } ), corner( a, t, what, shade, { 0, 0 } ), corner( b, t, what, shade, { 0, 0 } ) } );
            }
            return;
        }
        for ( int k = 0; k < 4; ++k )
        {
            Vector3 a = p[k], b = p[( k + 1 ) % 4], up = { 0, tall, 0 };
            Vector2 look = { ( a.x + b.x ) * 0.5f - at.x, ( a.z + b.z ) * 0.5f - at.z };
            look = { look.x / r, look.y / r };
            Corner a0 = corner( a, t, what, 1, look ), b0 = corner( b, t, what, 1, look ), a1 = corner( Vector3Add( a, up ), t, what, 1.2f, look ), b1 = corner( Vector3Add( b, up ), t, what, 1.2f, look );
            m_c.insert( m_c.end(), { a0, b0, b1, a0, b1, a1 } );
        }
        m_c.insert( m_c.end(), { corner( Vector3Add( p[0], { 0, tall, 0 } ), t, what, 1.4f, { 0, 0 } ), corner( Vector3Add( p[1], { 0, tall, 0 } ), t, what, 1.4f, { 0, 0 } ), corner( Vector3Add( p[2], { 0, tall, 0 } ), t, what, 1.4f, { 0, 0 } ),
                                 corner( Vector3Add( p[0], { 0, tall, 0 } ), t, what, 1.4f, { 0, 0 } ), corner( Vector3Add( p[2], { 0, tall, 0 } ), t, what, 1.4f, { 0, 0 } ), corner( Vector3Add( p[3], { 0, tall, 0 } ), t, what, 1.4f, { 0, 0 } ) } );
    }
};

Bouquet bouquet( GrowthE kind )
{
    Bouquet b;
    b.m_r.seed( 91 + (int)kind );
    auto &r = b.m_r;
    auto  round = [&]( int n, auto &&one ) {
        float turn = r.range( 0.0f, 6.28f );
        for ( int k = 0; k < n; ++k ) one( turn + 2.0f * Pi * ( k + r.range( -0.28f, 0.28f ) ) / n );
    };
    switch ( kind )
    {
    case GrowthE::GRASS:
    case GrowthE::FLOWERS:
        round( 7, [&]( float a ) { b.leaf( a, 0.05f, r.range( 0.75f, 1.20f ), r.range( 0.35f, 0.70f ), 0.18f, r.range( 0.075f, 0.105f ), 2 ); } );
        round( 4, [&]( float a ) { b.leaf( a, 0.02f, r.range( 0.25f, 0.55f ), r.range( 0.85f, 1.05f ), 0.05f, 0.075f, 2 ); } );
        if ( kind == GrowthE::FLOWERS )
            round( 4, [&]( float a ) {
                float q = r.range( 0.15f, 0.65f ), y = r.range( 0.85f, 1.15f );
                b.head( { std::cos( a ) * q, y, std::sin( a ) * q }, 0.12f, 0, 2, 0.8f );
            } );
        break;
    case GrowthE::REEDS:
        round( 7, [&]( float a ) { b.leaf( a, 0.03f, r.range( 0.28f, 0.55f ), r.range( 0.55f, 0.95f ), 0.10f, r.range( 0.020f, 0.028f ), 3 ); } );
        round( 4, [&]( float a ) {
            float q = r.range( 0.06f, 0.20f ), y = r.range( 0.86f, 1.05f );
            b.leaf( a, 0.02f, q, y, 0.0f, 0.012f, 2 );
            b.head( { std::cos( a ) * q * 0.9f, y * 0.86f, std::sin( a ) * q * 0.9f }, 0.024f, 0.13f, 1, 0.9f );
        } );
        break;
    case GrowthE::FERN:
        round( 8, [&]( float a ) { b.frond( a, r.range( 0.85f, 1.15f ), r.range( 0.15f, 0.45f ), r.range( 0.22f, 0.32f ) ); } );
        break;
    default:   // scrub: thin twigs, forked
        round( 7, [&]( float a ) {
            float q = r.range( 0.4f, 0.9f ), y = r.range( 0.45f, 0.95f );
            b.leaf( a, 0.02f, q, y, 0.05f, 0.032f, 2 );
            b.leaf( a + r.range( 0.25f, 0.5f ), q * 0.35f, q * 0.95f, y * 0.8f, 0.10f, 0.026f, 2 );
        } );
        break;
    }
    return b;
}

}   // namespace

const char *Growth::vs() { return GrowthVs; }
const char *Growth::fs() { return GrowthFs; }

void Growth::init()
{
    for ( int k = 0; k < (int)GrowthE::COUNT; ++k )
    {
        Bouquet b = bouquet( (GrowthE)k );
        Plant  &p = m_plant[k];
        // Each corner once, and indices to them: the lighting runs for half as many.
        std::vector<Corner>         once;
        std::vector<unsigned short> index;
        for ( const Corner &c : b.m_c )
        {
            size_t i = once.size();
            for ( size_t q = once.size() > 24 ? once.size() - 24 : 0; q < once.size(); ++q )
                if ( !memcmp( &once[q], &c, sizeof c ) ) i = q;
            if ( i == once.size() ) once.push_back( c );
            index.push_back( (unsigned short)i );
        }
        p.m_n = (int)index.size();
        p.m_vao = rlLoadVertexArray();
        rlEnableVertexArray( p.m_vao );
        p.m_vbo = rlLoadVertexBuffer( once.data(), (int)( once.size() * sizeof( Corner ) ), false );
        const int size[3] = { 3, 3, 2 }, at[3] = { 0, 12, 24 };
        for ( int a = 0; a < 3; ++a )
        {
            rlSetVertexAttribute( a, size[a], RL_FLOAT, false, sizeof( Corner ), at[a] );
            rlEnableVertexAttribute( a );
        }
        p.m_ebo = rlLoadVertexBufferElement( index.data(), (int)( index.size() * sizeof( unsigned short ) ), false );
        rlDisableVertexArray();
        rlDisableVertexBuffer();
        rlDisableVertexBufferElement();
    }
}

void Growth::clear( bool all )
{
    m_beds.clear();
    if ( !all ) return;
    for ( Plant &p : m_plant )
    {
        if ( p.m_vao ) rlUnloadVertexArray( p.m_vao );
        if ( p.m_vbo ) rlUnloadVertexBuffer( p.m_vbo );
        if ( p.m_ebo ) rlUnloadVertexBuffer( p.m_ebo );
        p = Plant();
    }
    if ( m_stream ) rlUnloadVertexBuffer( m_stream );
    m_stream = 0;
}

void Growth::scatter( const Track &t, const VenueDef &v, float share )
{
    m_beds.clear();
    if ( v.m_growth.empty() ) return;
    if ( !m_plant[0].m_vao ) init();
    constexpr float Cell = 9.0f, Far = 44.0f;
    const Rectangle b = t.m_bounds;
    int             nx = (int)std::ceil( ( b.width + 2 * Far ) / Cell ), nz = (int)std::ceil( ( b.height + 2 * Far ) / Cell );
    Vector2         none;
    // How far each cell's middle is from the drivable ground: most need no closer look.
    std::vector<float> away( (size_t)nx * nz );
    for ( int z = 0; z < nz; ++z )
        for ( int x = 0; x < nx; ++x ) away[(size_t)z * nx + x] = t.outside( { b.x - Far + ( x + 0.5f ) * Cell, b.y - Far + ( z + 0.5f ) * Cell }, none );
    int number = 0;
    for ( const GrowthDef &d : v.m_growth )
    {
        ++number;
        Bed bed;
        bed.m_def = d;
        Rng rng;
        rng.seed( 7700 + number * 31 );
        float count = d.m_density * share * Cell * Cell;
        for ( int z = 0; z < nz; ++z )
            for ( int x = 0; x < nx; ++x )
            {
                float mid = away[(size_t)z * nx + x];
                if ( mid > Far || mid < -Cell ) continue;
                Patch p;
                p.m_first = (int)bed.m_tufts.size();
                int n = (int)count + ( rng.range( 0.0f, 1.0f ) < count - std::floor( count ) );
                for ( int k = 0; k < n; ++k )
                {
                    Vector2 at = { b.x - Far + ( x + rng.range( 0.0f, 1.0f ) ) * Cell, b.y - Far + ( z + rng.range( 0.0f, 1.0f ) ) * Cell };
                    float   dice = rng.range( 0.0f, 1.0f ), yaw = rng.range( 0.0f, 6.28f ), h = d.m_height * rng.range( 0.7f, 1.3f );
                    float   off = mid > Cell * 0.8f ? mid : t.outside( at, none );
                    // Along the edge of the shoulder it thins out: that is where the wheels run.
                    if ( off < 0.35f )
                    {
                        if ( off < -1.7f || off > -0.25f || dice > 0.55f * ( off + 1.7f ) || d.m_height > 0.9f ) continue;
                        h *= 0.75f;
                    }
                    if ( t.inPond( at, d.m_kind == GrowthE::REEDS ? -0.8f : 0.3f ) ) continue;
                    bed.m_tufts.push_back( { at.x, at.y, yaw, h } );
                }
                p.m_count = (int)bed.m_tufts.size() - p.m_first;
                if ( !p.m_count ) continue;
                float edge = d.m_height * 1.7f;
                p.m_lo = { b.x - Far + x * Cell - edge, 0, b.y - Far + z * Cell - edge };
                p.m_hi = { p.m_lo.x + Cell + 2 * edge, d.m_height * 1.8f, p.m_lo.z + Cell + 2 * edge };
                bed.m_patches.push_back( p );
            }
        if ( !bed.m_tufts.empty() ) m_beds.push_back( std::move( bed ) );
    }
}

void Growth::draw( Shader s, const std::vector<GrowthPush> &push )
{
    if ( m_beds.empty() ) return;
    rlDrawRenderBatchActive();
    Matrix  vp = MatrixMultiply( rlGetMatrixModelview(), rlGetMatrixProjection() );
    Vector4 at[Pushes], way[Pushes];
    int     n = std::min( Pushes, (int)push.size() );
    for ( int k = 0; k < n; ++k ) at[k] = push[(size_t)k].m_at, way[k] = push[(size_t)k].m_way;
    SetShaderValue( s, uniformAt( s, "pushCount" ), &n, SHADER_UNIFORM_INT );
    if ( n )
    {
        SetShaderValueV( s, uniformAt( s, "pushAt" ), at, SHADER_UNIFORM_VEC4, n );
        SetShaderValueV( s, uniformAt( s, "pushWay" ), way, SHADER_UNIFORM_VEC4, n );
    }
    rlEnableShader( s.id );
    rlSetUniformMatrix( uniformAt( s, "viewProj" ), vp );
    for ( const Bed &b : m_beds )
    {
        m_seen.clear();
        for ( const Patch &p : b.m_patches )
            if ( sight().box( p.m_lo, p.m_hi ) ) m_seen.insert( m_seen.end(), b.m_tufts.begin() + p.m_first, b.m_tufts.begin() + p.m_first + p.m_count );
        if ( m_seen.empty() ) continue;
        auto colour = [&]( const char *name, Color c ) {
            // (as the models' colours reach the lit shader)
            Vector3 q = { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f };
            SetShaderValue( s, uniformAt( s, name ), &q, SHADER_UNIFORM_VEC3 );
        };
        colour( "rootCol", b.m_def.m_color );
        colour( "tipCol", b.m_def.m_tip );
        colour( "bloomCol", b.m_def.m_bloom );
        float shore = b.m_def.m_kind == GrowthE::REEDS ? 1.0f : 0.0f;
        SetShaderValue( s, uniformAt( s, "shore" ), &shore, SHADER_UNIFORM_FLOAT );
        streamBuffer( m_stream, m_seen.data(), m_seen.size() * sizeof( Tuft ) );
        const Plant &p = m_plant[(int)b.m_def.m_kind];
        rlEnableShader( s.id );
        rlEnableVertexArray( p.m_vao );
        rlEnableVertexBuffer( m_stream );
        rlSetVertexAttribute( 5, 4, RL_FLOAT, false, sizeof( Tuft ), 0 );
        rlEnableVertexAttribute( 5 );
        rlSetVertexAttributeDivisor( 5, 1 );
        rlEnableVertexBufferElement( p.m_ebo );
        rlDrawVertexArrayElementsInstanced( 0, p.m_n, nullptr, (int)m_seen.size() );
        rlDisableVertexArray();
        rlDisableVertexBuffer();
        rlDisableVertexBufferElement();
    }
    rlDisableShader();
}

}   // namespace grave
