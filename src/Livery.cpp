/**
 * @file Livery.cpp
 * @brief The paint shop's work (docs/DESIGN.md "Liveries"): stripes, flames, numbers, emblems and the tally of wrecks on
 *        a car's paint. Each car has a cell of one texture, drawn when something on it changes: its top seen from above
 *        and its two flanks; the paint's shader lays them over the painted panels.
 * @author Rene Weller
 */
#include "Render.h"
#include "Ui.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>

namespace grave
{

namespace
{

constexpr int Cell = 512, Cols = 4, Rows = 3;   // a car's cell: 512 x 256 the top, 2 x 512 x 128 the flanks

const char *Patterns[] = { "none", "stripes", "offset", "flames", "checker", "hazard", "twotone", "bolt", "camo", "ribs", "web", "band" };
const char *Emblems[] = { "none", "skull", "coffin", "spade", "shovels", "scythe", "raven", "bomb", "tomb", "eight", "cross", "candle", "heart", "dice", "anchor", "crown", "cat" };
const char *Coats[] = { "gloss", "metallic", "matt", "chrome" };

template <size_t N> int indexOf( const char *const ( &names )[N], const std::string &n )
{
    for ( size_t i = 0; i < N; ++i )
        if ( n == names[i] ) return (int)i;
    return -1;
}

float light( Color c ) { return ( 0.3f * c.r + 0.59f * c.g + 0.11f * c.b ) / 255.0f; }

Color shade( Color c, float k )
{
    auto f = [&]( unsigned char v ) { return (unsigned char)std::clamp( k <= 1.0f ? v * k : v + ( 255 - v ) * ( k - 1.0f ), 0.0f, 255.0f ); };
    return { f( c.r ), f( c.g ), f( c.b ), c.a };
}

/** @brief One side of the car to paint on: a along the car (metres, the nose at -L), b across it. */
struct Face
{
    float m_x0 = 0, m_ax = 0;                ///< pixel x = m_x0 + a * m_ax
    float m_y0 = 0, m_by = 0;                ///< pixel y = m_y0 + b * m_by
    float m_L = 2, m_B = 1;                  ///< half the length; the top: half the width, a flank: the height
    bool  m_top = false;

    Vector2 px( float a, float b ) const { return { m_x0 + a * m_ax, m_y0 + b * m_by }; }

    void fan( const std::vector<Vector2> &p, Color c ) const
    {
        rlSetTexture( 0 );
        rlBegin( RL_TRIANGLES );
        rlColor4ub( c.r, c.g, c.b, c.a );
        for ( size_t i = 1; i + 1 < p.size(); ++i )
            for ( const Vector2 &q : { p[0], p[i], p[i + 1] } )
            {
                Vector2 v = px( q.x, q.y );
                rlVertex2f( v.x, v.y );
            }
        rlEnd();
    }
    void quad( float a0, float b0, float a1, float b1, Color c ) const { fan( { { a0, b0 }, { a1, b0 }, { a1, b1 }, { a0, b1 } }, c ); }
    /** @brief A line of points with a width at each. */
    void ribbon( const std::vector<Vector2> &p, const std::vector<float> &w, Color c ) const
    {
        for ( size_t i = 0; i + 1 < p.size(); ++i )
        {
            Vector2 d0 = i > 0 ? sub( p[i + 1], p[i - 1] ) : sub( p[1], p[0] ), d1 = i + 2 < p.size() ? sub( p[i + 2], p[i] ) : sub( p[i + 1], p[i] );
            Vector2 n0 = mul( perp( d0 ), 0.5f * w[i] / std::max( 1e-4f, len( d0 ) ) ), n1 = mul( perp( d1 ), 0.5f * w[i + 1] / std::max( 1e-4f, len( d1 ) ) );
            fan( { sub( p[i], n0 ), add( p[i], n0 ), add( p[i + 1], n1 ), sub( p[i + 1], n1 ) }, c );
        }
    }
    void line( std::vector<Vector2> p, float w, Color c ) const { ribbon( p, std::vector<float>( p.size(), w ), c ); }
    void disc( float a, float b, float r, Color c ) const
    {
        std::vector<Vector2> p;
        for ( int i = 0; i < 40; ++i ) p.push_back( { a + r * std::cos( i * Pi / 20 ), b + r * std::sin( i * Pi / 20 ) } );
        fan( p, c );
    }
    /** @return which way one reads along the car: +1 to the tail, -1 to the nose */
    float reads() const { return m_ax > 0 ? 1.0f : -1.0f; }
    /** @return the ways right and down of something to read: the top's to the nose, a flank's upright */
    void reading( Vector2 &right, Vector2 &down ) const
    {
        right = m_top ? Vector2{ 0, 1 } : Vector2{ m_ax > 0 ? 1.0f : -1.0f, 0 };
        down = m_top ? Vector2{ 1, 0 } : Vector2{ 0, -1 };
    }
    void picture( const Texture2D &t, Rectangle src, float a, float b, float size, Color c ) const
    {
        Vector2 r, d;
        reading( r, d );
        float h = size * 0.5f;
        rlSetTexture( t.id );
        rlBegin( RL_QUADS );
        rlColor4ub( c.r, c.g, c.b, c.a );
        const float k[4][2] = { { -1, -1 }, { -1, 1 }, { 1, 1 }, { 1, -1 } };
        for ( auto &q : k )
        {
            rlTexCoord2f( ( src.x + src.width * ( q[0] * 0.5f + 0.5f ) ) / t.width, ( src.y + src.height * ( q[1] * 0.5f + 0.5f ) ) / t.height );
            Vector2 v = px( a + ( r.x * q[0] + d.x * q[1] ) * h, b + ( r.y * q[0] + d.y * q[1] ) * h );
            rlVertex2f( v.x, v.y );
        }
        rlEnd();
        rlSetTexture( 0 );
    }
    /** @brief Text, its middle at (a, b), 'size' metres high. */
    void text( const std::string &s, float a, float b, float size, Color c ) const
    {
        Vector2     r, d;
        reading( r, d );
        const Font &f = ui::font();
        const float fs = 96.0f;
        Vector2     m = MeasureTextEx( f, s.c_str(), fs, 0 ), o = px( a, b );
        float       k = size / fs;
        Vector2     ex = { r.x * m_ax * k, r.y * m_by * k }, ey = { d.x * m_ax * k, d.y * m_by * k };
        rlPushMatrix();
        const float mt[16] = { ex.x, ex.y, 0, 0, ey.x, ey.y, 0, 0, 0, 0, 1, 0, o.x, o.y, 0, 1 };
        rlMultMatrixf( mt );
        DrawTextEx( f, s.c_str(), { -m.x * 0.5f, -m.y * 0.5f }, fs, 0, c );
        rlPopMatrix();
    }
};

void flames( const Face &f, Color c )
{
    // Tongues from the nose back, each bent like an S and thinner towards its tip; a brighter one in each.
    int   n = f.m_top ? 7 : 4;
    Color hot = shade( { (unsigned char)std::min( 255, c.r + 60 ), (unsigned char)std::min( 255, c.g + 90 ), c.b, 255 }, 1.25f );
    float base = -0.86f * f.m_L;
    for ( int pass = 0; pass < 2; ++pass )
    {
        float k = pass ? 0.55f : 1.0f;
        f.quad( -f.m_L, f.m_top ? -f.m_B : 0.0f, base - ( pass ? 0.12f : 0.0f ), f.m_B * ( f.m_top ? 1.0f : 0.8f ), pass ? hot : c );
        for ( int i = 0; i < n; ++i )
        {
            float mid = f.m_top ? -f.m_B + ( i + 0.5f ) * 2 * f.m_B / n : f.m_B * ( 0.12f + 0.62f * ( i + 0.5f ) / n );
            float wide = ( f.m_top ? 2 * f.m_B / n : 0.62f * f.m_B / n ) * 1.35f * k, long_ = f.m_L * ( i % 2 ? 0.80f : 1.30f ) * ( pass ? 0.66f : 1.0f );
            std::vector<Vector2> p;
            std::vector<float>   w;
            for ( int j = 0; j <= 18; ++j )
            {
                float t = j / 18.0f;
                p.push_back( { base - 0.12f + t * long_, mid + wide * 0.55f * std::sin( t * 5.5f + i * 1.7f ) * t } );
                w.push_back( wide * std::pow( 1.0f - t, 0.75f ) );
            }
            f.ribbon( p, w, pass ? hot : c );
        }
    }
}

void pattern( const Face &f, int kind, Color c, Color base )
{
    const float L = f.m_L, B = f.m_B;
    const Color dark = { 18, 18, 20, 255 };
    switch ( kind )
    {
    case 1:   // racing stripes
        if ( f.m_top )
            for ( float s : { -1.0f, 1.0f } ) f.quad( -L, s * 0.10f * B, L, s * 0.36f * B, c );
        else f.quad( -L, 0.17f * B, L, 0.23f * B, c );
        break;
    case 2:   // one wide stripe beside the middle, a thin one with it
        if ( f.m_top ) f.quad( -L, 0.14f * B, L, 0.52f * B, c ), f.quad( -L, 0.60f * B, L, 0.67f * B, c );
        else f.quad( -L, 0.52f * B, L, 0.57f * B, c );
        break;
    case 3: flames( f, c ); break;
    case 4:   // chequers over the tail
    {
        float q = 0.24f;
        for ( int i = 0; i * q < 0.75f * L; ++i )
            for ( int j = -8; j < 8; ++j )
                if ( ( i + j ) & 1 )
                {
                    float shrink = clampf( 1.15f - i * q / ( 0.75f * L ), 0.25f, 1.0f ) * q * 0.5f, a = L - ( i + 0.5f ) * q, b = ( j + 0.5f ) * q;
                    f.quad( a - shrink, b - shrink, a + shrink, b + shrink, c );
                }
        break;
    }
    case 5:   // warning stripes: over the nose and along the sills
    {
        float a0 = f.m_top ? -L : -L, a1 = f.m_top ? -0.58f * L : L, b0 = f.m_top ? -B : 0.0f, b1 = f.m_top ? B : 0.30f * B, w = 0.26f;
        f.quad( a0, b0, a1, b1, dark );
        for ( float t = a0 - ( b1 - b0 ); t < a1; t += 2 * w )
        {
            // A slanting bar, cut at the field's ends.
            std::vector<Vector2> p = { { t, b0 }, { t + w, b0 }, { t + w + ( b1 - b0 ), b1 }, { t + ( b1 - b0 ), b1 } }, q;
            for ( int side = 0; side < 2; ++side )
            {
                q.clear();
                for ( size_t i = 0; i < p.size(); ++i )
                {
                    Vector2 u = p[i], v = p[( i + 1 ) % p.size()];
                    float   du = side ? a1 - u.x : u.x - a0, dv = side ? a1 - v.x : v.x - a0;
                    if ( du >= 0 ) q.push_back( u );
                    if ( ( du < 0 ) != ( dv < 0 ) ) q.push_back( add( u, mul( sub( v, u ), du / ( du - dv ) ) ) );
                }
                p = q;
                if ( p.size() < 3 ) break;
            }
            if ( p.size() >= 3 ) f.fan( p, c );
        }
        break;
    }
    case 6:   // two colours: the flanks' lower half, the tail cut off at a slant
        if ( f.m_top ) f.fan( { { 0.10f * L, -B }, { 0.10f * L + 0.35f * L, B }, { L, B }, { L, -B } }, c );
        else f.fan( { { -L, 0 }, { L, 0 }, { L, B }, { 0.62f * L, B }, { 0.30f * L, 0.42f * B }, { -L, 0.36f * B } }, c );
        break;
    case 7:   // a bolt of lightning
        for ( int s = -1; s <= 1; s += f.m_top ? 2 : 3 )
        {
            float                b = f.m_top ? s * 0.62f * B : 0.46f * B, h = f.m_top ? 0.16f * B : 0.12f * B;
            std::vector<Vector2> p;
            std::vector<float>   w;
            for ( int i = 0; i <= 8; ++i )
            {
                p.push_back( { -0.95f * L + i * 0.235f * L, b + ( i % 2 ? h : -h ) } );
                w.push_back( 0.17f * ( 1.0f - i / 8.5f ) + 0.02f );
            }
            f.ribbon( p, w, c );
        }
        break;
    case 8:   // camouflage
    {
        Rng   r;
        Color d2 = shade( base, 0.45f );
        r.seed( 77 );
        for ( int i = 0; i < 26; ++i )
        {
            float a = r.range( -L, L ), b = f.m_top ? r.range( -B, B ) : r.range( 0, B );
            for ( int k = 0; k < 4; ++k ) f.disc( a + r.range( -0.32f, 0.32f ), b + r.range( -0.13f, 0.13f ), r.range( 0.11f, 0.23f ), i % 2 ? c : d2 );
        }
        break;
    }
    case 9:   // a rib cage
        if ( f.m_top )
        {
            f.quad( -0.75f * L, -0.045f, 0.85f * L, 0.045f, c );
            for ( int i = 0; i < 9; ++i ) f.quad( ( -0.72f + i * 0.19f ) * L, -0.10f, ( -0.72f + i * 0.19f ) * L + 0.13f, 0.10f, c );
            for ( int i = 0; i < 7; ++i )
                for ( float s : { -1.0f, 1.0f } )
                {
                    std::vector<Vector2> p;
                    std::vector<float>   w;
                    for ( int j = 0; j <= 10; ++j )
                    {
                        float t = j / 10.0f;
                        p.push_back( { ( -0.42f + i * 0.17f ) * L + 0.30f * t * t, s * ( 0.10f + t * ( B - 0.10f ) ) } );
                        w.push_back( 0.10f - 0.035f * t );
                    }
                    f.ribbon( p, w, c );
                }
        }
        else
            for ( int i = 0; i < 7; ++i )
            {
                std::vector<Vector2> p;
                std::vector<float>   w;
                for ( int j = 0; j <= 10; ++j )
                {
                    float t = j / 10.0f;
                    p.push_back( { ( -0.42f + i * 0.17f ) * L + 0.30f - 0.32f * t * t, B * ( 0.98f - 0.75f * t ) } );
                    w.push_back( 0.075f * ( 1.0f - 0.6f * t ) );
                }
                f.ribbon( p, w, c );
            }
        break;
    case 10:   // a cobweb from the front corner
    {
        Vector2 at = f.m_top ? Vector2{ -L, -B } : Vector2{ -L, B };
        float   s = f.m_top ? 1.0f : -1.0f, reach = f.m_top ? 1.25f * L : 1.0f * L;
        for ( int i = 0; i <= 6; ++i )
        {
            float a = i * Pi / 12;
            f.line( { at, { at.x + std::cos( a ) * reach, at.y + s * std::sin( a ) * reach } }, 0.028f, c );
        }
        for ( int r = 1; r <= 6; ++r )
            for ( int i = 0; i < 6; ++i )
            {
                std::vector<Vector2> p;
                for ( int j = 0; j <= 6; ++j )
                {
                    float t = j / 6.0f, a = ( i + t ) * Pi / 12, d = reach * r / 6.3f * ( 1.0f - 0.10f * std::sin( t * Pi ) );
                    p.push_back( { at.x + std::cos( a ) * d, at.y + s * std::sin( a ) * d } );
                }
                f.line( p, 0.024f, c );
            }
        break;
    }
    case 11:   // a band over the car like a mourning ribbon
        f.quad( 0.12f * L, -B, 0.42f * L, B, c );
        f.quad( 0.03f * L, -B, 0.07f * L, B, c );
        f.quad( 0.47f * L, -B, 0.51f * L, B, c );
        break;
    default: break;
    }
}

}   // namespace

int  patternOf( const std::string &name ) { return indexOf( Patterns, name ); }
int  emblemOf( const std::string &name ) { return indexOf( Emblems, name ); }
int  coatOf( const std::string &name ) { return indexOf( Coats, name ); }

Color inkOn( Color want, Color ground )
{
    if ( std::fabs( light( want ) - light( ground ) ) > 0.22f ) return want;
    return light( ground ) > 0.45f ? Color{ 20, 20, 22, 255 } : Color{ 236, 230, 214, 255 };
}

std::string paintText( const Paint &p )
{
    char b[320];
    int  n = snprintf( b, sizeof b, "%d %d %d %d %d", p.m_pattern, p.m_number, p.m_emblem, p.m_coat, p.m_tally < 0 ? -1 : 0 );
    for ( const Color &c : { p.m_mark, p.m_ink, p.m_c[0], p.m_c[1], p.m_c[2] } ) n += snprintf( b + n, sizeof b - (size_t)n, " %d %d %d", c.r, c.g, c.b );
    return b;
}

void readPaint( const std::string &text, Paint &p )
{
    std::istringstream ss( text );
    Paint              q = p;
    int                v[3];
    if ( !( ss >> q.m_pattern >> q.m_number >> q.m_emblem >> q.m_coat >> q.m_tally ) ) return;
    for ( Color *c : { &q.m_mark, &q.m_ink, &q.m_c[0], &q.m_c[1], &q.m_c[2] } )
    {
        if ( !( ss >> v[0] >> v[1] >> v[2] ) ) return;
        *c = { (unsigned char)std::clamp( v[0], 0, 255 ), (unsigned char)std::clamp( v[1], 0, 255 ), (unsigned char)std::clamp( v[2], 0, 255 ), 255 };
    }
    q.m_pattern = std::clamp( q.m_pattern, 0, PatternCount - 1 );
    q.m_number = std::clamp( q.m_number, 0, 99 );
    q.m_emblem = std::clamp( q.m_emblem, 0, EmblemCount - 1 );
    q.m_coat = std::clamp( q.m_coat, 0, CoatCount - 1 );
    p = q;
}

void Renderer::livery( int slot, const CarDef &d, const Paint &p, int tally, bool roofTaken )
{
    static_assert( PatternCount == sizeof Patterns / sizeof *Patterns && EmblemCount == sizeof Emblems / sizeof *Emblems && CoatCount == sizeof Coats / sizeof *Coats );
    static_assert( LiveryCells == Cols * Rows );
    if ( slot < 0 || slot >= Cols * Rows ) return;
    if ( p.m_tally < 0 ) tally = 0;
    std::string key = d.m_model + "|" + paintText( p ) + "|" + std::to_string( tally ) + ( roofTaken ? "r" : "" );
    if ( m_liveryKey.size() != Cols * Rows ) m_liveryKey.assign( Cols * Rows, "" );
    if ( m_liveryKey[(size_t)slot] == key && m_decals.id ) return;
    m_liveryKey[(size_t)slot] = key;
    if ( !m_decals.id )
    {
        m_decals = LoadRenderTexture( Cell * Cols, Cell * Rows );
        BeginTextureMode( m_decals );
        ClearBackground( BLANK );
        EndTextureMode();
        std::string file = Forge::assetDir() + "/decals/emblems.png";
        if ( FileExists( file.c_str() ) )
        {
            m_emblems = LoadTexture( file.c_str() );
            GenTextureMipmaps( &m_emblems );
            SetTextureFilter( m_emblems, TEXTURE_FILTER_TRILINEAR );
        }
    }
    Vector4 box = carBox( d );
    float   W = box.x, H = box.y, L = box.z, ox = (float)( slot % Cols * Cell ), oy = (float)( slot / Cols * Cell );
    Face    face[3];
    // The top: the nose left, the car's right side up. The flanks: the left one's nose left, the right one's right.
    face[0] = { ox + Cell * 0.5f, Cell * 0.5f / L, oy + Cell * 0.25f, -Cell * 0.25f / W, L, W, true };
    face[1] = { ox + Cell * 0.5f, Cell * 0.5f / L, oy + Cell * 0.75f, -Cell * 0.25f / H, L, H, false };
    face[2] = { ox + Cell * 0.5f, -Cell * 0.5f / L, oy + Cell * 1.00f, -Cell * 0.25f / H, L, H, false };
    const Color ink = inkOn( p.m_ink, p.m_pattern ? shade( p.m_c[0], 1.0f ) : p.m_c[0] );
    BeginTextureMode( m_decals );
    rlDisableBackfaceCulling();
    // The colour comes out multiplied by its cover: edges stay clean when the picture is made smaller.
    rlSetBlendFactorsSeparate( RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD );
    BeginBlendMode( BLEND_CUSTOM_SEPARATE );
    for ( int i = 0; i < 3; ++i )
    {
        const Face &f = face[i];
        BeginScissorMode( (int)ox, (int)( oy + ( i == 0 ? 0 : i == 1 ? Cell / 2 : Cell * 3 / 4 ) ), Cell, i == 0 ? Cell / 2 : Cell / 4 );
        ClearBackground( BLANK );
        pattern( f, p.m_pattern, p.m_mark, p.m_c[0] );
        // The number in its white field, the emblem beside it: on the roof, or behind it when something stands there.
        auto number = [&]( float a, float b, float r ) {
            f.disc( a, b, r, { 24, 24, 26, 255 } );
            f.disc( a, b, r * 0.92f, { 238, 234, 222, 255 } );
            f.text( std::to_string( p.m_number ), a, b, r * ( p.m_number > 9 ? 1.45f : 1.7f ), { 20, 20, 22, 255 } );
        };
        auto emblem = [&]( float a, float b, float size ) {
            if ( m_emblems.id )
                f.picture( m_emblems, { (float)( ( p.m_emblem - 1 ) % 4 * 256 ), (float)( ( p.m_emblem - 1 ) / 4 * 256 ), 256, 256 }, a, b, size, ink );
        };
        if ( i == 0 )
        {
            float roof = d.m_mountRoof.z, back = std::min( 0.72f * L, roof + 0.95f );
            float first = roofTaken ? back : roof, second = roofTaken || back - roof < 0.85f ? -0.66f * L : back;
            if ( p.m_number > 0 ) number( first, 0, std::min( 0.38f, W * 0.42f ) );
            if ( p.m_emblem > 0 ) emblem( p.m_number > 0 ? second : first, 0, std::min( 0.72f, W * 0.8f ) );
        }
        else
        {
            if ( p.m_number > 0 ) number( -0.05f * L, 0.41f * H, 0.21f * H );
            if ( p.m_emblem > 0 ) p.m_number > 0 ? emblem( 0.62f * L, 0.61f * H, 0.27f * H ) : emblem( -0.05f * L, 0.45f * H, 0.38f * H );
            // Wrecks: a stroke each, the fifth across the four, a skull for every ten.
            float dir = f.reads(), a = 0.17f * L + ( dir < 0 ? 0.62f : 0.0f ), b = 0.40f * H, step = 0.055f;
            int   tens = std::min( tally / 10, 6 ), ones = tally % 10;
            auto  x = [&]( float k ) { return a + dir * k * step; };
            for ( int k = 0; k < tens && m_emblems.id; ++k ) f.picture( m_emblems, { 0, 0, 256, 256 }, x( 2.2f * k + 0.5f ), b + 0.15f, 0.13f, ink );
            for ( int k = 0; k < ones; ++k )
            {
                float at = k / 5 * 5.4f;
                if ( k % 5 == 4 ) f.line( { { x( at - 0.6f ), b - 0.065f }, { x( at + 3.6f ), b + 0.055f } }, 0.024f, ink );
                else f.line( { { x( at + k % 5 ), b - 0.08f }, { x( at + k % 5 + 0.1f ), b + 0.07f } }, 0.024f, ink );
            }
        }
        rlDrawRenderBatchActive();
        EndScissorMode();
    }
    EndBlendMode();
    EndTextureMode();
    rlEnableBackfaceCulling();
    GenTextureMipmaps( &m_decals.texture );
    SetTextureFilter( m_decals.texture, TEXTURE_FILTER_TRILINEAR );
}

}   // namespace grave
