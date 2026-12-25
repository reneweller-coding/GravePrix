/**
 * @file AppBuilder.cpp
 * @brief The screens of the track builder: the shelf with one's own tracks (and the field for a code somebody sent), and
 *        the drawing board: points on a grid with the stick, the keys or the mouse; the road follows at once, what is
 *        wrong with it turns red. Kept in "tracks.txt" beside the settings, a code a line.
 * @author Rene Weller
 */
#include "App.h"

#include "Files.h"
#include "Lang.h"
#include "Ui.h"
#include "Util.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>

namespace grave
{

namespace
{

constexpr int OwnShelf = 60;   ///< tracks at most

/** @return how far a point lies from the line between two */
float offLine( Vector2 p, Vector2 a, Vector2 b )
{
    Vector2 d = sub( b, a );
    float   l = dot( d, d ), t = l > 0 ? clampf( dot( sub( p, a ), d ) / l, 0, 1 ) : 0;
    return len( sub( p, add( a, mul( d, t ) ) ) );
}

const char *WidthNames[] = { "schmal", "wie üblich hier", "breit", "sehr breit" };
const char *DangerNames[] = { "keine", "ein paar", "viele", "irrsinnig viele" };
const char *WeatherNames[] = { "wie üblich hier", "Schauer ab Runde 2", "Nebel ab Runde 2", "Dauerregen ab Runde 2" };

std::string venueName( const std::string &v )
{
    const VenueDef *d = g_data.venue( v );
    return d ? d->m_title.get() : v;
}

}   // namespace

void App::loadOwns()
{
    m_owns.clear();
    std::ifstream f( userDir() + "tracks.txt" );
    std::string   line;
    while ( std::getline( f, line ) && (int)m_owns.size() < OwnShelf )
    {
        OwnTrack o;
        if ( ownRead( line, o ) ) m_owns.push_back( { o, ownFaults( o ) } );
    }
}

void App::saveOwns()
{
    std::ofstream f( userDir() + "tracks.txt" );
    for ( const Own &o : m_owns ) f << ownCode( o.m_track ) << "\n";
}

unsigned App::ownFaults( const OwnTrack &o )
{
    // The drawing board's picture is made here too: m_ownMap, m_ownPath.
    m_ownMap = Track();
    m_ownPath = false;
    std::string     name = ownTrack( o, true );
    const TrackDef *def = name.empty() ? nullptr : g_data.track( name );
    if ( !def ) return ~0u;
    std::vector<std::string> errors, warnings;
    m_ownPath = m_ownMap.build( *def, g_data.venue( def->m_venue ), false, false, errors, warnings );
    return m_ownPath ? m_ownMap.m_faults : ~0u;
}

std::string App::ownWords( const OwnTrack &o, unsigned faults ) const
{
    if ( (int)o.m_p.size() < OwnMin ) return T( "Mindestens drei Punkte, dann wird eine Strecke daraus." );
    if ( !m_ownPath ) return T( "Daraus wird keine Strecke." );
    std::string s = tf( T( "%.0f m   ·   %d Kurven" ), m_ownMap.m_length, (int)std::count_if( m_ownMap.m_def->m_pieces.begin(), m_ownMap.m_def->m_pieces.end(),
                        []( const TrackPiece &p ) { return p.m_kind != TrackPiece::STRAIGHT; } ) );
    if ( faults & Track::SHORT ) return s + "   ·   " + T( "zu kurz: mindestens 450 m" );
    if ( faults & Track::LONG ) return s + "   ·   " + T( "zu lang: höchstens 2600 m" );
    if ( faults & Track::TIGHT ) return s + "   ·   " + T( "die rote Kurve ist zu eng: Punkte weiter auseinander" );
    if ( faults & Track::NEAR_ ) return s + "   ·   " + T( "bei Rot liegen zwei Stücke zu dicht beieinander (kreuzen geht)" );
    return s + "   ·   " + T( "vom Ordnungsamt durchgewinkt" );
}

void App::drawOwn( Rectangle box, const OwnTrack &o, bool board )
{
    float k = ui::k();
    ui::panel( box, 0.9f );
    float sc = std::min( box.width / ( OwnCols * OwnCell ), box.height / ( OwnRows * OwnCell ) );
    auto  P = [&]( Vector2 p ) { return Vector2{ box.x + p.x * sc, box.y + p.y * sc }; };
    auto  C = [&]( Vector2 c ) { return P( mul( c, OwnCell ) ); };
    if ( board )
        for ( int i = 5; i < std::max( OwnCols, OwnRows ); i += 5 )
        {
            if ( i < OwnCols ) DrawLineV( C( { (float)i, 0 } ), C( { (float)i, (float)OwnRows } ), Fade( ui::Dim, i % 10 ? 0.07f : 0.14f ) );
            if ( i < OwnRows ) DrawLineV( C( { 0, (float)i } ), C( { (float)OwnCols, (float)i } ), Fade( ui::Dim, i % 10 ? 0.07f : 0.14f ) );
        }
    if ( m_ownPath )
    {
        const auto &s = m_ownMap.m_s;
        size_t      n = s.size();
        for ( int pass = 0; pass < 2; ++pass )   // the shoulder, the road
            for ( size_t i = 0; i < n; i += 2 )
            {
                float w = 2 * ( s[i].m_half + ( pass ? 0 : s[i].m_shoulder ) ) * sc;
                DrawLineEx( P( s[i].m_pos ), P( s[( i + 2 ) % n].m_pos ), w, pass ? Color{ 150, 144, 136, 255 } : Color{ 74, 66, 58, 255 } );
                DrawCircleV( P( s[i].m_pos ), w * 0.5f, pass ? Color{ 150, 144, 136, 255 } : Color{ 74, 66, 58, 255 } );
            }
        for ( Vector2 p : m_ownMap.m_problems ) DrawCircleV( P( p ), 14 * sc, Fade( ui::Warn, 0.55f + 0.25f * std::sin( m_time * 6 ) ) );
        // The line and which way it goes.
        const TrackSample &a = s[0];
        for ( int q = -3; q < 3; ++q )
            for ( int r = 0; r < 2; ++r )
            {
                Vector2 c = add( add( a.m_pos, mul( a.m_right, ( q + 0.5f ) * a.m_half / 3 ) ), mul( a.m_dir, ( r - 0.5f ) * 5.0f ) );
                DrawCircleV( P( c ), 2.2f * sc, ( q + r ) & 1 ? WHITE : BLACK );
            }
        for ( size_t i = n / 12; i < n; i += n / 6 )
        {
            Vector2 c = s[i].m_pos, d = mul( s[i].m_dir, 7.0f ), r = mul( s[i].m_right, 4.5f );
            DrawTriangle( P( add( c, d ) ), P( sub( sub( c, d ), r ) ), P( add( sub( c, d ), r ) ), Fade( BLACK, 0.6f ) );
        }
    }
    if ( !board ) return;
    for ( size_t i = 0; i < o.m_p.size(); ++i )
    {
        Vector2 a = { (float)o.m_p[i].m_x, (float)o.m_p[i].m_y }, b = { (float)o.m_p[( i + 1 ) % o.m_p.size()].m_x, (float)o.m_p[( i + 1 ) % o.m_p.size()].m_y };
        DrawLineEx( C( a ), C( b ), 1.5f * k, Fade( ui::Gold, i + 1 == o.m_p.size() ? 0.25f : 0.5f ) );
        DrawCircleV( C( a ), 8 * k, BLACK );
        DrawCircleV( C( a ), 6 * k, (int)i == m_ownGrab ? ui::Warn : ui::Gold );
    }
    if ( m_ownRows ) return;
    Vector2 c = C( m_ownCur );
    for ( int q = 0; q < 4; ++q )
    {
        Vector2 d = headingDir( q * Pi * 0.5f );
        DrawLineEx( add( c, mul( d, 6 * k ) ), add( c, mul( d, 22 * k ) ), 3 * k, ui::Ink );
    }
}

// ---------------------------------------------------------------------------------------------------- the shelf

void App::shelfScreen()
{
    backdrop();
    float k = ui::k();
    header( T( "Strecken-Baukasten" ), T( "Ein paar Punkte, eine Unterschrift, und das Ordnungsamt sieht weg." ) );
    Rectangle right = { GetScreenWidth() - 1010 * k, 200 * k, 950 * k, 592 * k };
    if ( m_ownTyping )
    {
        typeCode();
        return;
    }
    std::vector<std::string> items = { T( "Neue Strecke zeichnen" ), T( "Neue Strecke auswürfeln" ), T( "Code eingeben" ) };
    for ( const Own &o : m_owns )
        items.push_back( ownTitle( o.m_track ).get() + "  ·  " + venueName( o.m_track.m_venue ) + ( o.m_faults ? std::string( "  (" ) + T( "Entwurf" ) + ")" : "" ) );
    int &sel = m_sel[(int)ScreenE::SHELF];
    int  pick = menu( items, sel, { 96 * k, 210 * k, 760 * k, 700 * k }, 38 );
    int  at = sel - 3;
    if ( at >= 0 && at < (int)m_owns.size() )
    {
        const OwnTrack &o = m_owns[(size_t)at].m_track;
        std::string     code = ownCode( o );
        if ( m_ownShown != code )
        {
            m_ownShown = code;
            ownFaults( o );
        }
        drawOwn( right, o, false );
        float y = right.y + right.height + 16 * k;
        ui::text( ownWords( o, m_owns[(size_t)at].m_faults ), right.x, y, 28, m_owns[(size_t)at].m_faults ? ui::Warn : ui::Ink );
        y += 44 * k;
        for ( const std::string &l : ui::wrap( code, right.width, 34 ) )
        {
            ui::text( l, right.x, y, 34, ui::Gold );
            y += 42 * k;
        }
    }
    else
    {
        m_ownShown.clear();
        float y = right.y;
        for ( const char *t : { "Zeichne mit ein paar Punkten eine geschlossene Linie. Das Spiel rundet die Kurven, prüft die Strecke, stellt Tribünen, Laternen und Gerümpel dazu und verteilt, was explodiert.",
                                "Jede Strecke steckt in einem kurzen Code. Schick ihn jemandem, der dir Geld schuldet: Dort entsteht dieselbe Strecke bis auf das letzte Ölfass.",
                                "Fertige Strecken stehen im Schnellen Rennen unter dem Schauplatz „Eigenbau“ – mit Bestzeit und Geist." } )
        {
            for ( const std::string &l : ui::wrap( T( t ), right.width, 30 ) )
            {
                ui::text( l, right.x, y, 30, ui::Ink );
                y += 40 * k;
            }
            y += 22 * k;
        }
    }
    hints( m_in.padUsed() ? T( "A öffnen   ·   B zurück" ) : T( "Eingabe öffnen   ·   Esc zurück" ) );
    if ( m_in.back() )
    {
        sound( SfxE::UI_BACK );
        go( ScreenE::TITLE );
        return;
    }
    if ( pick < 0 ) return;
    if ( pick == 2 )
    {
        m_ownTyping = true;
        m_ownTyped.clear();
        m_ownKey = 0;
        while ( GetCharPressed() != 0 ) {}
        // A code already in the clipboard goes straight in.
        OwnTrack    o;
        const char *clip = m_test ? nullptr : GetClipboardText();
        if ( clip && std::strlen( clip ) < 200 && ownRead( clip, o ) ) m_ownTyped = ownCode( o );
        return;
    }
    if ( pick < 2 && (int)m_owns.size() >= OwnShelf )
    {
        sound( SfxE::UI_DENY );
        return;
    }
    OwnTrack o;
    if ( pick >= 3 ) o = m_owns[(size_t)pick - 3].m_track;
    else
    {
        o.m_venue = g_data.m_venueOrder.empty() ? "cemetery" : g_data.m_venueOrder[(size_t)GetRandomValue( 0, (int)g_data.m_venueOrder.size() - 1 )];
        o.m_dice = GetRandomValue( 0, 63 );
        if ( pick == 1 ) ownDice( o, m_test ? 5u : (uint32_t)GetRandomValue( 1, 1 << 30 ) );
    }
    openBuilder( o, pick >= 3 ? pick - 3 : -1 );
    m_ownRows = pick != 0;
}

void App::typeCode()
{
    // The keys, or the letters with the pad; the clipboard with Ctrl+V.
    static const char *grid = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    float              k = ui::k(), x = 96 * k, y = 230 * k;
    auto               plain = [&] {
        std::string s;
        for ( char c : m_ownTyped )
            if ( isalnum( (unsigned char)c ) ) s += (char)toupper( (unsigned char)c );
        return s;
    };
    std::string s = plain();
    int         c;
    while ( ( c = GetCharPressed() ) != 0 )
        if ( c < 128 && isalnum( c ) && s.size() < 80 ) s += (char)toupper( c );
    if ( m_in.word().rfind( "text:", 0 ) == 0 ) s += m_in.word().substr( 5 );   // the app test
    bool paste = ( IsKeyDown( KEY_LEFT_CONTROL ) || IsKeyDown( KEY_RIGHT_CONTROL ) ) && IsKeyPressed( KEY_V ), done = false, out = false;
    if ( IsKeyPressed( KEY_BACKSPACE ) && !s.empty() ) s.pop_back();
    if ( IsKeyPressed( KEY_ESCAPE ) ) out = true;
    if ( IsKeyPressed( KEY_ENTER ) || IsKeyPressed( KEY_KP_ENTER ) ) done = true;
    if ( m_in.padUsed() || m_in.scripted() )
    {
        const int cols = 8, last = 34;   // the letters, then: rub out, paste, done
        auto      step = [&]( int d ) {
            m_ownKey = std::clamp( m_ownKey + d, 0, last );
            sound( SfxE::UI_MOVE );
        };
        if ( m_in.left() ) step( -1 );
        if ( m_in.right() ) step( 1 );
        if ( m_in.up() ) step( -cols );
        if ( m_in.down() ) step( cols );
        if ( m_in.back() )
        {
            if ( s.empty() ) out = true;
            else s.pop_back();
        }
        if ( m_in.accept() )
        {
            if ( m_ownKey < 32 && s.size() < 80 ) s += grid[m_ownKey];
            if ( m_ownKey == 32 && !s.empty() ) s.pop_back();
            paste |= m_ownKey == 33;
            done |= m_ownKey == 34;
        }
    }
    if ( paste && !m_test )
        if ( const char *clip = GetClipboardText(); clip && std::strlen( clip ) < 200 )
        {
            m_ownTyped = clip;
            s = plain();
        }
    // Shown in groups of four behind the prefix, however it came in.
    if ( s.rfind( "GP", 0 ) == 0 ) s.erase( 0, 2 );
    m_ownTyped = "GP";
    for ( size_t i = 0; i < s.size(); ++i ) m_ownTyped += ( i % 4 ? "" : "-" ) + std::string( 1, s[i] );
    OwnTrack o;
    bool     good = ownRead( m_ownTyped, o );
    ui::text( T( "Der Code:" ), x, y, 34, ui::Dim );
    float yy = y + 50 * k;
    for ( const std::string &l : ui::wrap( m_ownTyped + ( std::fmod( m_time, 1.0f ) < 0.5f ? "_" : " " ), 1100 * k, 54 ) )
    {
        ui::text( l, x, yy, 54, good ? ui::Good : ui::Ink );
        yy += 66 * k;
    }
    if ( good )
    {
        std::string code = ownCode( o );
        if ( m_ownShown != code )
        {
            m_ownShown = code;
            ownFaults( o );
        }
        ui::text( ownTitle( o ).get() + "  ·  " + venueName( o.m_venue ), x, yy + 10 * k, 38, ui::Gold );
        drawOwn( { GetScreenWidth() - 760 * k, 420 * k, 700 * k, 436 * k }, o, false );
    }
    else ui::text( s.size() < 10 ? T( "Buchstaben und Ziffern, die Striche kommen von selbst." ) : T( "Noch keine gültige Strecke." ), x, yy + 10 * k, 30, ui::Dim );
    if ( m_in.padUsed() )
        for ( int i = 0; i < 35; ++i )
        {
            float     cw = 74 * k, gx = x + ( i < 32 ? i % 8 * cw : ( i - 32 ) * 3.4f * cw ), gy = 560 * k + ( i < 32 ? i / 8 : 4 ) * cw;
            Rectangle r = { gx, gy, i < 32 ? cw - 8 * k : 3.2f * cw, cw - 8 * k };
            if ( i == m_ownKey ) ui::highlight( r, m_time );
            std::string t = i < 32 ? std::string( 1, grid[i] ) : T( i == 32 ? "Löschen" : i == 33 ? "Einfügen" : "Fertig" );
            ui::text( t, r.x + r.width * 0.5f, r.y + 10 * k, 36, i == m_ownKey ? ui::Ink : ui::Dim, ui::AlignE::CENTER );
        }
    hints( m_in.padUsed() ? T( "A Buchstabe   ·   B löschen, zurück" ) : T( "Tippen oder Strg+V   ·   Eingabe fertig   ·   Esc zurück" ) );
    if ( out )
    {
        m_ownTyping = false;
        sound( SfxE::UI_BACK );
        return;
    }
    if ( !done ) return;
    if ( !good || (int)m_owns.size() >= OwnShelf )
    {
        sound( SfxE::UI_DENY );
        return;
    }
    m_ownTyping = false;
    sound( SfxE::UI_OK );
    std::string code = ownCode( o );
    for ( size_t i = 0; i < m_owns.size(); ++i )
        if ( ownCode( m_owns[i].m_track ) == code )
        {
            m_sel[(int)ScreenE::SHELF] = 3 + (int)i;
            return;
        }
    m_owns.push_back( { o, ownFaults( o ) } );
    saveOwns();
    m_sel[(int)ScreenE::SHELF] = 2 + (int)m_owns.size();
}

// ---------------------------------------------------------------------------------------------------- the drawing board

void App::openBuilder( const OwnTrack &o, int at )
{
    m_own = o;
    m_ownAt = at;
    m_ownGrab = m_ownPen = -1;
    m_ownRows = at >= 0;
    m_ownCur = { OwnCols * 0.5f, OwnRows * 0.5f };
    m_ownNote.clear();
    m_sel[(int)ScreenE::BUILDER] = 0;
    m_ownFault = ownFaults( m_own );
    go( ScreenE::BUILDER );
}

bool App::keepOwn()
{
    // The drawing onto the shelf (a draft too, but not a blank sheet).
    m_ownShown.clear();
    if ( m_own.m_p.empty() ) return false;
    if ( m_ownAt < 0 )
    {
        m_owns.push_back( {} );
        m_ownAt = (int)m_owns.size() - 1;
    }
    m_owns[(size_t)m_ownAt] = { m_own, m_ownFault };
    m_sel[(int)ScreenE::SHELF] = 3 + m_ownAt;
    saveOwns();
    return true;
}

void App::builderScreen()
{
    backdrop();
    float k = ui::k();
    header( ownTitle( m_own ).get() );
    float     bw = std::min( 1180 * k, GetScreenWidth() - 700 * k );
    Rectangle box = { 60 * k, 180 * k, bw, bw * OwnRows / OwnCols }, rows = { box.x + bw + 50 * k, 196 * k, GetScreenWidth() - box.x - bw - 90 * k, 740 * k };
    float     cell = bw / OwnCols;
    Vector2   mp = GetMousePosition(), md = GetMouseDelta();
    bool      moved = ( md.x != 0 || md.y != 0 ) && !m_in.scripted(), inBox = CheckCollisionPointRec( mp, box );
    if ( moved && inBox && m_ownRows )
    {
        m_ownRows = false;
        m_ownGrab = m_ownPen = -1;
    }
    if ( moved && mp.x > rows.x - 20 * k && m_ownGrab < 0 ) m_ownRows = true;
    if ( m_in.nextTab() || m_in.prevTab() || ( !m_in.scripted() && IsKeyPressed( KEY_TAB ) ) )
    {
        m_ownRows = !m_ownRows;
        m_ownGrab = m_ownPen = -1;
        sound( SfxE::UI_MOVE );
    }
    bool changed = false;
    int  pick = -1, dir = 0;
    int &sel = m_sel[(int)ScreenE::BUILDER];
    if ( !m_ownRows ) changed = drawPoints( box, cell );
    std::vector<std::string> items = {
        std::string( T( "Schauplatz: " ) ) + venueName( m_own.m_venue ),
        std::string( T( "Breite: " ) ) + T( WidthNames[m_own.m_width & 3] ),
        T( "Runden: " ) + std::to_string( m_own.m_laps ),
        std::string( T( "Gefahren: " ) ) + T( DangerNames[m_own.m_danger & 3] ),
        std::string( T( "Wetter: " ) ) + T( WeatherNames[m_own.m_weather & 3] ),
        std::string( T( "Rampen: " ) ) + T( m_own.m_ramps ? "wo es passt" : "nein" ),
        std::string( T( "Abkürzung: " ) ) + T( m_own.m_cuts ? "wo es passt" : "nein" ),
        tf( T( "Dekoration: Wurf %d" ), m_own.m_dice + 1 ),
        T( "Linie neu auswürfeln" ),
        T( "Code kopieren" ),
        T( "Strecke löschen" ),
        T( "Fahren!" ),
    };
    ui::panel( { rows.x - 24 * k, box.y, rows.width + 34 * k, box.height }, 0.75f );
    if ( m_ownRows )
    {
        pick = menu( items, sel, rows, 32 );
        dir = m_in.left() ? -1 : m_in.right() ? 1 : 0;
        if ( pick >= 0 && pick < 8 ) dir = 1;
    }
    else
        for ( size_t i = 0; i < items.size(); ++i ) ui::text( items[i], rows.x, rows.y + i * 32 * 1.45f * k, 32, ui::Dim );
    if ( dir )
    {
        auto turn = [&]( int &v, int n ) { v = ( v + dir + n ) % n; };
        sound( SfxE::UI_MOVE );
        changed = true;
        switch ( sel )
        {
        case 0:
        {
            const auto &all = g_data.m_venueOrder;
            int         at = (int)( std::find( all.begin(), all.end(), m_own.m_venue ) - all.begin() );
            turn( at, (int)all.size() );
            m_own.m_venue = all[(size_t)at];
            break;
        }
        case 1: turn( m_own.m_width, 4 ); break;
        case 2: m_own.m_laps = std::clamp( m_own.m_laps + dir, 1, 9 ); break;
        case 3: turn( m_own.m_danger, 4 ); break;
        case 4: turn( m_own.m_weather, 4 ); break;
        case 5: m_own.m_ramps = !m_own.m_ramps; break;
        case 6: m_own.m_cuts = !m_own.m_cuts; break;
        case 7: turn( m_own.m_dice, 64 ); break;
        default: changed = false; break;
        }
    }
    if ( pick == 8 )
    {
        ownDice( m_own, m_test ? 9u : (uint32_t)GetRandomValue( 1, 1 << 30 ) );
        changed = true;
    }
    if ( changed )
    {
        m_ownNote.clear();
        m_ownFault = ownFaults( m_own );
    }
    drawOwn( box, m_own, true );
    float y = box.y + box.height + 14 * k;
    ui::text( m_ownNote.empty() ? ownWords( m_own, m_ownFault ) : m_ownNote, box.x, y, 28, m_ownFault && m_ownNote.empty() && (int)m_own.m_p.size() >= OwnMin ? ui::Warn : ui::Ink );
    if ( !m_own.m_p.empty() ) ui::text( ownCode( m_own ), box.x, y + 38 * k, 24, ui::Dim );
    hints( m_ownRows ? ( m_in.padUsed() ? T( "LB/RB zeichnen   ·   Links/Rechts ändern   ·   A wählen   ·   B fertig" ) : T( "Tab zeichnen   ·   Links/Rechts ändern   ·   Eingabe wählen   ·   Esc fertig" ) )
                     : ( m_in.padUsed() ? T( "A Punkt setzen oder greifen (halten: ziehen)   ·   X Punkt weg   ·   LB/RB Einstellungen" )
                                        : T( "Eingabe oder Maus: Punkt setzen, greifen (halten: ziehen)   ·   Entf Punkt weg   ·   Tab Einstellungen" ) ) );
    if ( pick == 9 )
    {
        SetClipboardText( ownCode( m_own ).c_str() );
        m_ownNote = T( "Der Code liegt in der Zwischenablage." );
    }
    if ( pick == 10 )
    {
        if ( m_ownNote != T( "Wirklich löschen? Noch einmal wählen." ) && !m_own.m_p.empty() )
        {
            m_ownNote = T( "Wirklich löschen? Noch einmal wählen." );
            return;
        }
        if ( m_ownAt >= 0 ) m_owns.erase( m_owns.begin() + m_ownAt );
        saveOwns();
        m_ownShown.clear();
        go( ScreenE::SHELF );
        return;
    }
    if ( pick == 11 )
    {
        if ( m_ownFault )
        {
            sound( SfxE::UI_DENY );
            return;
        }
        keepOwn();
        // To the quick race with this track chosen.
        if ( m_qMode == 1 || m_qMode == 3 || m_qMode == 4 ) m_qMode = 0;
        m_qVenue = 1 << 20;   // the last one: the own tracks
        m_qTrack = 0;
        for ( int i = 0; i < m_ownAt; ++i ) m_qTrack += m_owns[(size_t)i].m_faults ? 0 : 1;
        m_qLaps = m_own.m_laps;
        m_sel[(int)ScreenE::QUICK] = 11;
        go( ScreenE::QUICK );
        return;
    }
    if ( m_in.back() )
    {
        sound( SfxE::UI_BACK );
        if ( !m_ownRows )
        {
            m_ownRows = true;
            m_ownGrab = m_ownPen = -1;
            return;
        }
        keepOwn();
        go( ScreenE::SHELF );
    }
}

bool App::drawPoints( Rectangle box, float cell )
{
    // The cursor: the mouse, the stick (freely), the keys (a step at a time).
    bool    script = m_in.scripted(), changed = false;
    Vector2 mp = GetMousePosition(), md = GetMouseDelta();
    if ( !script && ( md.x != 0 || md.y != 0 ) && CheckCollisionPointRec( mp, box ) ) m_ownCur = { ( mp.x - box.x ) / cell, ( mp.y - box.y ) / cell };
    Vector2 st = { 0, 0 };
    for ( int p = 0; p < 4 && !script; ++p )
        if ( IsGamepadAvailable( p ) )
            if ( Vector2 a = { GetGamepadAxisMovement( p, GAMEPAD_AXIS_LEFT_X ), GetGamepadAxisMovement( p, GAMEPAD_AXIS_LEFT_Y ) }; len( a ) > len( st ) ) st = a;
    bool l = m_in.left(), r = m_in.right(), u = m_in.up(), d = m_in.down();
    if ( len( st ) > 0.18f ) m_ownCur = add( m_ownCur, mul( st, len( st ) * 42.0f * GetFrameTime() ) );
    else m_ownCur = add( m_ownCur, { (float)( r - l ), (float)( d - u ) } );
    if ( float x, y; script && sscanf( m_in.word().c_str(), "at%fx%f", &x, &y ) == 2 ) m_ownCur = { x, y };   // the app test
    m_ownCur = { clampf( m_ownCur.x, 1, OwnCols - 1 ), clampf( m_ownCur.y, 1, OwnRows - 1 ) };
    OwnTrack::Cell c = { (int)std::lround( m_ownCur.x ), (int)std::lround( m_ownCur.y ) };
    auto          &p = m_own.m_p;
    auto           at = [&]( size_t i ) { return Vector2{ (float)p[i % p.size()].m_x, (float)p[i % p.size()].m_y }; };
    bool           mouse = !script && IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) && CheckCollisionPointRec( mp, box ), press = m_in.accept() || mouse;
    bool held = !script && ( IsMouseButtonDown( MOUSE_BUTTON_LEFT ) || IsKeyDown( KEY_ENTER ) || IsKeyDown( KEY_SPACE ) );
    for ( int g = 0; g < 4 && !script; ++g ) held |= IsGamepadAvailable( g ) && IsGamepadButtonDown( g, GAMEPAD_BUTTON_RIGHT_FACE_DOWN );
    int near = -1;
    for ( size_t i = 0; i < p.size(); ++i )
        if ( len( sub( at( i ), m_ownCur ) ) < 2.2f && ( near < 0 || len( sub( at( i ), m_ownCur ) ) < len( sub( at( (size_t)near ), m_ownCur ) ) ) ) near = (int)i;
    if ( m_ownGrab >= 0 )
    {
        if ( !( p[(size_t)m_ownGrab] == c ) )
        {
            p[(size_t)m_ownGrab] = c;
            changed = m_ownMoved = true;
        }
        if ( press || ( !held && m_ownMoved && m_ownHeld ) )
        {
            m_ownGrab = -1;
            sound( SfxE::UI_OK );
        }
        m_ownHeld = held && m_ownHeld;
    }
    else if ( press && near >= 0 )
    {
        m_ownGrab = near;
        m_ownMoved = false;
        m_ownHeld = true;
        sound( SfxE::UI_MOVE );
    }
    else if ( press || ( held && m_ownPen >= 0 && m_ownPen < (int)p.size() && len( sub( at( (size_t)m_ownPen ), m_ownCur ) ) > 9.0f && near < 0 ) )
    {
        // A new corner: into the side it lies on, else behind the last (drawing with the button held: behind the last one drawn).
        size_t where = p.size();
        if ( !press ) where = (size_t)m_ownPen + 1;
        else if ( p.size() >= 3 )
            for ( size_t i = 0; i < p.size(); ++i )
                if ( offLine( m_ownCur, at( i ), at( i + 1 ) ) < 2.0f ) where = i + 1;
        if ( (int)p.size() >= OwnMax )
        {
            if ( press ) sound( SfxE::UI_DENY );
        }
        else
        {
            p.insert( p.begin() + (long long)where, c );
            m_ownPen = (int)where;
            changed = true;
            sound( SfxE::UI_OK );
        }
    }
    if ( !held && !script ) m_ownPen = -1;
    bool away = !script && ( IsKeyPressed( KEY_DELETE ) || IsKeyPressed( KEY_X ) || IsMouseButtonPressed( MOUSE_BUTTON_RIGHT ) );
    for ( int g = 0; g < 4 && !script; ++g ) away |= IsGamepadAvailable( g ) && IsGamepadButtonPressed( g, GAMEPAD_BUTTON_RIGHT_FACE_LEFT );
    if ( ( away || ( script && m_in.word() == "rubout" ) ) && !p.empty() )
    {
        size_t which = m_ownGrab >= 0 ? (size_t)m_ownGrab : near >= 0 ? (size_t)near : p.size() - 1;
        p.erase( p.begin() + (long long)which );
        m_ownGrab = m_ownPen = -1;
        changed = true;
        sound( SfxE::UI_BACK );
    }
    return changed;
}

}   // namespace grave
