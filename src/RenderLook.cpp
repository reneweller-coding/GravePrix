/**
 * @file RenderLook.cpp
 * @brief The picture's look beyond the plain scene (docs/DESIGN.md "The miniature look, the sky and contact
 *        shadows"): the miniature's tilt-shift blur and the venue's colour grade in the post pass; the airship of
 *        Graves & Sons and the Sensenblatt's news helicopter crossing the track, seen by their shadows and heard (they
 *        fly above the camera); lightning over the storm; and the contact shadows baked at the foot of everything
 *        that stands on the ground.
 * @author Rene Weller
 */
#include "Gpu.h"
#include "Render.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

namespace grave
{

namespace
{

// Render.cpp's particle textures (its TexE): smoke and a spark.
constexpr int TexSmoke = 1, TexSpark = 2;
constexpr int SpillSlot = 17;   ///< the texture unit of the light that glowing things spill
// The news helicopter's height (metres): low enough to be seen at the picture's edge, high above the stands.
constexpr float HeliHeight = 24.0f;

// ---------------------------------------------------------------------------------------------------- shaders

// The contact shadows, first step: everything that stands on the ground drawn from above. Seen from above the side of
// a wall or a crypt is a line without area, so the vertices near the ground are pushed out along their faces: a skirt
// round the foot of each thing. r: such a foot (what meets the ground and is at least knee-high); g: the tops of tall
// things (buildings, tree crowns) for the wider shade beside and under them. Blended by the largest value.
const char *ContactVs = R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
uniform mat4 matModel;
uniform mat4 viewProj;
uniform float push;
out float height;
out float foot;
out float up;
void main()
{
    vec4 w = matModel * vec4( vertexPosition, 1.0 );
    vec3 n = normalize( mat3( matModel ) * vertexNormal );
    up = n.y;
    float side = length( n.xz );
    float low = side > 0.3 ? 1.0 - smoothstep( 0.05, 0.4, w.y ) : 0.0;
    vec2 out2 = side > 0.3 ? n.xz / side * push * low : vec2( 0.0 );
    height = w.y;
    foot = low;
    gl_Position = viewProj * vec4( w.x + out2.x, w.y, w.z + out2.y, 1.0 );
}
)";

const char *ContactFs = R"(#version 330
in float height;
in float foot;
in float up;
out vec4 finalColor;
void main()
{
    // b: a floor lies here (paving, a stage, a pond of a model's own): nothing grows through it
    float laid = step( 0.8, up ) * step( 0.02, height ) * step( height, 0.8 );
    // r: the skirt of anything at least ankle-high, and the whole top of low things (gravestones, walls, parked cars)
    float skirt = smoothstep( 0.02, 0.2, foot ) * smoothstep( 0.03, 0.35, height );
    float top = smoothstep( 0.15, 0.6, height ) * ( 1.0 - smoothstep( 3.0, 5.0, height ) );
    float g = smoothstep( 2.5, 6.0, height ) * ( 1.0 - smoothstep( 14.0, 24.0, height ) );
    finalColor = vec4( max( skirt, top ), g, laid, 1.0 );
}
)";

// The contact shadows, second step (run once across, once down): a bell-shaped blur, narrow for r, wide for g, and
// the second time a gain (a lone skirt is thin: blurred, its edge would be pale).
const char *SpreadFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 dir;
uniform vec2 sigma;   // texels: r, g
uniform vec2 gain;
out vec4 finalColor;
void main()
{
    ivec2 size = textureSize( texture0, 0 );
    ivec2 p = ivec2( gl_FragCoord.xy );
    int   n = int( ceil( 3.0 * max( sigma.x, sigma.y ) ) );
    vec2  k2 = 1.0 / ( 2.0 * sigma * sigma );
    vec2  sum = vec2( 0.0 ), wsum = vec2( 0.0 );
    for ( int k = -n; k <= n; ++k )
    {
        ivec2 q = clamp( p + ivec2( dir ) * k, ivec2( 0 ), size - 1 );
        vec2  w = exp( -float( k * k ) * k2 );
        sum += texelFetch( texture0, q, 0 ).rg * w;
        wsum += w;
    }
    finalColor = vec4( min( sum / wsum * gain, vec2( 1.0 ) ), texelFetch( texture0, p, 0 ).b, 1.0 );
}
)";

// The miniature's blur: a picture made smaller with a small tent (as the bloom's).
const char *ShrinkFs = R"(#version 330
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

// ---------------------------------------------------------------------------------------------------- shared

// The flyers, built from model lines like the engine's own models. Only their shadows are drawn: the airship's long
// hull with its fins and the banner it tows, the helicopter's body, tail and turning blades.
const char *AirshipParts[] = {
    "hull len=48 wid=12 hgt=12 shape=cigar color=#9a968a",
    "fin h=6 root=7 tip=3.5 sweep=2.5 thick=0.4 y=4.5 z=19 color=#3a3634",
    "fin h=6 root=7 tip=3.5 sweep=2.5 thick=0.4 y=-4.5 z=19 roll=180 color=#3a3634",
    "fin h=6 root=7 tip=3.5 sweep=2.5 thick=0.4 x=4.5 z=19 roll=90 color=#3a3634",
    "fin h=6 root=7 tip=3.5 sweep=2.5 thick=0.4 x=-4.5 z=19 roll=-90 color=#3a3634",
    "box w=3 h=2.2 d=10 y=-7 z=-3 color=#2a2624",
    "engine r=0.7 len=2.2 x=4 y=-6 z=3 color=#303030",
    "bar from=\"0,-3,24\" to=\"0,-4,33\" r=0.12 color=#202020",
    nullptr };
const char *HeliParts[] = {
    "hull len=8.5 wid=2.6 hgt=2.6 shape=tear color=#c83020",
    "box w=0.5 h=0.6 d=6 y=0.3 z=6.8 color=#c83020",
    "fin h=1.8 root=1.4 tip=0.7 sweep=0.6 thick=0.12 y=0.5 z=9.4 color=#202020",
    "box w=2.4 h=0.1 d=0.5 y=0.6 z=8.6 color=#202020",
    "bar from=\"1.1,-1.6,-2.2\" to=\"1.1,-1.6,2.2\" r=0.08 color=#202020",
    "bar from=\"-1.1,-1.6,-2.2\" to=\"-1.1,-1.6,2.2\" r=0.08 color=#202020",
    "disc r=0.25 h=0.7 y=1.4 color=#202020",
    nullptr };
const char *RotorParts[] = {
    "box w=11 h=0.06 d=0.34 color=#181818",
    "box w=0.34 h=0.06 d=11 color=#181818",
    nullptr };
const char *BannerText = "GRAVES & SONS";
constexpr float BannerCell = 0.55f;   ///< metres per pixel of the banner's letters

struct LookShared
{
    int       m_users = 0;
    Shader    m_contact = {}, m_spread = {}, m_shrink = {};
    Material  m_contactMat = {}, m_plainMat = {};
    ModelMesh m_airship, m_heli, m_rotor;
    Mesh      m_banner = {};
    float     m_bannerLen = 0.0f;
};
LookShared s_look;

ModelMesh buildFlyer( const char *name, const char *const *parts )
{
    ModelDef d;
    d.m_name = name;
    for ( int k = 0; parts[k]; ++k ) d.m_parts.push_back( parseLine( parts[k] ) );
    return Forge::build( d, true );
}

void freeFlyer( ModelMesh &m )
{
    if ( m.m_hasBase ) dropMesh( m.m_base );
    if ( m.m_hasHead ) dropMesh( m.m_head );
    if ( m.m_hasSpin ) dropMesh( m.m_spin );
    m = ModelMesh();
}

/** @brief The banner: its letters as flat quads (one per run of pixels), read from above with the top to the north. */
Mesh buildBanner( float &length )
{
    Image img = ImageTextEx( GetFontDefault(), BannerText, 10, 1, WHITE );
    MeshBuilder mb;
    mb.m_noise = 0;
    Color *px = (Color *)img.data;
    float  w = (float)img.width, h = (float)img.height;
    Vector3 up = { 0, 1, 0 };
    Color   ink = { 30, 30, 30, 0 };
    for ( int y = 0; px && y < img.height; ++y )
        for ( int x = 0; x < img.width; )
        {
            if ( px[y * img.width + x].a < 128 )
            {
                ++x;
                continue;
            }
            int x1 = x;
            while ( x1 < img.width && px[y * img.width + x1].a >= 128 ) ++x1;
            float x0m = ( x - w * 0.5f ) * BannerCell, x1m = ( x1 - w * 0.5f ) * BannerCell;
            float z0m = ( y - h * 0.5f ) * BannerCell, z1m = ( y + 1 - h * 0.5f ) * BannerCell;
            Vector3 a = { x0m, 0, z0m }, b = { x0m, 0, z1m }, c = { x1m, 0, z1m }, d = { x1m, 0, z0m };
            for ( Vector3 p : { a, b, c, a, c, d } ) mb.vert( p, up, ink );
            x = x1;
        }
    length = w * BannerCell;
    UnloadImage( img );
    return mb.count() ? mb.mesh( true ) : Mesh{};
}

/** @return a colour target without depth (8 bits, or 16-bit floats for the picture's blur) */
RenderTexture2D colorTarget( int w, int h, bool hdr )
{
    RenderTexture2D t = {};
    int             fmt = hdr ? PIXELFORMAT_UNCOMPRESSED_R16G16B16A16 : PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    t.id = rlLoadFramebuffer();
    rlEnableFramebuffer( t.id );
    t.texture.id = rlLoadTexture( nullptr, w, h, fmt, 1 );
    t.texture.width = w;
    t.texture.height = h;
    t.texture.format = fmt;
    t.texture.mipmaps = 1;
    rlFramebufferAttach( t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0 );
    if ( !rlFramebufferComplete( t.id ) ) TraceLog( LOG_ERROR, "GFX: look target %dx%d incomplete", w, h );
    rlDisableFramebuffer();
    rlTextureParameters( t.texture.id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_LINEAR );
    rlTextureParameters( t.texture.id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_LINEAR );
    rlTextureParameters( t.texture.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_CLAMP );
    rlTextureParameters( t.texture.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP );
    return t;
}

void freeTarget( RenderTexture2D &t )
{
    if ( t.id ) rlUnloadFramebuffer( t.id );
    if ( t.texture.id ) rlUnloadTexture( t.texture.id );
    t = {};
}

/** @brief Draws a texture over the whole target through a shader (orientation kept, as Render.cpp's passes). */
void pass( Shader s, Texture2D src, int w, int h )
{
    BeginShaderMode( s );
    DrawTexturePro( src, { 0, 0, (float)src.width, (float)-src.height }, { 0, 0, (float)w, (float)h }, { 0, 0 }, 0,
                    WHITE );
    EndShaderMode();
}

/** @return a tint of a colour that keeps the brightness (its luma brought to 1) */
Vector3 tintOf( Color c )
{
    Vector3 v = { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f };
    float   l = std::max( 0.05f, v.x * 0.3f + v.y * 0.55f + v.z * 0.15f );
    return { v.x / l, v.y / l, v.z / l };
}

/** @return a flash's brightness t seconds after it began: a stroke and two return strokes, each dying fast */
float flashCurve( float t )
{
    auto pulse = []( float t, float t0, float tau, float a ) {
        return t >= t0 ? a * std::exp( -( t - t0 ) / tau ) : 0.0f;
    };
    float f = pulse( t, 0.0f, 0.05f, 1.0f ) + pulse( t, 0.11f, 0.05f, 0.75f ) + pulse( t, 0.27f, 0.09f, 0.5f );
    return std::min( 1.2f, f );
}

}   // namespace

// ---------------------------------------------------------------------------------------------------- setup

void Renderer::lookInit()
{
    if ( s_look.m_users++ == 0 )
    {
        s_look.m_contact = LoadShaderFromMemory( ContactVs, ContactFs );
        s_look.m_contact.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation( s_look.m_contact, "matModel" );
        s_look.m_spread = LoadShaderFromMemory( nullptr, SpreadFs );
        s_look.m_shrink = LoadShaderFromMemory( nullptr, ShrinkFs );
        s_look.m_contactMat = LoadMaterialDefault();
        s_look.m_contactMat.shader = s_look.m_contact;
        s_look.m_plainMat = LoadMaterialDefault();
        s_look.m_airship = buildFlyer( "_airship", AirshipParts );
        s_look.m_heli = buildFlyer( "_heli", HeliParts );
        s_look.m_rotor = buildFlyer( "_heli_rotor", RotorParts );
        s_look.m_banner = buildBanner( s_look.m_bannerLen );
    }
}

void Renderer::blurTargets()
{
    // The miniature's blur at a half and a quarter of the picture (the lowest quality: only the half).
    m_blur[0] = colorTarget( std::max( 4, m_w / 2 ), std::max( 4, m_h / 2 ), true );
    if ( m_quality > 0 ) m_blur[1] = colorTarget( std::max( 4, m_w / 4 ), std::max( 4, m_h / 4 ), true );
}

void Renderer::lookShutdown()
{
    if ( --s_look.m_users == 0 )
    {
        for ( Shader s : { s_look.m_contact, s_look.m_spread, s_look.m_shrink } ) UnloadShader( s );
        freeFlyer( s_look.m_airship );
        freeFlyer( s_look.m_heli );
        freeFlyer( s_look.m_rotor );
        if ( s_look.m_banner.vertexCount ) dropMesh( s_look.m_banner );
        s_look.m_banner = {};
    }
}

void Renderer::lookTrack()
{
    // The venue's grade ("grade" in data/venues.txt; without it the old film's: darks a little cooler, lights warmer).
    m_grade = Grade();
    if ( m_venue )
        for ( const Line &l : m_venue->m_extra )
            if ( l.m_key == "grade" )
            {
                if ( l.has( "shadows" ) ) m_grade.m_lo = tintOf( l.color( "shadows" ) );
                if ( l.has( "highlights" ) ) m_grade.m_hi = tintOf( l.color( "highlights" ) );
                m_grade.m_amount = l.num( "amount", m_grade.m_amount );
                m_grade.m_sat = l.num( "sat", m_grade.m_sat );
                m_grade.m_contrast = l.num( "contrast", m_grade.m_contrast );
                m_grade.m_vignette = l.num( "vignette", m_grade.m_vignette );
            }
    m_tiltCentre = -1.0f;
    m_tiltHalf = 0.2f;
    m_flyer = Flyer();
    m_flyerTimer = m_rng.range( 14.0f, 30.0f );
    m_bolt = Bolt();
    m_flash = 0.0f;
    m_flashT = -1.0f;
    m_flashTimer = m_rng.range( 4.0f, 9.0f );
    m_thunderIn = -1.0f;
    m_hum = Hum();
}

// ---------------------------------------------------------------------------------------------------- the post pass

void Renderer::lookFrame( const World &w )
{
    if ( m_skyTest >= 0 && m_track && !w.m_cars.empty() )
    {
        if ( m_skyTest == 2 )
        {
            strike( true );
            m_flashT = 0.02f;
            m_flash = m_flashPeak * flashCurve( m_flashT );
        }
        else
            spawnFlyer( w, m_skyTest, m_skyTest == 0 ? 0.5f : 0.47f );
        m_skyTest = -1;
    }
    m_tiltNow = m_miniature && m_track;
    if ( !m_tiltNow ) return;
    // The sharp band follows the player's car (the camera looks ahead of it): the human car nearest to the view.
    Vector2 at = m_view.m_focus;
    float   best = 1e9f;
    for ( const Car &c : w.m_cars )
        if ( c.m_setup.m_human && !c.m_wrecked && dist2( c.m_pos, m_view.m_focus ) < best )
        {
            best = dist2( c.m_pos, m_view.m_focus );
            at = c.m_pos;
        }
    Vector2 p = project( { at.x, 0.6f, at.y } );
    float   v = clampf( 1.0f - p.y / (float)m_h, 0.25f, 0.75f );
    // A stand in the picture stays sharp: the band widens to take it in (its people are worth seeing).
    float lo = v - 0.2f, hi = v + 0.2f;
    for ( const Stand &st : m_stands )
    {
        if ( dist2( st.m_at, m_view.m_focus ) > ( m_view.m_height * 1.4f + st.m_r ) * ( m_view.m_height * 1.4f + st.m_r ) ) continue;
        float sLo = 2.0f, sHi = -1.0f;
        bool  seen = false;
        for ( float dz : { -st.m_r * 0.7f, 0.0f, st.m_r * 0.7f } )
        {
            Vector2 q = project( { st.m_at.x, 2.5f, st.m_at.y + dz } );
            if ( q.x < -40 || q.x > m_w + 40 ) continue;
            float sv = 1.0f - q.y / (float)m_h;
            seen = seen || ( sv > -0.05f && sv < 1.05f );
            sLo = std::min( sLo, sv );
            sHi = std::max( sHi, sv );
        }
        if ( !seen ) continue;
        lo = std::min( lo, clampf( sLo - 0.04f, 0.05f, 0.95f ) );
        hi = std::max( hi, clampf( sHi + 0.04f, 0.05f, 0.95f ) );
    }
    float centre = clampf( ( lo + hi ) * 0.5f, 0.25f, 0.75f ), half = clampf( ( hi - lo ) * 0.5f, 0.2f, 0.45f );
    m_tiltCentre = m_tiltCentre < 0 ? centre : m_tiltCentre + ( centre - m_tiltCentre ) * 0.08f;
    m_tiltHalf += ( half - m_tiltHalf ) * 0.08f;
}

void Renderer::miniaturePasses( bool tilt )
{
    if ( !tilt || !m_blur[0].id ) return;
    Texture2D src = m_hdr.texture;
    for ( int k = 0; k < 2 && m_blur[k].id; ++k )
    {
        BeginTextureMode( m_blur[k] );
        Vector2 texel = { 1.0f / src.width, 1.0f / src.height };
        SetShaderValue( s_look.m_shrink, uniformAt( s_look.m_shrink, "texel" ), &texel, SHADER_UNIFORM_VEC2 );
        pass( s_look.m_shrink, src, m_blur[k].texture.width, m_blur[k].texture.height );
        EndTextureMode();
        src = m_blur[k].texture;
    }
}

void Renderer::setPostUniforms( Shader &f, bool tilt )
{
    auto set3 = [&]( const char *n, Vector3 v ) {
        SetShaderValue( f, uniformAt( f, n ), &v, SHADER_UNIFORM_VEC3 );
    };
    bool    on = tilt && m_blur[0].id;
    // The Deck's quality: the half-size picture only, a little less blur.
    const RenderTexture2D &far = m_blur[1].id ? m_blur[1] : m_blur[0];
    float   strength = !on ? 0.0f : m_blur[1].id ? 1.0f : 0.8f;
    set3( "tilt", { strength, m_tiltCentre < 0 ? 0.45f : m_tiltCentre, m_tiltHalf } );
    if ( on )
    {
        SetShaderValueTexture( f, uniformAt( f, "blurTex" ), m_blur[0].texture );
        SetShaderValueTexture( f, uniformAt( f, "blurTex2" ), far.texture );
        Vector2 texel = { 1.0f / far.texture.width, 1.0f / far.texture.height };
        SetShaderValue( f, uniformAt( f, "blurTexel" ), &texel, SHADER_UNIFORM_VEC2 );
    }
    // A miniature's photograph is a little more saturated and harder.
    float   sat = m_grade.m_sat * ( on ? 1.06f : 1.0f ), con = m_grade.m_contrast * ( on ? 1.02f : 1.0f );
    Vector4 k = { m_grade.m_amount, sat, con, m_grade.m_vignette };
    set3( "gradeLo", m_grade.m_lo );
    set3( "gradeHi", m_grade.m_hi );
    SetShaderValue( f, uniformAt( f, "gradeK" ), &k, SHADER_UNIFORM_VEC4 );
}

// ---------------------------------------------------------------------------------------------------- the sky

void Renderer::skyTest( int kind )
{
    // Served by the next picture (lookFrame), where the view is known: the flyer half way, the flash at its height.
    m_skyTest = kind;
}

float Renderer::lampOn( float at ) const
{
    if ( !m_dayRuns ) return 1.0f;
    float k = ( m_night - at ) * 14.0f;
    if ( k <= 0 ) return 0.0f;
    if ( k >= 1 ) return 1.0f;
    return std::sin( m_time * 37.0f + at * 90.0f ) > 0.9f - 1.6f * k ? 0.35f + 0.65f * k : 0.05f;   // it flickers, then burns
}

void Renderer::passDay( const World &w )
{
    // The day passes during the race (docs/DESIGN.md "The day passes"): a place of the day runs from the golden evening
    // into the night, a place of the night into the sunrise. Between them the sun's power is nothing: there its
    // direction may change over to the moon's (or back) without a shadow jumping.
    const VenueDef *own = m_track ? m_track->m_venue : nullptr;
    if ( !own ) return;
    float at = m_dayTest >= 0 ? m_dayTest : w.progress();
    if ( at < m_dayAt && m_dayAt - at < 0.2f ) at = m_dayAt;   // never back
    m_dayAt = m_dayAt < 0 || std::fabs( at - m_dayAt ) > 0.2f ? at : m_dayAt + ( at - m_dayAt ) * 0.02f;
    struct Light
    {
        float m_dir, m_height, m_power;
        Color m_sun, m_ambient;
        float m_ambientPower;
        Color m_fog;
        float m_fogDensity, m_night;
    };
    bool  dark = own->m_time == "night" || own->m_time == "dusk" || own->m_time == "dawn" || own->m_weather == "storm";
    bool  morning = own->dawns();
    // Its own night where it has one.
    Color nightAmb = dark && own->m_time == "night" ? own->m_ambient : mixColor( own->m_ambient, { 44, 54, 84, 255 }, 0.8f );
    Color nightFog = dark && own->m_time == "night" ? own->m_fog : mixColor( own->m_fog, { 24, 28, 42, 255 }, 0.85f );
    float side = morning ? own->m_sunDir + 130.0f : own->m_sunDir;
    Light sunny = { side, morning ? 30.0f : 24.0f, morning ? 1.35f : 0.95f, morning ? Color{ 255, 196, 140, 255 } : Color{ 255, 176, 104, 255 },
                    mixColor( own->m_ambient, morning ? Color{ 128, 132, 152, 255 } : Color{ 138, 118, 134, 255 }, dark ? 0.75f : 0.45f ), morning ? 1.15f : 0.78f,
                    mixColor( own->m_fog, morning ? Color{ 200, 176, 164, 255 } : Color{ 196, 150, 122, 255 }, dark ? 0.7f : 0.45f ), own->m_fogDensity, 0.0f };
    Light low = sunny;   // the sun on the horizon: its last (or first) light, long shadows
    low.m_height = 9.0f;
    low.m_power = 0.55f;
    low.m_sun = { 255, 112, 58, 255 };
    low.m_ambient = mixColor( sunny.m_ambient, { 92, 78, 112, 255 }, 0.6f );
    low.m_ambientPower = 0.85f;
    low.m_fog = mixColor( sunny.m_fog, { 132, 84, 86, 255 }, 0.6f );
    low.m_night = 0.3f;
    Light blue = low;    // the blue hour: no sun, no moon
    blue.m_height = 6.0f;
    blue.m_power = 0.0f;
    blue.m_ambient = mixColor( nightAmb, { 74, 78, 118, 255 }, 0.65f );
    blue.m_ambientPower = 0.95f;
    blue.m_fog = mixColor( nightFog, { 58, 58, 84, 255 }, 0.5f );
    blue.m_night = 0.7f;
    Light night = { own->m_sunDir + ( morning ? 0.0f : 150.0f ), 38.0f, own->m_time == "night" ? own->m_sunPower : 0.4f,
                    own->m_time == "night" ? own->m_sunColor : Color{ 138, 154, 208, 255 }, nightAmb, own->m_time == "night" ? own->m_ambientPower : 1.0f, nightFog,
                    own->m_fogDensity, 1.0f };
    Light moonset = blue;
    moonset.m_dir = night.m_dir;
    moonset.m_height = night.m_height;
    moonset.m_sun = night.m_sun;
    // Where each stands in the race; the blue hour twice, once under each of the two directions.
    const Light *way[5] = { &sunny, &low, &blue, &moonset, &night };
    float        when[5] = { 0.05f, 0.3f, 0.52f, 0.52f, 0.78f };
    float        t = morning ? 1.0f - m_dayAt : m_dayAt;
    if ( morning )
        when[0] = 0.04f, when[1] = 0.24f, when[2] = when[3] = 0.46f, when[4] = 0.8f;
    int k = 0;
    while ( k < 3 && t > when[k + 1] ) ++k;
    float u = clampf( ( t - when[k] ) / std::max( 1e-4f, when[k + 1] - when[k] ), 0, 1 );
    const Light &a = *way[k], &b = *way[k + 1];
    m_now.m_sunColor = mixColor( a.m_sun, b.m_sun, u );
    m_now.m_sunPower = lerpf( a.m_power, b.m_power, u );
    m_now.m_ambient = mixColor( a.m_ambient, b.m_ambient, u );
    m_now.m_ambientPower = lerpf( a.m_ambientPower, b.m_ambientPower, u );
    m_now.m_fog = mixColor( a.m_fog, b.m_fog, u );
    m_now.m_fogDensity = lerpf( a.m_fogDensity, b.m_fogDensity, u );
    m_now.m_sunDir = lerpf( a.m_dir, b.m_dir, u );
    m_now.m_sunHeight = lerpf( a.m_height, b.m_height, u );
    m_night = lerpf( a.m_night, b.m_night, u );
    m_dark = m_night > 0.15f;
    float az = m_now.m_sunDir * Deg, el = m_now.m_sunHeight * Deg;
    m_sunDir = Vector3Negate( Vector3Normalize( { std::sin( az ) * std::cos( el ), std::sin( el ), -std::cos( az ) * std::cos( el ) } ) );
}

void Renderer::strike( bool inView, const Vector2 *where )
{
    m_flashTimer = m_rng.range( 6.0f, 16.0f );
    m_flashPeak = m_rng.range( 0.75f, 1.1f );
    m_flashT = 0.0f;
    if ( !inView && !where )
    {
        m_thunderNear = false;
        m_thunderIn = m_rng.range( 1.2f, 4.0f );
        return;
    }
    // A strike in view, beside the road: a bright channel down from the clouds, a scorch, sparks.
    Vector2 focus = m_view.m_focus;
    float   a = m_rng.range( 0.0f, 2.0f * Pi ), d = m_rng.range( 16.0f, 40.0f );
    Vector2 at = { focus.x + std::cos( a ) * d, focus.y + std::sin( a ) * d * 0.6f };
    if ( where ) at = *where;
    m_bolt = Bolt();
    m_bolt.m_t = 0.0f;
    m_bolt.m_at = at;
    float                top = std::min( 34.0f, m_view.m_height * 0.55f );
    std::vector<Vector3> chain = { { at.x, 0.0f, at.y } };
    int                  n = 14;
    Vector2              drift = { m_rng.range( -0.6f, 0.6f ), m_rng.range( -0.6f, 0.6f ) };
    for ( int k = 1; k <= n; ++k )
        chain.push_back( { chain.back().x + drift.x + m_rng.range( -1.4f, 1.4f ), top * k / n,
                           chain.back().z + drift.y + m_rng.range( -1.4f, 1.4f ) } );
    for ( int k = 0; k < n; ++k )
    {
        m_bolt.m_pts.push_back( chain[k] );
        m_bolt.m_pts.push_back( chain[k + 1] );
        m_bolt.m_width.push_back( 0.45f );
    }
    for ( int b = 0; b < 3; ++b )   // branches from the upper part, reaching out and down
    {
        Vector3 q = chain[n / 3 + m_rng.below( n - n / 3 )];
        float   ang = m_rng.range( 0.0f, 2.0f * Pi );
        int     steps = 4 + m_rng.below( 4 );
        for ( int k = 0; k < steps; ++k )
        {
            Vector3 r = { q.x + std::cos( ang ) * m_rng.range( 0.8f, 2.2f ), q.y - m_rng.range( 0.6f, 2.0f ),
                          q.z + std::sin( ang ) * m_rng.range( 0.8f, 2.2f ) };
            if ( r.y < 1.0f ) break;
            m_bolt.m_pts.push_back( q );
            m_bolt.m_pts.push_back( r );
            m_bolt.m_width.push_back( 0.2f );
            q = r;
            ang += m_rng.range( -0.6f, 0.6f );
        }
    }
    m_glows.push_back( { { at.x, 3.0f, at.y }, { 190, 210, 255, 255 }, 34.0f, 7.0f, 0, 0.45f } );
    if ( !m_marks.empty() )
    {
        m_marks[m_markNext] = Mark{ at, at, 1.5f, 0.6f, { 14, 12, 12, 255 } };
        m_markNext = ( m_markNext + 1 ) % m_marks.size();
    }
    puff( { at.x, 0.4f, at.y }, 16, 9.0f, 0.5f, { 220, 230, 255, 255 }, { 120, 160, 255, 0 }, 0.5f, TexSpark, true );
    puff( { at.x, 0.6f, at.y }, 4, 1.2f, 1.6f, { 60, 58, 60, 150 }, { 80, 78, 80, 0 }, 2.2f, TexSmoke, false );
    m_thunderNear = true;
    m_thunderIn = std::sqrt( d * d + 60.0f * 60.0f ) / 343.0f;   // the sound a moment later
}

namespace
{

/**
 * @return where the helicopter wants to hang at u (0..1) of its pass: in from one side of the picture, then near that
 *         edge for most of the pass (it is seen, filming the car with its lens and at night its searchlight), out the
 *         same side. It keeps to the view, not to the car: the camera leads the car off the middle, and a helicopter
 *         beside the car would leave the picture. At 24 m up, 0.77 x (height - 20) m beside the focus is the edge; it
 *         hangs at 0.85 of that, cut by the frame a little.
 */
Vector2 heliGoal( Vector2 focus, float height, float u, float side, float t )
{
    float x = 2.0f * u - 1.0f, x2 = x * x;
    float edge = 0.77f * std::max( 10.0f, height - 20.0f );
    float across = edge * 0.85f + 70.0f * x2 * x2 * x2;
    return { focus.x + across * side + 2.5f * std::sin( t * 0.9f ), focus.y + height * 0.12f + 4.0f * std::sin( t * 0.6f ) };
}

}   // namespace

void Renderer::spawnFlyer( const World &w, int kind, float at )
{
    Flyer &f = m_flyer;
    f = Flyer();
    f.m_kind = kind;
    // The car it is about: the one the camera follows (nearest to the view).
    Vector2 focus = m_view.m_focus;
    int     car = 0;
    for ( size_t i = 0; i < w.m_cars.size(); ++i )
        if ( dist2( w.m_cars[i].m_pos, focus ) < dist2( w.m_cars[car].m_pos, focus ) ) car = (int)i;
    f.m_car = car;
    f.m_side = m_rng.chance( 0.5f ) ? 1.0f : -1.0f;
    if ( kind == 0 )
    {
        // The airship drifts east or west across the track a little ahead of the field, so the cars drive through its
        // shadow; it takes the best part of a minute. (Asked for half way: across the view.)
        Vector2 mid = focus;
        if ( at <= 0 )
        {
            TrackPos tp = m_track->locate( w.m_cars[car].m_pos, -1 );
            mid = m_track->pointAt( m_track->wrap( tp.m_s + 160.0f ), 0.0f );
        }
        f.m_from = { mid.x - 190.0f * f.m_side, mid.y + m_rng.range( -20.0f, 20.0f ) };
        f.m_to = { mid.x + 190.0f * f.m_side, mid.y + m_rng.range( -20.0f, 20.0f ) };
        f.m_life = 380.0f / 7.5f;
        f.m_t = at * f.m_life;
        f.m_ground = { lerpf( f.m_from.x, f.m_to.x, at ), lerpf( f.m_from.y, f.m_to.y, at ) };
        f.m_head = headingOf( sub( f.m_to, f.m_from ) );
    }
    else
    {
        // The helicopter films the car: in from one side of the picture, near that edge, out again.
        f.m_life = 11.0f;
        f.m_t = at * f.m_life;
        f.m_ground = heliGoal( focus, m_view.m_height, at, f.m_side, f.m_t );
        f.m_head = w.m_cars[car].m_head;
    }
}

void Renderer::sky( const World &w, float dt )
{
    const VenueDef *v = m_venue;
    Vector2         focus = m_view.m_focus;
    Vector3         toSun = Vector3Negate( m_sunDir );
    // ---- lightning over the storm: a stroke and its return strokes, now and then one in view, thunder after
    if ( v && v->m_weather == "storm" && ( m_flashTimer -= dt ) <= 0 ) strike( m_rng.chance( 0.4f ) );
    if ( m_flashT >= 0 )
    {
        m_flashT += dt;
        m_flash = m_flashPeak * flashCurve( m_flashT );
        if ( m_flashT > 1.2f )
        {
            m_flashT = -1.0f;
            m_flash = 0.0f;
        }
    }
    else
        m_flash = std::max( 0.0f, m_flash - dt * 3.0f );
    if ( m_bolt.m_t >= 0 && ( m_bolt.m_t += dt ) > 0.45f ) m_bolt.m_t = -1.0f;
    if ( m_thunderIn >= 0 && ( m_thunderIn -= dt ) < 0 )
    {
        m_cues.push_back( { m_thunderNear ? 2 : 3, m_thunderNear ? m_bolt.m_at : focus } );
        m_thunderIn = -1.0f;
    }

    // ---- what flies over the track: now and then the airship (in daylight) or the news helicopter
    Flyer &f = m_flyer;
    if ( f.m_kind < 0 && m_track && !( m_venue && m_venue->m_indoor ) && !w.m_cars.empty() && w.m_time > 10.0f && ( m_flyerTimer -= dt ) <= 0 )
        spawnFlyer( w, !m_dark && toSun.y > 0.35f && m_rng.chance( 0.5f ) ? 0 : 1, 0.0f );
    m_hum = Hum();
    if ( f.m_kind < 0 ) return;
    f.m_t += dt;
    float   u = std::min( 1.0f, f.m_t / f.m_life );
    float   fade = clampf( std::min( f.m_t / 2.0f, ( f.m_life - f.m_t ) / 2.0f ), 0.0f, 1.0f );
    Vector2 was = f.m_ground;
    if ( f.m_kind == 0 )
        f.m_ground = { lerpf( f.m_from.x, f.m_to.x, u ), lerpf( f.m_from.y, f.m_to.y, u ) };
    else
    {
        Vector2 goal = heliGoal( focus, m_view.m_height, u, f.m_side, f.m_t );
        f.m_ground = add( f.m_ground, mul( sub( goal, f.m_ground ), std::min( 1.0f, dt * 2.5f ) ) );
        f.m_rotor += dt * 2.0f * Pi * 4.3f;
    }
    f.m_vel = dt > 0 ? mul( sub( f.m_ground, was ), 1.0f / dt ) : Vector2{ 0, 0 };
    if ( len( f.m_vel ) > 2.0f ) f.m_head = headingOf( f.m_vel );
    // Its sound: louder as its shadow comes nearer the view, higher while it comes closer (Doppler).
    float d = len( sub( f.m_ground, focus ) ), closing = -dot( f.m_vel, norm( sub( f.m_ground, focus ) ) );
    float near = fade / ( 1.0f + d / ( f.m_kind == 0 ? 90.0f : 60.0f ) );
    ( f.m_kind == 0 ? m_hum.m_airship : m_hum.m_rotor ) = near;
    m_hum.m_pitch = clampf( 343.0f / ( 343.0f - clampf( closing, -60.0f, 60.0f ) ), 0.85f, 1.18f );
    if ( f.m_t >= f.m_life )
    {
        f = Flyer();
        m_flyerTimer = m_rng.range( 35.0f, 75.0f );
    }
}

void Renderer::skyLights( const World &w )
{
    // At night the news helicopter shines a searchlight on the car it films (from the moon's side, where it hangs).
    const Flyer &f = m_flyer;
    m_beamOn = 0.0f;
    if ( !m_dark || f.m_kind != 1 || f.m_car < 0 || f.m_car >= (int)w.m_cars.size() || (int)m_spotPos.size() >= 8 )
        return;
    float   fade = clampf( std::min( f.m_t / 1.5f, ( f.m_life - f.m_t ) / 1.5f ), 0.0f, 1.0f );
    Vector2 c = w.m_cars[f.m_car].m_pos;
    Vector2 wob = { 3.0f * std::sin( m_time * 0.9f ), 3.0f * std::cos( m_time * 0.7f ) };
    Vector3 at = { c.x + wob.x, 0.0f, c.y + wob.y };
    // From the helicopter itself (beside the car, at the picture's edge), so its beam in the air meets the spot.
    Vector3 from = { f.m_ground.x, HeliHeight - 1.2f, f.m_ground.y };
    Vector3 dir = Vector3Normalize( Vector3Subtract( at, from ) );
    m_beamFrom = from;
    m_beamTo = at;
    m_beamOn = fade;
    m_spotPos.push_back( { from.x, from.y, from.z, 60.0f } );
    m_spotDir.push_back( { dir.x, dir.y, dir.z, std::cos( 14.0f * Deg ) } );
    m_spotCol.push_back( { 0.92f, 0.96f, 1.0f, 3.5f * fade } );   // brighter and the wet streets turn white
}

void Renderer::drawFlyer( bool shadow )
{
    // Only the shadow: the flyers are far above the camera. A directional light's shadow is the same wherever along
    // the sun's ray the thing hangs, so it is drawn low on that ray (inside the light's depth range), above the roofs.
    const Flyer &f = m_flyer;
    if ( f.m_kind < 0 ) return;
    Vector3 toSun = Vector3Negate( m_sunDir );
    if ( toSun.y < 0.08f ) return;
    if ( !shadow )
    {
        // The helicopter is seen too: it hangs beside the car, at the picture's edge; at night its lights blink.
        if ( f.m_kind != 1 ) return;
        // Lit like everything else (the plain material would blend it away: its colours' alpha is their glow).
        Vector3 at = { f.m_ground.x, HeliHeight, f.m_ground.y };
        Matrix  body = MatrixMultiply( MatrixMultiply( MatrixRotateX( -0.12f ), MatrixRotateY( -f.m_head ) ), MatrixTranslate( at.x, at.y, at.z ) );
        if ( s_look.m_heli.m_hasBase ) drawLit( s_look.m_heli.m_base, body );
        if ( s_look.m_rotor.m_hasBase )
            drawLit( s_look.m_rotor.m_base, MatrixMultiply( MatrixRotateY( f.m_rotor ), MatrixTranslate( at.x, at.y + 1.8f, at.z ) ) );
        if ( m_dark && std::fmod( m_time, 1.1f ) < 0.12f )
        {
            Particle p;
            p.m_pos = { at.x, at.y - 1.0f, at.z };
            p.m_size0 = p.m_size1 = 1.4f;
            p.m_c0 = { 255, 60, 50, 255 };
            p.m_c1 = { 255, 60, 50, 0 };
            p.m_life = 0.12f;
            p.m_tex = 3;   // the flare
            p.m_boost = 4.0f;
            spawn( p );
        }
        return;
    }
    auto onRay = [&]( Vector2 g, float height ) {
        float s = std::min( height / toSun.y, 80.0f );
        return Vector3Add( { g.x, 0.0f, g.y }, Vector3Scale( toSun, s ) );
    };
    auto put = [&]( const Mesh &m, Vector3 at, float head, float roll ) {
        Matrix xf = MatrixMultiply( MatrixMultiply( MatrixRotateZ( roll ), MatrixRotateY( -head ) ),
                                    MatrixTranslate( at.x, at.y, at.z ) );
        DrawMesh( m, s_look.m_plainMat, xf );
    };
    if ( f.m_kind == 0 )
    {
        Vector3 at = onRay( f.m_ground, 34.0f );
        if ( s_look.m_airship.m_hasBase ) put( s_look.m_airship.m_base, at, f.m_head, 0.0f );
        // The banner trails behind on its line; its letters lie east to west whichever way it flies, so they read.
        if ( s_look.m_banner.vertexCount )
        {
            Vector2 back = mul( headingDir( f.m_head ), -( 33.0f + s_look.m_bannerLen * 0.5f ) );
            Vector3 b = onRay( add( f.m_ground, back ), 30.0f );
            DrawMesh( s_look.m_banner, s_look.m_plainMat, MatrixTranslate( b.x, b.y, b.z ) );
        }
    }
    else
    {
        // The helicopter is seen, so it hangs where it is drawn: its shadow falls where the light puts it.
        Vector3 at = { f.m_ground.x, HeliHeight, f.m_ground.y };
        if ( s_look.m_heli.m_hasBase ) put( s_look.m_heli.m_base, at, f.m_head, 0.0f );
        if ( s_look.m_rotor.m_hasBase ) put( s_look.m_rotor.m_base, Vector3Add( at, { 0, 1.8f, 0 } ), f.m_rotor, 0.0f );
    }
}

void Renderer::drawBeam()
{
    // The searchlight in the air: a cone from the helicopter to the spot, faint on a clear night, bright in rain and fog.
    if ( !m_dark || m_flyer.m_kind != 1 || m_beamOn <= 0.01f ) return;
    float haze = ( m_venue && ( m_venue->m_weather == "rain" || m_venue->m_weather == "storm" || m_venue->m_weather == "fog" ) ) ? 1.0f : 0.45f;
    haze = std::min( 1.0f, haze + m_rainRace * 0.5f + m_fogRace * 4.0f );
    float   a = 0.13f * haze * m_beamOn;
    Vector3 axis = Vector3Subtract( m_beamTo, m_beamFrom );
    Vector3 mid = Vector3Scale( Vector3Add( m_beamFrom, m_beamTo ), 0.5f );
    Vector3 side = Vector3Normalize( Vector3CrossProduct( axis, Vector3Subtract( m_cam.position, mid ) ) );
    float   r0 = 0.35f, r1 = Vector3Length( axis ) * std::tan( 14.0f * Deg );
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode( BLEND_ADDITIVE );
    rlSetTexture( rlGetTextureIdDefault() );
    rlBegin( RL_QUADS );
    // Two layers: a soft wide one, a brighter core.
    for ( int layer = 0; layer < 2; ++layer )
    {
        float w0 = r0 * ( layer ? 0.5f : 1.0f ), w1 = r1 * ( layer ? 0.45f : 1.0f ), k = a * ( layer ? 1.2f : 0.7f );
        Vector3 p0 = Vector3Subtract( m_beamFrom, Vector3Scale( side, w0 ) ), p1 = Vector3Add( m_beamFrom, Vector3Scale( side, w0 ) );
        Vector3 q1 = Vector3Add( m_beamTo, Vector3Scale( side, w1 ) ), q0 = Vector3Subtract( m_beamTo, Vector3Scale( side, w1 ) );
        rlColor4f( 0.9f * k, 0.95f * k, 1.0f * k, 1.0f );
        rlVertex3f( p0.x, p0.y, p0.z );
        rlVertex3f( p1.x, p1.y, p1.z );
        rlColor4f( 0.9f * k * 0.35f, 0.95f * k * 0.35f, k * 0.35f, 1.0f );
        rlVertex3f( q1.x, q1.y, q1.z );
        rlVertex3f( q0.x, q0.y, q0.z );
    }
    rlEnd();
    rlSetTexture( 0 );
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableDepthMask();
}

void Renderer::drawBolt()
{
    if ( m_bolt.m_t < 0 || m_bolt.m_pts.empty() ) return;
    float k = clampf( m_flash * 1.2f, 0.0f, 1.0f );
    if ( k < 0.05f ) return;
    // Seen from above the channel runs from the strike towards the middle of the picture. Three layers added up: a
    // wide glow, a brighter one, the white core (above 1, so the bloom takes it).
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode( BLEND_ADDITIVE );
    rlSetTexture( rlGetTextureIdDefault() );
    rlBegin( RL_QUADS );
    const float layers[][4] = { { 3.2f, 0.22f, 0.3f, 0.7f }, { 1.8f, 0.5f, 0.6f, 1.0f }, { 0.8f, 1.0f, 1.0f, 1.0f } };
    for ( const auto &ly : layers )
        for ( size_t s = 0; s + 1 < m_bolt.m_pts.size(); s += 2 )
        {
            Vector3 a = m_bolt.m_pts[s], b = m_bolt.m_pts[s + 1];
            Vector3 mid = Vector3Scale( Vector3Add( a, b ), 0.5f );
            Vector3 side = Vector3CrossProduct( Vector3Subtract( b, a ), Vector3Subtract( m_cam.position, mid ) );
            side = Vector3Scale( Vector3Normalize( side ), m_bolt.m_width[s / 2] * ly[0] * 0.5f );
            rlColor4f( ly[1] * k, ly[2] * k, ly[3] * k, 1.0f );
            rlVertex3f( a.x - side.x, a.y - side.y, a.z - side.z );
            rlVertex3f( a.x + side.x, a.y + side.y, a.z + side.z );
            rlVertex3f( b.x + side.x, b.y + side.y, b.z + side.z );
            rlVertex3f( b.x - side.x, b.y - side.y, b.z - side.z );
        }
    rlEnd();
    rlSetTexture( 0 );
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableDepthMask();
}

// ---------------------------------------------------------------------------------------------------- contact shadows

void Renderer::bakeContact()
{
    const Track &t = *m_track;
    // The box: the track and the props around it (far things beyond it go without).
    float x0 = t.m_bounds.x, z0 = t.m_bounds.y;
    float x1 = t.m_bounds.x + t.m_bounds.width, z1 = t.m_bounds.y + t.m_bounds.height;
    for ( const PropSpot &p : t.m_props )
    {
        Vector2 q = { clampf( p.m_pos.x, t.m_bounds.x - 160.0f, t.m_bounds.x + t.m_bounds.width + 160.0f ),
                      clampf( p.m_pos.y, t.m_bounds.y - 160.0f, t.m_bounds.y + t.m_bounds.height + 160.0f ) };
        x0 = std::min( x0, q.x - 14.0f );
        z0 = std::min( z0, q.y - 14.0f );
        x1 = std::max( x1, q.x + 14.0f );
        z1 = std::max( z1, q.y + 14.0f );
    }
    float size = std::max( x1 - x0, z1 - z0 ) + 4.0f;
    x0 = ( x0 + x1 ) * 0.5f - size * 0.5f;
    z0 = ( z0 + z1 ) * 0.5f - size * 0.5f;
    // About a fifth of a metre a texel (a third on the Deck), at most 2048 / 3072 / 4096 texels across.
    int   cap = m_quality == 0 ? 2048 : m_quality == 1 ? 3072 : 4096;
    int   res = std::clamp( (int)std::ceil( size / ( m_quality == 0 ? 0.3f : 0.22f ) ), 256, cap );
    float texel = size / res;
    RenderTexture2D feet = colorTarget( res, res, false ), spread = colorTarget( res, res, false );
    // 1. the feet and the tall tops, seen from straight above
    Matrix vp = {};
    vp.m0 = 2.0f / size;
    vp.m12 = -2.0f * x0 / size - 1.0f;
    vp.m9 = 2.0f / size;
    vp.m13 = -2.0f * z0 / size - 1.0f;
    vp.m15 = 1.0f;
    Shader &cs = s_look.m_contact;
    SetShaderValueMatrix( cs, uniformAt( cs, "viewProj" ), vp );
    float push = std::max( 0.3f, texel * 2.0f );   // at least two texels: a thinner skirt would break into dots
    SetShaderValue( cs, uniformAt( cs, "push" ), &push, SHADER_UNIFORM_FLOAT );
    BeginTextureMode( feet );
    ClearBackground( BLANK );
    rlDisableBackfaceCulling();
    rlDisableDepthTest();
    rlSetBlendFactors( RL_ONE, RL_ONE, RL_MAX );
    BeginBlendMode( BLEND_CUSTOM );
    Material &mat = s_look.m_contactMat;
    for ( const Chunk &c : m_chunks ) DrawMesh( c.m_mesh, mat, MatrixIdentity() );
    auto model = [&]( const std::string &name, Matrix xf ) {
        if ( !g_data.model( name ) ) return;
        const ModelMesh &m = forge().get( g_data, name );
        if ( m.m_hasBase ) DrawMesh( m.m_base, mat, xf );
    };
    for ( const ObstacleSpot &o : t.m_obstacles )
        if ( !o.m_model.empty() )
            model( o.m_model,
                   MatrixMultiply( MatrixRotateY( -o.m_rot * Deg ), MatrixTranslate( o.m_pos.x, 0, o.m_pos.y ) ) );
    for ( const Person &pe : m_people )   // where they stand when calm
    {
        Matrix turn = MatrixMultiply( MatrixScale( pe.m_scale, pe.m_scale, pe.m_scale ), MatrixRotateY( -pe.m_rot ) );
        model( pe.m_model, MatrixMultiply( turn, MatrixTranslate( pe.m_pos.x, 0, pe.m_pos.y ) ) );
    }
    EndBlendMode();
    rlEnableBackfaceCulling();
    EndTextureMode();
    // 2. spread: across, then down. Beside things a narrow bell (about half a metre); beside tall ones a wide one.
    Shader &sp = s_look.m_spread;
    Vector2 sigma = { std::max( 1.5f, 0.45f / texel ), std::max( 2.5f, 1.3f / texel ) };
    SetShaderValue( sp, uniformAt( sp, "sigma" ), &sigma, SHADER_UNIFORM_VEC2 );
    for ( int k = 0; k < 2; ++k )
    {
        Vector2          dir = k == 0 ? Vector2{ 1, 0 } : Vector2{ 0, 1 };
        Vector2          gain = k == 0 ? Vector2{ 1, 1 } : Vector2{ 2.0f, 1.4f };
        RenderTexture2D &from = k == 0 ? feet : spread, &to = k == 0 ? spread : feet;
        SetShaderValue( sp, uniformAt( sp, "dir" ), &dir, SHADER_UNIFORM_VEC2 );
        SetShaderValue( sp, uniformAt( sp, "gain" ), &gain, SHADER_UNIFORM_VEC2 );
        BeginTextureMode( to );
        ClearBackground( BLANK );
        pass( sp, from.texture, res, res );
        EndTextureMode();
    }
    freeTarget( spread );
    m_contact = feet;
    m_contactRect = { x0, z0, 1.0f / size, 1.0f };
}

void Renderer::gatherGlow( const Mesh &m )
{
    if ( !m.vertices || !m.colors || !m.normals ) return;
    int n = m.indices ? m.triangleCount * 3 : m.vertexCount;
    for ( int i = 0; i + 2 < n; i += 3 )
    {
        int v[3];
        for ( int k = 0; k < 3; ++k ) v[k] = m.indices ? m.indices[i + k] : i + k;
        const unsigned char *c = m.colors + v[0] * 4;
        if ( c[3] < GLOW_ROOM ) continue;   // (small numbers name materials)
        Vector3 p[3];
        for ( int k = 0; k < 3; ++k ) p[k] = { m.vertices[v[k] * 3], m.vertices[v[k] * 3 + 1], m.vertices[v[k] * 3 + 2] };
        Vector3 e1 = Vector3Subtract( p[1], p[0] ), e2 = Vector3Subtract( p[2], p[0] ), nn = { m.normals[v[0] * 3], m.normals[v[0] * 3 + 1], m.normals[v[0] * 3 + 2] };
        float   area = 0.5f * Vector3Length( Vector3CrossProduct( e1, e2 ) );
        if ( area < 1e-6f ) continue;
        float   em = ( c[3] < GLOW_CHASE ? 0.5f : c[3] < GLOW_FIRST ? 0.8f : c[3] / 255.0f ) * area;
        Vector3 light = { c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f };
        if ( c[3] < GLOW_CHASE && !windowLit( c[3] >= GLOW_SHOP, c[2], light ) ) continue;
        // Large panes in pieces of about a square metre.
        float longest = std::max( { Vector3Length( e1 ), Vector3Length( e2 ), Vector3Distance( p[1], p[2] ) } );
        int   cut = std::clamp( (int)std::ceil( longest / 1.4f ), 1, 16 ), pieces = cut * cut;
        int   axis = std::fabs( nn.x ) > std::fabs( nn.y ) ? ( std::fabs( nn.x ) > std::fabs( nn.z ) ? 0 : 2 ) : ( std::fabs( nn.y ) > std::fabs( nn.z ) ? 1 : 2 );
        float along = axis == 0 ? nn.x : axis == 1 ? nn.y : nn.z;
        for ( int a = 0; a < cut; ++a )
            for ( int b = 0; b + a < cut; ++b )
                for ( int half = 0; half < ( a + b + 1 < cut ? 2 : 1 ); ++half )
                {
                    float   u = ( a + ( half ? 2.0f : 1.0f ) / 3.0f ) / cut, w = ( b + ( half ? 2.0f : 1.0f ) / 3.0f ) / cut;
                    Vector3 at = Vector3Add( p[0], Vector3Add( Vector3Scale( e1, u ), Vector3Scale( e2, w ) ) );
                    auto    cell = [&]( float q ) { return (uint64_t)( (int)std::floor( q ) + 30000 ) & 0xffff; };
                    uint64_t key = cell( at.x ) | cell( at.y ) << 16 | cell( at.z ) << 32 | (uint64_t)( axis * 2 + ( along < 0 ) + ( c[3] < GLOW_CHASE ? 8 : 0 ) ) << 48;
                    Glow    &g = m_glowing[key];
                    float    ww = em / pieces;
                    g.m_at = Vector3Add( g.m_at, Vector3Scale( at, ww ) );
                    g.m_n = Vector3Add( g.m_n, Vector3Scale( nn, ww ) );
                    g.m_light = Vector3Add( g.m_light, Vector3Scale( light, ww ) );
                    g.m_w += ww;
                }
    }
}

void Renderer::bakeSpill()
{
    if ( m_glowMap.id ) UnloadTexture( m_glowMap );
    m_glowMap = {};
    m_spillRect = { 0, 0, 0, 0 };
    if ( m_glowing.empty() || m_contactRect.z <= 0 ) return;
    // The contact shadows' box, a point for every eighty centimetres.
    float size = 1.0f / m_contactRect.z, x0 = m_contactRect.x, z0 = m_contactRect.y;
    int   res = std::clamp( (int)std::ceil( size / 0.8f ), 64, 1024 );
    float step = size / res;
    std::vector<Vector3> map( (size_t)res * res * 2, Vector3{ 0, 0, 0 } );
    auto                 spread = [&]( const Glow &g, bool roofs ) {
        Vector3 at = Vector3Scale( g.m_at, 1.0f / g.m_w ), n = Vector3Scale( g.m_n, 1.0f / g.m_w );
        float   nl = Vector3Length( n ), most = std::max( { g.m_light.x, g.m_light.y, g.m_light.z } );
        // A ball or a tube looks everywhere at once: its patches' normals cancel out, each still gives its share.
        if ( nl > 1e-3f ) n = Vector3Scale( n, 1.0f / nl );
        at = Vector3Add( at, Vector3Scale( n, 0.15f ) );
        // On a roof what glows is a few metres up at the most; how high the roof is nobody knows here.
        float reach = std::clamp( std::sqrt( most / 0.006f ), 2.0f, roofs ? 14.0f : 26.0f ), floorY = roofs ? at.y - 2.2f : 0.3f;
        int   ax = std::max( 0, (int)( ( at.x - reach - x0 ) / step ) ), bx = std::min( res - 1, (int)( ( at.x + reach - x0 ) / step ) );
        int   az = std::max( 0, (int)( ( at.z - reach - z0 ) / step ) ), bz = std::min( res - 1, (int)( ( at.z + reach - z0 ) / step ) );
        for ( int z = az; z <= bz; ++z )
            for ( int x = ax; x <= bx; ++x )
            {
                Vector3 l = Vector3Subtract( at, { x0 + ( x + 0.5f ) * step, floorY, z0 + ( z + 0.5f ) * step } );
                float   d2 = Vector3LengthSqr( l ) + 0.7f, d = std::sqrt( d2 );
                float   leaves = -( l.x * n.x + l.y * n.y + l.z * n.z ) / d;
                if ( leaves <= 0 ) continue;
                float edge = 1.0f - std::min( 1.0f, std::sqrt( l.x * l.x + l.z * l.z ) / reach );   // ends softly at its reach
                float k = ( roofs ? 3.0f : 1.0f ) * leaves * ( 0.35f + 0.65f * std::max( 0.0f, l.y / d ) ) / ( Pi * d2 ) * std::min( 1.0f, edge * 3.0f );
                Vector3 &q = map[( (size_t)z + ( roofs ? res : 0 ) ) * res + x];
                q = Vector3Add( q, Vector3Scale( g.m_light, k ) );
            }
    };
    for ( const auto &[key, g] : m_glowing )
    {
        spread( g, false );
        if ( g.m_at.y / g.m_w > 9.5f && ( key >> 48 ) < 8 ) spread( g, true );   // (not the windows of a taller house)
    }
    // Half floats: the brightest places by the signs reach far above one.
    auto half = []( float f ) {
        uint32_t u;
        std::memcpy( &u, &f, 4 );
        int e = (int)( u >> 23 & 0xff ) - 112;
        return (uint16_t)( e <= 0 ? 0 : e >= 31 ? 0x7bff : e << 10 | ( u >> 13 & 0x3ff ) );
    };
    std::vector<uint16_t> px( map.size() * 4 );
    for ( size_t i = 0; i < map.size(); ++i )
    {
        // Close to a large pane the light would burn the ground out: its colour stays, its strength levels off.
        float most = std::max( { map[i].x, map[i].y, map[i].z, 1e-6f } ), k = 1.0f / ( 1.0f + 1.3f * most );
        px[i * 4] = half( map[i].x * k );
        px[i * 4 + 1] = half( map[i].y * k );
        px[i * 4 + 2] = half( map[i].z * k );
        px[i * 4 + 3] = half( 1.0f );
    }
    m_glowMap.id = rlLoadTexture( px.data(), res, res * 2, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1 );
    m_glowMap.width = res;
    m_glowMap.height = res * 2;
    m_glowMap.mipmaps = 1;
    m_glowMap.format = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    SetTextureFilter( m_glowMap, TEXTURE_FILTER_BILINEAR );
    SetTextureWrap( m_glowMap, TEXTURE_WRAP_CLAMP );
    m_spillRect = { x0, z0, 1.0f / size, 1.0f };
    m_glowing.clear();
}

void Renderer::setSpillUniforms( Shader &s )
{
    Vector4 rect = m_spillRect;
    // By day the sun drowns it; in a power cut the signs are out.
    rect.w = m_venue && m_glowMap.id ? lerpf( 0.7f, 5.2f, m_night ) * ( 1.0f - 0.92f * m_lightsOut ) : 0.0f;
    SetShaderValue( s, uniformAt( s, "spillRect" ), &rect, SHADER_UNIFORM_VEC4 );
    int slot = SpillSlot;
    SetShaderValue( s, uniformAt( s, "spillMap" ), &slot, SHADER_UNIFORM_INT );
    if ( !m_glowMap.id ) return;
    rlActiveTextureSlot( SpillSlot );
    rlEnableTexture( m_glowMap.id );
    rlActiveTextureSlot( 0 );
}

void Renderer::setContactUniforms( Shader &s, float up )
{
    bool    on = m_venue && m_contact.id;
    Vector4 rect = on ? m_contactRect : Vector4{ 0, 0, 0, 0 };
    // Darker at night: the sky's light is most of what there is.
    Vector3 k = { lerpf( 0.55f, 0.62f, m_night ), lerpf( 0.3f, 0.34f, m_night ), up };
    SetShaderValue( s, uniformAt( s, "contactRect" ), &rect, SHADER_UNIFORM_VEC4 );
    SetShaderValue( s, uniformAt( s, "contactK" ), &k, SHADER_UNIFORM_VEC3 );
    int slot = 11;
    SetShaderValue( s, uniformAt( s, "contactMap" ), &slot, SHADER_UNIFORM_INT );
    if ( on )
    {
        rlActiveTextureSlot( 11 );
        rlEnableTexture( m_contact.texture.id );
        rlActiveTextureSlot( 0 );
    }
}

}   // namespace grave
