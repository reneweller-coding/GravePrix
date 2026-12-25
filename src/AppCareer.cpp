/**
 * @file AppCareer.cpp
 * @brief The career between the races: the paddock, the race day's offers, the garage, the black market, the loan
 *        shark, the sponsors, the tabloid and the table.
 * @author Rene Weller
 */
#include "App.h"

#include "Files.h"
#include "Lang.h"
#include "Ui.h"

#include <raylib.h>

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

/** @return a character's line for an event (and its speaker) */
std::string greet( const std::string &who, const std::string &event )
{
    const CharacterDef *c = g_data.character( who );
    if ( !c ) return "";
    std::string l = c->line( event, (uint32_t)GetRandomValue( 0, 9999 ) );
    return l.empty() ? "" : c->m_name + ": " + quote( l );
}

const char *TierNames[3] = { "Hinterhofrennen", "Hauptrennen", "Großer Preis" };

}   // namespace

void App::saveCareer() { m_career.save( careerFile( m_slot ) ); }

void App::carCard( Rectangle r, const CarSetup *next )
{
    float         k = ui::k();
    const CarDef *c = g_data.car( m_career.m_car );
    ui::panel( r );
    CarSetup own = m_career.playerSetup();
    m_show.showroom( c ? c->m_model : "?", m_career.m_paint, m_time * 0.5f, 7.5f, next ? next : &own );
    const Texture2D &t = m_show.texture();
    float            pw = r.width - 20 * k, ph = pw * 0.75f;
    DrawTexturePro( t, { 0, 0, (float)t.width, (float)-t.height }, { r.x + 10 * k, r.y + 10 * k, pw, ph }, { 0, 0 }, 0, WHITE );
    float y = r.y + ph + 16 * k;
    ui::text( c ? c->m_title.get() : m_career.m_car, r.x + 24 * k, y, 40, ui::Ink );
    y += 52 * k;
    CarStats st = carStats( m_career.playerSetup() );
    float    hp = 1.0f - m_career.m_damage;
    ui::text( T( "Zustand" ), r.x + 24 * k, y, 24, ui::Dim );
    ui::bar( { r.x + 200 * k, y + 4 * k, r.width - 230 * k, 20 * k }, hp, hp < 0.3f ? ui::Warn : hp < 0.7f ? ui::Gold : ui::Good );
    y += 36 * k;
    ui::text( tf( "Panzerung %d  ·  Spitze %d km/h  ·  %d kg", (int)st.m_hp, (int)( st.m_top * 3.6f ), (int)st.m_mass ), r.x + 24 * k, y, 24, ui::Ink );
    y += 32 * k;
    ui::text( tf( "Motor %d/%d  Reifen %d/%d  Panzer %d/%d  Kanone %d/%d", m_career.m_up[0], m_career.upgradeLevels( UpE::ENGINE ),
                  m_career.m_up[1], m_career.upgradeLevels( UpE::TIRES ), m_career.m_up[2], m_career.upgradeLevels( UpE::ARMOR ),
                  m_career.m_up[3], m_career.upgradeLevels( UpE::GUN ) ),
              r.x + 24 * k, y, 22, ui::Dim );
    y += 30 * k;
    // Only what is there.
    const std::pair<const char *, int> have[] = {
        { "Minen %d", m_career.m_rear[0] },       { "Krähenfüße %d", m_career.m_rear[1] }, { "Öl %d", m_career.m_rear[2] },
        { "Nebel %d", m_career.m_rear[3] },       { "Särge %d", m_career.m_rear[4] },      { "Raketen %d", m_career.m_front[0] },
        { "Harpunen %d", m_career.m_front[1] },   { "Kränze %d", m_career.m_front[2] },    { "Lachgas %d", m_career.m_nitro } };
    std::string gear;
    for ( const auto &h : have )
        if ( h.second > 0 ) gear += ( gear.empty() ? "" : "  " ) + std::string( tf( h.first, h.second ) );
    ui::text( gear.empty() ? T( "Nichts an Bord" ) : gear, r.x + 24 * k, y, 22, ui::Dim );
}

// ---------------------------------------------------------------------------------------------------- the paddock

void App::hub()
{
    if ( !m_career.m_story.empty() )
    {
        std::string key = m_career.m_story;
        m_career.m_story = key == "intro" ? "league_" + std::to_string( m_career.m_league ) : "";
        saveCareer();
        showStory( key, ScreenE::HUB );
        return;
    }
    if ( m_career.m_over )
    {
        go( ScreenE::TABLE );
        return;
    }
    if ( !m_career.m_chapter.empty() )
    {
        // Someone of the crew has something on their mind.
        m_chapterKey = m_career.m_chapter;
        m_chapterEnd = {};
        sound( SfxE::UI_PAPER );
        go( ScreenE::CHAPTER );
        return;
    }
    backdrop();
    float            k = ui::k();
    const LeagueDef *l = g_data.league( m_career.m_league );
    header( T( "Fahrerlager" ), ( l ? l->m_title.get() : T( "Finale" ) ) + "  ·  " + tf( "Platz %d", m_career.rank() ) + "  ·  " +
                                    tf( "Saisontag %d/%d", m_career.m_leagueDay % SeasonDays + 1, SeasonDays ) );
    moneyBox();
    bool                     sd = m_career.showdownReady();
    std::vector<std::string> items, keys;
    // The test drive heads the list until the first race; when it goes, the cursor stays on what it was on.
    bool tut = m_career.m_races == 0 && m_career.m_day == 1 && !m_rec.m_tutorial;
    if ( m_hubTutorial && !tut && m_sel[(int)ScreenE::HUB] > 0 ) --m_sel[(int)ScreenE::HUB];
    m_hubTutorial = tut;
    if ( tut )
    {
        items.push_back( T( "Probefahrt beim Bestatter (empfohlen)" ) );
        keys.push_back( "tutorial" );
    }
    if ( sd )
    {
        Offer           duel = m_career.showdown();
        const RivalDef *boss = duel.m_rivals.empty() ? nullptr : g_data.rival( duel.m_rivals[0] );
        const CarDef   *bc = boss ? g_data.car( boss->m_boss ) : nullptr;
        items.push_back( m_career.m_league == 0 ? std::string( T( "FINALE gegen Mortimer Graves" ) )
                         : boss && bc       ? tf( T( "SHOWDOWN gegen %s in %s" ), boss->m_name.c_str(), bc->m_title.get().c_str() )
                                            : std::string( T( "SHOWDOWN gegen den Ligachampion" ) ) );
        keys.push_back( "showdown" );
    }
    if ( m_career.m_league > 0 )
    {
        items.push_back( T( "Renntag: die Angebote" ) );
        keys.push_back( "offers" );
    }
    static const char *rest[][2] = { { "Werkstatt", "garage" },   { "Schwarzmarkt", "market" }, { "Kredithai", "shark" },
                                     { "Sponsor", "sponsor" },    { "Die Crew", "crew" }, { "Das Sensenblatt", "news" }, { "Tabelle", "table" },
                                     { "Ehrenfriedhof", "graveyard" }, { "Grabinschriften", "crypt" },
                                     { "Speichern und Hauptmenü", "save" } };
    for ( const auto &r : rest )
    {
        items.push_back( T( r[0] ) );
        keys.push_back( r[1] );
    }
    int pick = menu( items, m_sel[(int)ScreenE::HUB], { 96 * k, 210 * k, 760 * k, 780 * k }, 41 );
    carCard( { GetScreenWidth() - 760 * k, 200 * k, 700 * k, 760 * k } );
    hints( m_in.padUsed() ? T( "A wählen   ·   B Hauptmenü" ) : T( "Eingabe wählen   ·   Esc Hauptmenü" ) );
    if ( m_in.back() )
    {
        saveCareer();
        m_inCareer = false;
        m_audio.music( "title" );
        go( ScreenE::TITLE );
        return;
    }
    if ( pick < 0 ) return;
    const std::string &what = keys[(size_t)pick];
    if ( what == "tutorial" ) startTutorial();
    else if ( what == "showdown" )
    {
        if ( m_career.m_damage >= 0.95f )
        {
            go( ScreenE::GARAGE );
            m_greeting = greet( "mechanic", "broke" );
            return;
        }
        m_offer = m_career.showdown();
        int  player = 0;
        auto field = m_career.field( m_offer, player );
        if ( m_offer.m_final ) m_greeting = greet( "graves", "boss_intro" );
        std::string story = m_offer.m_final ? "" : "showdown_" + std::to_string( m_career.m_league );
        startRace( m_offer.m_track, false, field, ModeE::RACE, m_offer.m_laps, player );
        if ( !story.empty() && g_data.story( story ) )
        {
            // The story before the duel; the race waits behind it.
            m_racing = true;
            showStory( story, ScreenE::RACE );
        }
    }
    else if ( what == "offers" ) go( ScreenE::OFFERS );
    else if ( what == "garage" )
    {
        go( ScreenE::GARAGE );
        m_greeting = greet( "mechanic", "greet" );
    }
    else if ( what == "market" )
    {
        go( ScreenE::MARKET );
        m_greeting = greet( "dealer", "greet" );
    }
    else if ( what == "shark" )
    {
        go( ScreenE::SHARK );
        m_greeting = greet( "shark", "greet" );
    }
    else if ( what == "sponsor" ) go( ScreenE::SPONSOR );
    else if ( what == "crew" ) go( ScreenE::CREW );
    else if ( what == "news" )
    {
        go( ScreenE::NEWS );
        m_greeting = greet( "editor", "greet" );
    }
    else if ( what == "table" ) go( ScreenE::TABLE );
    else if ( what == "graveyard" ) go( ScreenE::GRAVEYARD );
    else if ( what == "crypt" ) go( ScreenE::CRYPT );
    else if ( what == "save" )
    {
        saveCareer();
        m_inCareer = false;
        m_audio.music( "title" );
        go( ScreenE::TITLE );
    }
}

// ---------------------------------------------------------------------------------------------------- the graveyard

void App::graveyard()
{
    backdrop();
    float k = ui::k();
    header( T( "Ehrenfriedhof" ), T( "Graves & Sons pflegen jedes Grab. Gegen Gebühr." ) );
    std::vector<const RivalState *> dead;
    for ( const RivalState &s : m_career.m_rivals )
        if ( !s.m_alive && s.m_died > 0 && g_data.rival( s.m_key ) ) dead.push_back( &s );
    std::sort( dead.begin(), dead.end(), []( const RivalState *a, const RivalState *b ) { return a->m_died > b->m_died; } );
    int &sel = m_sel[(int)ScreenE::GRAVEYARD];
    if ( !dead.empty() ) award( "mourner" );
    if ( dead.empty() )
    {
        ui::text( T( "Noch keine Gräber. Das wird sich ändern." ), 96 * k, 260 * k, 40, ui::Dim );
        sel = 0;
    }
    else
    {
        int n = (int)dead.size();
        sel = std::clamp( sel, 0, n - 1 );
        if ( m_in.left() || m_in.up() ) sel = ( sel + n - 1 ) % n;
        if ( m_in.right() || m_in.down() ) sel = ( sel + 1 ) % n;
        // A row of stones, the chosen one in the middle.
        static const char *causes[] = { "durchsiebt", "in die Luft gesprengt", "zerquetscht", "an einer Mauer zerschellt",
                                        "auf Krähenfüßen ausgeblutet", "verunglückt" };
        float cx = GetScreenWidth() * 0.5f, base = 640 * k, w = 300 * k, h = 380 * k, gap = 60 * k;
        for ( int i = std::max( 0, sel - 3 ); i <= std::min( n - 1, sel + 3 ); ++i )
        {
            float     x = cx + ( i - sel ) * ( w + gap ) - w * 0.5f;
            float     s = i == sel ? 1.0f : 0.82f;
            Rectangle r = { x + w * ( 1 - s ) * 0.5f, base - h * s, w * s, h * s };
            Color     stone = i == sel ? Color{ 128, 124, 120, 255 } : Color{ 82, 80, 80, 255 };
            DrawRectangleRec( { r.x, r.y + r.width * 0.5f, r.width, r.height - r.width * 0.5f }, stone );
            DrawCircleSector( { r.x + r.width * 0.5f, r.y + r.width * 0.5f }, r.width * 0.5f, 180, 360, 32, stone );
            DrawRectangleRec( { r.x - 12 * k, base, r.width + 24 * k, 18 * k }, { 48, 40, 34, 255 } );
            const RivalDef *d = g_data.rival( dead[i]->m_key );
            Color           ink = { 34, 30, 30, 255 };
            float           ty = r.y + r.width * 0.3f;
            ui::text( "\xE2\x80\xA0", r.x + r.width * 0.5f, ty - 30 * k * s, 56 * s, ink, ui::AlignE::CENTER );
            ty += 50 * k * s;
            for ( const std::string &l : ui::wrap( d->m_name, r.width - 30 * k, 30 * s ) )
            {
                ui::text( l, r.x + r.width * 0.5f, ty, 30 * s, ink, ui::AlignE::CENTER );
                ty += 34 * k * s;
            }
            ui::text( tf( "Renntag %d", dead[i]->m_died ), r.x + r.width * 0.5f, ty + 8 * k * s, 22 * s, ink, ui::AlignE::CENTER );
        }
        // The chosen one's story.
        const RivalState *g = dead[sel];
        const RivalDef   *d = g_data.rival( g->m_key );
        std::string       how = T( causes[std::clamp( g->m_cause, 0, 5 )] );
        std::string       by = g->m_killer == "_player" ? m_career.m_name
                             : g_data.rival( g->m_killer ) ? g_data.rival( g->m_killer )->m_name : "";
        const TrackDef   *td = g_data.track( g->m_where );
        std::string       line = tf( T( "Gestorben an Renntag %d" ), g->m_died ) + ( td ? std::string( T( " auf " ) ) + td->m_title.get() : "" ) +
                           ": " + how + ( by.empty() ? "" : std::string( T( ", besorgt von " ) ) + by ) + ".";
        Rectangle box = { 96 * k, base + 50 * k, GetScreenWidth() - 192 * k, 300 * k };
        ui::panel( box, 0.75f );
        float y = box.y + 18 * k;
        ui::text( line, box.x + 24 * k, y, 30, g->m_killer == "_player" ? ui::Warn : ui::Ink );
        y += 46 * k;
        if ( !g->m_words.empty() )
        {
            ui::text( T( "Letzte Worte: " ) + quote( g->m_words ), box.x + 24 * k, y, 28, ui::Gold );
            y += 42 * k;
        }
        for ( const std::string &l : ui::wrap( d->m_obit.get(), box.width - 48 * k, 26 ) )
        {
            if ( y > box.y + box.height - 34 * k ) break;
            ui::text( l, box.x + 24 * k, y, 26, ui::Dim );
            y += 32 * k;
        }
        ui::text( tf( T( "%d Gräber" ), n ), GetScreenWidth() - 96 * k, 200 * k, 28, ui::Dim, ui::AlignE::RIGHT );
    }
    hints( m_in.padUsed() ? T( "Links/Rechts blättern   ·   B zurück" ) : T( "Links/Rechts blättern   ·   Esc zurück" ) );
    if ( m_in.back() || m_in.accept() ) go( ScreenE::HUB );
}

// ---------------------------------------------------------------------------------------------------- offers

void App::offers()
{
    backdrop();
    float k = ui::k();
    header( T( "Renntag" ), tf( "Tag %d  ·  drei Angebote, ein Leben", m_career.m_day ) );
    moneyBox();
    int &sel = m_sel[(int)ScreenE::OFFERS];
    int  n = (int)m_career.m_offers.size();
    if ( n == 0 )
    {
        ui::text( T( "Heute keine Rennen." ), 96 * k, 240 * k, 40, ui::Ink );
        if ( m_in.back() || m_in.accept() ) go( ScreenE::HUB );
        return;
    }
    sel = std::clamp( sel, 0, n - 1 );
    if ( m_in.left() ) sel = ( sel + n - 1 ) % n;
    if ( m_in.right() ) sel = ( sel + 1 ) % n;
    float cw = ( GetScreenWidth() - 200 * k - ( n - 1 ) * 30 * k ) / n;
    for ( int i = 0; i < n; ++i )
    {
        const Offer    &o = m_career.m_offers[i];
        const TrackDef *td = g_data.track( o.m_track );
        const VenueDef *vd = td ? g_data.venue( td->m_venue ) : nullptr;
        Rectangle       r = { 100 * k + i * ( cw + 30 * k ), 210 * k, cw, 700 * k };
        ui::panel( r, 0.85f, i == sel ? ui::Accent : Color{ 160, 124, 70, 255 } );
        if ( i == sel ) ui::highlight( { r.x, r.y, r.width, 70 * k }, m_time );
        float y = r.y + 16 * k;
        ui::text( o.m_job != JobE::NONE ? T( "Auftrag von Graves" ) : o.m_mode == ModeE::DERBY ? T( "Derby" ) : o.m_mode == ModeE::LAST ? T( "Der Letzte geht" )
                  : o.m_mode == ModeE::HEIST ? T( "Sterbekasse" ) : o.m_mode == ModeE::CORTEGE ? T( "Trauerzug" ) : T( TierNames[o.m_tier] ), r.x + 24 * k, y, 40,
                  i == sel ? ui::Ink : ui::Gold );
        y += 70 * k;
        ui::text( td ? td->m_title.get() : o.m_track, r.x + 24 * k, y, 34, ui::Ink );
        y += 44 * k;
        ui::text( ( vd ? vd->m_title.get() : "" ) + ( o.m_reverse ? T( "  ·  rückwärts" ) : "" ), r.x + 24 * k, y, 24, ui::Dim );
        y += 40 * k;
        if ( o.m_mode != ModeE::DERBY ) ui::text( o.m_mode == ModeE::CORTEGE ? tf( T( "zwei Halbzeiten zu %d Runden" ), o.m_laps ) : tf( "%d Runden", o.m_laps ), r.x + 24 * k, y, 28, ui::Ink );
        if ( vd && m_career.dayPasses( o ) )
            ui::text( vd->dawns() ? T( "in den Morgen hinein" ) : T( "in die Nacht hinein" ), r.x + r.width - 24 * k, y + 3 * k, 24, ui::Accent, ui::AlignE::RIGHT );
        y += 44 * k;
        ui::text( ( o.m_mode == ModeE::HEIST ? T( "Je Geldsack: " ) + formatMoney( (long long)( o.m_purse * SackShare ) )
                                             : T( "Siegprämie: " ) + formatMoney( o.m_purse ) ), r.x + 24 * k, y, 28, ui::Gold );
        y += 38 * k;
        ui::text( T( "Startgeld: " ) + formatMoney( m_career.fee( o ) ), r.x + 24 * k, y, 28, m_career.fee( o ) > m_career.m_money ? ui::Warn : ui::Ink );
        y += 54 * k;
        if ( o.m_mode == ModeE::LAST || o.m_mode == ModeE::HEIST || o.m_mode == ModeE::CORTEGE )
        {
            for ( const std::string &l : ui::wrap( T( modeRule( o.m_mode ) ), r.width - 48 * k, 24 ) )
            {
                ui::text( l, r.x + 24 * k, y - 14 * k, 24, ui::Accent );
                y += 30 * k;
            }
            y += 8 * k;
        }
        if ( o.m_job != JobE::NONE )
        {
            // What Graves wants, and what he pays for it.
            ui::text( T( "Lohn: " ) + formatMoney( o.m_pay ) + T( "  ·  keine Ligapunkte" ), r.x + 24 * k, y - 14 * k, 26, ui::Good );
            y += 26 * k;
            const RivalDef *t = g_data.rival( o.m_target );
            std::string     what = o.m_job == JobE::COFFIN ? tf( T( "Ein Sarg auf dem Dach, Kundschaft drin. Ins Ziel, mit höchstens %d %% Schaden, sonst fällt er runter." ), (int)( CoffinLimit * 100 ) )
                                 : o.m_job == JobE::DEBTOR ? tf( T( "%s schuldet Graves & Sons Geld. Verschrotte den Wagen, und zwar eigenhändig." ), t ? t->m_name.c_str() : "?" )
                                 : o.m_job == JobE::ESCORT ? std::string( T( "Der Leichenwagen von Graves & Sons muss heil ins Ziel. Die Konkurrenz hat andere Pläne." ) )
                                                           : tf( T( "Neun Kränze liegen auf der Strecke. Sammle %d davon, bevor die anderen sie plattfahren." ), WreathsNeeded );
            for ( const std::string &l : ui::wrap( what, r.width - 48 * k, 24 ) )
            {
                ui::text( l, r.x + 24 * k, y, 24, ui::Ink );
                y += 30 * k;
            }
            y += 10 * k;
        }
        ui::text( T( "Gegner:" ), r.x + 24 * k, y, 24, ui::Dim );
        y += 34 * k;
        for ( const std::string &rk : o.m_rivals )
        {
            const RivalDef *d = g_data.rival( rk );
            if ( !d ) continue;
            DrawRectangle( (int)( r.x + 24 * k ), (int)( y + 4 * k ), (int)( 8 * k ), (int)( 22 * k ), d->m_colors[0] );
            ui::text( d->m_name + ( d->m_champion ? std::string( "  · " ) + T( "Champion" ) : std::string() ), r.x + 42 * k, y, 24, ui::Ink );
            y += 32 * k;
        }
    }
    if ( m_career.m_damage > 0.4f )
        ui::text( tf( "Achtung: dein Wagen ist zu %d %% Schrott.", (int)( m_career.m_damage * 100 ) ), 100 * k, 930 * k, 30, ui::Warn );
    hints( m_in.padUsed() ? T( "Links/Rechts wählen   ·   A antreten   ·   B zurück" ) : T( "Links/Rechts wählen   ·   Eingabe antreten   ·   Esc zurück" ) );
    if ( m_in.back() )
    {
        go( ScreenE::HUB );
        return;
    }
    if ( m_in.accept() || ( IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) ) )
    {
        const Offer &o = m_career.m_offers[sel];
        if ( m_career.m_damage >= 0.95f || !m_career.enter( o ) )
        {
            sound( SfxE::UI_DENY );
            return;
        }
        m_offer = o;
        int  player = 0;
        auto field = m_career.field( o, player );
        startRace( o.m_track, o.m_reverse, field, o.m_mode, o.m_laps, player, m_career.dayPasses( o ) );
    }
}

// ---------------------------------------------------------------------------------------------------- the garage

void App::garage()
{
    backdrop();
    float k = ui::k();
    static const char *tabs[] = { "Reparatur", "Tuning", "Autohaus", "Bordwaffen", "Lack" };
    counter( T( "Werkstatt" ), "mechanic" );
    moneyBox();
    if ( m_in.prevTab() ) m_tab = ( m_tab + 4 ) % 5;
    if ( m_in.nextTab() ) m_tab = ( m_tab + 1 ) % 5;
    float tx = 96 * k;
    for ( int i = 0; i < 5; ++i )
    {
        float w = ui::text( T( tabs[i] ), tx, 186 * k, 32, i == m_tab ? ui::Accent : ui::Dim );
        tx += w + 40 * k;
    }
    int      &sel = m_sel[(int)ScreenE::GARAGE];
    Rectangle area = { 96 * k, 260 * k, 940 * k, 640 * k };
    std::vector<std::string> items;
    std::vector<bool>        on;
    std::vector<std::string> keys;
    std::string              showModel;
    CarSetup                 next;             // the car with the upgrade the cursor is on
    bool                     isNext = false;
    const CarDef            *cur = g_data.car( m_career.m_car );
    if ( m_tab == 0 )
    {
        int cost = m_career.repairCost();
        items.push_back( cost > 0 ? T( "Reparieren: " ) + formatMoney( cost ) : T( "Der Wagen ist heil." ) );
        on.push_back( cost > 0 && m_career.m_money > 0 );
    }
    else if ( m_tab == 1 )
    {
        static const char *up[] = { "Motor", "Reifen", "Panzerung", "Bordkanone" };
        for ( int u = 0; u < 4; ++u )
        {
            int cost = m_career.upgradeCost( (UpE)u );
            items.push_back( tf( "%s  %d/%d", T( up[u] ), m_career.upgradeLevel( (UpE)u ), m_career.upgradeLevels( (UpE)u ) ) +
                             ( cost < 0 ? T( "   ·   ausgereizt" ) : "   ·   " + formatMoney( cost ) ) );
            on.push_back( cost >= 0 && cost <= m_career.m_money );
        }
    }
    else if ( m_tab == 2 )
    {
        items.push_back( T( "Eintauschwert deines Wagens: " ) + formatMoney( m_career.sellValue() ) );
        on.push_back( false );
        keys.push_back( "" );
        if ( const CarDef *u = g_data.car( m_career.m_used ) )
        {
            items.push_back( std::string( T( "Gebraucht: " ) ) + u->m_title.get() + "   ·   " + formatMoney( m_career.m_usedPrice ) );
            on.push_back( m_career.m_usedPrice <= m_career.m_money + m_career.sellValue() );
            keys.push_back( "_used" );
        }
        for ( const std::string &c : g_data.m_carOrder )
        {
            const CarDef &d = g_data.m_cars.at( c );
            if ( d.m_class >= 6 || d.m_league < m_career.m_league ) continue;
            int price = m_career.carPrice( c );
            items.push_back( d.m_title.get() + "   ·   " + formatMoney( price ) + ( c == m_career.m_car ? T( "   (deiner)" ) : "" ) );
            on.push_back( c != m_career.m_car && price <= m_career.m_money + m_career.sellValue() );
            keys.push_back( c );
        }
        sel = std::clamp( sel, 0, (int)items.size() - 1 );
        if ( sel == 0 && items.size() > 1 ) sel = 1;
        if ( sel < (int)keys.size() && keys[sel] == "_used" ) showModel = g_data.m_cars.at( m_career.m_used ).m_model;
        else if ( sel < (int)keys.size() && !keys[sel].empty() ) showModel = g_data.m_cars.at( keys[sel] ).m_model;
    }
    else if ( m_tab == 3 )
    {
        std::string current = m_career.m_gun.empty() && cur ? cur->m_gun : m_career.m_gun;
        for ( const std::string &gname : g_data.m_gunOrder )
        {
            const GunDef &gd = g_data.m_guns.at( gname );
            items.push_back( gd.m_title.get() + "   ·   " + ( gname == current ? T( "eingebaut" ) : formatMoney( m_career.gunPrice( gname ) ) ) );
            on.push_back( gname != current && m_career.gunPrice( gname ) <= m_career.m_money );
            keys.push_back( gname );
        }
    }
    int pick = m_tab == 4 ? -1 : menu( items, sel, area, 36, &on );
    if ( m_tab == 4 && paintShop( m_career.m_paint, sel, area ) && GetRandomValue( 0, 7 ) == 0 ) m_greeting = greet( "mechanic", "paint" );
    // The description of what is selected.
    std::string desc;
    if ( m_tab == 2 && sel < (int)keys.size() && keys[sel] == "_used" )
    {
        const RivalDef *from = g_data.rival( m_career.m_usedFrom );
        const RivalState *st = m_career.rival( m_career.m_usedFrom );
        desc = from && st && !st->m_alive
                   ? tf( T( "Aus dem Nachlass von %s. Nur einmal gefahren, und zwar zu Ende. Ein Drittel Schrott, ohne Tuning, ohne Garantie." ), from->m_name.c_str() )
                   : from ? tf( T( "Von %s, der Geld für Raketen brauchte. Ein Drittel Schrott, ohne Tuning, ohne Garantie." ), from->m_name.c_str() )
                          : std::string( T( "Herkunft unbekannt, Fragen unerwünscht. Ein Drittel Schrott, ohne Tuning, ohne Garantie." ) );
    }
    else if ( m_tab == 2 && sel < (int)keys.size() && !keys[sel].empty() )
    {
        const CarDef &d = g_data.m_cars.at( keys[sel] );
        CarSetup      s;
        s.m_car = keys[sel];
        CarStats st = carStats( s );
        desc = d.m_desc.get() + "\n" + tf( "Panzerung %d   Spitze %d km/h   Kraft %.1f   Grip %.2f", (int)st.m_hp, (int)( st.m_top * 3.6f ), st.m_power, st.m_grip );
    }
    else if ( m_tab == 3 && sel < (int)keys.size() )
        desc = g_data.m_guns.at( keys[sel] ).m_desc.get();
    else if ( m_tab == 1 )
    {
        static const char *keysUp[] = { "engine", "tires", "armor", "gun" };
        int                u = std::clamp( sel, 0, 3 );
        if ( const UpgradeDef *ud = g_data.upgrade( keysUp[u] ) ) desc = ud->m_desc.get();
        // What the next level gives and takes, in the car's own numbers.
        if ( m_career.upgradeCost( (UpE)u ) >= 0 )
        {
            CarSetup s = m_career.playerSetup(), &n = next;
            n = s;
            isNext = true;
            ( u == 0 ? n.m_engine : u == 1 ? n.m_tires : u == 2 ? n.m_armor : n.m_gunLv ) += 1;
            CarStats a = carStats( s ), b = carStats( n );
            if ( u == 0 )
                desc += "\n" + tf( T( "Nächste Stufe: Kraft %.1f » %.1f · Spitze %d » %d km/h · Heck unter Vollgas %d » %d %% weniger Grip" ),
                                   a.m_power, b.m_power, (int)( a.m_top * 3.6f ), (int)( b.m_top * 3.6f ), (int)( a.m_slip * 100 ),
                                   (int)( b.m_slip * 100 ) );
            else if ( u == 1 )
                desc += "\n" + tf( T( "Nächste Stufe: Grip %.2f » %.2f · Bremsen %.2f » %.2f · Spitze %d » %d km/h" ), a.m_grip, b.m_grip,
                                   a.m_brake, b.m_brake, (int)( a.m_top * 3.6f ), (int)( b.m_top * 3.6f ) );
            else if ( u == 2 )
                desc += "\n" + tf( T( "Nächste Stufe: Panzerung %d » %d · Gewicht %d » %d kg · Kraft %.1f » %.1f" ), (int)a.m_hp, (int)b.m_hp,
                                   (int)a.m_mass, (int)b.m_mass, a.m_power, b.m_power );
            else
                desc += "\n" + tf( T( "Nächste Stufe: Schaden %.1f » %.1f · Kadenz %.1f » %.1f · Munition %d » %d" ), a.m_damage, b.m_damage,
                                   a.m_rate, b.m_rate, (int)a.m_ammo, (int)b.m_ammo );
        }
    }
    if ( !desc.empty() )
    {
        float y = 920 * k;
        for ( const std::string &l : ui::wrap( desc, 940 * k, 26 ) )
        {
            ui::text( l, 96 * k, y, 26, ui::Ink );
            y += 32 * k;
        }
    }
    if ( showModel.empty() )
        carCard( { GetScreenWidth() - 760 * k, 200 * k, 700 * k, 760 * k }, isNext ? &next : nullptr );
    else
    {
        Paint p = m_career.m_paint;
        m_show.showroom( showModel, p, m_time * 0.5f, 7.5f );
        const Texture2D &t = m_show.texture();
        Rectangle        r = { GetScreenWidth() - 760 * k, 200 * k, 700 * k, 525 * k };
        ui::panel( r );
        DrawTexturePro( t, { 0, 0, (float)t.width, (float)-t.height }, r, { 0, 0 }, 0, WHITE );
    }
    if ( m_tab == 4 ) hints( m_in.padUsed() ? T( "LB/RB Bereich   ·   Links/Rechts ändern   ·   B zurück" ) : T( "Q/E Bereich   ·   Links/Rechts ändern   ·   Esc zurück" ) );
    else hints( m_in.padUsed() ? T( "LB/RB Bereich   ·   A kaufen   ·   B zurück" ) : T( "Q/E Bereich   ·   Eingabe kaufen   ·   Esc zurück" ) );
    if ( m_in.back() )
    {
        saveCareer();
        go( ScreenE::HUB );
        return;
    }
    if ( pick < 0 ) return;
    bool ok = false;
    if ( m_tab == 0 )
    {
        ok = m_career.repair();
        if ( ok ) m_greeting = greet( "mechanic", "repair" );
    }
    else if ( m_tab == 1 )
    {
        ok = m_career.upgrade( (UpE)pick );
        if ( ok ) m_greeting = greet( "mechanic", "upgrade" );
        bool full = true;
        for ( int u = 0; u < (int)UpE::COUNT; ++u ) full = full && m_career.upgradeLevel( (UpE)u ) >= m_career.upgradeLevels( (UpE)u );
        if ( ok && full ) award( "full_tune" );
    }
    else if ( m_tab == 2 && pick < (int)keys.size() && !keys[pick].empty() )
    {
        const RivalState *from = m_career.rival( m_career.m_usedFrom );
        bool              estate = keys[pick] == "_used" && from && !from->m_alive;
        ok = keys[pick] == "_used" ? m_career.buyUsed() : m_career.buyCar( keys[pick] );
        if ( ok ) m_greeting = greet( "mechanic", "buy" );
        if ( ok && estate ) award( "used_car" );
        if ( ok && g_data.car( m_career.m_car ) && g_data.car( m_career.m_car )->m_class >= 5 ) award( "top_car" );
    }
    else if ( m_tab == 3 && pick < (int)keys.size() )
        ok = m_career.buyGun( keys[pick] );
    if ( ok )
    {
        sound( SfxE::UI_CASH );
        saveCareer();
    }
    else if ( m_tab != 4 )
    {
        sound( SfxE::UI_DENY );
        m_greeting = greet( "mechanic", "broke" );
    }
}

// ---------------------------------------------------------------------------------------------------- the paint shop

namespace
{

struct Tin
{
    const char *m_name;
    Color       m_c;
};

/** @brief The tins on the shelf. */
const Tin Tins[] = {
    { "Blutrot", { 150, 20, 24, 255 } },        { "Feuerrot", { 212, 36, 28, 255 } },      { "Ziegel", { 160, 82, 45, 255 } },
    { "Kürbis", { 230, 120, 20, 255 } },        { "Warngelb", { 236, 192, 30, 255 } },     { "Messing", { 190, 150, 64, 255 } },
    { "Sand", { 204, 182, 132, 255 } },         { "Knochen", { 230, 226, 214, 255 } },     { "Leichentuch", { 250, 250, 248, 255 } },
    { "Giftgrün", { 80, 226, 40, 255 } },       { "Efeu", { 46, 122, 58, 255 } },          { "Grabmoos", { 62, 78, 42, 255 } },
    { "Flaschengrün", { 20, 66, 48, 255 } },    { "Türkis", { 42, 178, 168, 255 } },       { "Eisfach", { 150, 214, 226, 255 } },
    { "Leichenhallenblau", { 40, 84, 156, 255 } }, { "Mitternacht", { 22, 32, 72, 255 } }, { "Trauerviolett", { 92, 34, 116, 255 } },
    { "Kranzrosa", { 224, 92, 146, 255 } },     { "Magenta", { 206, 20, 128, 255 } },      { "Sargbraun", { 82, 50, 30, 255 } },
    { "Schlamm", { 104, 88, 62, 255 } },        { "Grundierung", { 112, 112, 118, 255 } }, { "Silber", { 188, 190, 196, 255 } },
    { "Anthrazit", { 52, 54, 60, 255 } },       { "Bestatterschwarz", { 16, 16, 20, 255 } },
};
constexpr int TinCount = (int)( sizeof Tins / sizeof *Tins );

int tinOf( Color c )
{
    for ( int i = 0; i < TinCount; ++i )
        if ( Tins[i].m_c.r == c.r && Tins[i].m_c.g == c.g && Tins[i].m_c.b == c.b ) return i;
    return -1;
}

const char *PatternNames[PatternCount] = { "ohne", "Rennstreifen", "Breiter Streifen", "Flammen", "Karos", "Warnstreifen", "Zweifarbig", "Blitz", "Tarnung", "Gerippe", "Spinnennetz", "Trauerflor" };
const char *EmblemNames[EmblemCount] = { "ohne", "Totenkopf", "Sarg", "Pik", "Schaufeln", "Sense", "Rabe", "Bombe", "Grabstein", "Schwarze Acht", "Kreuz", "Grablicht", "Gebrochenes Herz", "Würfel", "Anker", "Krone", "Katze" };
const char *CoatNames[CoatCount] = { "Hochglanz", "Metallic", "Matt", "Chrom" };

}   // namespace

bool App::paintShop( Paint &p, int &sel, Rectangle area )
{
    struct Row
    {
        std::string m_text;
        Color      *m_tin = nullptr;
        int        *m_value = nullptr;
        int         m_from = 0, m_count = 0;
    };
    auto tin = [&]( const char *what, Color &c ) { return Row{ std::string( T( what ) ) + T( tinOf( c ) < 0 ? "eigene Mischung" : Tins[tinOf( c )].m_name ), &c }; };
    Row  rows[] = {
        tin( "Grundfarbe: ", p.m_c[0] ),
        tin( "Zweite Farbe: ", p.m_c[1] ),
        tin( "Dritte Farbe: ", p.m_c[2] ),
        { std::string( T( "Lack: " ) ) + T( CoatNames[p.m_coat] ), nullptr, &p.m_coat, 0, CoatCount },
        { std::string( T( "Muster: " ) ) + T( PatternNames[p.m_pattern] ), nullptr, &p.m_pattern, 0, PatternCount },
        tin( "Farbe des Musters: ", p.m_mark ),
        { T( "Startnummer: " ) + ( p.m_number ? std::to_string( p.m_number ) : std::string( T( "ohne" ) ) ), nullptr, &p.m_number, 0, 100 },
        { std::string( T( "Emblem: " ) ) + T( EmblemNames[p.m_emblem] ), nullptr, &p.m_emblem, 0, EmblemCount },
        tin( "Farbe des Emblems: ", p.m_ink ),
        { std::string( T( "Strichliste der Abschüsse: " ) ) + T( p.m_tally < 0 ? "aus" : "an" ), nullptr, &p.m_tally, -1, 2 },
    };
    std::vector<std::string> items;
    for ( const Row &r : rows ) items.push_back( r.m_text );
    int   pick = menu( items, sel, area, 36 );
    float k = ui::k(), row = 36 * 1.45f * k;
    for ( size_t i = 0; i < items.size(); ++i )
        if ( rows[i].m_tin )
        {
            Rectangle q = { area.x + area.width - 130 * k, area.y + i * row + 2 * k, 90 * k, 34 * k };
            DrawRectangleRounded( q, 0.3f, 6, *rows[i].m_tin );
            DrawRectangleRoundedLinesEx( q, 0.3f, 6, 2 * k, ui::Dim );
        }
    int dir = m_in.left() ? -1 : m_in.right() || pick == sel ? 1 : 0;
    if ( !dir ) return false;
    Row &r = rows[(size_t)std::clamp( sel, 0, (int)items.size() - 1 )];
    if ( r.m_tin )
    {
        int at = tinOf( *r.m_tin );
        *r.m_tin = Tins[at < 0 ? 0 : ( at + dir + TinCount ) % TinCount].m_c;
    }
    else
        *r.m_value = r.m_from + ( std::min( *r.m_value, r.m_from + r.m_count - 1 ) - r.m_from + dir + r.m_count ) % r.m_count;
    sound( SfxE::UI_MOVE );
    return true;
}

void App::paintScreen()
{
    // The paint shop for the quick race's own car.
    backdrop();
    float k = ui::k();
    header( T( "Lackierwerkstatt" ) );
    paintShop( m_set.m_paint, m_sel[(int)ScreenE::PAINT], { 96 * k, 230 * k, 940 * k, 640 * k } );
    std::vector<std::string> cars;
    for ( const std::string &c : g_data.m_carOrder )
        if ( g_data.m_cars.at( c ).m_class < 6 ) cars.push_back( c );
    const CarDef *cd = cars.empty() ? nullptr : g_data.car( cars[(size_t)std::clamp( m_qCar, 0, (int)cars.size() - 1 )] );
    CarSetup own;   // the quick race's car, tuned as far as it is there (quickField)
    own.m_engine = own.m_tires = own.m_armor = 3;
    m_show.showroom( cd ? cd->m_model : "?", m_set.m_paint, m_time * 0.5f, 6.5f, &own );
    const Texture2D &t = m_show.texture();
    Rectangle        r = { GetScreenWidth() - 860 * k, 200 * k, 800 * k, 600 * k };
    ui::panel( r );
    DrawTexturePro( t, { 0, 0, (float)t.width, (float)-t.height }, r, { 0, 0 }, 0, WHITE );
    hints( m_in.padUsed() ? T( "Links/Rechts ändern   ·   B zurück" ) : T( "Links/Rechts ändern   ·   Esc zurück" ) );
    if ( !m_in.back() ) return;
    saveSettings();
    sound( SfxE::UI_BACK );
    go( ScreenE::QUICK );
}

// ---------------------------------------------------------------------------------------------------- the black market

void App::market()
{
    backdrop();
    float k = ui::k();
    counter( T( "Schwarzmarkt" ), "dealer" );
    moneyBox();
    int                     &sel = m_sel[(int)ScreenE::MARKET];
    std::vector<std::string> items, keys;
    std::vector<bool>        on;
    for ( const std::string &gname : g_data.m_gearOrder )
    {
        const GearDef &gd = g_data.m_gear.at( gname );
        if ( gd.m_league < m_career.m_league ) continue;
        int price = m_career.gearPrice( gname ), have = m_career.gearCount( gname ), max = m_career.gearMax( gname );
        items.push_back( gd.m_title.get() + tf( "   %d/%d", have, max ) + "   ·   " + formatMoney( price ) +
                         ( gd.m_pack > 1 ? tf( T( " für %d" ), gd.m_pack ) : "" ) );
        on.push_back( have < max && price <= m_career.m_money );
        keys.push_back( gname );
    }
    // Sabotage: one rival of the league, chosen with left/right.
    std::vector<std::string> roster;
    for ( const RivalState &r : m_career.m_rivals )
        if ( r.m_active && r.m_alive && r.m_league == m_career.m_league && r.m_key != "_player" ) roster.push_back( r.m_key );
    static int target = 0;
    if ( !roster.empty() )
    {
        target = std::clamp( target, 0, (int)roster.size() - 1 );
        const RivalDef *d = g_data.rival( roster[target] );
        items.push_back( m_career.m_sabotaged.empty()
                             ? std::string( T( "Sabotage: " ) ) + ( d ? d->m_name : roster[target] ) + "   ·   " + formatMoney( m_career.sabotagePrice() )
                             : std::string( T( "Sabotage bestellt: " ) ) + ( g_data.rival( m_career.m_sabotaged ) ? g_data.rival( m_career.m_sabotaged )->m_name : "" ) );
        on.push_back( m_career.m_sabotaged.empty() && m_career.sabotagePrice() <= m_career.m_money );
        keys.push_back( "_sabotage" );
    }
    int pick = menu( items, sel, { 96 * k, 220 * k, 1100 * k, 700 * k }, 36, &on );
    if ( sel < (int)keys.size() && keys[sel] == "_sabotage" )
    {
        int dir = m_in.left() ? -1 : m_in.right() ? 1 : 0;
        if ( dir && !roster.empty() ) target = ( target + dir + (int)roster.size() ) % (int)roster.size();
    }
    std::string desc = sel < (int)keys.size() && keys[sel] != "_sabotage" ? g_data.m_gear.at( keys[sel] ).m_desc.get()
                                                                           : T( "Ihr Wagen startet im nächsten Rennen halb kaputt. Wer erwischt wird, zahlt." );
    float y = 930 * k;
    for ( const std::string &l : ui::wrap( desc, GetScreenWidth() - 890 * k, 26 ) )
    {
        ui::text( l, 96 * k, y, 26, ui::Ink );
        y += 32 * k;
    }
    carCard( { GetScreenWidth() - 760 * k, 200 * k, 700 * k, 760 * k } );
    hints( m_in.padUsed() ? T( "A kaufen   ·   Links/Rechts: Sabotageziel   ·   B zurück" ) : T( "Eingabe kaufen   ·   Links/Rechts: Sabotageziel   ·   Esc zurück" ) );
    if ( m_in.back() )
    {
        saveCareer();
        go( ScreenE::HUB );
        return;
    }
    if ( pick < 0 ) return;
    bool ok = keys[pick] == "_sabotage" ? m_career.sabotage( roster[target] ) : m_career.buyGear( keys[pick] );
    if ( ok && keys[pick] == "_sabotage" ) award( "saboteur" );
    if ( ok )
    {
        sound( SfxE::UI_CASH );
        m_greeting = greet( "dealer", keys[pick] == "_sabotage" ? "sabotage" : "buy" );
        saveCareer();
    }
    else
    {
        sound( SfxE::UI_DENY );
        m_greeting = greet( "dealer", "broke" );
    }
}

// ---------------------------------------------------------------------------------------------------- the loan shark

void App::shark()
{
    backdrop();
    float k = ui::k();
    counter( T( "Kredithai" ), "shark" );
    moneyBox();
    const DifficultyDef &dif = g_data.difficulty( m_career.m_difficulty );
    int                  step = std::max( 250, m_career.purse() / 2 );
    long long            room = m_career.loanLimit() - m_career.m_loan;
    std::vector<std::string> items = {
        T( "Leihen: " ) + formatMoney( step ),
        T( "Leihen: alles, was geht (" ) + formatMoney( std::max( 0LL, room ) ) + ")",
        T( "Zurückzahlen: " ) + formatMoney( step ),
        T( "Zurückzahlen: alles" ),
    };
    std::vector<bool> on = { room >= step, room > 0, m_career.m_loan > 0 && m_career.m_money > 0, m_career.m_loan > 0 && m_career.m_money > 0 };
    int pick = menu( items, m_sel[(int)ScreenE::SHARK], { 96 * k, 220 * k, 1000 * k, 400 * k }, 38, &on );
    float y = 660 * k;
    ui::text( T( "Schulden: " ) + formatMoney( m_career.m_loan ), 96 * k, y, 34, m_career.m_loan > 0 ? ui::Warn : ui::Ink );
    y += 50 * k;
    ui::text( tf( "Zinsen: %d %% pro Renntag", (int)std::lround( dif.m_interest * 100 ) ), 96 * k, y, 30, ui::Dim );
    y += 44 * k;
    if ( m_career.m_loan > 0 )
        ui::text( tf( "Fällig an Tag %d. Danach kommen die Inkasso-Herren.", m_career.m_loanDue ), 96 * k, y, 30,
                  m_career.m_day >= m_career.m_loanDue ? ui::Warn : ui::Dim );
    hints( m_in.padUsed() ? T( "A wählen   ·   B zurück" ) : T( "Eingabe wählen   ·   Esc zurück" ) );
    if ( m_in.back() )
    {
        saveCareer();
        go( ScreenE::HUB );
        return;
    }
    bool ok = false;
    if ( pick == 0 ) ok = m_career.borrow( step );
    else if ( pick == 1 ) ok = m_career.borrow( (int)room );
    if ( ok && pick <= 1 ) award( "loan" );
    else if ( pick == 2 ) ok = m_career.repay( step );
    else if ( pick == 3 ) ok = m_career.repay( (int)m_career.m_loan );
    if ( pick >= 0 )
    {
        sound( ok ? SfxE::UI_CASH : SfxE::UI_DENY );
        m_greeting = greet( "shark", ok ? ( pick < 2 ? "borrow" : "repay" ) : "refuse" );
        if ( ok ) saveCareer();
    }
}

// ---------------------------------------------------------------------------------------------------- sponsors

void App::sponsor()
{
    backdrop();
    float k = ui::k();
    header( T( "Sponsoren" ), T( "Wer zahlt, bestimmt die Grabinschrift." ) );
    moneyBox();
    std::vector<std::string> keys = m_career.sponsors(), items;
    for ( const std::string &s : keys )
    {
        const SponsorDef *d = g_data.sponsor( s );
        items.push_back( ( d ? d->m_title.get() : s ) + ( s == m_career.m_sponsor ? T( "   (unter Vertrag)" ) : "" ) );
    }
    if ( items.empty() )
    {
        ui::text( T( "Niemand will dich. Noch nicht." ), 96 * k, 240 * k, 36, ui::Ink );
        if ( m_in.back() || m_in.accept() ) go( ScreenE::HUB );
        return;
    }
    int &sel = m_sel[(int)ScreenE::SPONSOR];
    int  pick = menu( items, sel, { 96 * k, 220 * k, 900 * k, 640 * k }, 36 );
    if ( const SponsorDef *d = g_data.sponsor( keys[std::clamp( sel, 0, (int)keys.size() - 1 )] ) )
    {
        Rectangle r = { 1060 * k, 220 * k, GetScreenWidth() - 1130 * k, 640 * k };
        ui::panel( r );
        float y = r.y + 20 * k;
        for ( const std::string &l : ui::wrap( d->m_desc.get(), r.width - 40 * k, 28 ) )
        {
            ui::text( l, r.x + 20 * k, y, 28, ui::Ink );
            y += 36 * k;
        }
        y += 20 * k;
        static const std::pair<const char *, const char *> conds[] = { { "win", "Sieg" }, { "podium", "Podest" }, { "wreck", "je Wrack" },
                                                                       { "clean", "ohne Kratzer" }, { "lap", "schnellste Runde" }, { "nogun", "ohne einen Schuss" } };
        for ( auto &c : conds )
        {
            auto it = d->m_bonus.find( c.first );
            if ( it == d->m_bonus.end() ) continue;
            ui::text( T( c.second ), r.x + 20 * k, y, 28, ui::Dim );
            ui::text( formatMoney( it->second ), r.x + r.width - 20 * k, y, 28, ui::Gold, ui::AlignE::RIGHT );
            y += 38 * k;
        }
    }
    hints( m_in.padUsed() ? T( "A unterschreiben   ·   B zurück" ) : T( "Eingabe unterschreiben   ·   Esc zurück" ) );
    if ( pick >= 0 )
    {
        m_career.sign( keys[pick] );
        award( "sponsor" );
        sound( SfxE::UI_STAMP );
        saveCareer();
    }
    if ( m_in.back() ) go( ScreenE::HUB );
}

// ---------------------------------------------------------------------------------------------------- the tabloid

const Texture2D *App::photo( const std::string &event, uint32_t pick )
{
    // The event's kind of picture (assets/news/<kind>_<n>.jpg), one of its takes.
    static const std::map<std::string, std::string> kinds = {
        { "player_wrecked", "crash" },  { "rival_dead", "funeral" },  { "feud_end", "funeral" },   { "player_win", "victory" },
        { "showdown_won", "victory" },  { "boss_won", "victory" },    { "player_podium", "victory" }, { "record", "victory" },
        { "player_spree", "victory" },  { "player_clean", "victory" }, { "player_lose", "defeat" },  { "showdown_lost", "defeat" },
        { "loan_overdue", "shark" },    { "loan_paid", "shark" },     { "bought_car", "dealer" },   { "bought_used", "dealer" },
        { "sabotage_done", "sabotage" }, { "sabotage_caught", "sabotage" }, { "feud", "feud" },     { "league_up", "league" },
        { "rookie", "league" },         { "day", "crowd" } };
    auto k = kinds.find( event );
    if ( k == kinds.end() ) return nullptr;
    for ( int n : { (int)( pick % 2 ) + 1, 1 } )
    {
        std::string file = m_opt.m_root + "/assets/news/" + k->second + "_" + std::to_string( n ) + ".jpg";
        auto        it = m_photos.find( file );
        if ( it != m_photos.end() ) return it->second.id ? &it->second : nullptr;
        Texture2D t = FileExists( file.c_str() ) ? LoadTexture( file.c_str() ) : Texture2D{};
        if ( t.id ) SetTextureFilter( t, TEXTURE_FILTER_BILINEAR );
        m_photos[file] = t;
        if ( t.id ) return &m_photos[file];
    }
    return nullptr;
}

void App::newsScreen()
{
    float k = ui::k();
    int   W = GetScreenWidth(), H = GetScreenHeight();
    // Old paper.
    DrawRectangleGradientV( 0, 0, W, H, { 222, 212, 188, 255 }, { 196, 184, 156, 255 } );
    Color ink = { 30, 24, 20, 255 }, red = { 150, 20, 18, 255 };
    ui::text( T( "Das Sensenblatt" ), W * 0.5f, 30 * k, 96, ink, ui::AlignE::CENTER );
    ui::text( tf( "Tag %d  ·  Unabhängig von allem außer dem Bestattungsgewerbe  ·  Preis: ein Stoßgebet", m_career.m_day ), W * 0.5f, 140 * k, 24, ink,
              ui::AlignE::CENTER );
    DrawRectangle( (int)( 60 * k ), (int)( 180 * k ), W - (int)( 120 * k ), (int)( 4 * k ), ink );
    // The newest first; the ads in their own column.
    std::vector<const NewsItem *> heads, ads;
    for ( auto it = m_career.m_news.rbegin(); it != m_career.m_news.rend(); ++it ) ( it->m_ad ? ads : heads ).push_back( &*it );
    float colW = ( W - 200 * k ) * 0.68f;
    float y = 210 * k, photoEnd = 0, photoW = 0;
    for ( size_t i = 0; i < heads.size(); ++i )
    {
        float size = i == 0 ? 52 : 34;
        // The front page's photo beside its text.
        float textW = colW;
        static const char *raceEvents[] = { "player_win", "player_podium", "showdown_won", "boss_won", "record", "player_spree",
                                            "player_clean", "player_lose", "showdown_lost", "rival_dead", "feud_end" };
        bool fromRace = false;
        for ( const char *e : raceEvents ) fromRace = fromRace || heads[0]->m_event == e;
        const Texture2D *own = i == 0 && fromRace && m_racePhoto.id && m_racePhotoDay == m_career.m_day ? &m_racePhoto : nullptr;
        if ( i == 0 )
            if ( const Texture2D *p = own ? own : photo( heads[0]->m_event, (uint32_t)heads[0]->m_head.size() ) )
            {
                float pw = colW * 0.36f, ph = pw * p->height / std::max( 1, p->width );
                Rectangle at = { 80 * k + colW - pw, y + 8 * k, pw, ph };
                DrawTexturePro( *p, { 0, 0, (float)p->width, (float)p->height }, at, { 0, 0 }, 0, { 236, 226, 206, 255 } );
                DrawRectangleLinesEx( at, 2, ink );
                photoEnd = at.y + at.height + 6 * k;
                photoW = pw + 24 * k;
            }
        if ( y < photoEnd ) textW = colW - photoW;   // also a second story beside it
        // Only whole stories, and none under the editor's word at the foot of the page.
        auto head = ui::wrap( heads[i]->m_head, textW, size ), text = ui::wrap( heads[i]->m_text, textW, 26 );
        if ( i > 0 && y + ( head.size() * size * 1.15f + text.size() * 31 ) * k > H - ( m_greeting.empty() ? 66 : 184 ) * k ) break;
        for ( const std::string &l : head )
        {
            ui::text( l, 80 * k, y, size, i == 0 ? red : ink );
            y += size * 1.15f * k;
        }
        for ( const std::string &l : text )
        {
            ui::text( l, 80 * k, y, 26, ink );
            y += 31 * k;
        }
        y += 24 * k;
    }
    float ax = 80 * k + colW + 40 * k, aw = W - ax - 80 * k, ay = 210 * k;
    ui::text( T( "Kleinanzeigen" ), ax, ay, 34, red );
    ay += 50 * k;
    for ( const NewsItem *a : ads )
    {
        if ( ay > H - 200 * k ) break;
        auto  lines = ui::wrap( a->m_text, aw - 30 * k, 24 );
        float h = lines.size() * 29 * k + 24 * k;
        DrawRectangleLinesEx( { ax, ay, aw, h }, 2, ink );
        float ly = ay + 12 * k;
        for ( const std::string &l : lines )
        {
            ui::text( l, ax + 15 * k, ly, 24, ink );
            ly += 29 * k;
        }
        ay += h + 18 * k;
    }
    if ( !m_greeting.empty() )
        ui::text( m_greeting, drawFace( "editor", { 80 * k, H - 172 * k, 88 * k, 110 * k } ) ? 186 * k : 80 * k, H - 104 * k, 24, { 90, 60, 40, 255 } );
    hints( m_in.padUsed() ? T( "A weiter" ) : T( "Eingabe weiter" ) );
    if ( m_in.accept() || m_in.back() || IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) )
    {
        sound( SfxE::UI_PAPER );
        go( ScreenE::HUB );
    }
}

void App::tableScreen()
{
    backdrop();
    float            k = ui::k();
    const LeagueDef *l = g_data.league( m_career.m_league );
    header( m_career.m_over ? ( m_career.m_won ? T( "Du hast den Grave Prix gewonnen" ) : T( "Pleite und begraben" ) ) : T( "Tabelle" ),
            l ? l->m_title.get() : T( "Finale" ) );
    moneyBox();
    Rectangle r = { 96 * k, 210 * k, 1000 * k, 700 * k };
    ui::panel( r );
    float y = r.y + 20 * k;
    auto  t = m_career.table();
    for ( size_t i = 0; i < t.size(); ++i )
    {
        bool me = std::get<2>( t[i] ).empty();
        ui::text( std::to_string( i + 1 ), r.x + 20 * k, y, 34, me ? ui::Gold : ui::Ink );
        ui::text( std::get<0>( t[i] ), r.x + 90 * k, y, 34, me ? ui::Gold : ui::Ink );
        ui::text( tf( "%d P", std::get<1>( t[i] ) ), r.x + r.width - 20 * k, y, 34, me ? ui::Gold : ui::Ink, ui::AlignE::RIGHT );
        y += 48 * k;
    }
    if ( l )
        ui::text( tf( "Showdown ab %d Punkten unter den ersten %d  ·  Saisontag %d/%d, danach beginnt die Tabelle von vorn", m_career.showdownPoints(),
                      m_career.showdownRank(),
                      m_career.m_leagueDay % SeasonDays + 1, SeasonDays ),
                  r.x + 20 * k, r.y + r.height - 50 * k, 24, ui::Dim );
    // The dead of this career.
    Rectangle d = { 1140 * k, 210 * k, GetScreenWidth() - 1210 * k, 700 * k };
    ui::panel( d );
    ui::text( T( "Auf dem Friedhof" ), d.x + 20 * k, d.y + 16 * k, 32, ui::Accent );
    float dy = d.y + 70 * k;
    for ( const RivalState &rs : m_career.m_rivals )
        if ( !rs.m_alive )
        {
            const RivalDef *rd = g_data.rival( rs.m_key );
            ui::text( "† " + ( rd ? rd->m_name : rs.m_key ) + tf( "  (Tag %d)", rs.m_died ), d.x + 20 * k, dy, 26, ui::Dim );
            dy += 34 * k;
            if ( dy > d.y + d.height - 40 * k ) break;
        }
    ui::text( tf( "Rennen %d  ·  Siege %d  ·  Wracks verursacht %d  ·  selbst verschrottet %d  ·  verdient %s", m_career.m_races, m_career.m_wins,
                  m_career.m_wrecks, m_career.m_wrecked, formatMoney( m_career.m_earned ).c_str() ),
              96 * k, 930 * k, 26, ui::Ink );
    hints( m_in.padUsed() ? T( "A / B zurück" ) : T( "Eingabe / Esc zurück" ) );
    if ( m_in.accept() || m_in.back() )
    {
        if ( m_career.m_over )
        {
            m_inCareer = false;
            m_audio.music( "title" );
            go( ScreenE::TITLE );
        }
        else
            go( ScreenE::HUB );
    }
}

}   // namespace grave
