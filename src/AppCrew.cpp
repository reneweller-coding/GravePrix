/**
 * @file AppCrew.cpp
 * @brief The crew's screens in the career: who sits in the four seats, who could be hired, what they do and what goes
 *        wrong with them; a chapter of somebody's story with its choices and how the one taken ends. The painted
 *        portraits of the people (assets/people).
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

const char *SeatNames[(int)SeatE::COUNT] = { "Schrauber", "Spitzel", "Hehler", "Dachschütze" };

/** @return a member's line about the colleague they like or cannot stand */
std::string company( const CrewDef &d )
{
    const CrewDef *a = g_data.crew( d.m_likes ), *b = g_data.crew( d.m_hates );
    std::string    s = a ? tf( "Mag %s.", a->m_name.c_str() ) : "";
    if ( b ) s += ( s.empty() ? "" : "  " ) + tf( "Kann %s nicht ausstehen.", b->m_name.c_str() );
    return s;
}

}   // namespace

const Texture2D *App::face( const std::string &key )
{
    std::string file = m_opt.m_root + "/assets/people/" + key + ".jpg";
    auto        it = m_photos.find( file );
    if ( it == m_photos.end() )
    {
        Texture2D t = FileExists( file.c_str() ) ? LoadTexture( file.c_str() ) : Texture2D{};
        if ( t.id )
        {
            GenTextureMipmaps( &t );
            SetTextureFilter( t, TEXTURE_FILTER_TRILINEAR );
        }
        it = m_photos.emplace( file, t ).first;
    }
    return it->second.id ? &it->second : nullptr;
}

bool App::drawFace( const std::string &key, Rectangle r, bool grey )
{
    const Texture2D *t = face( key );
    if ( !t ) return false;
    // The picture's middle in the frame's shape.
    float w = (float)t->width, h = w * r.height / r.width;
    if ( h > t->height )
    {
        h = (float)t->height;
        w = h * r.width / r.height;
    }
    DrawTexturePro( *t, { ( t->width - w ) * 0.5f, ( t->height - h ) * 0.25f, w, h }, r, { 0, 0 }, 0, grey ? Color{ 110, 104, 104, 255 } : WHITE );
    DrawRectangleLinesEx( r, std::max( 1.0f, 2 * ui::k() ), { 160, 124, 70, 255 } );
    return true;
}

void App::counter( const std::string &title, const std::string &who )
{
    float k = ui::k(), x = 70 * k;
    if ( drawFace( who, { x, 22 * k, 104 * k, 128 * k } ) ) x += 126 * k;
    ui::text( title, x, 34 * k, 56, ui::Ink );
    float y = 98 * k;
    for ( const std::string &l : ui::wrap( m_greeting, GetScreenWidth() - x - 520 * k, 25 ) )
    {
        if ( y > 130 * k ) break;
        ui::text( l, x + 2 * k, y, 25, ui::Gold );
        y += 28 * k;
    }
    DrawRectangle( (int)( 70 * k ), (int)( 158 * k ), (int)( 420 * k ), std::max( 2, (int)( 3 * k ) ), ui::Accent );
}

// ---------------------------------------------------------------------------------------------------- the crew

void App::crewScreen()
{
    backdrop();
    float k = ui::k();
    int   wages = m_career.crewWages();
    header( T( "Die Crew" ), wages > 0 ? tf( "Löhne an jedem Renntag: %s", formatMoney( wages ).c_str() ) : T( "Vier Plätze, zwölf Bewerber, keine Zeugnisse" ) );
    moneyBox();
    const std::vector<std::string> &all = g_data.m_crewOrder;
    if ( all.empty() || m_in.back() )
    {
        m_crewSure.clear();
        saveCareer();
        go( ScreenE::HUB );
        return;
    }
    int &sel = m_sel[(int)ScreenE::CREW], n = (int)all.size(), was = sel;
    sel = std::clamp( sel, 0, n - 1 );
    if ( m_in.up() ) sel = ( sel + n - 1 ) % n, sound( SfxE::UI_MOVE );
    if ( m_in.down() ) sel = ( sel + 1 ) % n, sound( SfxE::UI_MOVE );
    // The list, seat by seat.
    bool    pick = m_in.accept();
    Vector2 mp = GetMousePosition(), md = GetMouseDelta();
    float   y = 184 * k;
    SeatE   seat = SeatE::COUNT;
    for ( int i = 0; i < n; ++i )
    {
        const CrewDef   *d = g_data.crew( all[(size_t)i] );
        const CrewState *s = m_career.crew( d->m_key );
        if ( d->m_seat != seat )
        {
            seat = d->m_seat;
            y += 8 * k;
            ui::text( T( SeatNames[(int)seat] ), 82 * k, y, 24, ui::Gold );
            y += 32 * k;
        }
        Rectangle row = { 82 * k, y, 800 * k, 41 * k };
        if ( CheckCollisionPointRec( mp, row ) )
        {
            if ( md.x != 0 || md.y != 0 ) sel = i;
            if ( IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) && sel == i ) pick = true;
        }
        if ( i == sel ) ui::highlight( row, m_time );
        bool        on = s && s->m_hired, free = m_career.crewFree( *d );
        Color       c = on ? ui::Good : !free ? Color{ 90, 84, 80, 255 } : i == sel ? ui::Ink : ui::Dim;
        std::string state = on                          ? ( s->m_rest > 0 ? tf( "fehlt noch %d", s->m_rest ) : std::string( T( "an Bord" ) ) )
                            : s && s->m_gone            ? std::string( T( "über alle Berge" ) )
                            : m_career.m_league > d->m_from ? tf( "ab Liga %s", g_data.league( d->m_from ) ? g_data.league( d->m_from )->m_title.get().c_str() : "?" )
                            : s && m_career.m_day < s->m_back ? tf( "wieder ab Tag %d", s->m_back )
                                                        : tf( "%s am Tag", formatMoney( m_career.crewWage( *d ) ).c_str() );
        ui::text( d->m_name, row.x + 16 * k, y + 5 * k, 30, c );
        ui::text( state, row.x + row.width - 14 * k, y + 8 * k, 25, c, ui::AlignE::RIGHT );
        y += 42 * k;
    }
    if ( sel != was ) m_crewSure.clear();
    // What they did on the last race day.
    y += 16 * k;
    for ( const CrewNote &q : m_career.m_crewNotes )
        for ( const std::string &l : ui::wrap( q.m_text, 800 * k, 22 ) )
        {
            if ( y > GetScreenHeight() - 84 * k ) break;
            ui::text( l, 98 * k, y, 22, q.m_bad ? ui::Warn : ui::Ink );
            y += 26 * k;
        }
    // The one chosen.
    const CrewDef   &d = *g_data.crew( all[(size_t)sel] );
    const CrewState *s = m_career.crew( d.m_key );
    bool             on = s && s->m_hired, free = m_career.crewFree( d );
    Rectangle        r = { 920 * k, 184 * k, GetScreenWidth() - 990 * k, GetScreenHeight() - 184 * k - 78 * k };
    ui::panel( r );
    float pw = 304 * k, ph = 380 * k, x = r.x + 24 * k, tx = x + pw + 26 * k, tw = r.x + r.width - tx - 20 * k;
    if ( !drawFace( d.m_key, { x, r.y + 24 * k, pw, ph }, !on && !free ) ) tx = x, tw = r.width - 44 * k;
    float ty = r.y + 20 * k;
    ui::text( d.m_name, tx, ty, 42, ui::Ink );
    ty += 50 * k;
    for ( const std::string &l : ui::wrap( d.m_role.get(), tw, 25 ) ) ui::text( l, tx, ty, 25, ui::Gold ), ty += 30 * k;
    ty += 8 * k;
    ui::text( tf( "Lohn %s am Tag", formatMoney( m_career.crewWage( d ) ).c_str() ), tx, ty, 25, ui::Ink );
    ty += 34 * k;
    ui::text( T( "Loyalität" ), tx, ty, 25, ui::Dim );
    int loyal = s ? s->m_loyalty : 50;
    ui::bar( { tx + 130 * k, ty + 6 * k, std::min( tw - 130 * k, 250 * k ), 18 * k }, loyal * 0.01f, loyal < 25 ? ui::Warn : loyal < 60 ? ui::Gold : ui::Good );
    ty += 36 * k;
    ui::text( T( "Geschichte" ), tx, ty, 25, ui::Dim );
    ui::pips( tx + 130 * k, ty + 5 * k, s ? s->m_step : 0, 3, 20, ui::Gold );
    ty += 40 * k;
    for ( const std::string &l : ui::wrap( company( d ), tw, 23 ) ) ui::text( l, tx, ty, 23, ui::Dim ), ty += 27 * k;
    ty = std::max( ty, r.y + 24 * k + ph ) + 18 * k;
    float w = r.width - 48 * k;
    for ( const std::string &l : ui::wrap( d.m_about.get(), w, 25 ) ) ui::text( l, x, ty, 25, ui::Ink ), ty += 30 * k;
    ty += 6 * k;
    for ( const std::string &l : ui::wrap( d.m_quirk.get(), w, 25 ) ) ui::text( l, x, ty, 25, ui::Accent ), ty += 30 * k;
    ty += 12 * k;
    // The effects: what helps, then what does not (with their loyalty in it).
    std::vector<std::string> keys;
    for ( const auto &q : d.m_does ) keys.push_back( q.first );
    if ( s )
        for ( const auto &q : s->m_set )
            if ( !d.m_does.count( q.first ) ) keys.push_back( q.first );
    for ( bool bad : { false, true } )
        for ( const std::string &key : keys )
        {
            if ( crewDrawback( key ) != bad || key == "mishapsize" || key == "losssize" ) continue;
            float v = m_career.crewDoes( d, key );
            if ( bad && v <= 0 ) continue;
            if ( bad && key != "tithe" && key != "pride" ) v = std::min( 1.0f, v * m_career.crewLuck( d ) );
            std::string words = crewEffect( key, v, m_career.crewDoes( d, key == "loss" ? "losssize" : "mishapsize" ) );
            ui::text( ( bad ? "\xE2\x88\x92  " : "+  " ) + words, x, ty, 25, bad ? ui::Warn : ui::Good );
            ty += 31 * k;
        }
    // What Enter does.
    const CrewDef *old = m_career.hired( d.m_seat );
    std::string    what = on ? ( m_crewSure == d.m_key ? tf( "Noch einmal drücken: %s entlassen", d.m_name.c_str() ) : std::string( T( "Entlassen" ) ) )
                          : !free ? std::string()
                          : old   ? tf( "Einstellen für %s Handgeld, %s muss gehen", formatMoney( m_career.crewFee( d ) ).c_str(), old->m_name.c_str() )
                                  : tf( "Einstellen für %s Handgeld", formatMoney( m_career.crewFee( d ) ).c_str() );
    if ( !what.empty() )
        ui::text( what, x, r.y + r.height - 44 * k, 28, on ? ui::Warn : m_career.crewFee( d ) <= m_career.m_money ? ui::Gold : Color{ 120, 110, 104, 255 } );
    hints( m_in.padUsed() ? T( "A einstellen / entlassen   ·   B zurück" ) : T( "Eingabe einstellen / entlassen   ·   Esc zurück" ) );
    if ( !pick ) return;
    if ( on )
    {
        if ( m_crewSure != d.m_key )
        {
            m_crewSure = d.m_key;
            sound( SfxE::UI_MOVE );
            return;
        }
        m_career.dismiss( d.m_key );
        sound( SfxE::UI_PAPER );
    }
    else if ( m_career.hire( d.m_key ) )
    {
        sound( SfxE::UI_CASH );
        bool full = true;
        for ( int q = 0; q < (int)SeatE::COUNT; ++q ) full = full && m_career.hired( (SeatE)q );
        if ( full ) award( "crew_full" );
    }
    else
        sound( SfxE::UI_DENY );
    m_crewSure.clear();
    saveCareer();
}

// ---------------------------------------------------------------------------------------------------- a chapter

void App::chapterScreen()
{
    const ChapterDef *c = g_data.chapter( m_chapterKey );
    const CrewDef    *d = c ? g_data.crew( c->m_who ) : nullptr;
    if ( !d )
    {
        go( ScreenE::HUB );
        return;
    }
    backdrop();
    float     k = ui::k();
    Rectangle r = { GetScreenWidth() * 0.5f - 800 * k, 168 * k, 1600 * k, GetScreenHeight() - 168 * k - 78 * k };
    ui::panel( r, 0.92f );
    moneyBox();
    float pw = 408 * k, ph = 510 * k, x = r.x + 40 * k, tx = x + pw + 44 * k;
    if ( !drawFace( d->m_key, { x, r.y + 40 * k, pw, ph } ) ) tx = x;
    float tw = r.x + r.width - tx - 44 * k, y = r.y + 34 * k;
    ui::text( c->m_title.get(), tx, y, 48, ui::Gold );
    y += 62 * k;
    ui::text( d->m_name + "  ·  " + d->m_role.get(), tx, y, 25, ui::Dim );
    y += 48 * k;
    auto para = [&]( const std::string &p, float size, Color col ) {
        for ( const std::string &l : ui::wrap( p, tw, size ) )
        {
            ui::text( l, tx, y, size, col );
            y += size * 1.32f * k;
        }
        y += 16 * k;
    };
    if ( !m_chapterEnd.m_end )
    {
        for ( const std::string &p : c->prose() ) para( p, 34, ui::Ink );
        std::vector<std::string> items;
        std::vector<bool>        can;
        for ( const ChoiceDef &q : c->m_choices )
        {
            int         cost = (int)( q.m_cost * m_career.purse() );
            std::string s = q.m_text.get();
            if ( cost > 0 ) s += "   (" + formatMoney( -cost ) + ")";
            if ( q.m_chance < 1 ) s += "   " + tf( "(klappt zu %d %%)", (int)std::lround( q.m_chance * 100 ) );
            items.push_back( s );
            can.push_back( cost <= 0 || cost <= m_career.m_money );
        }
        float at = std::max( y + 14 * k, r.y + 40 * k + ph + 30 * k );
        int   pick = menu( items, m_sel[(int)ScreenE::CHAPTER], { x + 14 * k, at, r.width - 80 * k, r.y + r.height - at - 10 * k }, 32, &can );
        hints( m_in.padUsed() ? T( "A entscheiden" ) : T( "Eingabe entscheiden" ) );
        if ( pick < 0 ) return;
        m_chapterEnd = m_career.choose( pick );
        m_sel[(int)ScreenE::CHAPTER] = pick;
        if ( !m_chapterEnd.m_end ) return;
        sound( SfxE::UI_PAPER );
        if ( const CrewState *s = m_career.crew( d->m_key ); s && s->m_step >= 3 ) award( "crew_story" );
        saveCareer();
        return;
    }
    // What was said, how it went, what it changed.
    int pick = std::clamp( m_sel[(int)ScreenE::CHAPTER], 0, (int)c->m_choices.size() - 1 );
    para( c->m_choices[(size_t)pick].m_text.get(), 32, ui::Dim );
    para( m_chapterEnd.m_end->m_text.get(), 35, ui::Ink );
    y += 10 * k;
    for ( const std::string &s : m_chapterEnd.m_changes )
        if ( !s.empty() )
        {
            ui::text( s, tx, y, 30, ui::Gold );
            y += 38 * k;
        }
    hints( m_in.padUsed() ? T( "A weiter" ) : T( "Eingabe weiter" ) );
    if ( m_in.accept() || m_in.back() || IsMouseButtonPressed( MOUSE_BUTTON_LEFT ) )
    {
        sound( SfxE::UI_PAPER );
        m_sel[(int)ScreenE::CHAPTER] = 0;
        m_chapterEnd = {};
        go( ScreenE::HUB );
    }
}

}   // namespace grave
