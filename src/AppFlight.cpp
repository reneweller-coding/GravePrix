/**
 * @file AppFlight.cpp
 * @brief The flight over the venue before the race: from where there is most to see to the player's car on the grid
 *        (docs/DESIGN.md "The flight before the race"). Any key ends it.
 * @author Rene Weller
 */
#include "App.h"

#include "Lang.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{
constexpr float DipOut = 0.16f, DipIn = 0.22f;   ///< skipped: the picture dips to black and comes back on the grid

float soft( float t ) { return t * t * ( 3.0f - 2.0f * t ); }

/** @return the share of the way after the share t of the time: up to speed in a quarter, down again in the last third */
float glide( float t )
{
    constexpr float A = 0.25f, B = 0.67f;
    constexpr float V = 2.0f / ( 1.0f + B - A );   // the speed between, for the whole way to be 1
    t = clampf( t, 0.0f, 1.0f );
    if ( t < A ) return V * t * t / ( 2.0f * A );
    if ( t < B ) return V * ( t - A * 0.5f );
    float left = 1.0f - t;
    return 1.0f - V * left * left / ( 2.0f * ( 1.0f - B ) );
}

/** @return whether anything was pressed that is no function key */
bool anyPressed()
{
    bool hit = false;
    for ( int key = GetKeyPressed(); key; key = GetKeyPressed() )
        hit = hit || ( !( key >= KEY_F1 && key <= KEY_F12 ) && key != KEY_PRINT_SCREEN && key != KEY_LEFT_ALT && key != KEY_RIGHT_ALT && key != KEY_LEFT_SUPER && key != KEY_RIGHT_SUPER );
    for ( int p = 0; p < 4; ++p )
        for ( int b = GAMEPAD_BUTTON_LEFT_FACE_UP; b <= GAMEPAD_BUTTON_RIGHT_THUMB; ++b ) hit = hit || IsGamepadButtonPressed( p, b );
    return hit || IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) || IsMouseButtonPressed( MOUSE_BUTTON_RIGHT );
}
}   // namespace

void App::startFlight( bool again )
{
    m_flight = -1.0f;
    m_flightDip = 0.0f;
    if ( again || !m_set.m_flight || ( m_in.scripted() && m_set.m_flight < 2 ) || m_player2 >= 0 || m_tutorialOn || m_schoolOn ) return;
    // Where from: the stretch of the road with the most standing round it, a good way off the grid, but no journey.
    const Vector2 grid = m_world.m_cars[(size_t)m_player].m_pos;
    Vector2       best = add( grid, { 70, -60 } );
    float         most = -1.0f;
    std::vector<std::pair<Vector2, float>> sights;
    for ( const PropSpot &p : m_track.m_props )
        if ( const ModelDef *d = g_data.model( p.m_model ) )
            if ( d->m_parts.size() > 12 ) sights.push_back( { p.m_pos, std::min( 1.0f, d->m_parts.size() / 90.0f ) } );
    for ( float s = 0; s < m_track.m_length && !m_track.m_s.empty(); s += 12.0f )
    {
        Vector2 p = m_track.sampleAt( s ).m_pos;
        float   away = len( sub( p, grid ) ), much = 0.0f;
        for ( const auto &[at, weight] : sights )
            if ( float d = len( sub( at, p ) ); d < 45.0f ) much += weight * ( 1.0f - d / 45.0f );
        much = ( much + 0.2f ) * clampf( away / 130.0f, 0.02f, 1.0f ) * clampf( 1.0f - ( away - 190.0f ) / 60.0f, 0.001f, 1.0f );
        if ( much > most ) most = much, best = p;
    }
    Vector2 way = sub( grid, best );
    float   far = std::max( 1.0f, len( way ) );
    m_flightFrom = best;
    m_flightOver = add( add( best, mul( way, 0.5f ) ), mul( { -way.y / far, way.x / far }, far * 0.16f ) );
    m_flightYaw = clampf( wrapRad( std::atan2( way.x, -way.y ) ), -0.55f, 0.55f );   // it turns little: turning makes people sick
    m_flightLen = clampf( far / 27.0f, 4.0f, 7.0f );
    m_flight = 0.0f;
}

View App::flightView( float t ) const
{
    const float u = glide( t ), v = 1.0f - u;
    // Its end is the race's own camera at the start (Renderer::render): the same point, height and tilt.
    const float   h1 = m_cam.m_height;
    const Vector2 to = { m_cam.m_focus.x, m_cam.m_focus.y - h1 * 0.06f };
    View          c;
    c.m_free = true;
    c.m_focus = add( add( mul( m_flightFrom, v * v ), mul( m_flightOver, 2.0f * u * v ) ), mul( to, u * u ) );
    c.m_height = lerpf( 46.0f, h1, soft( u ) ) + 10.0f * 4.0f * u * v;
    c.m_yaw = m_flightYaw * ( 1.0f - soft( u ) );
    c.m_tilt = lerpf( 47.0f, 67.2f, soft( u ) );
    return c;
}

bool App::flight( float dt )
{
    if ( m_flight < 0.0f )
    {
        m_flightDip = std::max( 0.0f, m_flightDip - dt );
        return false;
    }
    m_flight += dt;
    bool skip = m_flightDip > 0.0f || ( m_flight > 0.25f && ( m_in.scripted() ? m_in.accept() : anyPressed() ) );
    if ( skip ) m_flightDip = m_flightDip > 0.0f ? m_flightDip - dt : DipOut + DipIn;
    if ( m_flight >= m_flightLen || ( skip && m_flightDip <= DipIn ) )
    {
        m_flight = -1.0f;   // the lights of the start
        return false;
    }
    m_view.update( m_world, dt );
    m_view.m_cues.clear();
    raceSound( dt );
    m_view.render( m_world, flightView( m_flight / m_flightLen ) );
    const Texture2D &t = m_view.texture();
    const float      W = (float)GetScreenWidth(), H = (float)GetScreenHeight(), k = ui::k();
    DrawTexturePro( t, { 0, 0, (float)t.width, (float)-t.height }, { 0, 0, W, H }, { 0, 0 }, 0, WHITE );
    // The bars slide in and out, the venue's name between them.
    float in = soft( clampf( m_flight / 0.5f, 0, 1 ) ), out = soft( clampf( ( m_flightLen - m_flight ) / 0.6f, 0, 1 ) ), bar = H * 0.085f * std::min( in, out );
    DrawRectangleRec( { 0, 0, W, bar }, BLACK );
    DrawRectangleRec( { 0, H - bar, W, bar }, BLACK );
    float a = soft( clampf( ( m_flight - 0.35f ) / 0.6f, 0, 1 ) ) * out, x = W * 0.055f, y = H * 0.915f - 200 * k;
    DrawRectangleGradientH( 0, (int)( y - 24 * k ), (int)( W * 0.62f ), (int)( 214 * k ), Fade( BLACK, 0.55f * a ), Fade( BLACK, 0.0f ) );
    if ( m_track.m_venue ) ui::text( m_track.m_venue->m_title.get(), x, y, 34, Fade( ui::Gold, a ) );
    if ( m_track.m_def ) ui::text( m_track.m_def->m_title.get(), x, y + 36 * k, 88, Fade( ui::Ink, a ) );
    std::string more = m_mode == ModeE::DERBY || m_track.m_arena ? std::string() : std::string( tf( "%d Runden", m_track.m_laps ) ) + "  -  " + std::to_string( (int)std::round( m_track.m_length / 10.0f ) * 10 ) + " m";
    if ( !more.empty() ) ui::text( more, x, y + 138 * k, 32, Fade( ui::Ink, 0.85f * a ) );
    ui::text( T( "Beliebige Taste: überspringen" ), W - x, H - bar + ( bar - 26 * k ) * 0.5f, 22, Fade( ui::Ink, 0.6f * std::min( in, out ) ), ui::AlignE::RIGHT );
    if ( m_flightDip > 0.0f ) DrawRectangle( 0, 0, (int)W, (int)H, Fade( BLACK, clampf( ( DipOut + DipIn - m_flightDip ) / DipOut, 0, 1 ) ) );
    return true;
}

void App::flightDip() const
{
    if ( m_flight < 0.0f && m_flightDip > 0.0f ) DrawRectangle( 0, 0, GetScreenWidth(), GetScreenHeight(), Fade( BLACK, clampf( m_flightDip / DipIn, 0, 1 ) ) );
}

}   // namespace grave
