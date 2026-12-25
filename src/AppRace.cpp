/**
 * @file AppRace.cpp
 * @brief The race on screen: the steps, the camera, the sound of the engines, loops and effects, the rumble, the
 *        rivals' shouts and the announcer, the HUD with its minimap, the pause, and the results.
 * @author Rene Weller
 */
#include "App.h"

#include "Files.h"
#include "Lang.h"
#include "Rumble.h"
#include "Ui.h"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdio>
#include <filesystem>

namespace grave
{

namespace
{

/** @brief The gear's names in the display, by RearE and FrontE. */
const char *const RearNames[(int)RearE::COUNT] = { "Minen", "Krähenfüße", "Öl", "Nebel", "Särge" };
const char *const FrontNames[(int)FrontE::COUNT] = { "Raketen", "Harpunen", "Trauerkränze" };

/** @return how many are still in it: the elimination race's cars less the ones who are out, a heist's without the truck */
int stillIn( const World &w, int n )
{
    if ( w.m_mode == ModeE::HEIST || w.m_mode == ModeE::CORTEGE ) return n - 1;
    if ( w.m_mode != ModeE::LAST ) return n;
    int in = 0;
    for ( const Car &c : w.m_cars ) in += c.m_wrecked || c.m_collected ? 0 : 1;
    return std::max( 1, in );
}

std::string clock( float t )
{
    if ( t <= 0 ) return "-:--.-";
    int m = (int)( t / 60 );
    return TextFormat( "%d:%04.1f", m, t - m * 60 );
}

/** @return a line of the announcer for an event ({name} filled in) */
std::string announcerLine( const std::string &event, const std::string &name, uint32_t pick )
{
    const CharacterDef *c = g_data.character( "announcer" );
    if ( !c ) return "";
    std::string s = c->line( event, pick );
    for ( const char *who = "{player}"; s.find( who ) != std::string::npos; ) s.replace( s.find( who ), 8, name );
    for ( size_t p = s.find( "{name}" ); p != std::string::npos; p = s.find( "{name}" ) ) s.replace( p, 6, name );
    return s;
}

/** @return a colour with its alpha times a */
Color faded( Color c, float a ) { return { c.r, c.g, c.b, (unsigned char)( c.a * clampf( a, 0, 1 ) ) }; }

/**
 * @brief Draws a bend as an arrow seen from above, north up like the picture: a stem the way the road comes in, an arc
 *        through the bend's turn, a head the way it goes out; fitted into a box.
 * @param[in] box    where
 * @param[in] head   the way in (radians, 0 up the screen, clockwise)
 * @param[in] turn   how far it turns (radians, > 0 clockwise)
 * @param[in] c      its colour
 * @param[in] thick  the line's width (pixels)
 */
void drawBend( Rectangle box, float head, float turn, Color c, float thick )
{
    turn = clampf( turn, -3.5f, 3.5f );
    std::vector<Vector2> pts = { { 0, 0 } };
    Vector2              p = headingDir( head );
    pts.push_back( p );
    int n = std::max( 3, (int)( std::fabs( turn ) / 0.15f ) );
    for ( int i = 0; i < n; ++i )
    {
        p = add( p, mul( headingDir( head + turn * ( i + 0.5f ) / n ), std::fabs( turn ) * 0.7f / n ) );
        pts.push_back( p );
    }
    float   out = head + turn;
    Vector2 f = headingDir( out ), r = headingRight( out );
    p = add( p, mul( f, 0.45f ) );
    pts.push_back( p );
    Vector2 tip = add( p, mul( f, 0.55f ) ), wing1 = add( p, mul( r, 0.42f ) ), wing2 = sub( p, mul( r, 0.42f ) );
    // Fitted into the box, the same scale both ways.
    Vector2 lo = tip, hi = tip;
    for ( Vector2 q : pts )
        for ( Vector2 e : { q, wing1, wing2 } )
        {
            lo = { std::min( lo.x, e.x ), std::min( lo.y, e.y ) };
            hi = { std::max( hi.x, e.x ), std::max( hi.y, e.y ) };
        }
    float   sc = std::min( ( box.width - thick * 2 ) / std::max( 0.5f, hi.x - lo.x ),
                           ( box.height - thick * 2 ) / std::max( 0.5f, hi.y - lo.y ) );
    Vector2 mid = { box.x + box.width * 0.5f, box.y + box.height * 0.5f }, c0 = mul( add( lo, hi ), 0.5f );
    auto    P = [&]( Vector2 q ) { return add( mid, mul( sub( q, c0 ), sc ) ); };
    auto    tri = [&]( Vector2 a, Vector2 b, Vector2 d, Color col ) {
        // raylib wants the corners counter-clockwise on the screen.
        if ( cross( sub( b, a ), sub( d, a ) ) > 0 ) std::swap( b, d );
        DrawTriangle( a, b, d, col );
    };
    // A dark edge first, so it reads on any ground; then the colour.
    for ( int pass = 0; pass < 2; ++pass )
    {
        float w = pass == 0 ? thick + 4.0f : thick;
        Color col = pass == 0 ? Color{ 8, 6, 8, c.a } : c;
        for ( size_t i = 0; i + 1 < pts.size(); ++i )
        {
            DrawLineEx( P( pts[i] ), P( pts[i + 1] ), w, col );
            DrawCircleV( P( pts[i + 1] ), w * 0.5f, col );
        }
        Vector2 grow = pass == 0 ? mul( f, 2.5f / sc ) : Vector2{ 0, 0 };
        Vector2 side = pass == 0 ? mul( r, 2.5f / sc ) : Vector2{ 0, 0 };
        tri( P( add( tip, grow ) ), P( add( wing1, side ) ), P( sub( wing2, side ) ), col );
    }
}

}   // namespace

Color sideColor( int team ) { return team == 1 ? Color{ 214, 172, 74, 255 } : Color{ 164, 104, 222, 255 }; }

const char *modeRule( ModeE m )
{
    switch ( m )
    {
    case ModeE::LAST: return "Ab der zweiten Runde holt Graves' Luftschiff jeden ab, der als Letzter über die Linie fährt. Wer übrig bleibt, gewinnt.";
    case ModeE::HEIST: return "Der Geldtransport der Sterbekasse fährt vorneweg. Jeder Treffer kostet ihn Geldsäcke. Wer die meisten einsammelt, gewinnt.";
    case ModeE::CORTEGE: return "Drei gegen drei. Eine Seite beschützt ihren Leichenwagen, die andere hält ihn auf, zur Halbzeit wird getauscht. Wessen Leichenwagen weiter kommt, gewinnt. Wracks setzt das Luftschiff wieder ab.";
    case ModeE::DERBY: return "Der Letzte, der fährt, gewinnt";
    default: return "";
    }
}

// ---------------------------------------------------------------------------------------------------- start

void App::startRace( const std::string &track, bool reverse, const std::vector<CarSetup> &field, ModeE mode, int laps, int player, bool dayRuns )
{
    const TrackDef *def = g_data.track( track );
    if ( !def ) return;
    std::vector<std::string> e, w;
    if ( !m_track.build( *def, g_data.venue( def->m_venue ), reverse, false, e, w ) ) return;
    if ( mode != ModeE::DERBY ) m_track.m_laps = std::max( 1, laps );
    // The race of the day: its rule on the road and in the sky (driven once more it stays what it was).
    if ( !m_again ) m_daily = m_dailyNext;
    m_dailyNext = 0;
    m_dayRank = -1;
    const DailyRace *dr = m_daily ? &dayRace( m_daily ) : nullptr;
    m_world.m_rules = dr ? dailyRules( dr->m_twist ) : HouseRules();
    if ( dr ) dailyWeather( dr->m_twist, m_track );
    m_trackName = track;
    m_saidTrain = m_saidBridge = m_saidOpen = false;
    m_trackReverse = reverse;
    m_dayRuns = dayRuns;
    m_field = field;
    for ( CarSetup &s : m_field )
        if ( s.m_human ) s.m_assist = m_set.m_assist;
    // Two in one car: the player drives, somebody else has the gun on the roof (not against the clock, not at school).
    bool two = m_player2 < 0 && !m_schoolOn && !m_tutorialOn && !m_daily && mode != ModeE::TRIAL && ( m_inCareer ? m_set.m_gunner : m_qPlayers == 3 );
    if ( player >= 0 && player < (int)m_field.size() && m_field[(size_t)player].m_human ) m_field[(size_t)player].m_gunner = two ? 1 : m_field[(size_t)player].m_gunner;
    m_in.setGunner( two );
    // Colour vision: the rivals in the Okabe-Ito colours, which stay apart for red-green and blue-yellow eyes.
    if ( m_set.m_palette != 0 )
    {
        static const Color safe[] = { { 230, 159, 0, 255 },  { 86, 180, 233, 255 }, { 0, 158, 115, 255 }, { 240, 228, 66, 255 },
                                      { 0, 114, 178, 255 },  { 213, 94, 0, 255 },   { 204, 121, 167, 255 }, { 245, 245, 245, 255 } };
        int k = 0;
        for ( size_t i = 0; i < m_field.size(); ++i )
            if ( (int)i != player )
            {
                m_field[i].m_paint.m_c[0] = safe[k % 8];
                m_field[i].m_paint.m_c[1] = { 20, 20, 24, 255 };
                ++k;
            }
    }
    m_mode = mode;
    m_player = player;
    int difficulty = m_inCareer ? m_career.m_difficulty : m_qDiff;
    m_world.init( m_track, m_field, mode, difficulty, dr ? dr->m_seed : (uint32_t)( GetTime() * 1000 ) + 13 );
    m_world.m_noPieces = m_schoolOn || m_tutorialOn;
    m_hot = false;
    m_heat = m_heatHold = 0.0f;
    m_tricks.clear();
    m_potShown = 0.0f;
    m_replayHead = m_replayCount = 0;
    m_replayFreeze = -1;
    m_standCheer.clear();
    m_lastGasp = -10.0f;
    m_frameWatch = m_frameCount = m_slowFrames = 0.0f;
    m_slowWindows = 0;
    m_plan[0].clear();
    m_plan[1].clear();
    if ( m_player2 >= 0 ) splitViews( true );
    m_closeTime = 0.0f;
    m_lastQuip = -10.0f;
    m_racing = true;   // before the views: applySettings (a window resized) keeps them split
    m_view.setTrack( m_track, m_dayRuns );
    sizeViews( true );
    if ( m_player2 >= 0 )
    {
        m_view2.setTrack( m_track, m_dayRuns );
        m_view2.setSlogan( T( "Graves & Sons – Ihr letzter Boxenstopp" ) );
        const Car &p2 = m_world.m_cars[m_player2];
        m_cam2.m_focus = m_camCar2 = m_camAnchor2 = p2.m_pos;
        m_camLead2 = { 0, 0 };
        m_cam2.m_height = 64.0f * m_set.m_zoom;
    }
    m_paused = false;
    m_photoOn = false;
    m_acc = 0;
    m_blend.forget();
    m_slowTime = m_hitStop = m_hitWait = 0;
    m_endTimer = 0;
    m_shake = 0;
    m_bubbles.clear();
    m_feed.clear();
    m_announce.clear();
    m_center.clear();
    if ( m_world.m_cars[(size_t)player].m_setup.m_gunner == 1 )
        m_feed.push_back( { m_in.gunnerPad() ? T( "Schütze, zweites Pad: Stick zielt, RT schießt, LT Heck, RB Bug, LB und B wechseln" )
                                             : T( "Schütze, Maus: zielen, links schießen, rechts Heck, Rad gedrückt Bug, Rad wechselt" ), 9.0f } );
    m_lastBest = 0;
    m_worstPlace = 0;
    m_slipped = false;
    m_moverSeen = -100.0f;
    // The sponsor's sticker on the player's roof.
    {
        const SponsorDef *sp = m_inCareer ? g_data.sponsor( m_career.m_sponsor ) : nullptr;
        static const Color backs[] = { { 240, 236, 226, 255 }, { 240, 200, 40, 255 }, { 24, 22, 24, 255 }, { 170, 30, 26, 255 }, { 30, 90, 60, 255 } };
        static const Color inks[] = { { 20, 20, 20, 255 }, { 20, 20, 20, 255 }, { 220, 180, 80, 255 }, { 245, 240, 230, 255 }, { 240, 236, 226, 255 } };
        size_t h = sp ? std::hash<std::string>()( sp->m_key ) % 5 : 0;
        m_view.setSticker( sp ? sp->m_title.get() : "", backs[h], inks[h], player );
        m_view.setSlogan( T( "Graves & Sons – Ihr letzter Boxenstopp" ) );   // the stands' banners
    }
    // The dead rivals haunt the cemetery's tracks and the final: the last two to die, along the racing line.
    m_spiritList.clear();
    m_view.m_spirits.clear();
    m_spiritSeen = false;
    if ( m_inCareer && !m_tutorialOn && m_track.m_venue && ( m_track.m_venue->m_name == "cemetery" || track == "est_finale" ) )
    {
        std::vector<const RivalState *> dead;
        for ( const RivalState &s : m_career.m_rivals )
            if ( !s.m_alive && s.m_died > 0 && g_data.rival( s.m_key ) ) dead.push_back( &s );
        std::sort( dead.begin(), dead.end(), []( const RivalState *a, const RivalState *b ) { return a->m_died > b->m_died; } );
        for ( size_t k = 0; k < dead.size() && k < 2; ++k )
        {
            Spirit sp;
            sp.m_rival = dead[k]->m_key;
            sp.m_s = m_track.wrap( -25.0f - 14.0f * k );
            sp.m_wait = 5.0f + 8.0f * k;
            sp.m_lane = k ? 2.0f : -2.0f;
            m_spiritList.push_back( sp );
            const RivalDef  *rd = g_data.rival( sp.m_rival );
            const CarDef    *cd = g_data.car( rd->m_car );
            Renderer::Ghost  gh;
            gh.m_model = cd ? cd->m_model : "?";
            gh.m_paint = rd->m_paint;
            m_view.m_spirits.push_back( gh );
        }
        // Their pace: what the racing line's bends allow, braking ahead of them.
        int n = (int)m_track.m_s.size();
        m_spiritV.assign( (size_t)n, 30.0f );
        for ( int i = 0; i < n; ++i ) m_spiritV[i] = std::min( 31.0f, std::sqrt( 15.0f * 0.85f / std::max( m_track.m_s[i].m_lineCurv, 1e-4f ) ) );
        for ( int pass = 0; pass < 2; ++pass )
            for ( int i = n - 1; i >= 0; --i )
            {
                int j = ( i + 1 ) % n;
                m_spiritV[i] = std::min( m_spiritV[i], std::sqrt( m_spiritV[j] * m_spiritV[j] + 2.0f * 9.0f * m_track.m_step ) );
            }
    }
    // Graves' job: the debtor or the hearse found, the coffin strapped on, the wreaths laid out.
    m_jobState = 0;
    m_jobCar = m_world.m_truck;   // a heist's money truck
    m_view.m_roofCoffin = -1;
    if ( m_inCareer && !m_tutorialOn && m_offer.m_job != JobE::NONE )
    {
        for ( size_t i = 0; i < m_world.m_cars.size(); ++i )
        {
            const CarSetup &s = m_world.m_cars[i].m_setup;
            if ( ( m_offer.m_job == JobE::DEBTOR && s.m_rival == m_offer.m_target ) || ( m_offer.m_job == JobE::ESCORT && s.m_escort ) )
                m_jobCar = (int)i;
        }
        if ( m_offer.m_job == JobE::COFFIN ) m_view.m_roofCoffin = player;
        if ( m_offer.m_job == JobE::WREATHS )
            for ( int k = 0; k < 9; ++k )
            {
                float              s = m_track.m_length * ( k + 0.5f ) / 9.0f;
                const TrackSample &ts = m_track.sampleAt( s );
                m_world.m_pickups.push_back( { "wreath", m_track.pointAt( s, ts.m_line + ( k % 3 - 1 ) * ts.m_half * 0.25f ), 0.0f, (float)k } );
            }
        if ( const CharacterDef *g = g_data.character( "graves" ) )
            bubble( g->m_name, g->line( std::string( "job_" ) + jobKey( m_offer.m_job ), (uint32_t)GetRandomValue( 0, 999 ) ), { 30, 30, 34, 255 } );
    }
    m_ghostRec.clear();
    m_ghost.clear();
    m_ghostAt = 0;
    m_view.m_ghost.m_on = false;
    m_ghostWayRec.clear();
    m_ghostWay.clear();
    if ( ( mode == ModeE::TRIAL || m_daily ) && !m_tutorialOn ) loadGhost();
    const Car &me = m_world.m_cars[player];
    m_cam.m_focus = m_camCar = m_camAnchor = me.m_pos;
    m_camLead = { 0, 0 };
    m_cam.m_height = 64.0f * m_set.m_zoom;
    findBends();
    startFlight( m_again );
    m_again = false;
    m_hudLow = false;
    m_hudFade = 1.0f;
    m_stuckTime = 0.0f;
    const VenueDef *v = m_track.m_venue;
    m_audio.music( v ? v->m_music : "race" );
    go( ScreenE::RACE );
}

// ---------------------------------------------------------------------------------------------------- the race

void App::bubble( const std::string &who, const std::string &text, Color c )
{
    if ( !m_set.m_speech || text.empty() ) return;
    for ( const Bubble &b : m_bubbles )
        if ( b.m_who == who ) return;
    if ( m_bubbles.size() >= 3 ) m_bubbles.erase( m_bubbles.begin() );
    m_bubbles.push_back( { who, text, c, 3.6f } );
}

void App::musicHeat( float dt )
{
    // Alone on the road the drums stay back; a car alongside, a hit taken, nitro, the last lap bring them on, and after
    // a kill they stop for a breath and come back full (docs/DESIGN.md "Music that follows").
    const Car &me = m_world.m_cars[m_player];
    m_heatHold = std::max( 0.0f, m_heatHold - dt );
    float want = 1.0f;
    if ( m_world.m_phase == World::PhaseE::COUNTDOWN ) want = 0.1f;
    else if ( me.racing() )
    {
        float near = 1e9f;
        for ( const Car &c : m_world.m_cars )
            if ( &c != &me && !c.m_wrecked && !c.m_gone ) near = std::min( near, dist2( c.m_pos, me.m_pos ) );
        want = 0.3f + 0.45f * clampf( 1.35f - std::sqrt( near ) / 40.0f, 0, 1 );
        if ( m_mode == ModeE::DERBY ) want += 0.2f;
        if ( m_mode != ModeE::TRIAL && me.m_lap >= m_world.m_laps - 1 ) want += 0.25f;
        if ( me.m_nitroTime > 0 ) want += 0.2f;
        if ( me.m_hitFlash > 0.5f ) m_heatHold = std::max( m_heatHold, 2.5f );
        if ( m_heatHold > 0 ) want = 1.0f;
    }
    m_heat += clampf( clampf( want, 0, 1 ) - m_heat, -dt * 0.5f, dt * 2.0f );
    float slow = m_slowTime > 0 ? clampf( m_slowTime / 0.3f, 0, 1 ) : 0.0f;
    m_audio.drive( m_heat, 1.0f - 0.16f * slow );
}

void App::goHot()
{
    if ( m_hot ) return;
    if ( const VenueDef *v = g_data.venue( g_data.track( m_trackName ) ? g_data.track( m_trackName )->m_venue : "" ) )
        if ( m_audio.hasMusic( v->m_music + "_hot" ) )
        {
            m_audio.music( v->m_music + "_hot" );
            m_hot = true;
        }
}

bool App::quip( const std::string &event )
{
    // A short cry of Ricky's at a rival's moment; the display keeps the line with the name.
    if ( !m_set.m_speech || m_world.m_time - m_lastQuip < 4.0f ) return false;
    const CharacterDef *c = g_data.character( "announcer_voice" );
    if ( !c ) return false;
    const Says &says = english() ? c->m_sayEn : c->m_say;
    auto        it = says.find( "quip_" + event );
    if ( it == says.end() || it->second.empty() ) return false;
    size_t      n = (size_t)GetRandomValue( 0, (int)it->second.size() - 1 );
    std::string file = m_opt.m_root + "/assets/voice/" + ( english() ? "en" : "de" ) + "/ricky_quip_" + event + "_" + std::to_string( n + 1 ) + ".ogg";
    if ( !m_audio.voice( file ) ) return false;
    m_lastQuip = m_world.m_time;
    return true;
}

bool App::speak( const std::string &event )
{
    // Ricky's recorded lines (data/characters.txt "announcer_voice", assets/voice/<language>/ricky_<event>_<n>.ogg):
    // what he says is what the display shows.
    if ( !m_set.m_speech ) return false;
    const CharacterDef *c = g_data.character( "announcer_voice" );
    if ( !c ) return false;
    const Says &says = english() ? c->m_sayEn : c->m_say;
    auto        it = says.find( event );
    if ( it == says.end() || it->second.empty() ) return false;
    size_t      n = (size_t)GetRandomValue( 0, (int)it->second.size() - 1 );
    std::string file = m_opt.m_root + "/assets/voice/" + ( english() ? "en" : "de" ) + "/ricky_" + event + "_" + std::to_string( n + 1 ) + ".ogg";
    if ( !m_audio.voice( file ) ) return false;
    m_announce = it->second[n];
    m_announceTime = 5.0f;
    return true;
}

void App::announce( const std::string &event, const std::string &name )
{
    if ( !m_set.m_speech ) return;
    if ( m_tutorialOn && event == "start" ) return;   // Ricky explains the first step instead
    // The player's big moments are spoken.
    bool mine = name.empty() || name == m_world.m_cars[m_player].m_setup.m_driver;
    if ( event == "start" && ( ( m_world.m_cars[m_player].m_setup.m_gunner == 1 && speak( "start_duo" ) ) ||
                               ( m_trackName.rfind( "own_", 0 ) == 0 && speak( "start_own" ) ) ) )
        return;
    if ( mine && ( event == "start" || event == "final_lap" || event == "player_lead" || event == "player_wrecked" ||
                   event == "wrong_way" || ( event == "win" && !name.empty() ) || event == "lose" ) &&
         speak( event ) )
        return;
    if ( event == "wreck" || event == "lead_change" || event == "mine_hit" || event == "rocket_hit" || event == "lap_record" ||
         event == "oil_slip" )
        quip( event );
    bool important = event == "win" || event == "lose" || event == "player_wrecked" || event == "start";
    if ( m_announceTime > 1.2f && !important ) return;
    std::string s = announcerLine( event, name, (uint32_t)( m_world.m_time * 977 ) + (uint32_t)event.size() );
    if ( s.empty() ) return;
    m_announce = s;
    m_announceTime = 4.5f;
}

float App::pace( float dt )
{
    // Time holds its breath for a hard hit and stretches for a kill (docs/DESIGN.md "Weight"); the race itself, step
    // for step, knows nothing of it.
    float quick = m_schoolOn ? 1.0f : m_set.m_speed;
    m_hitWait -= dt;
    if ( m_hitStop > 0 )
    {
        m_hitStop -= dt;
        return quick * 0.06f;
    }
    if ( m_slowTime > 0 )
    {
        m_slowTime -= dt;
        float back = 1.0f - clampf( m_slowTime / 0.3f, 0, 1 );
        return quick * ( 0.32f + 0.68f * back * back );
    }
    return quick;
}

void App::race( float dt )
{
    if ( flight( dt ) ) return;
    if ( !m_paused )
    {
        if ( m_in.pause() )
        {
            m_paused = true;
            m_pausedAt = m_time;
            m_pauseSel = 0;
            m_audio.quiet();
            sound( SfxE::UI_OK );
        }
        // The game speed (the option): the race steps slower, the screen keeps its pace.
        m_blend.restore( m_world );
        float quick = pace( dt );
        m_acc += dt * quick;
        int steps = 0;
        while ( m_acc >= Dt && steps++ < 5 && !m_paused )
        {
            m_acc -= Dt;
            m_blend.before( m_world );
            raceStep();
        }
        if ( m_acc > Dt * 5 ) m_acc = 0;
        // Fewer steps than pictures: the cars stand between two steps.
        if ( quick < 0.99f || dt < Dt * 0.9f ) m_blend.apply( m_world, clampf( m_acc / Dt, 0, 1 ) );
        m_view.update( m_world, dt * quick );
        if ( m_player2 >= 0 ) m_view2.update( m_world, dt * quick );
        watchFrameRate( dt );
        for ( const Renderer::Cue &c : m_view.m_cues )
        {
            if ( c.m_kind == 2 || c.m_kind == 3 )   // thunder: heard however far away
            {
                float pan = clampf( ( c.m_pos.x - m_cam.m_focus.x ) / 60.0f, -0.6f, 0.6f );
                m_audio.play( c.m_kind == 2 ? SfxE::THUNDER_NEAR : SfxE::THUNDER_FAR, pan, c.m_kind == 2 ? 0.9f : 0.6f,
                              0.92f + GetRandomValue( 0, 16 ) / 100.0f );
                continue;
            }
            float d = len( sub( c.m_pos, m_cam.m_focus ) );
            if ( d > 70.0f ) continue;
            float pan = clampf( ( c.m_pos.x - m_cam.m_focus.x ) / 45.0f, -1, 1 );
            m_audio.play( c.m_kind == 0 ? SfxE::BIRDS_UP : c.m_kind == 4 ? SfxE::GASP : SfxE::DOG_BARK, pan, 0.7f / ( 1.0f + d / 25.0f ),
                          0.9f + GetRandomValue( 0, 25 ) / 100.0f );
        }
        m_view.m_cues.clear();
        const Car &me = m_world.m_cars[m_player];
        raceCamera( dt );
        racingLine( m_view, m_player );
        if ( m_player2 >= 0 )
        {
            leadCamera( dt, m_player2, m_cam2, m_camCar2, m_camAnchor2, m_camLead2 );
            racingLine( m_view2, m_player2 );
            m_cam2.m_shake = std::min( 1.0f, m_shake ) * m_set.m_shake * 0.5f;
        }
        m_shake = std::max( 0.0f, m_shake - dt * 2.5f );
        m_cam.m_shake = std::min( 1.0f, m_shake ) * m_set.m_shake;
        m_view.m_hurt = std::max( m_view.m_hurt - dt * 1.5f, me.m_hitFlash * 0.4f + ( me.m_hp < me.m_maxHp * 0.25f && !me.m_wrecked ? 0.25f + 0.1f * std::sin( m_time * 6 ) : 0.0f ) );
        for ( Bubble &b : m_bubbles ) b.m_time -= dt;
        m_bubbles.erase( std::remove_if( m_bubbles.begin(), m_bubbles.end(), []( const Bubble &b ) { return b.m_time <= 0; } ), m_bubbles.end() );
        for ( Trick &t : m_tricks ) t.m_time -= dt;
        m_tricks.erase( std::remove_if( m_tricks.begin(), m_tricks.end(), []( const Trick &t ) { return t.m_time <= 0; } ), m_tricks.end() );
        for ( auto &f : m_feed ) f.second -= dt;
        m_feed.erase( std::remove_if( m_feed.begin(), m_feed.end(), []( const auto &f ) { return f.second <= 0; } ), m_feed.end() );
        m_announceTime -= dt;
        m_centerTime -= dt;
        raceSound( dt );
        // Rumble.
        m_rumbleLow = std::max( 0.0f, m_rumbleLow - dt * 3 );
        m_rumbleHigh = std::max( 0.0f, m_rumbleHigh - dt * 5 );
        if ( m_set.m_rumble )
            rumble::set( std::min( 1.0f, m_rumbleLow ), std::min( 1.0f, m_rumbleHigh + me.m_skid * 0.15f + m_gripSing * 0.12f ) );
        if ( m_world.humansDone() )
        {
            m_endTimer += dt;
            if ( m_endTimer > 4.0f || ( m_endTimer > 1.0f && m_in.accept() ) )
            {
                // The finish once more in slow motion (the option), then the results.
                if ( startReplay() )
                    go( ScreenE::REPLAY );
                else
                    endRace();
                return;
            }
        }
    }
    if ( m_player2 >= 0 )
    {
        // Two players: side by side, a dark seam between them.
        float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
        if ( !testIdle() ) m_view.render( m_world, m_cam );
        if ( !testIdle() ) m_view2.render( m_world, m_cam2 );
        const Texture2D &a = m_view.texture(), &b = m_view2.texture();
        DrawTexturePro( a, { 0, 0, (float)a.width, (float)-a.height }, { 0, 0, W * 0.5f, H }, { 0, 0 }, 0, WHITE );
        DrawTexturePro( b, { 0, 0, (float)b.width, (float)-b.height }, { W * 0.5f, 0, W * 0.5f, H }, { 0, 0 }, 0, WHITE );
        DrawRectangle( (int)( W * 0.5f ) - 2, 0, 4, (int)H, { 12, 10, 10, 255 } );
        raceHud();
        if ( m_paused ) racePause();
        return;
    }
    if ( m_photoOn )
    {
        photoMode( dt );
        return;
    }
    if ( !testIdle() ) m_view.render( m_world, m_cam );
    const Texture2D &t = m_view.texture();
    DrawTexturePro( t, { 0, 0, (float)t.width, (float)-t.height }, { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() }, { 0, 0 }, 0, WHITE );
    raceHud();
    flightDip();
    if ( m_paused ) racePause();
}

void App::raceCamera( float dt ) { leadCamera( dt, m_player, m_cam, m_camCar, m_camAnchor, m_camLead ); }

void App::leadCamera( float dt, int player, View &cam, Vector2 &camCar, Vector2 &anchor, Vector2 &lead )
{
    // The camera leads the car the way it goes, so a bend shows in time (docs/DESIGN.md "Seeing the road"). It never
    // turns (turning makes people sick). The picture is tilted: from the focus it sees 0.65 of its height up the
    // screen and 0.36 down, so it leads further down the screen than up, and driving down shows as much road ahead
    // as driving up: 61 m at 108 km/h either way (56 m up and 34 m down before), across the screen 84 m (66 m).
    // The lead follows the velocity, damped: a spin or a crash glides instead of jerking.
    constexpr float LeadUp = 0.18f, LeadDown = 0.465f, LeadSide = 0.35f;   // shares of the height
    const Car &me = m_world.m_cars[player];
    float      speed = len( me.m_vel );
    // Two players: each half is narrow, the camera a little higher.
    float      h = ( 58.0f + speed * 0.55f ) * m_set.m_zoom * ( m_player2 >= 0 ? 1.12f : 1.0f );
    cam.m_height += ( h - cam.m_height ) * std::min( 1.0f, dt * 1.5f );
    // The anchor goes with the car without trailing it; a jump (back on the track) glides.
    Vector2    at = me.m_tow >= 0 ? me.m_towAt : me.m_pos;   // on the hook (then away): where it lay
    Vector2    moved = sub( at, camCar );
    camCar = at;
    if ( len( moved ) < 3.0f + speed * 0.1f ) anchor = add( anchor, moved );
    anchor = add( anchor, mul( sub( at, anchor ), std::min( 1.0f, dt * 6.0f ) ) );
    Vector2 want = { 0, 0 };
    if ( !me.m_wrecked && speed > 0.5f )
    {
        // The whole lead from 54 km/h, less while crawling (the start, a car stuck).
        Vector2 d = mul( me.m_vel, 1.0f / speed );
        float   k = clampf( ( speed - 3.0f ) / 12.0f, 0, 1 ) * cam.m_height;
        want = { d.x * LeadSide * k * ( m_player2 >= 0 ? 0.55f : 1.0f ), d.y * ( d.y > 0 ? LeadDown : LeadUp ) * k };
    }
    lead = add( lead, mul( sub( want, lead ), std::min( 1.0f, dt * 1.6f ) ) );
    cam.m_focus = add( anchor, lead );
}

void App::racingLine( Renderer &view, int player )
{
    view.m_guide.clear();
    if ( ( !m_set.m_racingLine && !m_schoolOn ) || m_mode == ModeE::DERBY || m_track.m_arena || m_track.m_s.empty() ) return;
    const Car &me = m_world.m_cars[player];
    if ( !me.racing() || me.m_wrongWay > 0.0f || me.m_cut >= 0 || m_world.m_phase == World::PhaseE::DONE ) return;
    int slot = player == m_player ? 0 : 1;
    std::vector<float> &plan = m_plan[slot];
    if ( plan.size() != m_track.m_s.size() || std::fabs( m_planWet[slot] - m_world.m_wetness ) > 0.05f )
    {
        m_world.speedPlan( player, 0.95f, plan );
        m_planWet[slot] = m_world.m_wetness;
    }
    // From just ahead of the nose as far as the camera leads; each point coloured by the speed the car has now against
    // the speed the plan allows there (the plan already brakes down to the next bend: red starts where to brake).
    float v = std::max( 0.0f, me.speed() ), look = clampf( v * 4.0f, 60.0f, 170.0f );
    Color go = { 70, 210, 90, 255 }, lift = { 245, 205, 50, 255 }, stop = { 235, 55, 40, 255 };
    if ( m_set.m_palette == 1 ) go = { 60, 140, 235, 255 }, lift = { 240, 228, 120, 255 }, stop = { 230, 110, 20, 255 };
    for ( float d = 4.0f; d <= look; d += 2.0f )
    {
        float              s = m_track.wrap( me.m_s + d );
        const TrackSample &ts = m_track.sampleAt( s );
        float              allow = plan[(size_t)m_track.indexAt( s )];
        float              t = clampf( ( v - allow + 1.0f ) / 4.0f, 0, 1 );
        Color              c = t < 0.5f ? mixColor( go, lift, t * 2.0f ) : mixColor( lift, stop, t * 2.0f - 1.0f );
        float              a = clampf( ( d - 4.0f ) / 6.0f, 0, 1 ) * clampf( ( look - d ) / ( look * 0.3f ), 0, 1 );
        c.a = (unsigned char)( 215 * a );
        view.m_guide.push_back( { m_track.pointAt( s, m_world.holeLane( s, m_world.pieceLane( s, ts.m_line ), ts.m_half ) ), c } );
    }
}

void App::raceStep()
{
    std::vector<CarInput> inputs( m_world.m_cars.size() );
    bool                  two = m_world.m_cars[(size_t)m_player].m_setup.m_gunner == 1;
    int                   players = m_player2 >= 0 || ( two && m_in.gunnerPad() ) ? 2 : 1;
    inputs[m_player] = m_in.car( 0, players, m_set.m_stickAims ? &m_world.m_cars[m_player] : nullptr );
    if ( two )
    {
        const Car &c = m_world.m_cars[(size_t)m_player];
        float      sx = (float)GetScreenWidth() / std::max( 1, m_view.m_w ), sy = (float)GetScreenHeight() / std::max( 1, m_view.m_h );
        Vector2    at = m_view.project( { c.m_pos.x, 1.5f, c.m_pos.y } );
        m_in.gunner( inputs[m_player], { at.x * sx, at.y * sy } );
    }
    if ( m_player2 >= 0 )
    {
        inputs[m_player2] = m_in.car( 1, 2, m_set.m_stickAims ? &m_world.m_cars[m_player2] : nullptr );
        if ( m_in.latched( ActE::RESET, 1 ) && m_world.resetCar( m_player2 ) )
        {
            m_audio.play( SfxE::PICK_MYSTERY, 0.5f, 0.7f, 0.6f );
            m_camCar2 = m_world.m_cars[m_player2].m_pos;
        }
    }
    // Back on the track: the key asks, the race decides (not in the countdown, not wrecked, not too soon again).
    if ( m_in.latched( ActE::RESET, 0 ) )
    {
        const Car &c = m_world.m_cars[m_player];
        if ( m_world.resetCar( m_player ) )
        {
            m_audio.play( SfxE::PICK_MYSTERY, 0, 0.7f, 0.6f );
            m_camCar = c.m_pos;   // the camera glides after it
            m_stuckTime = 0.0f;
        }
        else if ( m_world.m_phase == World::PhaseE::RACE && c.racing() )
            m_audio.play( SfxE::UI_DENY, 0, 0.5f );
    }
    int before = m_world.m_cars[m_player].m_place;
    int leader = m_world.m_leader;
    int lapBefore = m_world.m_cars[m_player].m_lap;
    m_world.step( inputs );
    // The replay keeps the last seconds (a ring of whole steps; the effects come again from their events).
    if ( m_set.m_replay && !m_schoolOn && !m_tutorialOn && ( !m_test || m_testReplay ) )
    {
        // The moment worth keeping (a human's finish or wreck; in a derby any wreck, the last one ends it): the ring
        // runs on 1.5 s after it and then stops, so a long run-out (the second player still racing, the field coming
        // home) cannot push it out. A later moment starts it again.
        for ( const Event &e : m_world.m_events )
            if ( ( e.m_type == EvE::FINISH || e.m_type == EvE::WRECK || e.m_type == EvE::COLLECTED ) &&
                 ( e.m_car == m_player || ( m_player2 >= 0 && e.m_car == m_player2 ) || ( m_mode == ModeE::DERBY && e.m_type == EvE::WRECK ) ) )
                m_replayFreeze = 90;
        constexpr size_t Keep = 480;   // eight seconds
        if ( m_replayBuf.size() != Keep ) m_replayBuf.resize( Keep );
        if ( m_replayFreeze != 0 )
        {
            m_replayBuf[m_replayHead] = m_world;
            m_replayHead = ( m_replayHead + 1 ) % Keep;
            m_replayCount = std::min( m_replayCount + 1, Keep );
            if ( m_replayFreeze > 0 ) --m_replayFreeze;
        }
    }
    // Graves & Sons come for a wreck: the hook just came down.
    for ( const Car &c : m_world.m_cars )
        if ( c.m_tow > 0.0f && c.m_tow <= Dt * 1.5f )
        {
            m_feed.push_back( { tf( T( "Graves & Sons holen %s ab" ), c.m_setup.m_driver.c_str() ), 4.0f } );
            if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
        }
    if ( m_daily && m_world.m_phase != World::PhaseE::COUNTDOWN )
    {
        // The race of the day: the whole last attempt drives along, from the lights to its end.
        const Car &c = m_world.m_cars[m_player];
        if ( c.racing() )
        {
            m_ghostRec.push_back( { c.m_pos.x, c.m_pos.y, c.m_head } );
            m_ghostWayRec.push_back( c.m_dist );
        }
        m_view.m_ghost.m_on = m_ghostAt < m_ghost.size();
        if ( m_view.m_ghost.m_on )
        {
            const Vector3 &g = m_ghost[m_ghostAt++];
            m_view.m_ghost.m_pos = { g.x, g.y };
            m_view.m_ghost.m_head = g.z;
            m_view.m_ghost.m_model = c.m_def->m_model;
            m_view.m_ghost.m_paint = c.m_setup.m_paint;
        }
    }
    else if ( m_mode == ModeE::TRIAL && m_world.m_phase != World::PhaseE::COUNTDOWN && !m_tutorialOn )
    {
        // The ghost: this lap recorded, the best one played back from the lap's start.
        const Car &c = m_world.m_cars[m_player];
        if ( c.m_lap != lapBefore )
        {
            bool best = c.m_lastLap > 0 && c.m_lastLap <= c.m_bestLap + 1e-4f && lapBefore >= 0 && m_ghostRec.size() > 60;
            if ( best && m_set.m_speed >= 0.999f && ( m_ghost.empty() || c.m_lastLap < m_ghostTime ) )
            {
                if ( !m_ghost.empty() ) award( "ghost_beaten" );
                m_ghost = m_ghostRec;
                m_ghostTime = c.m_lastLap;
                saveGhost();
            }
            m_ghostRec.clear();
            m_ghostAt = 0;
        }
        if ( c.m_dist >= 0 ) m_ghostRec.push_back( { c.m_pos.x, c.m_pos.y, c.m_head } );
        if ( !m_ghost.empty() && c.m_dist >= 0 )
        {
            const Vector3 &g = m_ghost[std::min( m_ghostAt, m_ghost.size() - 1 )];
            m_view.m_ghost.m_on = m_ghostAt < m_ghost.size();
            m_view.m_ghost.m_pos = { g.x, g.y };
            m_view.m_ghost.m_head = g.z;
            m_view.m_ghost.m_model = c.m_def->m_model;
            m_view.m_ghost.m_paint = c.m_setup.m_paint;
            ++m_ghostAt;
        }
    }
    m_in.consumed();
    {
        // The reset's hint: the player stands still trying to drive (against a wall, in a wreck), or drives the
        // wrong way.
        const Car &c = m_world.m_cars[m_player];
        float      sp = len( c.m_vel );
        bool       trying = c.m_in.m_throttle > 0.3f || c.m_in.m_brake > 0.3f;
        bool       race = m_world.m_phase == World::PhaseE::RACE && c.racing();
        if ( race && ( ( sp < 1.5f && trying ) || c.m_wrongWay > 2.0f ) )
            m_stuckTime += Dt;
        else if ( sp > 4.0f || !c.racing() )
            m_stuckTime = 0.0f;
    }
    m_view.events( m_world );
    if ( m_player2 >= 0 ) m_view2.events( m_world );
    raceEvents();
    schoolStep();
    awardsEvents();
    spirits();
    if ( m_tutorialOn ) tutorial();
    if ( m_inCareer && !m_tutorialOn && m_offer.m_job != JobE::NONE && m_jobState == 0 && m_world.m_phase != World::PhaseE::COUNTDOWN ) jobWatch();
    // Places and lead changes.
    const Car &me = m_world.m_cars[m_player];
    // A close fight for a podium place (or, in a derby, three cars left): the music goes up a gear.
    if ( !m_hot && m_world.m_phase == World::PhaseE::RACE && !me.m_wrecked )
    {
        bool close = false;
        if ( m_mode == ModeE::DERBY )
        {
            int alive = 0;
            for ( const Car &c : m_world.m_cars ) alive += c.m_wrecked ? 0 : 1;
            close = alive <= 3;
        }
        else if ( m_mode == ModeE::HEIST ) close = m_world.m_crackTime >= 0;
        else if ( m_mode == ModeE::CORTEGE ) close = m_world.m_half == 1 && m_world.m_share[1] > 0.5f * m_world.m_share[0];
        else if ( m_mode == ModeE::RACE && me.m_place <= 3 && me.m_lap >= 1 )
            for ( const Car &c : m_world.m_cars )
                if ( &c != &me && !c.m_wrecked && std::fabs( c.m_dist - me.m_dist ) < 22.0f ) close = true;
        m_closeTime = close ? m_closeTime + Dt : std::max( 0.0f, m_closeTime - Dt * 0.5f );
        if ( m_closeTime > ( m_mode == ModeE::DERBY ? 0.1f : 6.0f ) ) goHot();
    }
    if ( m_world.m_phase == World::PhaseE::RACE && m_mode == ModeE::RACE )
    {
        if ( me.m_place > before && before > 0 && !me.m_wrecked )
        {
            // Someone went past.
            std::vector<int> o = m_world.order();
            int              passer = o[std::max( 0, me.m_place - 2 )];
            const Car       &p = m_world.m_cars[passer];
            if ( const RivalDef *d = g_data.rival( p.m_setup.m_rival ) )
                if ( GetRandomValue( 0, 1 ) == 0 ) bubble( d->m_name, d->line( "overtake", (uint32_t)( m_world.m_time * 31 ) ), d->m_colors[0] );
        }
        if ( m_world.m_leader != leader )
        {
            if ( m_world.m_leader == m_player )
                announce( "player_lead", me.m_setup.m_driver );
            else
                announce( "lead_change", m_world.m_cars[m_world.m_leader].m_setup.m_driver );
        }
    }
    if ( m_world.m_bestLap > 0 && m_world.m_bestLap != m_lastBest )
    {
        if ( m_lastBest > 0 && !( m_world.m_bestLapCar == m_player && speak( "player_record" ) ) )
            announce( "lap_record", m_world.m_cars[m_world.m_bestLapCar].m_setup.m_driver );
        m_lastBest = m_world.m_bestLap;
    }
}

void App::raceEvents()
{
    const Car &me = m_world.m_cars[m_player];
    auto       heard = [&]( Vector2 p, float &vol, float &pan ) {
        float d = len( sub( p, m_cam.m_focus ) );
        vol = 1.0f / ( 1.0f + d / 35.0f );
        pan = clampf( ( p.x - m_cam.m_focus.x ) / 45.0f, -1, 1 );
    };
    auto play = [&]( SfxE s, Vector2 p, float v = 1.0f, float pitch = 1.0f ) {
        float vol, pan;
        heard( p, vol, pan );
        m_audio.playAt( s, len( sub( p, m_cam.m_focus ) ), pan, vol * v, pitch );
    };
    for ( const Event &e : m_world.m_events )
    {
        bool mine = e.m_car == m_player;
        switch ( e.m_type )
        {
        case EvE::COUNTDOWN:
            m_center = std::to_string( e.m_kind );
            m_centerTime = 0.9f;
            m_audio.play( SfxE::COUNT_BEEP );
            break;
        case EvE::GO:
        {
            m_center = T( "LOS!" );
            m_centerTime = 1.0f;
            m_audio.play( SfxE::COUNT_GO );
            announce( "start", "" );
            // One of the rivals has something to say.
            std::vector<int> rivals;
            for ( size_t i = 0; i < m_world.m_cars.size(); ++i )
                if ( !m_world.m_cars[i].m_setup.m_rival.empty() ) rivals.push_back( (int)i );
            if ( !rivals.empty() )
            {
                const Car      &c = m_world.m_cars[rivals[GetRandomValue( 0, (int)rivals.size() - 1 )]];
                const RivalDef *d = g_data.rival( c.m_setup.m_rival );
                if ( d ) bubble( d->m_name, d->line( "start", (uint32_t)GetRandomValue( 0, 999 ) ), d->m_colors[0] );
            }
            break;
        }
        case EvE::SHOT:
        {
            const Car &c = m_world.m_cars[e.m_car];
            SfxE       s = e.m_kind == 2 ? SfxE::CANNON : c.m_gun->m_name.find( "twin" ) != std::string::npos ? SfxE::TWINMG : SfxE::MG;
            play( s, e.m_pos, mine ? 0.55f : 0.45f, 0.97f + 0.06f * ( ( e.m_car * 7 ) % 5 ) / 5.0f );
            if ( mine ) m_rumbleHigh += 0.04f;
            break;
        }
        case EvE::FLAME: play( SfxE::FLAME_START, e.m_pos, 0.4f ); break;
        case EvE::HIT:
            play( SfxE::BULLET_HIT, e.m_pos, 0.5f, 0.9f + ( e.m_car % 3 ) * 0.07f );
            if ( mine )
            {
                m_rumbleHigh += 0.12f;
                m_shake += 0.03f;
                if ( e.m_other >= 0 && GetRandomValue( 0, 40 ) == 0 )
                    if ( const RivalDef *d = g_data.rival( m_world.m_cars[e.m_other].m_setup.m_rival ) )
                        bubble( d->m_name, d->line( "hit", (uint32_t)GetRandomValue( 0, 999 ) ), d->m_colors[0] );
            }
            break;
        case EvE::RICOCHET: play( SfxE::RICOCHET, e.m_pos, 0.35f, 0.9f + GetRandomValue( 0, 20 ) / 100.0f ); break;
        case EvE::CRASH:
        {
            bool me2 = mine || e.m_other == m_player;
            if ( e.m_power > 14 ) crowdGasp( e.m_pos );
            play( e.m_power > 12 ? SfxE::CRASH_HEAVY : SfxE::CRASH_LIGHT, e.m_pos, clampf( e.m_power / 15.0f, 0.3f, 1.0f ) );
            if ( e.m_power > 18 ) play( SfxE::METAL_CRUNCH, e.m_pos, 0.8f );
            if ( me2 )
            {
                m_shake += e.m_power * 0.025f;
                m_rumbleLow += e.m_power * 0.04f;
                if ( punchy() && e.m_power > 13 && m_hitWait <= 0 )
                {
                    m_hitStop = clampf( 0.02f + e.m_power * 0.0028f, 0.05f, 0.1f );
                    m_hitWait = 1.2f;
                }
            }
            break;
        }
        case EvE::WALL:
            play( SfxE::CRASH_WALL, e.m_pos, clampf( e.m_power / 15.0f, 0.3f, 1.0f ) );
            if ( mine )
            {
                m_shake += e.m_power * 0.02f;
                m_rumbleLow += e.m_power * 0.03f;
            }
            break;
        case EvE::EXPLODE:
        {
            play( e.m_power >= 6 ? SfxE::EXPLOSION_BIG : SfxE::EXPLOSION_SMALL, e.m_pos, 1.0f );
            float d = len( sub( e.m_pos, me.m_pos ) );
            if ( d < 30 && e.m_power >= 4 ) m_audio.duck( 0.5f + e.m_power * 0.05f, 0.3f );   // the blast drowns the band
            if ( d < 25 )
            {
                m_shake += 0.6f * ( 1.0f - d / 25.0f );
                m_rumbleLow += 0.8f * ( 1.0f - d / 25.0f );
            }
            if ( punchy() && d < 9 && e.m_power >= 4 && m_hitWait <= 0 )
            {
                m_hitStop = 0.07f;
                m_hitWait = 1.2f;
            }
            break;
        }
        case EvE::WRECK:
        {
            play( SfxE::WRECK, e.m_pos, 1.0f );
            if ( e.m_other == m_player && e.m_car != m_player )
            {
                m_audio.drop( 0.55f );
                m_heatHold = 7.0f;
            }
            crowdGasp( e.m_pos );
            const Car  &victim = m_world.m_cars[e.m_car];
            std::string killer = e.m_other >= 0 ? m_world.m_cars[e.m_other].m_setup.m_driver : std::string( "" );
            m_feed.push_back( { killer.empty() ? victim.m_setup.m_driver + T( " ist verschrottet" )
                                               : killer + "  »  " + victim.m_setup.m_driver,
                                5.0f } );
            if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
            if ( e.m_car == m_player )
            {
                announce( "player_wrecked", victim.m_setup.m_driver );
                m_center = T( "VERSCHROTTET" );
                m_centerTime = m_mode == ModeE::CORTEGE ? 2.0f : 3.5f;
                m_rumbleLow = 1.2f;
                if ( e.m_other >= 0 )
                    if ( const RivalDef *d = g_data.rival( m_world.m_cars[e.m_other].m_setup.m_rival ) )
                        bubble( d->m_name, d->line( "wreck_player", (uint32_t)GetRandomValue( 0, 999 ) ), d->m_colors[0] );
            }
            else
            {
                announce( "wreck", victim.m_setup.m_driver );
                // In the career a rival may not climb out: the band plays, the last words are said.
                if ( m_inCareer && m_mode != ModeE::CORTEGE && !victim.m_setup.m_rival.empty() && m_career.dies( victim.m_setup.m_rival, e.m_other == m_player ) )
                {
                    m_audio.play( SfxE::FUNERAL_MARCH, 0, 0.8f );
                    m_audio.duck( 5.5f, 0.75f );
                    m_feed.push_back( { "\xE2\x80\xA0 " + victim.m_setup.m_driver, 6.0f } );
                    if ( const RivalDef *d = g_data.rival( victim.m_setup.m_rival ) )
                    {
                        std::string words = m_career.lastWords( victim.m_setup.m_rival );
                        if ( !words.empty() ) bubble( d->m_name + "  \xE2\x80\xA0", words, { 90, 90, 100, 255 } );
                    }
                }
                // The player's kill in sight: time stretches, the band ducks, the blast goes on and on.
                if ( e.m_other == m_player && punchy() && !me.m_wrecked && dist2( e.m_pos, me.m_pos ) < 42.0f * 42.0f )
                {
                    m_slowTime = 0.95f;
                    m_audio.duck( 0.9f, 0.55f );
                    play( SfxE::EXPLOSION_BIG, e.m_pos, 0.8f, 0.55f );
                }
                if ( e.m_other == m_player )
                {
                    if ( const RivalDef *d = g_data.rival( victim.m_setup.m_rival ) )
                        bubble( d->m_name, d->line( "wrecked_by_player", (uint32_t)GetRandomValue( 0, 999 ) ), d->m_colors[0] );
                    // Ricky on the player's deed: the third of the race, a feud settled, or a short cry now and then.
                    const RivalState *st = m_inCareer ? m_career.rival( victim.m_setup.m_rival ) : nullptr;
                    if ( m_world.m_cars[m_player].m_wrecks == 3 ) speak( "player_spree" );
                    else if ( st && st->m_grudge >= 2 ) speak( "player_revenge" );
                    else if ( m_world.m_time - m_lastQuip > 6.0f && speak( "player_wreck" ) ) m_lastQuip = m_world.m_time;
                }
                if ( m_mode == ModeE::DERBY )
                {
                    int alive = 0;
                    for ( const Car &c : m_world.m_cars ) alive += c.m_wrecked ? 0 : 1;
                    if ( alive == 2 ) announce( "derby_last", "" );
                }
            }
            break;
        }
        case EvE::PICKUP:
        {
            SfxE s = SfxE::PICK_MYSTERY;
            if ( e.m_text.rfind( "cash", 0 ) == 0 ) s = SfxE::PICK_CASH;
            else if ( e.m_text == "wrench" || e.m_text == "repair" ) s = SfxE::PICK_WRENCH;
            else if ( e.m_text == "ammo" ) s = SfxE::PICK_AMMO;
            else if ( e.m_text.rfind( "nitro", 0 ) == 0 ) s = SfxE::PICK_NITRO;
            else if ( e.m_text != "curse" ) s = SfxE::PICK_WEAPON;
            if ( mine && e.m_text == "wreath" )
            {
                m_audio.play( SfxE::PICK_MYSTERY, 0, 0.8f );
                m_feed.push_back( { tf( T( "+ Kranz (%d/%d)" ), std::min( me.m_wreaths, WreathsNeeded ), WreathsNeeded ), 2.5f } );
                if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
            }
            else if ( mine )
            {
                m_audio.play( s, 0, 0.8f );
                static const std::pair<const char *, const char *> names[] = {
                    { "cash", "Bargeld" }, { "cash3", "Ein Sack voll Bargeld" }, { "wrench", "Reparatur" }, { "repair", "Volle Reparatur" },
                    { "ammo", "Munition" }, { "nitro", "Lachgas" }, { "nitro2", "Zwei Lachgas" }, { "mine", "Minen" }, { "mine3", "Drei Minen" },
                    { "rocket", "Rakete" }, { "rocket2", "Zwei Raketen" }, { "oil2", "Öl" }, { "smoke", "Nebel" }, { "spikes", "Krähenfüße" },
                    { "curse", "Grabbeigabe: Öl unterm eigenen Wagen" }, { "harpoon2", "Zwei Harpunen" }, { "sympathy2", "Zwei Trauerkränze" },
                    { "coffin2", "Zwei Särge" } };
                for ( auto &n : names )
                    if ( e.m_text == n.first )
                    {
                        m_feed.push_back( { std::string( "+ " ) + T( n.second ), 2.5f } );
                        if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
                    }
            }
            break;
        }
        case EvE::MINE_DROP: play( SfxE::MINE_DROP, e.m_pos, 0.7f ); break;
        case EvE::MINE_ARM: play( SfxE::MINE_ARM, e.m_pos, 0.4f ); break;
        case EvE::ROCKET: play( SfxE::ROCKET_LAUNCH, e.m_pos, 0.9f ); break;
        case EvE::HARPOON:
            if ( e.m_kind == 0 ) play( SfxE::HARPOON, e.m_pos, 0.9f );
            else if ( e.m_kind == 1 )
            {
                play( SfxE::HARPOON_HIT, e.m_pos, 0.9f );
                if ( mine || e.m_other == m_player ) m_rumbleLow += 0.5f;
            }
            break;
        case EvE::WREATH:
            if ( e.m_kind == 0 ) play( SfxE::WREATH, e.m_pos, 0.8f );
            else if ( e.m_kind == 2 ) play( SfxE::MINE_ARM, e.m_pos, mine ? 0.7f : 0.25f );
            else
            {
                play( SfxE::WREATH_STICK, e.m_pos, 0.9f );
                if ( mine ) m_rumbleLow += 0.4f;
            }
            break;
        case EvE::COFFIN:
            if ( e.m_text.empty() ) play( e.m_kind == 0 ? SfxE::COFFIN_DROP : SfxE::COFFIN_BREAK, e.m_pos, 0.9f );
            else play( e.m_kind == 0 ? SfxE::COFFIN_DROP : e.m_text == "haz_bottle" ? SfxE::GLASS : e.m_text == "haz_tyre" ? SfxE::TIRE_BURST : SfxE::METAL_CRUNCH, e.m_pos, 0.9f, e.m_kind == 0 ? 1.4f : 1.0f );
            if ( mine && e.m_kind == 1 ) m_rumbleLow += 0.6f;
            break;
        case EvE::NITRO:
            play( SfxE::NITRO, e.m_pos, 0.8f );
            if ( mine ) m_rumbleLow += 0.3f;
            break;
        case EvE::OIL:
            if ( e.m_kind == 0 ) play( SfxE::OIL_DROP, e.m_pos, 0.7f );
            else if ( mine ) announce( "oil_slip", me.m_setup.m_driver );
            break;
        case EvE::SPIKES: play( SfxE::SPIKES_DROP, e.m_pos, 0.7f ); break;
        case EvE::SMOKE: play( SfxE::SMOKE_DROP, e.m_pos, 0.7f ); break;
        case EvE::WHEEL:
            if ( e.m_kind < 0 ) break;
            play( SfxE::METAL_CRUNCH, e.m_pos, 1.0f );
            if ( mine )
            {
                m_rumbleLow += 0.7f;
                speak( "wheel" );
                m_feed.push_back( { T( "Ein Rad ist ab! Ein Schraubenschlüssel bringt ein neues." ), 4.0f } );
                if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
            }
            break;
        case EvE::TIRE_BURST:
            play( SfxE::TIRE_BURST, e.m_pos, 0.9f );
            if ( mine ) m_rumbleHigh += 0.6f;
            break;
        case EvE::BARREL: play( SfxE::BARREL, e.m_pos, 1.0f ); break;
        case EvE::LOOSE:
        {
            // Plastic, wood, tin: a knock by what it was.
            const std::string &m = e.m_text;
            if ( const ModelDef *md = g_data.model( m ); md && !md->m_smash.m_sound.empty() )
            {
                /** @brief What it sounds like: the blow, and what comes after it. */
                struct Snd
                {
                    const char *m_name;
                    SfxE        m_a, m_b;
                    float       m_va, m_vb, m_pa, m_pb;
                };
                static const Snd snds[] = { { "wood", SfxE::WOOD_BREAK, SfxE::STRAW, 0.6f, 0.0f, 1.12f, 1.0f },    { "splash", SfxE::CRASH_LIGHT, SfxE::SPLASH, 0.7f, 0.6f, 0.8f, 0.85f },
                                            { "cart", SfxE::CART, SfxE::CRASH_LIGHT, 0.8f, 0.3f, 1.0f, 1.7f },    { "straw", SfxE::STRAW, SfxE::CRASH_LIGHT, 0.9f, 0.0f, 1.0f, 1.0f },
                                            { "cloth", SfxE::STRAW, SfxE::WOOD_BREAK, 0.7f, 0.25f, 0.8f, 1.5f }, { "jingle", SfxE::HORN_ICE, SfxE::WOOD_BREAK, 0.45f, 0.5f, 1.25f, 1.3f },
                                            { "bees", SfxE::BEES, SfxE::CRASH_LIGHT, 0.75f, 0.3f, 1.0f, 1.3f },   { "glass", SfxE::GLASS, SfxE::WOOD_BREAK, 0.6f, 0.4f, 1.0f, 1.2f },
                                            { "stone", SfxE::BRICK_BREAK, SfxE::CRASH_LIGHT, 0.6f, 0.4f, 1.12f, 0.75f } };
                for ( const Snd &s : snds )
                    if ( md->m_smash.m_sound == s.m_name )
                    {
                        float jitter = 0.96f + GetRandomValue( 0, 8 ) / 100.0f;
                        play( s.m_a, e.m_pos, s.m_va, s.m_pa * jitter );
                        if ( s.m_vb > 0 ) play( s.m_b, e.m_pos, s.m_vb, s.m_pb * jitter );
                    }
                if ( mine ) m_rumbleHigh += 0.25f, m_shake += 0.08f;
                break;
            }
            bool tin = m == "bin" || m == "barrel_oil" || m == "mailbox" || m == "sign_post" || m == "hydrant";
            play( tin ? SfxE::METAL_CRUNCH : SfxE::CRASH_LIGHT, e.m_pos, tin ? 0.35f : 0.45f, tin ? 1.4f : 1.5f + GetRandomValue( 0, 30 ) / 100.0f );
            if ( mine ) m_rumbleHigh += 0.15f;
            break;
        }
        case EvE::TRAIN:
        case EvE::BRIDGE:
            if ( e.m_kind == 0 ) play( SfxE::BELL, e.m_pos, 0.9f, e.m_type == EvE::TRAIN ? 1.0f : 0.8f );
            if ( e.m_kind == 0 && len( sub( e.m_pos, me.m_pos ) ) < 250 )
            {
                bool &said = e.m_type == EvE::TRAIN ? m_saidTrain : m_saidBridge;
                if ( !said ) said = speak( e.m_type == EvE::TRAIN ? "train" : "bridge" );
            }
            else if ( e.m_type == EvE::TRAIN ) play( SfxE::HORN_TRUCK, e.m_pos, 1.0f, 0.7f );
            break;
        case EvE::PLANE:
            if ( e.m_kind == 0 )
            {
                play( SfxE::BELL, e.m_pos, 0.8f, 1.25f );
                if ( len( sub( e.m_pos, me.m_pos ) ) < 250 && !m_saidTrain ) m_saidTrain = speak( "plane" );
            }
            break;
        case EvE::BLACKOUT:
            // The lights go in the whole tunnel, and come back.
            if ( e.m_kind == 0 )
            {
                m_audio.play( SfxE::POWER_DOWN, 0, 0.8f );
                m_center = T( "STROMAUSFALL!" );
                m_centerTime = 1.8f;
                if ( !m_saidBridge ) m_saidBridge = speak( "blackout" );
            }
            else if ( e.m_kind == 2 ) m_audio.play( SfxE::POWER_UP, 0, 0.7f );
            break;
        case EvE::STAGE:
        {
            // The champion's monster loses its armour: a blast, a breath of silence, its words, what comes next.
            play( SfxE::EXPLOSION_BIG, e.m_pos, 1.0f, 0.85f );
            play( SfxE::METAL_CRUNCH, e.m_pos, 1.0f, 0.7f );
            m_audio.duck( 0.75f, 0.6f );
            m_shake += 0.8f;
            m_rumbleLow += 0.9f;
            m_bossFlash = 1.6f;
            const Car      &b = m_world.m_cars[(size_t)e.m_car];
            const RivalDef *d = g_data.rival( b.m_setup.m_rival );
            if ( d )
            {
                for ( size_t q = m_bubbles.size(); q-- > 0; )
                    if ( m_bubbles[q].m_who == d->m_name ) m_bubbles.erase( m_bubbles.begin() + (long long)q );
                bubble( d->m_name, d->line( e.m_kind == 1 ? "stage2" : "stage3", 0 ), d->m_colors[0] );
            }
            if ( b.m_st ) m_feed.push_back( { tf( e.m_kind == 1 ? "Zweite Etappe: %s" : "Letzte Etappe: %s", b.m_st->m_title.get().c_str() ), 5.0f } );
            speak( e.m_kind == 1 ? "boss2" : "boss3" );
            break;
        }
        case EvE::BREAK:
        {
            // A wall bursts: by what it is made of; the roof over it a little later and lower.
            static const SfxE  sound[] = { SfxE::WOOD_BREAK, SfxE::BRICK_BREAK, SfxE::WOOD_BREAK, SfxE::METAL_CRUNCH, SfxE::GLASS, SfxE::ICE_BREAK, SfxE::WOOD_BREAK };
            static const float loud[] = { 0.9f, 1.0f, 0.35f, 0.9f, 1.0f, 0.8f, 0.5f }, pitch[] = { 1.0f, 1.0f, 1.7f, 1.0f, 1.0f, 1.35f, 1.5f };
            int  mat = std::clamp( e.m_kind, 0, 6 );
            bool roof = e.m_power > 1.5f;
            play( sound[mat], e.m_pos, loud[mat] * ( roof ? 0.8f : 1.0f ), pitch[mat] * ( roof ? 0.75f : 0.92f + GetRandomValue( 0, 16 ) / 100.0f ) );
            if ( mine )
            {
                m_shake += mat == 2 || mat == 6 ? 0.15f : mat == 1 ? 0.7f : 0.4f;
                m_rumbleLow += mat == 1 ? 0.9f : mat == 2 ? 0.1f : 0.5f;
                m_rumbleHigh += 0.3f;
            }
            // Whoever opens a side way opens it for all.
            const BreakSpot &p = m_track.m_breaks[(size_t)e.m_other];
            if ( e.m_power == 1.0f && p.m_cut >= 0 && p.m_house < 0 && e.m_car >= 0 && !m_saidOpen )
            {
                m_saidOpen = true;
                m_feed.push_back( { tf( T( "%s reißt den Weg frei: Abkürzung offen!" ), m_world.m_cars[(size_t)e.m_car].m_setup.m_driver.c_str() ), 6.0f } );
                if ( len( sub( e.m_pos, me.m_pos ) ) < 200 ) speak( "wall" );
            }
            break;
        }
        case EvE::ICE:
            if ( e.m_kind == 0 ) play( SfxE::ICE_CRACK, e.m_pos, 0.9f, 0.9f + GetRandomValue( 0, 20 ) / 100.0f );
            else if ( e.m_kind == 1 )
            {
                play( SfxE::ICE_BREAK, e.m_pos, 1.0f );
                if ( len( sub( e.m_pos, me.m_pos ) ) < 60 )
                {
                    m_shake += 0.4f;
                    m_rumbleLow += 0.4f;
                    if ( !m_saidTrain ) m_saidTrain = speak( "ice" );
                }
            }
            else
            {
                play( SfxE::SPLASH, e.m_pos, 1.0f );
                if ( mine )
                {
                    m_shake += 0.6f;
                    m_rumbleLow += 0.8f;
                    m_center = T( "EINGEBROCHEN!" );
                    m_centerTime = 1.8f;
                    speak( "dunk" );
                }
            }
            break;
        case EvE::ROCK:
            if ( e.m_kind == 1 )
            {
                play( SfxE::CRASH_HEAVY, e.m_pos, 1.0f, 0.6f );
                play( SfxE::EXPLOSION_SMALL, e.m_pos, 0.6f, 0.5f );
            }
            break;
        case EvE::PIECE:
        {
            // Something large breaks ahead: it groans, everyone shouts, then it comes down.
            if ( e.m_kind == 0 )
            {
                m_center = T( e.m_text.c_str() );
                m_centerTime = 3.0f;
                play( SfxE::CREAK, e.m_pos, 1.0f );
                crowdGasp( e.m_pos );
                speak( "piece" );
            }
            else if ( e.m_kind == 1 )
                play( SfxE::CREAK, e.m_pos, 0.8f, 1.35f );
            else
            {
                play( SfxE::EXPLOSION_BIG, e.m_pos, 0.8f, 0.7f );
                play( SfxE::METAL_CRUNCH, e.m_pos, 1.0f, 0.75f );
                float d = len( sub( e.m_pos, me.m_pos ) );
                if ( d < 110 )
                {
                    m_shake += 0.8f * ( 1.0f - d / 110.0f );
                    m_rumbleLow += 1.0f * ( 1.0f - d / 110.0f );
                }
            }
            break;
        }
        case EvE::WEATHER:
        {
            if ( e.m_kind != 2 ) speak( e.m_kind == 0 ? "rain" : e.m_kind == 1 ? "fog" : "clearing" );
            static const char *words[] = { "Es fängt an zu regnen.", "Nebel zieht auf.", "Das Wetter schlägt um.", "Der Regen hört auf. Auf der Linie trocknet es zuerst." };
            m_feed.push_back( { T( words[std::clamp( e.m_kind, 0, 3 )] ), 6.0f } );
            if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
            break;
        }
        case EvE::HORN:
        {
            const Car &c = m_world.m_cars[e.m_car];
            play( Audio::hornOf( c.m_def->m_horn ), e.m_pos, 0.8f );
            break;
        }
        case EvE::LAP:
            if ( mine )
            {
                m_audio.play( SfxE::LAP, 0, 0.7f );
                m_center = tf( "Runde %d", e.m_kind + 1 );
                m_centerTime = 1.2f;
            }
            break;
        case EvE::FINAL_LAP:
            if ( mine || e.m_car == m_world.m_truck )
            {
                goHot();   // the music goes up a gear for the last lap
                m_audio.play( SfxE::FINAL_LAP, 0, 0.8f );
                m_center = T( "LETZTE RUNDE" );
                m_centerTime = 1.6f;
                announce( "final_lap", me.m_setup.m_driver );
            }
            break;
        case EvE::FINISH:
            if ( mine && m_view.standCount() > 0 ) m_audio.play( SfxE::APPLAUSE, 0, 0.55f );
            if ( mine )
            {
                m_audio.play( SfxE::FINISH, 0, 0.9f );
                m_center = e.m_kind == 1 ? T( "SIEG!" ) : m_mode == ModeE::CORTEGE ? T( "VERLOREN" ) : tf( "ZIEL  ·  Platz %d", e.m_kind );
                m_centerTime = 4.0f;
                bool said = false;
                if ( e.m_kind == 1 && m_mode == ModeE::RACE )
                {
                    float gap = 1e9f;
                    for ( const Car &c : m_world.m_cars )
                        if ( &c != &me && !c.m_wrecked ) gap = std::min( gap, me.m_dist - c.m_dist );
                    if ( gap < 15.0f ) said = speak( "player_close" );
                    else if ( m_world.m_cars.size() >= 4 && m_worstPlace >= (int)m_world.m_cars.size() ) said = speak( "player_comeback" );
                    else if ( me.m_damage < me.m_maxHp * 0.05f ) said = speak( "player_clean" );
                }
                if ( !said ) announce( e.m_kind == 1 ? "win" : "lose", me.m_setup.m_driver );
            }
            else if ( e.m_kind == 1 )
                if ( const RivalDef *d = g_data.rival( m_world.m_cars[e.m_car].m_setup.m_rival ) )
                    bubble( d->m_name, d->line( "win", (uint32_t)GetRandomValue( 0, 999 ) ), d->m_colors[0] );
            break;
        case EvE::COLLECTED:
        {
            // The last one of the lap: Graves & Sons send the airship.
            const std::string &who = m_world.m_cars[e.m_car].m_setup.m_driver;
            m_audio.play( SfxE::BELL, 0, 0.8f );
            m_feed.push_back( { tf( "%s wird abgeholt", who.c_str() ), 5.0f } );
            if ( mine )
            {
                m_center = T( "ABGEHOLT" );
                m_centerTime = 4.0f;
                speak( "job_failed" );
            }
            else
            {
                m_center = e.m_kind > 1 ? tf( "Noch %d", e.m_kind ) : "";
                m_centerTime = 1.6f;
                announce( "collected", who );
            }
            break;
        }
        case EvE::HALF:
            if ( e.m_kind == 2 )
            {
                // The second grid: the cameras go there at once.
                const Car &c = m_world.m_cars[m_player];
                m_cam.m_focus = m_camCar = m_camAnchor = c.m_pos;
                m_camLead = { 0, 0 };
                if ( m_player2 >= 0 )
                {
                    m_cam2.m_focus = m_camCar2 = m_camAnchor2 = m_world.m_cars[m_player2].m_pos;
                    m_camLead2 = { 0, 0 };
                }
                m_centerTime = 0.0f;
                break;
            }
            m_audio.play( SfxE::BELL, 0, 0.9f );
            announce( e.m_kind == 1 ? "hearse_safe" : "hearse_stopped", "" );
            if ( m_world.m_teamWon )
            {
                m_center = m_world.m_teamWon == me.m_setup.m_team ? T( "SIEG!" ) : T( "VERLOREN" );   // (also for whoever hangs on the hook just now)
                m_centerTime = 4.0f;
            }
            break;
        case EvE::BACK:
            play( SfxE::CREAK, e.m_pos, 0.9f );
            if ( mine )
            {
                m_center = T( "ZURÜCK IM ZUG" );
                m_centerTime = 1.4f;
            }
            break;
        case EvE::LOOT:
            if ( e.m_kind == 0 )
            {
                play( SfxE::METAL_CRUNCH, e.m_pos, 0.5f, 1.3f );
                if ( e.m_other == m_player ) m_feed.push_back( { T( "Ein Geldsack fällt vom Wagen" ), 3.0f } );
            }
            else if ( e.m_kind == 1 )
            {
                play( SfxE::PICK_CASH, e.m_pos, mine ? 1.0f : 0.35f, 0.8f );
                if ( mine )
                {
                    m_center = tf( "Säcke: %d", me.m_loot );
                    m_centerTime = 1.0f;
                }
            }
            else if ( e.m_kind == 2 )
            {
                m_center = T( "GEKNACKT!" );
                m_centerTime = 2.2f;
                m_audio.play( SfxE::UI_CASH, 0, 0.9f );
                goHot();
                announce( "heist_cracked", "" );
            }
            else
            {
                m_center = T( "DIE KASSE IST IN SICHERHEIT" );
                m_centerTime = 2.5f;
                announce( "heist_safe", "" );
            }
            if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
            break;
        case EvE::TUMBLE:
            if ( e.m_kind == 0 )
            {
                play( SfxE::METAL_CRUNCH, e.m_pos, 0.9f, 0.85f );
                crowdGasp( e.m_pos );
            }
            else
            {
                float hard = clampf( e.m_power / 7.0f, 0.2f, 1.0f );
                play( e.m_power > 3.0f ? SfxE::CRASH_HEAVY : SfxE::CRASH_LIGHT, e.m_pos, 0.45f + 0.45f * hard, 0.8f + 0.02f * GetRandomValue( 0, 14 ) );
                if ( e.m_kind == 1 && e.m_power > 3.0f ) play( SfxE::GLASS, e.m_pos, 0.5f );
            }
            if ( mine )
            {
                m_shake += 0.18f + 0.03f * e.m_power;
                m_rumbleLow += 0.35f + 0.05f * e.m_power;
            }
            break;
        case EvE::JUMP:
            if ( e.m_kind == 1 )
            {
                play( SfxE::CRASH_LIGHT, e.m_pos, clampf( e.m_power / 9.0f, 0.15f, 0.8f ), 0.6f );
                if ( mine )
                {
                    m_shake += clampf( e.m_power * 0.05f, 0.0f, 0.5f );
                    m_rumbleLow += clampf( e.m_power * 0.09f, 0.1f, 0.9f );
                }
            }
            break;
        case EvE::STYLE:
            if ( mine )
            {
                static const char *names[] = { "Drift", "Haarscharf vorbei", "Rammstoß", "Verschrottet", "Überholt", "Flugstunde", "Dachlandung",
                                               "Am Haken", "Beileid weitergereicht", "Applaus verspielt", "Unter dem Flieger durch", "Mit dem Kopf durch die Wand",
                                               "Monster zerlegt", "Überschlag und weiter", "Kleinholz" };
                StyleE what = (StyleE)std::clamp( e.m_kind, 0, (int)StyleE::COUNT - 1 );
                Trick  tr;
                tr.m_time = 2.2f;
                std::string called = T( names[e.m_kind] );
                if ( what == StyleE::SMASHED )   // each thing has a word of its own
                    if ( const ModelDef *md = g_data.model( e.m_text ); md && !md->m_smash.m_say.empty() ) called = md->m_smash.m_say.get();
                tr.m_text = what == StyleE::LOST ? called
                            : me.m_chain > 1.0f  ? tf( "%s  +%d  ·  Kette x%.1f", called.c_str(), (int)e.m_power, me.m_chain )
                                                 : tf( "%s  +%d", called.c_str(), (int)e.m_power );
                tr.m_color = what == StyleE::LOST ? ui::Warn : me.m_chain >= 3.0f ? ui::Accent : ui::Gold;
                m_tricks.push_back( tr );
                if ( m_tricks.size() > 4 ) m_tricks.erase( m_tricks.begin() );
                if ( what != StyleE::LOST && e.m_power >= 90.0f && m_view.standCount() > 0 )
                    m_audio.play( SfxE::CHEER, 0, clampf( e.m_power / 500.0f, 0.2f, 0.6f ), 1.0f );
            }
            break;
        case EvE::WRONG_WAY:
            if ( mine )
            {
                m_audio.play( SfxE::WRONG_WAY, 0, 0.7f );
                m_center = T( "FALSCHE RICHTUNG" );
                m_centerTime = 2.0f;
                announce( "wrong_way", me.m_setup.m_driver );
            }
            break;
        default: break;
        }
    }
}

void App::spirits()
{
    if ( m_spiritList.empty() || m_world.m_phase != World::PhaseE::RACE ) return;
    const Car &me = m_world.m_cars[m_player];
    for ( size_t k = 0; k < m_spiritList.size() && k < m_view.m_spirits.size(); ++k )
    {
        Spirit          &sp = m_spiritList[k];
        Renderer::Ghost &gh = m_view.m_spirits[k];
        if ( m_world.m_time < sp.m_wait ) continue;
        sp.m_s = m_track.wrap( sp.m_s + m_spiritV[(size_t)m_track.indexAt( sp.m_s )] * 0.95f * Dt );
        const TrackSample &ts = m_track.sampleAt( sp.m_s );
        float              lane = clampf( ts.m_line + sp.m_lane * std::sin( m_world.m_time * 0.4f + k ), -ts.m_half + 1.5f, ts.m_half - 1.5f );
        gh.m_on = true;
        gh.m_pos = m_track.pointAt( sp.m_s, lane );
        gh.m_head = headingOf( ts.m_dir );
        float d = len( sub( gh.m_pos, me.m_pos ) );
        if ( d < 40.0f && !m_spiritSeen )
        {
            m_spiritSeen = true;
            award( "ghost_seen" );
            speak( "ghost" );
        }
        if ( d < 26.0f && m_world.m_time - sp.m_said > 14.0f )
        {
            // Their old lines from the other side, or their last words again.
            sp.m_said = m_world.m_time;
            const RivalDef   *rd = g_data.rival( sp.m_rival );
            const RivalState *st = m_career.rival( sp.m_rival );
            static const char *events[] = { "overtake", "start", "hit", "win" };
            std::string line = GetRandomValue( 0, 2 ) == 0 && st && !st->m_words.empty()
                                   ? st->m_words
                                   : rd->line( events[GetRandomValue( 0, 3 )], (uint32_t)GetRandomValue( 0, 999 ) );
            bubble( rd->m_name + "  \xE2\x80\xA0", line, { 120, 220, 160, 255 } );
        }
    }
}

void App::jobWatch()
{
    const Car &me = m_world.m_cars[m_player];
    auto       end = [&]( int state, const char *text, const char *say ) {
        m_jobState = state;
        m_feed.push_back( { T( text ), 6.0f } );
        if ( m_feed.size() > 5 ) m_feed.erase( m_feed.begin() );
        m_audio.play( state > 0 ? SfxE::UI_CASH : SfxE::UI_DENY, 0, 0.7f );
        speak( say );
    };
    const Car *other = m_jobCar >= 0 ? &m_world.m_cars[m_jobCar] : nullptr;
    switch ( m_offer.m_job )
    {
    case JobE::COFFIN:
        if ( me.m_wrecked || me.m_damage > CoffinLimit * me.m_maxHp )
        {
            m_view.dropCoffin( m_world, m_player );
            end( -1, "Der Sarg ist vom Dach gefallen. Auftrag verpatzt.", "job_coffin_lost" );
        }
        else if ( me.m_finished )
            end( 1, "Der Sarg ist angekommen. Die Kundschaft hat nichts gemerkt.", "job_done" );
        break;
    case JobE::DEBTOR:
        if ( other && other->m_wrecked )
        {
            if ( other->m_wreckedBy == m_player ) end( 1, "Schuld beglichen. Graves lässt grüßen.", "job_debtor_done" );
            else end( -1, "Jemand anderes war schneller. Der Schuldner ist hin, das Geld auch.", "job_failed" );
        }
        else if ( me.m_finished || me.m_wrecked )
            end( -1, "Der Schuldner ist entwischt.", "job_failed" );
        break;
    case JobE::ESCORT:
        if ( other && other->m_wrecked ) end( -1, "Der Leichenwagen ist ein Wrack. Graves wird das nicht gefallen.", "job_escort_lost" );
        else if ( other && other->m_finished ) end( 1, "Der Leichenwagen ist heil im Ziel.", "job_done" );
        break;
    case JobE::WREATHS:
        if ( me.m_wreaths >= WreathsNeeded ) end( 1, "Genug Kränze für die ganze Familie.", "job_done" );
        else if ( me.m_finished || me.m_wrecked ) end( -1, "Zu wenig Kränze. Die Trauerfeier wird karg.", "job_failed" );
        break;
    default: break;
    }
}

void App::jobHud()
{
    if ( !m_inCareer || m_offer.m_job == JobE::NONE ) return;
    float       k = ui::k();
    const Car  &me = m_world.m_cars[m_player];
    const Car  *other = m_jobCar >= 0 ? &m_world.m_cars[m_jobCar] : nullptr;
    static const char *titles[] = { "", "Auftrag: der Sarg auf dem Dach", "Auftrag: der Schuldner", "Auftrag: der Leichenwagen",
                                    "Auftrag: die Kränze" };
    std::string line;
    switch ( m_offer.m_job )
    {
    case JobE::COFFIN:
        line = tf( T( "Schaden %d %% von höchstens %d %%" ), (int)( me.m_damage / std::max( 1.0f, me.m_maxHp ) * 100 ), (int)( CoffinLimit * 100 ) );
        break;
    case JobE::DEBTOR: line = other ? tf( T( "%s muss verschrottet werden. Von dir." ), other->m_setup.m_driver.c_str() ) : ""; break;
    case JobE::ESCORT:
        line = other ? tf( T( "Panzerung des Leichenwagens: %d %%" ), (int)( std::max( 0.0f, other->m_hp ) / std::max( 1.0f, other->m_maxHp ) * 100 ) ) : "";
        break;
    case JobE::WREATHS: line = tf( T( "Kränze: %d von %d" ), std::min( me.m_wreaths, WreathsNeeded ), WreathsNeeded ); break;
    default: break;
    }
    if ( m_jobState > 0 ) line = T( "Erledigt!" );
    if ( m_jobState < 0 ) line = T( "Verpatzt." );
    float     w = std::max( ui::width( T( titles[(int)m_offer.m_job] ), 26 ), ui::width( line, 24 ) ) + 40 * k;
    Rectangle r = { GetScreenWidth() * 0.5f - w * 0.5f, 20 * k, w, 82 * k };
    ui::panel( r, 0.6f );
    ui::text( T( titles[(int)m_offer.m_job] ), r.x + 20 * k, r.y + 8 * k, 26, ui::Gold );
    ui::text( line, r.x + 20 * k, r.y + 44 * k, 24, m_jobState > 0 ? ui::Good : m_jobState < 0 ? ui::Warn : ui::Ink );
}

void App::raceSound( float dt )
{
    musicHeat( dt );
    if ( m_paused ) return;
    const VenueDef *v = m_track.m_venue;
    m_audio.room( v ? Audio::roomOf( v->m_name ) : RoomE::OPEN );
    float   skid = 0, skidLoose = 0, fire = 0;
    Vector2 ear = m_world.m_cars[m_player].m_vel;
    for ( size_t i = 0; i < m_world.m_cars.size() && i < 8; ++i )
    {
        const Car &c = m_world.m_cars[i];
        float      d = len( sub( c.m_pos, m_cam.m_focus ) );
        bool       me = (int)i == m_player || (int)i == m_player2;
        float      vol = me ? 0.85f : 0.75f / ( 1.0f + d / 22.0f );
        if ( c.m_wrecked ) vol = 0;
        float pan = clampf( ( c.m_pos.x - m_cam.m_focus.x ) / 45.0f, -1, 1 );
        // One going by drops in pitch: how fast it closes in, felt more strongly the further it is from the ear itself.
        float bend = 1.0f;
        if ( !me && d > 0.5f )
        {
            Vector2 n = mul( sub( m_cam.m_focus, c.m_pos ), 1.0f / d );
            float   close = ( c.m_vel.x - ear.x ) * n.x + ( c.m_vel.y - ear.y ) * n.y;
            bend = 343.0f / ( 343.0f - clampf( close * 1.4f, -90, 90 ) * d / ( d + 5.0f ) );
        }
        m_audio.engine( (int)i, Audio::engineKind( c.m_def->m_engine ), c.m_rpm, c.m_load, vol, pan, me ? 0.0f : d, bend,
                        clampf( c.m_setup.m_engine / 6.0f, 0, 1 ) );
        // The gears: the sound changes up at once and down only once the revs are clearly below (no hunting at the edge).
        int &g = m_gearHeard[i];
        if ( c.m_wrecked || c.m_gear > 5 || c.m_gear < 1 ) g = 1;
        else if ( c.m_gear > g )
        {
            if ( g > 0 && vol > 0.05f && c.m_load > 0.3f ) m_audio.shift( (int)i, true );
            g = c.m_gear;
        }
        else if ( c.m_gear < g && c.m_rpm < 0.88f )
        {
            if ( vol > 0.05f && len( c.m_vel ) > 6.0f ) m_audio.shift( (int)i, false );
            g = c.m_gear;
        }
        float near = 1.0f / ( 1.0f + d / 20.0f );
        if ( surfaceLoose( c.m_surface ) )
            skidLoose = std::max( skidLoose, c.m_skid * near );
        else
            skid = std::max( skid, c.m_skid * near );
        if ( c.m_wrecked && c.m_wreckTime < 25.0f ) fire = std::max( fire, near );
    }
    const Car &me = m_world.m_cars[m_player];
    m_audio.loop( LoopE::SKID, skid * 0.7f, 0.9f + skid * 0.2f );
    // The warning before the tyres let go (the option): they sing from 80 % of their grip, the squeal takes over.
    float sing = 0.0f;
    if ( m_set.m_gripWarn && me.racing() && !me.m_offRoad )
    {
        float u = me.m_gripUse, sp0 = len( me.m_vel );
        sing = smoothstepf( 0.78f, 0.97f, u ) * ( 1.0f - smoothstepf( 1.0f, 1.15f, u ) ) * clampf( ( sp0 - 6.0f ) / 10.0f, 0, 1 );
    }
    m_gripSing = sing;
    m_audio.loop( LoopE::TYRE_SING, sing * 0.45f, 0.92f + 0.25f * clampf( me.m_gripUse, 0, 1.2f ) );
    m_audio.loop( LoopE::SKID_LOOSE, skidLoose * 0.6f );
    // On three wheels the hub grinds along.
    float hub = me.m_wheelOff >= 0 && !me.m_wrecked && !me.m_air && !surfaceLoose( me.m_surface ) ? 0.4f * clampf( len( me.m_vel ) / 20.0f, 0, 1 ) : 0.0f;
    m_audio.loop( LoopE::SCRAPE, std::max( me.m_scrape * 0.8f, hub ) );
    float sp = len( me.m_vel );
    m_audio.loop( LoopE::GRAVEL, me.m_offRoad && !me.m_wrecked ? clampf( sp / 25.0f, 0, 0.7f ) : 0.0f, 0.8f + sp / 80.0f );
    m_audio.loop( LoopE::FLAMER, me.m_firing && me.m_gun->m_heat > 0 ? 0.7f : 0.0f );
    m_audio.loop( LoopE::FIRE, fire * 0.6f );
    if ( v )
    {
        if ( v->m_weather == "rain" || v->m_weather == "storm" ) m_audio.loop( LoopE::RAIN, 0.45f );
        else if ( m_world.m_rain > 0.02f ) m_audio.loop( LoopE::RAIN, 0.45f * m_world.m_rain );
        if ( v->m_weather == "snow" || v->m_weather == "dust" || v->m_weather == "storm" ) m_audio.loop( LoopE::WIND, 0.35f );
        m_audio.loop( Audio::ambienceOf( v->m_name ), 0.45f );
    }
    // What flies over the track (the renderer moves it): the helicopter's rotor, the airship's engines.
    m_audio.loop( LoopE::ROTOR, m_view.m_hum.m_rotor * 0.75f, m_view.m_hum.m_pitch );
    m_audio.loop( LoopE::AIRSHIP, m_view.m_hum.m_airship * 0.6f, m_view.m_hum.m_pitch );
    // Planes and engines on their stands: louder the nearer, and in their blast.
    float jet = 0;
    for ( const MoverSpot &m : m_track.m_movers )
    {
        if ( m.m_kind == "plane" )
        {
            World::PlaneAt p = m_world.planeAt( m );
            jet = std::max( jet, ( 0.3f + 0.55f * p.m_thrust ) * clampf( 1.0f - len( sub( p.m_pos, me.m_pos ) ) / 110.0f, 0, 1 ) );
        }
        else if ( m.m_kind == "blast" )
        {
            float blow;
            m_world.blastState( m, blow );
            jet = std::max( jet, ( 0.25f + 0.7f * blow ) * clampf( 1.0f - len( sub( m.m_pos, me.m_pos ) ) / 100.0f, 0, 1 ) );
        }
    }
    if ( jet > 0 ) m_audio.loop( LoopE::JET, jet * 0.85f, 0.85f + 0.2f * jet );
    if ( me.m_blown > 0 ) m_rumbleLow = std::max( m_rumbleLow, 0.35f * clampf( me.m_blown, 0, 1 ) );
    crowdSound();
    (void)dt;
}

void App::crowdSound()
{
    // The stands near the camera: their roar (louder while they cheer after a finish), and a cheer when a fast car
    // comes by (each stand at most every seven seconds).
    int n = m_view.standCount();
    if ( (int)m_standCheer.size() != n ) m_standCheer.assign( (size_t)n, 0.0f );
    float best = 0.0f, dt = GetFrameTime();
    for ( int k = 0; k < n; ++k )
    {
        m_standCheer[k] = std::max( 0.0f, m_standCheer[k] - dt );
        Vector2 at = m_view.standAt( k );
        float   r = m_view.standReach( k );
        float   d = std::max( 0.0f, len( sub( at, m_cam.m_focus ) ) - r );
        float   near = 1.0f / ( 1.0f + d / 30.0f );
        best = std::max( best, near );
        if ( m_standCheer[k] > 0 || near < 0.25f || m_world.m_phase != World::PhaseE::RACE ) continue;
        for ( const Car &c : m_world.m_cars )
            if ( !c.m_wrecked && len( c.m_vel ) > 16.0f && len( sub( c.m_pos, at ) ) < r + 16.0f )
            {
                float pan = clampf( ( at.x - m_cam.m_focus.x ) / 60.0f, -1, 1 );
                m_audio.play( SfxE::CHEER, pan, 0.7f * near, 0.94f + GetRandomValue( 0, 12 ) / 100.0f );
                m_standCheer[k] = 7.0f;
                break;
            }
    }
    m_audio.loop( LoopE::CROWD, best * ( 0.3f + 0.3f * m_view.joy() ), 1.0f );
}

void App::crowdGasp( Vector2 at )
{
    // A crash before a stand: a long "oooh" (not more than one every two seconds).
    if ( m_world.m_time - m_lastGasp < 2.0f ) return;
    for ( int k = 0; k < m_view.standCount(); ++k )
    {
        Vector2 st = m_view.standAt( k );
        if ( len( sub( st, at ) ) > m_view.standReach( k ) + 40.0f ) continue;
        float d = std::max( 0.0f, len( sub( st, m_cam.m_focus ) ) - m_view.standReach( k ) );
        float near = 1.0f / ( 1.0f + d / 30.0f );
        if ( near < 0.2f ) continue;
        m_audio.play( SfxE::GASP, clampf( ( st.x - m_cam.m_focus.x ) / 60.0f, -1, 1 ), 0.7f * near );
        m_lastGasp = m_world.m_time;
        return;
    }
}

// ---------------------------------------------------------------------------------------------------- HUD

void App::raceHud()
{
    // Names over the rivals' cars (who is who without telling the paints apart).
    if ( m_set.m_tags && m_mode != ModeE::TRIAL )
    {
        float sx = (float)GetScreenWidth() / std::max( 1, m_view.m_w ), sy = (float)GetScreenHeight() / std::max( 1, m_view.m_h );
        for ( size_t i = 0; i < m_world.m_cars.size(); ++i )
        {
            const Car &c = m_world.m_cars[i];
            if ( (int)i == m_player || c.m_wrecked || c.m_gone || (int)i == m_world.m_truck ) continue;
            Vector2 p = m_view.project( { c.m_pos.x, 2.6f, c.m_pos.y } );
            p = { p.x * sx, p.y * sy };
            if ( p.x < 0 || p.y < 0 || p.x > GetScreenWidth() || p.y > GetScreenHeight() ) continue;
            std::string tag = m_mode == ModeE::DERBY || m_mode == ModeE::CORTEGE ? c.m_setup.m_driver : std::to_string( c.m_place ) + "  " + c.m_setup.m_driver;
            float       w = ui::width( tag, 20 ) + 14 * ui::k();
            DrawRectangleRec( { p.x - w * 0.5f, p.y - 30 * ui::k(), w, 26 * ui::k() }, m_mode == ModeE::CORTEGE ? Fade( mixColor( sideColor( c.m_setup.m_team ), BLACK, 0.55f ), 0.78f ) : Color{ 0, 0, 0, 150 } );
            DrawRectangleRec( { p.x - w * 0.5f, p.y - 30 * ui::k(), ( m_mode == ModeE::CORTEGE ? 6 : 4 ) * ui::k(), 26 * ui::k() }, m_mode == ModeE::CORTEGE ? sideColor( c.m_setup.m_team ) : c.m_setup.m_paint.m_c[0] );
            ui::text( tag, p.x, p.y - 29 * ui::k(), 20, ui::Ink, ui::AlignE::CENTER );
        }
    }
    // The champion's monster: its armour in stages, across the top.
    if ( m_world.m_boss >= 0 )
    {
        const Car &b = m_world.m_cars[(size_t)m_world.m_boss];
        auto       it = g_data.m_stages.find( b.m_setup.m_car );
        if ( b.m_st && it != g_data.m_stages.end() )
        {
            float     k = ui::k(), w = 620 * k, x = ( GetScreenWidth() - w ) * 0.5f, y = 18 * k;
            Rectangle r = { x, y, w, 84 * k };
            ui::panel( r, 0.62f );
            m_bossFlash = std::max( 0.0f, m_bossFlash - GetFrameTime() );
            ui::text( b.m_setup.m_driver, x + 18 * k, y + 8 * k, 28, ui::Ink );
            ui::text( b.m_wrecked ? std::string( T( "Erledigt" ) ) : b.m_st->m_title.get(), x + w - 18 * k, y + 10 * k, 24, m_bossFlash > 0 ? ui::Warn : ui::Gold, ui::AlignE::RIGHT );
            // One bar per stage, the last one left: each as wide as its share.
            float full = w - 36 * k, at = x + 18 * k + full, gap = 5 * k, hp = b.m_maxHp > 0 ? b.m_hp / b.m_maxHp : 0.0f, top = 1.0f;
            for ( size_t s = 0; s < it->second.size(); ++s )
            {
                float low = it->second[s].m_until, share = clampf( ( hp - low ) / std::max( 0.01f, top - low ), 0.0f, 1.0f ), wide = full * ( top - low );
                at -= wide;
                bool now = (int)s == b.m_stage;
                ui::bar( { at, y + 48 * k, wide - ( s + 1 < it->second.size() ? 0.0f : 0.0f ) - gap, 20 * k }, share, now && m_bossFlash > 0 && std::fmod( m_bossFlash, 0.3f ) > 0.15f ? ui::Ink : now ? ui::Warn : Color{ 150, 60, 50, 255 } );
                top = low;
            }
        }
    }
    // The debtor or the hearse: always named.
    if ( m_jobCar >= 0 && !m_world.m_cars[m_jobCar].m_wrecked && m_jobState == 0 )
    {
        float      sx = (float)GetScreenWidth() / std::max( 1, m_view.m_w ), sy = (float)GetScreenHeight() / std::max( 1, m_view.m_h );
        const Car &c = m_world.m_cars[m_jobCar];
        Vector2    p = m_view.project( { c.m_pos.x, 3.0f, c.m_pos.y } );
        p = { p.x * sx, p.y * sy };
        std::string tag = m_mode == ModeE::CORTEGE ? T( "LEICHENWAGEN" ) : m_mode == ModeE::HEIST ? T( "STERBEKASSE" ) : m_offer.m_job == JobE::DEBTOR ? T( "SCHULDNER" ) : T( "LEICHENWAGEN" );
        float       w = ui::width( tag, 22 ) + 16 * ui::k();
        DrawRectangleRec( { p.x - w * 0.5f, p.y - 34 * ui::k(), w, 28 * ui::k() }, m_mode == ModeE::CORTEGE ? Fade( mixColor( sideColor( m_world.m_guard ), BLACK, 0.4f ), 0.85f ) : Color{ 120, 20, 16, 200 } );
        ui::text( tag, p.x, p.y - 33 * ui::k(), 22, ui::Ink, ui::AlignE::CENTER );
    }
    if ( m_player2 >= 0 )
    {
        float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
        ui::setScale( m_set.m_hud * 0.85f );
        splitHud( m_player, { 0, 0, W * 0.5f, H } );
        splitHud( m_player2, { W * 0.5f, 0, W * 0.5f, H } );
        float k = ui::k();
        // Shared: the map at the top in the middle, the countdown, the announcer.
        float size = 210 * k;
        miniMap( { W * 0.5f - size * 0.5f, 14 * k, size, size } );
        if ( m_mode == ModeE::CORTEGE ) processionPanel();
        if ( m_centerTime > 0 && !m_center.empty() )
        {
            float a = std::min( 1.0f, m_centerTime * 2.0f );
            ui::text( m_center, W * 0.5f, H * 0.3f, 96, { 240, 60, 40, (unsigned char)( 255 * a ) }, ui::AlignE::CENTER );
        }
        if ( m_announceTime > 0 && !m_announce.empty() )
        {
            float a = std::min( 1.0f, m_announceTime );
            float w = ui::width( m_announce, 26 ) + 60 * k;
            DrawRectangle( (int)( W * 0.5f - w * 0.5f ), (int)( H - 84 * k ), (int)w, (int)( 46 * k ), { 0, 0, 0, (unsigned char)( 150 * a ) } );
            ui::text( m_announce, W * 0.5f, H - 77 * k, 26, faded( ui::Gold, a ), ui::AlignE::CENTER );
        }
        ui::setScale( 1.0f );
        return;
    }
    ui::setScale( m_set.m_hud );
    raceHudPanels();
    if ( m_mode == ModeE::CORTEGE ) processionPanel();
    if ( m_daily ) dailyPanel();
    ui::setScale( 1.0f );
}

void App::processionHud( int player, Rectangle r, bool small )
{
    // What this side has to do now, how far the hearse is, the mark of the first half on its way, its armour.
    float        k = ui::k(), s = small ? 0.8f : 1.0f;
    const World &w = m_world;
    if ( w.m_truck < 0 ) return;
    const Car &me = w.m_cars[(size_t)player], &h = w.m_cars[(size_t)w.m_truck];
    bool       guard = me.m_setup.m_team == w.m_guard;
    ui::text( guard ? T( "BESCHÜTZEN" ) : T( "AUFHALTEN" ), r.x + 18 * k, r.y + 8 * k, 38 * s, guard ? ui::Good : ui::Warn );
    ui::text( tf( "Halbzeit %d/2", w.m_half + 1 ), r.x + r.width - 18 * k, r.y + 14 * k, 24 * s, ui::Gold, ui::AlignE::RIGHT );
    float     share = w.m_share[w.m_half], y = r.y + 62 * k * s, x = r.x + 18 * k, wide = r.width - 36 * k;
    Rectangle bar = { x, y, wide, 20 * k * s };
    ui::bar( bar, share, sideColor( w.m_guard ) );
    if ( w.m_half == 1 && w.m_share[0] < 1.0f )
    {
        float at = bar.x + bar.width * w.m_share[0];
        DrawRectangleRec( { at - 2 * k, bar.y - 6 * k, 4 * k, bar.height + 12 * k }, ui::Ink );
    }
    ui::text( tf( "%d %%", (int)( share * 100 ) ), bar.x + bar.width * 0.5f, bar.y - 3 * k, 20 * s, ui::Ink, ui::AlignE::CENTER );
    y += 32 * k * s;
    float gap = h.m_dist - me.m_dist;
    std::string where = me.m_gone || std::fabs( gap ) < 45.0f ? std::string( T( "Panzerung" ) ) : gap > 0 ? tf( "%d m voraus", (int)gap ) : tf( "%d m hinter dir", (int)-gap );
    ui::text( where, x, y, 22 * s, std::fabs( gap ) < 45.0f ? ui::Dim : ui::Gold );
    float left = h.m_maxHp > 0 ? h.m_hp / h.m_maxHp : 0;
    ui::bar( { x + 190 * k * s, y + 5 * k, wide - 190 * k * s, 16 * k * s }, left, left < 0.3f ? ui::Warn : ui::Ink );
}

void App::processionPanel()
{
    // On the grid and in the break: who does what now.
    const World &w = m_world;
    bool         start = w.m_phase == World::PhaseE::COUNTDOWN, pause = w.m_breakTime >= 0 && !w.m_teamWon;
    if ( ( !start && !pause ) || m_flight >= 0 ) return;
    float       k = ui::k(), W = (float)GetScreenWidth(), wide = 900 * k;
    int         mine = m_world.m_cars[(size_t)m_player].m_setup.m_team, next = pause ? 3 - w.m_guard : w.m_guard;
    std::string head = w.m_half == 1 || pause ? T( "HALBZEIT" ) : T( "TRAUERZUG" ), first;
    if ( w.m_half == 1 || pause )
        first = w.m_share[0] >= 1.0f ? tf( T( "Der Leichenwagen von %s ist angekommen, mit %d %% Panzerung." ), sideName( 1 ), (int)std::lround( w.m_left[0] * 100 ) )
                                     : tf( T( "Der Leichenwagen von %s kam %d %% weit." ), sideName( 1 ), (int)( w.m_share[0] * 100 ) );
    std::string now = next == mine ? tf( T( "Beschützt den Leichenwagen von %s!" ), sideName( next ) )
                                   : tf( T( "Haltet den Leichenwagen von %s auf!" ), sideName( next ) );
    float     high = ( first.empty() ? 132 : 172 ) * k;
    Rectangle r = { ( W - wide ) * 0.5f, GetScreenHeight() * 0.13f, wide, high };
    ui::panel( r, 0.78f, sideColor( next ) );
    float y = r.y + 12 * k;
    ui::text( head, W * 0.5f, y, 48, sideColor( next ), ui::AlignE::CENTER );
    y += 62 * k;
    if ( !first.empty() )
    {
        ui::text( first, W * 0.5f, y, 27, ui::Ink, ui::AlignE::CENTER );
        y += 40 * k;
    }
    ui::text( now, W * 0.5f, y, 32, next == mine ? ui::Good : ui::Warn, ui::AlignE::CENTER );
}

void App::splitHud( int player, Rectangle area )
{
    float      k = ui::k();
    const Car &me = m_world.m_cars[player];
    int        n = (int)m_world.m_cars.size();
    bool       left = area.x < 1.0f;
    // Top: place, lap, time, under the player's name (the map takes the middle).
    Rectangle top = { area.x + ( left ? 20 * k : area.width - 360 * k ), 14 * k, 340 * k, 132 * k };
    ui::panel( top, 0.6f );
    ui::text( player == m_player ? T( "Spieler 1" ) : T( "Spieler 2" ), top.x + 16 * k, top.y + 8 * k, 22,
              player == m_player ? ui::Gold : ui::Accent );
    if ( m_mode == ModeE::DERBY )
    {
        int alive = 0;
        for ( const Car &c : m_world.m_cars ) alive += c.m_wrecked ? 0 : 1;
        ui::text( tf( "Noch %d", alive ), top.x + 16 * k, top.y + 38 * k, 56, ui::Ink );
    }
    else if ( m_mode == ModeE::CORTEGE ) processionHud( player, { top.x, top.y + 28 * k, top.width, top.height - 28 * k }, true );
    else
    {
        ui::text( m_mode == ModeE::HEIST ? tf( "Säcke: %d", me.m_loot ) : tf( "%d/%d", me.m_place, stillIn( m_world, n ) ), top.x + 16 * k, top.y + 34 * k,
                  m_mode == ModeE::HEIST ? 36 : 60, ui::Ink );
        int lap = std::clamp( me.m_lap + 1, 1, m_world.m_laps );
        ui::text( tf( "Runde %d/%d", lap, m_world.m_laps ), top.x + 170 * k, top.y + 44 * k, 28, ui::Gold );
        ui::text( clock( m_world.m_time - me.m_lapStart ), top.x + 170 * k, top.y + 80 * k, 26, ui::Ink );
    }
    // Bottom: armour, ammunition, the gear; the speed on the outer side.
    Rectangle bl = { area.x + ( left ? 20 * k : 20 * k ), area.height - 140 * k, 400 * k, 120 * k };
    ui::panel( bl, 0.6f );
    float hp = me.m_maxHp > 0 ? me.m_hp / me.m_maxHp : 0;
    ui::text( T( "Panzerung" ), bl.x + 14 * k, bl.y + 10 * k, 22, ui::Dim );
    ui::bar( { bl.x + 140 * k, bl.y + 14 * k, 240 * k, 18 * k }, hp, hp < 0.25f ? ui::Warn : hp < 0.5f ? ui::Gold : ui::Good );
    bool flame = me.m_gun->m_heat > 0;
    ui::text( flame ? T( "Hitze" ) : T( "Munition" ), bl.x + 14 * k, bl.y + 42 * k, 22, ui::Dim );
    ui::bar( { bl.x + 140 * k, bl.y + 46 * k, 240 * k, 18 * k },
             flame ? me.m_heat : me.m_maxAmmo > 0 ? me.m_ammo / me.m_maxAmmo : 0, flame && me.m_heat > 0.8f ? ui::Warn : ui::Gold );
    ui::text( tf( "%s %d  ·  %s %d  ·  Lachgas %d", T( RearNames[me.m_rearSel] ), me.m_rear[me.m_rearSel], T( FrontNames[me.m_frontSel] ),
                  me.m_front[me.m_frontSel], me.m_nitro ),
              bl.x + 14 * k, bl.y + 80 * k, 22, ui::Ink );
    float kmh = len( me.m_vel ) * 3.6f;
    ui::text( TextFormat( "%d", (int)kmh ), area.x + area.width - 70 * k, area.height - 120 * k, 72, ui::Ink, ui::AlignE::RIGHT );
    ui::text( "km/h", area.x + area.width - 20 * k, area.height - 70 * k, 22, ui::Dim, ui::AlignE::RIGHT );
    // Finished or wrecked: a word over the half.
    if ( me.m_finished || me.m_wrecked || me.m_collected )
    {
        std::string s = me.m_wrecked ? std::string( T( "VERSCHROTTET" ) ) : me.m_collected ? std::string( T( "ABGEHOLT" ) ) : me.m_place == 1 ? std::string( T( "SIEG!" ) ) : tf( "ZIEL  ·  Platz %d", me.m_place );
        ui::text( s, area.x + area.width * 0.5f, area.height * 0.42f, 64, { 240, 60, 40, 230 }, ui::AlignE::CENTER );
    }
}

void App::miniMap( Rectangle box )
{
    float k = ui::k();
    float size = box.width;
    ui::panel( box, 0.85f );
    Rectangle b = m_track.m_bounds;
    float     sc = std::min( ( size - 30 * k ) / b.width, ( box.height - 30 * k ) / b.height );
    float     ox = box.x + ( size - b.width * sc ) * 0.5f, oy = box.y + ( box.height - b.height * sc ) * 0.5f;
    auto      P = [&]( Vector2 p ) { return Vector2{ ox + ( p.x - b.x ) * sc, oy + ( p.y - b.y ) * sc }; };
    int       ns = (int)m_track.m_s.size();
    for ( int i = 0; i < ns; i += 2 )
    {
        const TrackSample &a = m_track.m_s[i], &c = m_track.m_s[( i + 2 ) % ns];
        DrawLineEx( P( a.m_pos ), P( c.m_pos ), std::max( 3.0f, a.m_half * 2 * sc ), { 200, 190, 178, 235 } );
    }
    for ( const Shortcut &c : m_track.m_cuts )
        for ( size_t i = 0; i + 2 < c.m_p.size(); i += m_world.cutShut( 0 ) ? 4 : 2 )   // dashed as long as its gate stands
            DrawLineEx( P( c.m_p[i] ), P( c.m_p[i + 2] ), std::max( 1.5f, c.m_half * sc ), { 226, 180, 40, 220 } );
    DrawCircleV( P( m_track.m_s[0].m_pos ), 4 * k, WHITE );
    for ( size_t i = 0; i < m_world.m_cars.size(); ++i )
    {
        const Car &c = m_world.m_cars[i];
        if ( c.m_wrecked || c.m_gone ) continue;
        bool  human = (int)i == m_player || (int)i == m_player2;
        float r = human ? 7 * k : 5 * k;
        DrawCircleV( P( c.m_pos ), r + 1.5f * k, BLACK );
        DrawCircleV( P( c.m_pos ), r, (int)i == m_player ? ui::Gold : (int)i == m_player2 ? ui::Accent : c.m_setup.m_paint.m_c[0] );
    }
    float fy = box.y + box.height + 12 * k;
    for ( auto &f : m_feed )
    {
        ui::text( f.first, box.x + size * 0.5f, fy, 22, { 230, 200, 180, (unsigned char)( 255 * std::min( 1.0f, f.second ) ) }, ui::AlignE::CENTER );
        fy += 28 * k;
    }
}

void App::gunSight()
{
    // The gunner's cross: where the gun on the roof points; red brackets round what it is on.
    const Car &c = m_world.m_cars[(size_t)m_player];
    if ( !c.m_setup.m_gunner || c.m_wrecked || m_world.m_phase == World::PhaseE::DONE ) return;
    float sx = (float)GetScreenWidth() / std::max( 1, m_view.m_w ), sy = (float)GetScreenHeight() / std::max( 1, m_view.m_h ), k = ui::k();
    auto  on = [&]( Vector2 p, float y ) {
        Vector2 q = m_view.project( { p.x, y, p.y } );
        return Vector2{ q.x * sx, q.y * sy };
    };
    if ( c.m_setup.m_gunner == 1 )
    {
        Vector2 from = sub( c.m_pos, mul( c.fwd(), c.roof().z ) ), way = headingDir( c.m_turret );
        for ( int n = 0; n < 5; ++n ) DrawCircleV( on( add( from, mul( way, 5.0f + 3.0f * n ) ), 1.4f ), 2.5f * k, Fade( ui::Gold, 0.25f + 0.1f * n ) );
        Vector2 p = on( add( from, mul( way, 21.0f ) ), 1.4f );
        float   r = 15 * k, th = 3 * k;
        Color   col = c.m_gunLock >= 0 ? ui::Warn : ui::Gold;
        DrawRing( p, r - th, r, 0, 360, 32, col );
        for ( int q = 0; q < 4; ++q )
        {
            Vector2 d = headingDir( q * Pi * 0.5f );
            DrawLineEx( add( p, mul( d, r * 0.55f ) ), add( p, mul( d, r * 1.55f ) ), th, col );
        }
    }
    if ( c.m_gunLock >= 0 && c.m_gunLock < (int)m_world.m_cars.size() )
    {
        const Car &o = m_world.m_cars[(size_t)c.m_gunLock];
        Vector2    p = on( o.m_pos, 0.8f );
        float      half = std::fabs( on( add( o.m_pos, { o.m_len * 0.62f, 0 } ), 0.8f ).x - p.x ), arm = half * 0.45f, th = 3 * k;
        for ( int a : { -1, 1 } )
            for ( int b : { -1, 1 } )
            {
                Vector2 e = { p.x + a * half, p.y + b * half };
                DrawLineEx( e, { e.x - a * arm, e.y }, th, ui::Warn );
                DrawLineEx( e, { e.x, e.y - b * arm }, th, ui::Warn );
            }
    }
}

void App::raceHudPanels()
{
    gunSight();
    float      k = ui::k();
    int        W = GetScreenWidth(), H = GetScreenHeight();
    const Car &me = m_world.m_cars[m_player];
    int        n = (int)m_world.m_cars.size();
    // Top left: place, lap, time.
    Rectangle top = { 24 * k, 20 * k, 420 * k, 150 * k };
    ui::panel( top, 0.6f );
    if ( m_mode == ModeE::DERBY )
    {
        int alive = 0;
        for ( const Car &c : m_world.m_cars ) alive += c.m_wrecked ? 0 : 1;
        ui::text( tf( "Noch %d", alive ), top.x + 20 * k, top.y + 10 * k, 64, ui::Ink );
        ui::text( T( "Der Letzte, der fährt, gewinnt" ), top.x + 20 * k, top.y + 90 * k, 24, ui::Dim );
    }
    else if ( m_mode == ModeE::CORTEGE ) processionHud( m_player, top, false );
    else
    {
        ui::text( m_tutorialOn ? T( "Probefahrt" ) : m_mode == ModeE::TRIAL ? T( "Zeitfahren" )
                  : m_mode == ModeE::HEIST ? tf( "Säcke: %d", me.m_loot ) : tf( "%d/%d", me.m_place, stillIn( m_world, n ) ), top.x + 20 * k,
                  top.y + 6 * k, m_mode == ModeE::TRIAL || m_mode == ModeE::HEIST ? 44 : 72, ui::Ink );
        int lap = std::clamp( me.m_lap + 1, 1, m_world.m_laps );
        ui::text( tf( "Runde %d/%d", lap, m_world.m_laps ), top.x + 220 * k, top.y + 16 * k, 32, ui::Gold );
        ui::text( clock( m_world.m_time - me.m_lapStart ), top.x + 220 * k, top.y + 56 * k, 30, ui::Ink );
        if ( m_mode == ModeE::HEIST && m_world.m_truck >= 0 )
        {
            // How much armour the money still has round it.
            const Car &t = m_world.m_cars[m_world.m_truck];
            if ( t.m_wrecked )
                ui::text( tf( "Noch %d Säcke auf der Straße", m_world.lootLeft() ), top.x + 20 * k, top.y + 104 * k, 26, ui::Gold );
            else
            {
                ui::text( T( "Sterbekasse" ), top.x + 20 * k, top.y + 104 * k, 24, ui::Dim );
                ui::bar( { top.x + 170 * k, top.y + 108 * k, 230 * k, 18 * k }, t.m_hp / std::max( 1.0f, t.m_maxHp ), ui::Warn );
            }
        }
        else if ( m_mode == ModeE::LAST )
        {
            bool last = me.racing() && m_world.m_time > 6.0f && me.m_place == stillIn( m_world, n );
            ui::text( last ? T( "LETZTER! Überhole jemanden bis zur Linie" ) : T( "Der Letzte wird abgeholt" ), top.x + 20 * k, top.y + 104 * k, 22,
                      last ? Fade( ui::Warn, 0.65f + 0.35f * std::sin( m_time * 9.0f ) ) : ui::Dim );
        }
        else if ( m_daily )
        {
            float gap = ghostGap();
            if ( m_ghost.empty() || m_ghostWayRec.empty() ) ui::text( T( twistName( dayRace( m_daily ).m_twist ) ), top.x + 20 * k, top.y + 104 * k, 26, ui::Dim );
            else ui::text( tf( gap >= 0 ? T( "Geist: %.1f s hinter dir" ) : T( "Geist: %.1f s voraus" ), std::fabs( gap ) ), top.x + 20 * k, top.y + 104 * k, 26, gap >= 0 ? ui::Good : ui::Warn );
        }
        else
            ui::text( T( "Beste " ) + clock( me.m_bestLap ), top.x + 20 * k, top.y + 104 * k, 26, ui::Dim );
    }
    // The field under it.
    std::vector<int> order = m_world.order();
    float            y = top.y + top.height + 10 * k;
    for ( size_t p = 0; p < order.size() && p < 8; ++p )
    {
        const Car &c = m_world.m_cars[order[p]];
        bool       isMe = order[p] == m_player;
        if ( order[p] == m_world.m_truck ) continue;
        Color      col = c.m_wrecked || c.m_collected ? Color{ 110, 90, 90, 255 } : isMe ? ui::Gold : ui::Ink;
        DrawRectangle( (int)( 24 * k ), (int)y, (int)( 8 * k ), (int)( 26 * k ), m_mode == ModeE::CORTEGE ? sideColor( c.m_setup.m_team ) : c.m_setup.m_paint.m_c[0] );
        std::string name = ( m_mode == ModeE::CORTEGE ? std::string() : std::to_string( p + 1 ) + "  " ) + c.m_setup.m_driver + ( c.m_wrecked ? "  †" : c.m_collected ? "  \xE2\x86\x91" : m_mode == ModeE::HEIST ? "  ·  " + std::to_string( c.m_loot ) : std::string() );
        ui::text( name, 40 * k, y, 24, col );
        y += 30 * k;
    }
    // Bottom left: armour, gun, gear.
    Rectangle bl = { 24 * k, H - 200 * k, 520 * k, 176 * k };
    ui::panel( bl, 0.6f );
    float hp = me.m_maxHp > 0 ? me.m_hp / me.m_maxHp : 0;
    ui::text( T( "Panzerung" ), bl.x + 18 * k, bl.y + 12 * k, 24, ui::Dim );
    ui::bar( { bl.x + 150 * k, bl.y + 16 * k, 350 * k, 22 * k }, hp, hp < 0.25f ? ui::Warn : hp < 0.5f ? ui::Gold : ui::Good );
    bool flame = me.m_gun->m_heat > 0;
    ui::text( flame ? T( "Hitze" ) : T( "Munition" ), bl.x + 18 * k, bl.y + 48 * k, 24, ui::Dim );
    if ( flame )
        ui::bar( { bl.x + 150 * k, bl.y + 52 * k, 350 * k, 22 * k }, me.m_heat, me.m_heat > 0.8f ? ui::Warn : ui::Gold );
    else
        ui::bar( { bl.x + 150 * k, bl.y + 52 * k, 350 * k, 22 * k }, me.m_maxAmmo > 0 ? me.m_ammo / me.m_maxAmmo : 0, ui::Gold );
    int rearTotal = 0, frontTotal = 0;
    for ( int f : me.m_front ) frontTotal += f;
    for ( int r = 0; r < (int)RearE::COUNT; ++r ) rearTotal += me.m_rear[r];
    std::string rear = rearTotal > 0 ? tf( "%s %d", T( RearNames[me.m_rearSel] ), me.m_rear[me.m_rearSel] ) : T( "Heck leer" );
    ui::text( rear, bl.x + 18 * k, bl.y + 88 * k, 30, rearTotal > 0 ? ui::Ink : ui::Dim );
    ui::text( frontTotal > 0 ? tf( "%s %d", T( FrontNames[me.m_frontSel] ), me.m_front[me.m_frontSel] ) : T( "Bug leer" ), bl.x + 18 * k,
              bl.y + 128 * k, 28, frontTotal > 0 ? ui::Ink : ui::Dim );
    if ( me.m_bomb > 0 )
    {
        // Somebody sent flowers: what to do about it.
        float a = 0.6f + 0.4f * std::sin( m_time * 16.0f );
        ui::text( T( "KRANZ AUF DEM DACH! Weitergeben: jemanden rammen" ), W * 0.5f, H * 0.24f, 40, Fade( ui::Warn, a ), ui::AlignE::CENTER );
    }
    ui::text( tf( "Lachgas %d", me.m_nitro ), bl.x + 270 * k, bl.y + 128 * k, 28, me.m_nitroTime > 0 ? ui::Accent : me.m_nitro > 0 ? ui::Ink : ui::Dim );
    // Bottom right: the speed.
    float kmh = len( me.m_vel ) * 3.6f;
    ui::text( TextFormat( "%d", (int)kmh ), W - 140 * k, H - 150 * k, 96, ui::Ink, ui::AlignE::RIGHT );
    ui::text( "km/h", W - 40 * k, H - 90 * k, 28, ui::Dim, ui::AlignE::RIGHT );
    applauseHud();
    // Top right: the map.
    {
        float     size = 270 * k;
        Rectangle box = { W - size - 24 * k, 20 * k, size, size };
        ui::panel( box, 0.55f );
        Rectangle b = m_track.m_bounds;
        float     sc = std::min( ( size - 30 * k ) / b.width, ( size - 30 * k ) / b.height );
        float     ox = box.x + ( size - b.width * sc ) * 0.5f, oy = box.y + ( size - b.height * sc ) * 0.5f;
        auto      P = [&]( Vector2 p ) { return Vector2{ ox + ( p.x - b.x ) * sc, oy + ( p.y - b.y ) * sc }; };
        int       ns = (int)m_track.m_s.size();
        for ( int i = 0; i < ns; i += 2 )
        {
            const TrackSample &a = m_track.m_s[i], &c = m_track.m_s[( i + 2 ) % ns];
            DrawLineEx( P( a.m_pos ), P( c.m_pos ), std::max( 2.0f, a.m_half * 2 * sc ), { 150, 140, 130, 200 } );
        }
        for ( const Shortcut &c : m_track.m_cuts )   // the side way
            for ( size_t i = 0; i + 2 < c.m_p.size(); i += m_world.cutShut( 0 ) ? 4 : 2 )
                DrawLineEx( P( c.m_p[i] ), P( c.m_p[i + 2] ), std::max( 1.5f, c.m_half * sc ), { 226, 180, 40, 200 } );
        Vector2 s0 = P( m_track.m_s[0].m_pos );
        DrawCircleV( s0, 4 * k, WHITE );
        for ( size_t i = 0; i < m_world.m_cars.size(); ++i )
        {
            const Car &c = m_world.m_cars[i];
            if ( c.m_wrecked ) continue;
            float r = (int)i == m_player ? 7 * k : 5 * k;
            if ( (int)i == m_jobCar ) DrawCircleLinesV( P( c.m_pos ), r + 5 * k, std::fmod( m_time, 0.6f ) < 0.3f ? ui::Warn : ui::Gold );
            DrawCircleV( P( c.m_pos ), r + 1.5f * k, BLACK );
            DrawCircleV( P( c.m_pos ), r, (int)i == m_player ? ui::Gold : c.m_setup.m_paint.m_c[0] );
        }
        // The feed under the map.
        float fy = box.y + size + 14 * k;
        for ( auto &f : m_feed )
        {
            ui::text( f.first, box.x + size, fy, 24, { 230, 200, 180, (unsigned char)( 255 * std::min( 1.0f, f.second ) ) }, ui::AlignE::RIGHT );
            fy += 30 * k;
        }
    }
    if ( !m_tutorialOn ) jobHud();
    tutorialHud();
    schoolHud();
    // The middle: countdown, laps, wreck.
    if ( m_centerTime > 0 && !m_center.empty() )
    {
        float a = std::min( 1.0f, m_centerTime * 2.0f );
        ui::text( m_center, W * 0.5f, H * 0.3f, 110, { 240, 60, 40, (unsigned char)( 255 * a ) }, ui::AlignE::CENTER );
    }
    // The messages in the middle (the pace notes, the shouts) keep out of the car's way: under the panels at the top,
    // or at the bottom while the car drives high on the screen (heading down the screen, the camera leads it up there).
    // They fade out and in when they change sides.
    {
        Vector2 cp = m_view.project( { me.m_pos.x, 0.0f, me.m_pos.y } );
        float   cy = cp.y / std::max( 1, m_view.m_h );
        bool    low = m_hudLow ? cy < 0.5f : cy < 0.36f;
        if ( low != m_hudLow )
        {
            m_hudFade -= GetFrameTime() * 6.0f;
            if ( m_hudFade <= 0.0f ) m_hudLow = low;
        }
        else
            m_hudFade = std::min( 1.0f, m_hudFade + GetFrameTime() * 6.0f );
    }
    float fade = clampf( m_hudFade, 0, 1 );
    float panels = m_tutorialOn ? 162 * k : m_schoolOn ? 156 * k : m_inCareer && m_offer.m_job != JobE::NONE ? 112 * k : 20 * k;
    float bottom = H - 212 * k;   // above the panels at the bottom (the armour reaches up to H - 200)
    float notes = paceNotes( m_hudLow ? bottom : panels, m_hudLow, fade );
    // Shouts.
    float by = m_hudLow ? bottom - ( notes > 0 ? notes + 12 * k : 0.0f ) - 80 * k
                        : std::max( 190 * k, panels + notes + 12 * k );
    for ( const Bubble &b : m_bubbles )
    {
        float     a = std::min( 1.0f, b.m_time * 2.0f ) * fade;
        float     w = std::max( ui::width( b.m_text, 28 ), ui::width( b.m_who, 22 ) ) + 40 * k;
        Rectangle r = { W * 0.5f - w * 0.5f, by, w, 80 * k };
        DrawRectangleRec( r, { 10, 6, 8, (unsigned char)( 190 * a ) } );
        DrawRectangleRec( { r.x, r.y, 6 * k, r.height }, faded( b.m_color, a ) );
        ui::text( b.m_who, r.x + 20 * k, r.y + 6 * k, 22, { ui::Gold.r, ui::Gold.g, ui::Gold.b, (unsigned char)( 255 * a ) } );
        ui::text( quote( b.m_text ), r.x + 20 * k, r.y + 36 * k, 28, { 240, 236, 226, (unsigned char)( 255 * a ) } );
        by += ( m_hudLow ? -92.0f : 92.0f ) * k;
    }
    // Stuck against a wall, or the wrong way round: the key that puts the car back on the track.
    if ( m_stuckTime > 2.5f && me.racing() && m_world.m_phase == World::PhaseE::RACE )
    {
        std::string key = m_in.label( ActE::RESET, m_in.padUsed() );
        std::string s = tf( "Festgefahren? %s: zurück auf die Strecke", key.c_str() );
        float       w = ui::width( s, 30 ) + 50 * k, a = clampf( ( m_stuckTime - 2.5f ) * 3.0f, 0, 1 );
        Rectangle   r = { W * 0.5f - w * 0.5f, H * 0.68f, w, 54 * k };
        DrawRectangleRec( r, { 10, 6, 8, (unsigned char)( 200 * a ) } );
        DrawRectangleRec( { r.x, r.y, 6 * k, r.height }, faded( ui::Gold, a ) );
        ui::text( s, W * 0.5f, r.y + 10 * k, 30, faded( ui::Ink, a ), ui::AlignE::CENTER );
    }
    // The announcer.
    if ( m_announceTime > 0 && !m_announce.empty() )
    {
        float a = std::min( 1.0f, m_announceTime );
        float w = ui::width( m_announce, 28 ) + 60 * k;
        DrawRectangle( (int)( W * 0.5f - w * 0.5f ), (int)( H - 90 * k ), (int)w, (int)( 50 * k ), { 0, 0, 0, (unsigned char)( 150 * a ) } );
        ui::text( m_announce, W * 0.5f, H - 82 * k, 28, { ui::Gold.r, ui::Gold.g, ui::Gold.b, (unsigned char)( 255 * a ) }, ui::AlignE::CENTER );
    }
}

void App::applauseHud()
{
    // Over the speed: the slipstream, the applause waiting (in a career the money it is worth now) and the last tricks.
    float      k = ui::k(), right = GetScreenWidth() - 40 * k, y = GetScreenHeight() - 176 * k;
    const Car &me = m_world.m_cars[m_player];
    if ( m_mode == ModeE::TRIAL || m_tutorialOn ) return;
    m_potShown += ( me.m_pot - m_potShown ) * std::min( 1.0f, GetFrameTime() * 6.0f );
    if ( me.m_pot <= 0.0f ) m_potShown = 0.0f;
    if ( m_potShown > 1.0f )
    {
        std::string s = m_inCareer ? tf( "Applaus %s", formatMoney( applausePay( m_offer.m_purse, m_potShown ) ).c_str() )
                                   : tf( "Applaus %d", (int)std::lround( m_potShown ) );
        ui::text( s, right, y, 30, ui::Gold, ui::AlignE::RIGHT );
        // The chain: how long the next trick may still take to count more.
        if ( me.m_chainTime > 0 )
        {
            float w = 150 * k * clampf( me.m_chainTime / 6.0f, 0, 1 );
            DrawRectangleRec( { right - w, y + 38 * k, w, 4 * k }, faded( ui::Gold, 0.8f ) );
        }
        y -= 40 * k;
    }
    if ( me.m_draft > 0.35f && me.racing() )
    {
        ui::text( T( "WINDSCHATTEN" ), right, y, 26, faded( ui::Accent, clampf( ( me.m_draft - 0.35f ) * 3.0f, 0, 1 ) ), ui::AlignE::RIGHT );
        y -= 36 * k;
    }
    for ( size_t i = m_tricks.size(); i-- > 0; )
    {
        const Trick &t = m_tricks[i];
        ui::text( t.m_text, right, y, 26, faded( t.m_color, std::min( 1.0f, t.m_time * 2.0f ) ), ui::AlignE::RIGHT );
        y -= 32 * k;
    }
}

void App::findBends()
{
    // The bends for the pace notes (docs/DESIGN.md "Pace notes"): where the centre line bends one way, its turn, and
    // the racing line's tightest radius in it (the speed it allows). None in an arena.
    m_bends.clear();
    const std::vector<TrackSample> &S = m_track.m_s;
    int                             n = (int)S.size();
    if ( m_mode == ModeE::DERBY || m_track.m_arena || n < 20 ) return;
    // Which way it bends where it bends at all (a radius under 250 m), the curvature smoothed over 14 m.
    std::vector<int> side( (size_t)n, 0 );
    for ( int i = 0; i < n; ++i )
    {
        float k = 0;
        for ( int j = -3; j <= 3; ++j ) k += S[( i + j + n ) % n].m_curv;
        k /= 7.0f;
        side[i] = k > 1.0f / 250.0f ? 1 : k < -1.0f / 250.0f ? -1 : 0;
    }
    // A short straight between two arcs the same way (a bend that tightens again) belongs to the bend.
    for ( int i = 0; i < n; ++i )
    {
        if ( side[i] == 0 || side[( i + 1 ) % n] != 0 ) continue;
        int j = 1;
        while ( j <= 7 && side[( i + j ) % n] == 0 ) ++j;
        if ( j <= 7 && side[( i + j ) % n] == side[i] )
            for ( int g = 1; g < j; ++g ) side[( i + g ) % n] = side[i];
    }
    // The bends, read from a straight so that none is cut in two at the start line.
    int first = 0;
    while ( first < n && side[first] != 0 ) ++first;
    if ( first == n ) return;   // one endless bend: nothing to announce
    for ( int m = 0; m < n; )
    {
        int i0 = ( first + m ) % n;
        if ( side[i0] == 0 )
        {
            ++m;
            continue;
        }
        int count = 0;
        while ( m + count < n && side[( i0 + count ) % n] == side[i0] ) ++count;
        m += count;
        float turn = 0, curv = 0;
        for ( int j = 0; j < count; ++j ) turn += S[( i0 + j ) % n].m_curv * m_track.m_step;
        for ( int j = -6; j < count + 6; ++j ) curv = std::max( curv, S[( ( i0 + j ) % n + n ) % n].m_lineCurv );
        if ( std::fabs( turn ) < 15.0f * Deg && curv < 1.0f / 40.0f ) continue;   // a kink
        Bend b;
        b.m_s0 = S[i0].m_s;
        b.m_s1 = S[( i0 + count - 1 ) % n].m_s;
        b.m_turn = turn;
        b.m_radius = curv > 1e-4f ? 1.0f / curv : 1e4f;
        b.m_head = headingOf( S[i0].m_dir );
        b.m_grade = b.m_radius < 22.0f ? 4 : b.m_radius < 40.0f ? 3 : b.m_radius < 75.0f ? 2 : 1;
        m_bends.push_back( b );
    }
}

float App::paceNotes( float y, bool low, float alpha )
{
    // The next bend and the one after it, when it follows close, as arrows: their shape seen from above (north up,
    // like the picture), how sharp (the colour and one to four marks) and how far.
    if ( !m_set.m_paceNotes || m_bends.empty() || m_world.m_phase == World::PhaseE::DONE ) return 0.0f;
    const Car &me = m_world.m_cars[m_player];
    if ( !me.racing() || me.m_wrongWay > 0.0f ) return 0.0f;
    float look = std::max( 140.0f, len( me.m_vel ) * 4.5f );
    const Bend *next[2] = { nullptr, nullptr };
    float       dist[2] = { 1e9f, 1e9f };
    for ( const Bend &b : m_bends )
    {
        // Bends this car takes flat out are left out (its tyres' side grip on asphalt).
        if ( std::sqrt( sideGrip( me ) * b.m_radius ) >= me.m_top * 0.97f ) continue;
        float d = m_track.wrap( b.m_s0 - me.m_s );
        if ( d < dist[0] )
        {
            next[1] = next[0];
            dist[1] = dist[0];
            next[0] = &b;
            dist[0] = d;
        }
        else if ( d < dist[1] )
        {
            next[1] = &b;
            dist[1] = d;
        }
    }
    if ( !next[0] || dist[0] > look ) return 0.0f;
    // The second only when it comes right after the first (rally notes: "into").
    float into = dist[1] - m_track.wrap( next[0]->m_s1 - me.m_s );
    int   shown = next[1] && into < 60.0f && dist[1] < look + 60.0f ? 2 : 1;
    float k = ui::k(), pad = 10 * k, gap = 16 * k;
    float icon[2] = { 86 * k, 64 * k }, col[2] = { 92 * k, 80 * k };
    float w = pad * 2 + icon[0] + col[0] + ( shown > 1 ? gap + icon[1] + col[1] : 0.0f ), h = icon[0] + pad * 2;
    Rectangle r = { GetScreenWidth() * 0.5f - w * 0.5f, low ? y - h : y, w, h };
    // Fading in as it comes into view.
    float a = alpha * clampf( ( look - dist[0] ) / 25.0f + 0.35f, 0, 1 );
    DrawRectangleRec( r, { 10, 6, 8, (unsigned char)( 200 * a ) } );
    float x = r.x + pad;
    for ( int i = 0; i < shown; ++i )
    {
        const Bend &b = *next[i];
        Color       c = b.m_grade <= 1 ? ui::Good : b.m_grade == 2 ? ui::Gold
                      : b.m_grade == 3 ? mixColor( ui::Gold, ui::Warn, 0.55f ) : ui::Warn;
        float       f = a * ( i == 0 ? 1.0f : 0.8f );
        Color       off = { 70, 64, 60, (unsigned char)( 200 * f ) };
        float       s = icon[i], top = r.y + ( h - s ) * 0.5f, mid = top + s * 0.5f;
        drawBend( { x, top, s, s }, b.m_head, b.m_turn, faded( c, f ), ( i == 0 ? 7.0f : 5.5f ) * k );
        x += s + 8 * k;
        int m = std::max( 10, (int)std::lround( dist[i] / 10.0f ) * 10 );
        ui::text( TextFormat( "%d m", m ), x, mid - ( i == 0 ? 30 : 24 ) * k, i == 0 ? 32 : 26, faded( ui::Ink, f ) );
        ui::pips( x, mid + 8 * k, b.m_grade, 4, i == 0 ? 10 : 8, faded( c, f ), off );
        x += col[i] - 8 * k + gap;
    }
    return h;
}

void App::startPhoto()
{
    m_photoOn = true;
    m_photoBare = false;
    m_photoFlash = 0.0f;
    m_photoFile.clear();
    const Car &me = m_world.m_cars[m_player];
    m_photoCam = View();
    m_photoCam.m_free = true;
    m_photoCam.m_focus = me.m_tow >= 0 ? me.m_towAt : me.m_pos;
    m_photoCam.m_height = 34.0f;
    m_photoCam.m_tilt = 55.0f;
    m_view.m_guide.clear();   // the racing line is not part of the picture
    m_in.consumed();
}

void App::photoMode( float dt )
{
    // The race stands still; the camera goes where one likes. Keys: WASD or the arrows move, Q/E turn, R/F tilt, the
    // plus and minus keys or the wheel zoom; pad: the left stick moves, the right one turns and tilts, the triggers zoom.
    float k = ui::k(), mx = 0, my = 0, turn = 0, tilt = 0, zoom = 0;
    auto  key = []( int a, int b ) { return IsKeyDown( a ) || ( b && IsKeyDown( b ) ) ? 1.0f : 0.0f; };
    if ( !m_in.scripted() )
    {
        mx = key( KEY_D, KEY_RIGHT ) - key( KEY_A, KEY_LEFT );
        my = key( KEY_W, KEY_UP ) - key( KEY_S, KEY_DOWN );
        turn = key( KEY_E, 0 ) - key( KEY_Q, 0 );
        tilt = key( KEY_R, KEY_PAGE_UP ) - key( KEY_F, KEY_PAGE_DOWN );
        zoom = key( KEY_KP_SUBTRACT, KEY_MINUS ) - key( KEY_KP_ADD, KEY_EQUAL ) - GetMouseWheelMove() * 6.0f;
        for ( int p = 0; p < 4; ++p )
        {
            if ( !IsGamepadAvailable( p ) ) continue;
            auto axis = [p]( int a ) {
                float v = GetGamepadAxisMovement( p, a );
                return std::fabs( v ) < 0.18f ? 0.0f : v;
            };
            mx += axis( GAMEPAD_AXIS_LEFT_X );
            my -= axis( GAMEPAD_AXIS_LEFT_Y );
            turn += axis( GAMEPAD_AXIS_RIGHT_X );
            tilt -= axis( GAMEPAD_AXIS_RIGHT_Y );
            zoom += ( GetGamepadAxisMovement( p, GAMEPAD_AXIS_LEFT_TRIGGER ) - GetGamepadAxisMovement( p, GAMEPAD_AXIS_RIGHT_TRIGGER ) ) * 0.5f;
        }
    }
    View &c = m_photoCam;
    c.m_yaw = wrapRad( c.m_yaw + clampf( turn, -1, 1 ) * 1.3f * dt );
    c.m_tilt = clampf( c.m_tilt + clampf( tilt, -1, 1 ) * 32.0f * dt, 42.0f, 89.0f );
    c.m_height = clampf( c.m_height * std::exp( clampf( zoom, -8, 8 ) * 1.1f * dt ), 13.0f, 130.0f );
    Vector2 way = headingDir( c.m_yaw ), side = perp( way );
    if ( dot( side, headingDir( c.m_yaw + Pi * 0.5f ) ) < 0 ) side = mul( side, -1.0f );
    float speed = c.m_height * 0.9f * dt;
    c.m_focus = add( c.m_focus, add( mul( way, clampf( my, -1, 1 ) * speed ), mul( side, clampf( mx, -1, 1 ) * speed ) ) );
    Rectangle b = m_track.m_bounds;
    c.m_focus = { clampf( c.m_focus.x, b.x - 25, b.x + b.width + 25 ), clampf( c.m_focus.y, b.y - 25, b.y + b.height + 25 ) };
    bool pad3 = false, pad4 = false;
    for ( int p = 0; p < 4; ++p )
    {
        pad3 = pad3 || IsGamepadButtonPressed( p, GAMEPAD_BUTTON_RIGHT_FACE_LEFT );
        pad4 = pad4 || IsGamepadButtonPressed( p, GAMEPAD_BUTTON_RIGHT_FACE_UP );
    }
    if ( IsKeyPressed( KEY_M ) || pad3 ) m_view.m_miniature = !m_view.m_miniature;
    if ( IsKeyPressed( KEY_H ) || pad4 ) m_photoBare = !m_photoBare;
    float hurt = m_view.m_hurt;
    m_view.m_hurt = 0.0f;
    m_view.render( m_world, c );
    m_view.m_hurt = hurt;
    const Texture2D &t = m_view.texture();
    DrawTexturePro( t, { 0, 0, (float)t.width, (float)-t.height }, { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() }, { 0, 0 }, 0, WHITE );
    if ( m_in.accept() )
    {
        // The picture as the renderer made it, without the display over it.
        Image img = LoadImageFromTexture( t );
        if ( img.data )
        {
            ImageFlipVertical( &img );
            ImageFormat( &img, PIXELFORMAT_UNCOMPRESSED_R8G8B8 );
            std::string dir = userDir() + "photos/";
            MakeDirectory( dir.c_str() );
            char        name[64];
            std::time_t now = std::time( nullptr );
            std::strftime( name, sizeof( name ), "graveprix_%Y%m%d_%H%M%S", std::localtime( &now ) );
            m_photoFile = dir + name + ".png";
            for ( int n = 2; FileExists( m_photoFile.c_str() ); ++n ) m_photoFile = dir + name + "_" + std::to_string( n ) + ".png";
            if ( !ExportImage( img, m_photoFile.c_str() ) ) m_photoFile.clear();
            UnloadImage( img );
        }
        m_photoFlash = 4.0f;
        sound( m_photoFile.empty() ? SfxE::UI_DENY : SfxE::UI_STAMP );
    }
    m_photoFlash = std::max( 0.0f, m_photoFlash - dt );
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    if ( m_photoFlash > 3.75f ) DrawRectangle( 0, 0, (int)W, (int)H, Fade( WHITE, ( m_photoFlash - 3.75f ) * 3.0f ) );
    if ( m_photoFlash > 0 && m_photoFlash < 3.75f )
        ui::text( m_photoFile.empty() ? std::string( T( "Das Foto ließ sich nicht speichern." ) ) : T( "Gespeichert: " ) + m_photoFile, W * 0.5f, 30 * k, 24,
                  Fade( ui::Gold, std::min( 1.0f, m_photoFlash ) ), ui::AlignE::CENTER );
    if ( !m_photoBare )
        hints( m_in.padUsed() ? T( "Stick bewegen   ·   rechter Stick drehen, neigen   ·   LT/RT Zoom   ·   A Foto   ·   X Miniatur   ·   Y Hilfe aus   ·   B zurück" )
                              : T( "WASD bewegen   ·   Q/E drehen   ·   R/F neigen   ·   Mausrad Zoom   ·   Eingabe Foto   ·   M Miniatur   ·   H Hilfe aus   ·   Esc zurück" ) );
    if ( m_in.back() )
    {
        m_photoOn = false;
        m_view.m_miniature = miniatureOn();
        m_pausedAt = m_time;
        m_in.consumed();
        sound( SfxE::UI_BACK );
    }
}

void App::racePause()
{
    float k = ui::k();
    DrawRectangle( 0, 0, GetScreenWidth(), GetScreenHeight(), { 0, 0, 0, 150 } );
    Rectangle r = { GetScreenWidth() * 0.5f - 360 * k, GetScreenHeight() * 0.5f - 255 * k, 720 * k, 510 * k };
    ui::panel( r, 0.92f );
    ui::text( T( "Pause" ), r.x + 40 * k, r.y + 24 * k, 56, ui::Ink );
    bool                     booked = m_inCareer && !m_tutorialOn;
    std::vector<bool>        can = { true, true, true, m_player2 < 0, true };   // the two halves are no picture
    std::vector<std::string> items = { T( "Weiter" ), booked ? T( "Aufgeben (letzter Platz)" ) : T( "Neu starten" ), T( "Optionen" ), T( "Fotomodus" ),
                                       booked ? T( "Aufgeben und Speichern" ) : m_schoolOn ? T( "Zur Fahrschule" ) : T( "Zum Hauptmenü" ) };
    int pick = menu( items, m_pauseSel, { r.x + 50 * k, r.y + 120 * k, r.width - 80 * k, 370 * k }, 40, &can );
    // The key that paused is still down in this frame: it must not unpause at once.
    if ( m_time - m_pausedAt > 0.05f && ( m_in.back() || m_in.pause() ) ) pick = 0;
    if ( pick == 0 )
    {
        m_paused = false;
        m_in.consumed();   // the presses of the pause (Backspace went back) are not the race's
    }
    else if ( pick == 1 )
    {
        if ( m_tutorialOn )
        {
            m_paused = false;
            startTutorial();
        }
        else if ( m_inCareer )
        {
            Car &me = m_world.m_cars[m_player];
            me.m_dist = -1e9f;
            me.m_finished = false;
            m_paused = false;
            endRace();
        }
        else if ( m_schoolOn )
        {
            m_paused = false;
            startSchool( m_schoolEx );   // the gates and the penalties from the start
        }
        else
        {
            m_again = true;
            startRace( m_trackName, m_trackReverse, m_field, m_mode, m_track.m_laps, m_player, m_dayRuns );
        }
    }
    else if ( pick == 2 )
    {
        m_paused = true;
        go( ScreenE::OPTIONS );
    }
    else if ( pick == 3 )
        startPhoto();
    else if ( pick == 4 )
    {
        if ( m_tutorialOn )
        {
            m_paused = false;
            m_world.m_phase = World::PhaseE::DONE;
            endRace();
        }
        else if ( m_inCareer )
        {
            Car &me = m_world.m_cars[m_player];
            me.m_dist = -1e9f;
            m_paused = false;
            endRace();
        }
        else
        {
            m_racing = false;
            m_paused = false;
            m_audio.quiet();
            rumble::stop();
            m_atReady = false;
            if ( m_player2 >= 0 )
            {
                m_player2 = -1;
                splitViews( false );
            }
            if ( m_schoolOn )
            {
                // Out of the driving school: back to its screen, the career (if any) as it was.
                m_schoolOn = false;
                m_inCareer = m_schoolCareer;
                m_audio.music( m_inCareer ? "garage" : "title" );
                go( ScreenE::SCHOOL );
                return;
            }
            m_audio.music( "title" );
            go( ScreenE::TITLE );
        }
    }
}

// ---------------------------------------------------------------------------------------------------- the ghost

std::string App::ghostPath() const
{
    return userDir() + "ghosts/" + ( m_daily ? std::string( "day" ) : m_trackName + ( m_trackReverse ? "_r" : "" ) ) + ".txt";
}

void App::loadGhost()
{
    FILE *f = fopen( ghostPath().c_str(), "r" );
    if ( !f ) return;
    float    t = 0;
    unsigned day = 0;
    bool     ok = fscanf( f, "%f", &t ) == 1;
    if ( ok && m_daily ) ok = fscanf( f, "%u", &day ) == 1 && day == m_daily;   // yesterday's ghost drives on another track
    if ( ok )
    {
        m_ghostTime = t;
        Vector3 v;
        float   way = 0;
        while ( fscanf( f, "%f %f %f", &v.x, &v.y, &v.z ) == 3 && ( !m_daily || fscanf( f, "%f", &way ) == 1 ) )
        {
            m_ghost.push_back( v );
            if ( m_daily ) m_ghostWay.push_back( way );
        }
    }
    fclose( f );
}

void App::saveGhost()
{
    std::error_code ec;
    std::filesystem::create_directories( userDir() + "ghosts", ec );
    std::string path = ghostPath();
    FILE       *f = beginWrite( path );
    if ( !f ) return;
    fprintf( f, "%.3f\n", m_ghostTime );
    if ( m_daily ) fprintf( f, "%u\n", m_daily );
    for ( size_t i = 0; i < m_ghost.size(); ++i )
    {
        const Vector3 &v = m_ghost[i];
        fprintf( f, "%.2f %.2f %.4f", v.x, v.y, v.z );
        if ( m_daily ) fprintf( f, " %.1f", i < m_ghostWay.size() ? m_ghostWay[i] : 0.0f );
        fputc( '\n', f );
    }
    endWrite( f, path );
}

float App::ghostGap() const
{
    // When the ghost was here, against now.
    if ( m_ghostWay.empty() || m_ghostWayRec.empty() ) return 0.0f;
    float  way = m_ghostWayRec.back();
    size_t now = m_ghostWayRec.size(), at = std::min( now, m_ghostWay.size() ) - 1;
    if ( m_ghostWay[at] < way )
        while ( at + 1 < m_ghostWay.size() && m_ghostWay[at] < way ) ++at;
    else
        while ( at > 0 && m_ghostWay[at - 1] >= way ) --at;
    return ( (float)at - (float)( now - 1 ) ) * Dt;
}

void App::dailyPanel()
{
    if ( m_world.m_phase != World::PhaseE::COUNTDOWN || m_flight >= 0 ) return;
    const DailyRace &d = dayRace( m_daily );
    float            k = ui::k(), W = (float)GetScreenWidth(), wide = 960 * k;
    auto             lines = ui::wrap( T( twistRule( d.m_twist ) ), wide - 60 * k, 28 );
    Rectangle        r = { ( W - wide ) * 0.5f, GetScreenHeight() * 0.13f, wide, ( 116 + 34 * (float)lines.size() ) * k };
    ui::panel( r, 0.78f );
    ui::text( tf( T( "Rennen des Tages  ·  %02u.%02u." ), m_daily % 100, m_daily / 100 % 100 ), W * 0.5f, r.y + 12 * k, 24, ui::Dim, ui::AlignE::CENTER );
    ui::text( T( twistName( d.m_twist ) ), W * 0.5f, r.y + 42 * k, 46, ui::Accent, ui::AlignE::CENTER );
    float y = r.y + 100 * k;
    for ( const std::string &l : lines )
    {
        ui::text( l, W * 0.5f, y, 28, ui::Ink, ui::AlignE::CENTER );
        y += 34 * k;
    }
}

void App::dailyList( Rectangle r, uint32_t day, int mark )
{
    float k = ui::k(), y = r.y;
    int   n = 0;
    auto  row = [&]( const std::string &left, const DayRun &d, Color c ) {
        ui::text( left, r.x, y, 26, c );
        ui::text( clock( d.m_time ), r.x + r.width * 0.34f, y, 26, c );
        ui::text( tf( "Platz %d", d.m_place ), r.x + r.width * 0.56f, y, 26, c );
        ui::text( g_data.difficulty( d.m_difficulty ).m_title.get(), r.x + r.width, y, 22, Fade( c, 0.75f ), ui::AlignE::RIGHT );
        y += 34 * k;
    };
    ui::text( T( "Deine Bestenliste von heute" ), r.x, y, 26, ui::Gold );
    y += 38 * k;
    for ( const DayRun &d : m_rec.m_days )
        if ( d.m_day == day && y + 30 * k < r.y + r.height )
        {
            row( tf( "%d.", n + 1 ), d, n == mark ? ui::Accent : ui::Ink );
            ++n;
        }
    if ( n == 0 )
    {
        ui::text( T( "Noch nichts gefahren. Der Leichenschmaus wartet." ), r.x, y, 26, ui::Dim );
        y += 34 * k;
    }
    y += 12 * k;
    bool head = false;
    for ( const DayRun &d : m_rec.m_days )
        if ( d.m_day != day && y + ( head ? 30 : 68 ) * k < r.y + r.height )
        {
            if ( !head )
            {
                ui::text( T( "Frühere Tage" ), r.x, y, 26, ui::Gold );
                y += 38 * k;
                head = true;
            }
            row( tf( "%02u.%02u.%04u", d.m_day % 100, d.m_day / 100 % 100, d.m_day / 10000 ), d, ui::Dim );
        }
}

// ---------------------------------------------------------------------------------------------------- the end

void App::endRace()
{
    m_audio.quiet();
    rumble::stop();
    m_replayClip.clear();
    int p2 = m_player2 >= 0 ? m_player2 : m_splitWas;
    bool split = m_player2 >= 0;
    m_player2 = -1;   // first: applySettings keeps the views split while there is a second player
    m_splitWas = -1;
    if ( split ) splitViews( false );
    if ( m_schoolOn ) schoolFinish();
    const Car  &me = m_world.m_cars[m_player];
    std::string key = m_trackName + ( m_trackReverse ? ":r" : "" );
    if ( me.m_bestLap > 0 && !m_tutorialOn && !m_schoolOn && m_set.m_speed >= 0.999f &&
         ( m_rec.m_bestLap[key] <= 0 || me.m_bestLap < m_rec.m_bestLap[key] ) )
        m_rec.m_bestLap[key] = me.m_bestLap;
    awardsRace();
    if ( m_daily && !m_ghostRec.empty() )
    {
        if ( me.m_finished && !me.m_wrecked && m_set.m_speed >= 0.999f )
            m_dayRank = m_rec.addDay( { m_daily, me.m_finishTime, me.m_place, me.m_wrecks, m_qDiff } );
        // The last attempt drives along in the next one (one given up only while there is no better).
        if ( ( me.m_finished || m_ghost.empty() ) && m_set.m_speed >= 0.999f )
        {
            m_ghost = m_ghostRec;
            m_ghostWay = m_ghostWayRec;
            m_ghostTime = me.m_finished ? me.m_finishTime : 0.0f;
            saveGhost();
        }
    }
    if ( m_inCareer && !m_tutorialOn )
    {
        m_report = m_career.finish( m_offer, m_world, m_player );
        if ( m_report.m_won ) ++m_rec.m_careersWon;
        saveCareer();
        awardsCareer();
    }
    else
    {
        m_report = RaceReport();
        std::vector<int> o = m_world.order();
        for ( size_t p = 0; p < o.size(); ++p )
        {
            if ( o[p] == m_world.m_truck ) continue;
            const Car &c = m_world.m_cars[o[p]];
            ResultLine l;
            l.m_collected = c.m_collected;
            l.m_loot = c.m_loot;
            l.m_name = c.m_setup.m_driver;
            l.m_car = c.m_def ? c.m_def->m_title.get() : c.m_setup.m_car;
            l.m_place = (int)p + 1;
            l.m_wrecked = c.m_wrecked;
            l.m_player = o[p] == m_player || o[p] == p2;
            l.m_time = c.m_finished ? c.m_finishTime : 0.0f;
            l.m_wrecks = c.m_wrecks;
            if ( m_mode == ModeE::CORTEGE )
            {
                // The sides share their places (given up: the others' win).
                l.m_team = c.m_setup.m_team;
                l.m_place = l.m_team == ( m_world.m_teamWon ? m_world.m_teamWon : 2 ) ? 1 : 4;
                l.m_wrecked = false;
                l.m_time = 0;
            }
            if ( l.m_player ) m_report.m_place = l.m_place;
            m_report.m_lines.push_back( l );
        }
        if ( m_report.m_place == 1 && !me.m_wrecked && !m_schoolOn ) ( m_mode == ModeE::DERBY ? m_rec.m_derbyWins : m_rec.m_quickWins )++;
    }
    m_rec.save( userDir() + "records.txt" );
    m_racing = false;
    m_atReady = false;
    m_audio.music( m_schoolOn ? ( m_schoolMedal > 0 ? "win" : "results" ) : m_report.m_place == 1 ? "win" : "results" );
    m_resultsTime = 0.0f;
    go( ScreenE::RESULTS );
}

// ---------------------------------------------------------------------------------------------------- the replay

bool App::startReplay()
{
    if ( !m_set.m_replay || m_schoolOn || m_tutorialOn || m_replayCount < 60 || ( m_test && !m_testReplay ) ) return false;
    // The moment: the player's finish; else the player's wreck; else the winner's finish; in a derby the last wreck.
    size_t Keep = m_replayBuf.size(), first = ( m_replayHead + Keep - m_replayCount ) % Keep;
    auto   at = [&]( size_t i ) -> const World & { return m_replayBuf[( first + i ) % Keep]; };
    long   found = -1;
    int    car = -1;
    int    humans[2] = { m_player, m_player2 };
    for ( int pass = 0; pass < 3 && found < 0; ++pass )
        for ( size_t i = 0; i < m_replayCount; ++i )
            for ( const Event &e : at( i ).m_events )
            {
                bool human = e.m_car == humans[0] || ( humans[1] >= 0 && e.m_car == humans[1] );
                bool hit = pass == 0 ? e.m_type == EvE::FINISH && human
                         : pass == 1 ? ( e.m_type == EvE::WRECK || e.m_type == EvE::COLLECTED ) && human
                                     : ( e.m_type == EvE::FINISH && e.m_kind == 1 ) || ( m_mode == ModeE::DERBY && e.m_type == EvE::WRECK );
                if ( hit && ( found < 0 || pass == 2 ) )
                {
                    found = (long)i;
                    car = e.m_car;
                }
            }
    if ( found < 0 || car < 0 ) return false;
    // Two and a half seconds before it, one and a half after.
    size_t from = (size_t)std::max( 0L, found - 150 ), to = std::min( m_replayCount, (size_t)found + 90 );
    if ( to <= from + 30 ) return false;
    m_replayClip.clear();
    m_replayClip.reserve( to - from );
    for ( size_t i = from; i < to; ++i ) m_replayClip.push_back( at( i ) );
    m_replayMoment = (size_t)found - from;
    m_replayCar = car;
    m_replayAt = 0.0f;
    m_replaySaid = false;
    // Two players: the replay fills the screen.
    if ( m_player2 >= 0 )
    {
        m_splitWas = m_player2;
        m_player2 = -1;
        splitViews( false );
    }
    m_audio.quiet();
    m_replayCam.m_focus = m_replayClip[m_replayMoment].m_cars[(size_t)car].m_pos;
    m_replayCam.m_height = 26.0f;
    return true;
}

void App::replay( float dt )
{
    if ( m_replayClip.empty() )
    {
        endRace();
        return;
    }
    // Slow motion: a step of the race takes nearly three frames. Each step's events once (the effects come again).
    constexpr float Slow = 0.35f;
    size_t          before = (size_t)m_replayAt;
    m_replayAt += dt * 60.0f * Slow;
    size_t now = std::min( (size_t)m_replayAt, m_replayClip.size() - 1 );
    for ( size_t s = before + 1; s <= now; ++s ) m_view.events( m_replayClip[s] );
    m_view.m_cues.clear();   // the birds and the dogs of the replay stay silent
    // Between two steps, so the slow motion glides.
    World &shown = m_replayClip[std::min( now + 1, m_replayClip.size() - 1 )];
    m_blend.forget();
    m_blend.before( m_replayClip[now] );
    m_blend.apply( shown, m_replayAt - (float)now );
    const World &w = shown;
    m_view.update( w, dt * Slow );
    // The cameras at the track: one waiting where the moment happens, one low behind the car, one wide above the line.
    const Car &c = w.m_cars[(size_t)std::clamp( m_replayCar, 0, (int)w.m_cars.size() - 1 )];
    const Car &cm = m_replayClip[m_replayMoment].m_cars[(size_t)std::clamp( m_replayCar, 0, (int)w.m_cars.size() - 1 )];
    long       t = (long)now - (long)m_replayMoment;
    View       want;
    if ( t < -70 )
    {
        // Waiting ahead: the car comes into the picture.
        want.m_focus = add( cm.m_pos, mul( cm.fwd(), -10.0f ) );
        want.m_height = 30.0f;
    }
    else if ( t < 45 )
    {
        want.m_focus = add( c.m_pos, mul( c.m_vel, 0.3f ) );
        want.m_height = 20.0f;
    }
    else
    {
        want.m_focus = add( cm.m_pos, mul( cm.fwd(), 8.0f ) );
        want.m_height = 36.0f + ( t - 45 ) * 0.1f;
    }
    bool cut = ( t == -70 || t == 45 ) && (size_t)m_replayAt != before;
    float glide = cut ? 1.0f : std::min( 1.0f, dt * 3.0f );
    m_replayCam.m_focus = add( m_replayCam.m_focus, mul( sub( want.m_focus, m_replayCam.m_focus ), glide ) );
    m_replayCam.m_height += ( want.m_height - m_replayCam.m_height ) * glide;
    // The moment heard: the crowd for a finish, the crash for a wreck (slowed down too).
    if ( !m_replaySaid && t >= 0 )
    {
        m_replaySaid = true;
        bool wreck = c.m_wrecked;
        m_audio.play( wreck ? SfxE::EXPLOSION_BIG : SfxE::APPLAUSE, 0, 0.7f, wreck ? 0.6f : 0.85f );
        if ( !wreck ) m_audio.play( SfxE::CHEER, 0, 0.6f, 0.8f );
    }
    m_view.render( w, m_replayCam );
    m_blend.restore( shown );
    float            W = (float)GetScreenWidth(), H = (float)GetScreenHeight(), k = ui::k();
    const Texture2D &tex = m_view.texture();
    DrawTexturePro( tex, { 0, 0, (float)tex.width, (float)-tex.height }, { 0, 0, W, H }, { 0, 0 }, 0, WHITE );
    // A television's replay: bars, the word, who it is.
    DrawRectangle( 0, 0, (int)W, (int)( H * 0.08f ), BLACK );
    DrawRectangle( 0, (int)( H * 0.92f ), (int)W, (int)( H * 0.08f ) + 1, BLACK );
    if ( std::fmod( m_time, 1.0f ) < 0.6f ) DrawCircleV( { 50 * k, H * 0.04f }, 11 * k, { 220, 30, 30, 255 } );
    ui::text( T( "WIEDERHOLUNG" ), 74 * k, H * 0.04f - 18 * k, 32, ui::Ink );
    std::string who = c.m_setup.m_driver + ( c.m_wrecked ? std::string( T( "  ·  verschrottet" ) ) : std::string( T( "  ·  im Ziel" ) ) );
    ui::text( who, W - 40 * k, H * 0.04f - 16 * k, 28, ui::Gold, ui::AlignE::RIGHT );
    ui::text( m_in.padUsed() ? T( "A überspringen" ) : T( "Eingabe überspringen" ), W * 0.5f, H * 0.96f - 14 * k, 24, ui::Dim, ui::AlignE::CENTER );
    if ( m_in.accept() || m_in.back() || IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) || now + 1 >= m_replayClip.size() ) endRace();
}

// ---------------------------------------------------------------------------------------------------- the tabloid's photo

void App::takePhoto( const Texture2D &t, Rectangle src )
{
    // The podium as the results show it, in the tabloid's newsprint: grey, hard, a little grain, the paper's tint.
    m_racePhotoDay = m_career.m_day;
    Image img = LoadImageFromTexture( t );
    if ( !img.data ) return;
    ImageFlipVertical( &img );
    // A press photo's 3:2 round the middle of the scene (the results' strip is too flat for a front page), as tall as
    // the results show it at most.
    float     ch = std::min( (float)img.height, std::max( std::fabs( src.height ), img.height * 0.75f ) );
    float     cw = std::min( (float)img.width, ch * 1.5f );
    ch = cw / 1.5f;
    Rectangle crop = { ( img.width - cw ) * 0.5f, ( img.height - ch ) * 0.5f, cw, ch };
    ImageCrop( &img, crop );
    ImageFormat( &img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 );
    ImageColorGrayscale( &img );
    ImageFormat( &img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 );
    ImageColorContrast( &img, 28 );
    Color *px = (Color *)img.data;
    Rng    r;
    r.seed( (uint32_t)m_career.m_day * 7919u + 3u );
    for ( int i = 0; i < img.width * img.height; ++i )
    {
        float v = px[i].r / 255.0f;
        v = clampf( v * 0.92f + 0.05f + ( r.unit() - 0.5f ) * 0.08f, 0, 1 );
        px[i] = { (unsigned char)( v * 238 ), (unsigned char)( v * 230 ), (unsigned char)( v * 214 ), 255 };
    }
    if ( m_racePhoto.id ) UnloadTexture( m_racePhoto );
    m_racePhoto = LoadTextureFromImage( img );
    SetTextureFilter( m_racePhoto, TEXTURE_FILTER_BILINEAR );
    UnloadImage( img );
}

void App::results()
{
    backdrop();
    float k = ui::k();
    m_resultsTime += m_test ? 1.0f / 30.0f : GetFrameTime();
    if ( m_schoolOn )
    {
        schoolResults();
        return;
    }
    auto hearseGot = [&]( int h ) {
        return m_world.m_share[h] >= 1.0f ? tf( T( "am Ziel (%d %% Panzerung)" ), (int)std::lround( m_world.m_left[h] * 100 ) ) : tf( "%d m", (int)std::ceil( m_world.m_share[h] * m_track.m_length * m_world.m_laps ) );
    };
    if ( m_tutorialOn )
        header( m_tutStep >= 8 ? T( "Probefahrt bestanden" ) : T( "Probefahrt abgebrochen" ),
                m_tutStep >= 8 ? T( "Graves & Sons stellen dir einen Führerschein aus. Auf Probe, versteht sich." )
                               : T( "Kein Führerschein heute. Der Hof bleibt offen." ) );
    else
        header( m_mode == ModeE::CORTEGE ? ( m_report.m_place == 1 ? T( "Sieg für Graves & Sons!" ) : T( "Prunk & Pomp gewinnt" ) ) : m_report.m_place == 1 ? T( "Sieg!" ) : m_mode == ModeE::LAST && !m_report.m_wrecked ? tf( "Abgeholt  ·  Platz %d", m_report.m_place ) : m_report.m_wrecked ? T( "Verschrottet" ) : tf( "Platz %d", m_report.m_place ),
                ( g_data.track( m_trackName ) ? g_data.track( m_trackName )->m_title.get() : m_trackName ) +
                    ( m_mode == ModeE::CORTEGE ? "  ·  " + tf( T( "Leichenwagen: %s gegen %s" ), hearseGot( 0 ).c_str(), hearseGot( 1 ).c_str() ) : std::string() ) );
    moneyBox();
    Rectangle r = { 70 * k, 200 * k, 1100 * k, 620 * k };
    ui::panel( r );
    float y = r.y + 20 * k;
    ui::text( T( "Platz" ), r.x + 20 * k, y, 24, ui::Dim );
    ui::text( T( "Fahrer" ), r.x + 120 * k, y, 24, ui::Dim );
    ui::text( T( "Wagen" ), r.x + 500 * k, y, 24, ui::Dim );
    ui::text( m_mode == ModeE::CORTEGE ? T( "Seite" ) : T( "Zeit" ), r.x + 760 * k, y, 24, ui::Dim );
    if ( m_inCareer && !m_tutorialOn ) ui::text( T( "Preis / Punkte" ), r.x + r.width - 20 * k, y, 24, ui::Dim, ui::AlignE::RIGHT );
    y += 44 * k;
    for ( const ResultLine &l : m_report.m_lines )
    {
        Color c = l.m_player ? ui::Gold : l.m_wrecked ? Color{ 150, 120, 120, 255 } : ui::Ink;
        ui::text( std::to_string( l.m_place ), r.x + 20 * k, y, 32, c );
        ui::text( l.m_name + ( l.m_died ? T( "  † verstorben" ) : "" ), r.x + 120 * k, y, 32, l.m_died ? ui::Warn : c );
        ui::text( l.m_car, r.x + 500 * k, y, 28, c );
        ui::text( l.m_wrecked ? std::string( T( "Wrack" ) ) : l.m_collected ? std::string( T( "Abgeholt" ) )
                  : m_mode == ModeE::HEIST ? tf( l.m_loot == 1 ? "%d Sack" : "%d Säcke", l.m_loot ) : l.m_team ? std::string( sideName( l.m_team ) ) : std::string( clock( l.m_time ) ), r.x + 760 * k, y, 28,
                  l.m_team ? sideColor( l.m_team ) : c );
        if ( m_inCareer && !m_tutorialOn ) ui::text( formatMoney( l.m_prize ) + ( l.m_points ? tf( "  ·  %d P", l.m_points ) : "" ), r.x + r.width - 20 * k, y, 28, c, ui::AlignE::RIGHT );
        y += 48 * k;
    }
    // The podium in the table's free lower part: the first three on Graves & Sons' coffins, a derby's runners-up as
    // the wrecks they are. Not after the test drive or a time trial (one car).
    {
        Rectangle box = { r.x + 20 * k, y + 8 * k, r.width - 40 * k, r.y + r.height - 16 * k - ( y + 8 * k ) };
        if ( !m_tutorialOn && m_world.m_cars.size() >= 2 && box.height > 110 * k )
        {
            std::vector<Renderer::PodiumCar> top;
            for ( int i : m_world.order() )
            {
                const Car &c = m_world.m_cars[i];
                if ( !c.m_def || top.size() >= 3 || i == m_world.m_truck ) continue;
                top.push_back( { c.m_def->m_model, c.m_setup.m_paint, c.m_wrecked } );
            }
            m_podium.podium( top, GetFrameTime() );
            // The picture cut to the box's shape round its middle.
            const Texture2D &t = m_podium.texture();
            float sw = (float)t.width, sh = sw * box.height / box.width;
            if ( sh > t.height )
            {
                sh = (float)t.height;
                sw = sh * box.width / box.height;
            }
            Rectangle src = { ( t.width - sw ) * 0.5f, ( t.height - sh ) * 0.5f, sw, -sh };
            DrawTexturePro( t, src, box, { 0, 0 }, 0, WHITE );
            DrawRectangleLinesEx( box, std::max( 1.0f, 2 * k ), { 60, 54, 48, 255 } );
            // The tabloid's photographer: the podium when the confetti is in the air (the career's front page); at the
            // latest when the screen is left.
            m_photoSrc = src;
            if ( m_inCareer && m_racePhotoDay != m_career.m_day && m_resultsTime > 1.4f ) takePhoto( t, src );
        }
    }
    // Last words of the departed.
    float lw = r.y + r.height + 16 * k;
    for ( const std::string &key : m_report.m_dead )
        if ( const RivalDef *d = g_data.rival( key ) )
        {
            const RivalState *st = m_career.rival( key );
            std::string       line = st ? st->m_words : "";
            if ( line.empty() ) continue;
            ui::text( "† " + d->m_name + ":  " + quote( line ), r.x, lw, 26, ui::Warn );
            lw += 34 * k;
        }
    if ( m_inCareer && !m_tutorialOn )
    {
        Rectangle m = { r.x + r.width + 30 * k, r.y, GetScreenWidth() - r.x - r.width - 100 * k, 620 * k };
        ui::panel( m );
        float my = m.y + 20 * k;
        auto  row = [&]( const char *label, int v ) {
            if ( v == 0 ) return;
            ui::text( T( label ), m.x + 20 * k, my, 28, ui::Ink );
            ui::text( formatMoney( v ), m.x + m.width - 20 * k, my, 28, ui::Gold, ui::AlignE::RIGHT );
            my += 42 * k;
        };
        row( "Preisgeld", m_report.m_prize );
        row( "Kopfgeld", m_report.m_bounty );
        row( "Aufgesammelt", m_report.m_cash );
        row( "Schnellste Runde", m_report.m_lap );
        row( "Applaus", m_report.m_applause );
        row( "Sponsor", m_report.m_sponsor );
        row( "Aufstiegsprämie von Graves", m_report.m_promoBonus );
        row( "Auftrag von Graves", m_report.m_jobPay );
        row( "Anteil der Crew", m_report.m_crew );
        row( "Löhne", -m_report.m_wages );
        if ( m_report.m_job != JobE::NONE && !m_report.m_jobDone )
        {
            ui::text( T( "Auftrag verpatzt: kein Lohn" ), m.x + 20 * k, my, 28, ui::Warn );
            my += 42 * k;
        }
        DrawRectangle( (int)( m.x + 20 * k ), (int)my, (int)( m.width - 40 * k ), 2, ui::Dim );
        my += 12 * k;
        ui::text( T( "Gesamt" ), m.x + 20 * k, my, 34, ui::Ink );
        ui::text( formatMoney( m_report.m_total + m_report.m_promoBonus - m_report.m_wages ), m.x + m.width - 20 * k, my, 34, ui::Gold, ui::AlignE::RIGHT );
        my += 60 * k;
        if ( m_career.m_damage > 0.01f )
        {
            ui::text( tf( "Schaden: %d %%", (int)( m_career.m_damage * 100 ) ), m.x + 20 * k, my, 28, ui::Warn );
            my += 40 * k;
            ui::text( T( "Reparatur: " ) + formatMoney( m_career.repairCost() ), m.x + 20 * k, my, 28, ui::Dim );
            my += 40 * k;
        }
        if ( m_report.m_points ) ui::text( tf( "%d Ligapunkte", m_report.m_points ), m.x + 20 * k, my, 28, ui::Good );
        // What the crew was up to meanwhile.
        float cy = m.y + m.height + 16 * k;
        for ( const CrewNote &n : m_career.m_crewNotes )
            for ( const std::string &l : ui::wrap( n.m_text, m.width, 23 ) )
            {
                if ( cy > GetScreenHeight() - 84 * k ) break;
                ui::text( l, m.x, cy, 23, n.m_bad ? ui::Warn : ui::Ink );
                cy += 28 * k;
            }
    }
    if ( m_daily )
    {
        const DailyRace &d = dayRace( m_daily );
        Rectangle        m = { r.x + r.width + 30 * k, r.y, GetScreenWidth() - r.x - r.width - 100 * k, 620 * k };
        ui::panel( m );
        ui::text( tf( T( "Rennen des Tages  ·  %02u.%02u." ), m_daily % 100, m_daily / 100 % 100 ), m.x + 24 * k, m.y + 18 * k, 26, ui::Dim );
        ui::text( T( twistName( d.m_twist ) ), m.x + 24 * k, m.y + 50 * k, 38, ui::Accent );
        dailyList( { m.x + 24 * k, m.y + 112 * k, m.width - 48 * k, m.height - 130 * k }, m_daily, m_dayRank );
    }
    hints( m_in.padUsed() ? T( "A weiter" ) : T( "Eingabe weiter" ) );
    if ( m_in.accept() || IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) )
    {
        sound( SfxE::UI_OK );
        if ( m_inCareer && !m_tutorialOn && m_racePhotoDay != m_career.m_day && m_photoSrc.width > 0 )
            takePhoto( m_podium.texture(), m_photoSrc );   // left before the photographer was ready: the podium as it is
        m_photoSrc = {};
        if ( m_tutorialOn )
        {
            m_tutorialOn = false;
            m_audio.music( m_inCareer ? "garage" : "title" );
            go( m_inCareer ? ScreenE::HUB : ScreenE::TITLE );
        }
        else if ( m_inCareer )
        {
            m_audio.music( "garage" );
            ScreenE after = m_career.m_over ? ScreenE::TABLE : ScreenE::NEWS;
            if ( m_report.m_won )
            {
                m_creditsAfter = ScreenE::TABLE;
                m_creditLines.clear();
                after = ScreenE::CREDITS;
            }
            if ( !m_report.m_story.empty() )
                showStory( m_report.m_story, after );
            else
                go( after );
        }
        else if ( m_tour > 0 )
        {
            // The endless tournament: a podium place goes on, anything else ends it.
            const Car &me = m_world.m_cars[m_player];
            if ( me.m_place <= 3 && !me.m_wrecked )
            {
                ++m_tour;
                if ( m_tour - 1 >= 5 ) award( "tour_5" );
                if ( m_tour - 1 >= 10 ) award( "tour_10" );
                startTourRound();
            }
            else
            {
                m_rec.m_tourBest = std::max( m_rec.m_tourBest, m_tour - 1 );
                m_rec.save( userDir() + "records.txt" );
                m_tour = 0;
                m_audio.music( "title" );
                go( ScreenE::QUICK );
            }
        }
        else
        {
            m_audio.music( "title" );
            go( ScreenE::QUICK );
        }
    }
}

}   // namespace grave
