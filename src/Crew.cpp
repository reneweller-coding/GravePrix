/**
 * @file Crew.cpp
 * @brief The career's crew (docs/DESIGN.md "The crew"): four seats, who can be hired, what they do and what goes
 *        wrong with them, their wages and loyalty, their stories in three chapters with choices that count.
 * @author Rene Weller
 */
#include "Career.h"

#include "Lang.h"

#include <algorithm>
#include <cmath>

namespace grave
{

namespace
{

constexpr int   HandBack = SeasonDays;      ///< days until someone who left in anger can be asked again
constexpr int   ChapterRest = 2;            ///< days between two chapters of anybody
constexpr float TipShare = 0.05f;           ///< (of the money) what someone who leaves in anger takes along

int percent( float v ) { return (int)std::lround( v * 100.0f ); }

/** @return a chapter's or a member's number for the dice */
uint32_t salted( const std::string &s, uint32_t h = 2166136261u )
{
    for ( char c : s ) h = ( h ^ (unsigned char)c ) * 16777619u;
    return h;
}

}   // namespace

bool crewDrawback( const std::string &key )
{
    static const char *bad[] = { "mishap", "mishapsize", "leak", "raid", "loss", "losssize", "tithe", "skip", "pride" };
    return std::any_of( std::begin( bad ), std::end( bad ), [&]( const char *b ) { return key == b; } );
}

std::string crewEffect( const std::string &key, float v, float size )
{
    int less = percent( 1.0f - v ), p = percent( v );
    if ( key == "repair" ) return tf( "Reparaturen %d %% billiger", less );
    if ( key == "upgrade" ) return tf( "Umbauten %d %% billiger", less );
    if ( key == "gear" ) return tf( "Schwarzmarkt %d %% billiger", less );
    if ( key == "sabotage" ) return tf( "Sabotage %d %% billiger und seltener entdeckt", less );
    if ( key == "fee" ) return v <= 0 ? std::string( T( "Kein Startgeld mehr" ) ) : tf( "Startgeld %d %% niedriger", less );
    if ( key == "loan" ) return tf( "Zinsen beim Kredithai %d %% niedriger", less );
    if ( key == "heal" ) return tf( "Flickt über Nacht %d %% des Schadens", p );
    if ( key == "tip" ) return tf( "%d %% am Tag: ein Rivale startet angeschlagen", p );
    if ( key == "offer" ) return T( "Jeden Tag ein Auftrag von Graves" );
    if ( key == "prize" ) return tf( "%d %% mehr Preisgeld", p );
    if ( key == "calm" ) return tf( "%d %% am Tag: eine Fehde kühlt ab", p );
    if ( key == "gunner" ) return tf( "Schießt vom Dach, Zielsicherheit %d %%", p );
    if ( key == "applause" ) return tf( "%d %% mehr Applausgeld", p );
    if ( key.rfind( "gift_", 0 ) == 0 )
    {
        const GearDef *g = g_data.gear( key.substr( 5 ) );
        return tf( "%d %% am Tag: %s geschenkt", p, g ? g->m_title.get().c_str() : "?" );
    }
    if ( key == "mishap" ) return tf( "%d %% am Tag: eine Panne, %d %% Schaden", p, percent( size ) );
    if ( key == "mishapsize" ) return tf( "Pannen machen nur noch %d %% Schaden", p );
    if ( key == "leak" ) return tf( "%d %% am Tag: ein Rivale wird wütend auf dich", p );
    if ( key == "raid" ) return tf( "%d %% am Tag: Ware wird beschlagnahmt", p );
    if ( key == "loss" ) return tf( "%d %% am Tag: %d %% deines Geldes sind weg", p, percent( size ) );
    if ( key == "tithe" ) return tf( "Spendet %d %% deines Preisgelds", p );
    if ( key == "skip" ) return tf( "%d %% am Tag: es wird nichts geflickt", p );
    if ( key == "pride" ) return v > 0 ? T( "Geht beim ersten Tag ohne Lohn" ) : T( "Bleibt auch ohne Lohn" );
    return "";
}

// ---------------------------------------------------------------------------------------------------- who is who

const CrewState *Career::crew( const std::string &key ) const
{
    for ( const CrewState &s : m_crew )
        if ( s.m_key == key ) return &s;
    return nullptr;
}

CrewState &Career::crewState( const std::string &key )
{
    for ( CrewState &s : m_crew )
        if ( s.m_key == key ) return s;
    m_crew.emplace_back();
    m_crew.back().m_key = key;
    return m_crew.back();
}

const CrewDef *Career::hired( SeatE seat ) const
{
    for ( const CrewState &s : m_crew )
        if ( const CrewDef *d = g_data.crew( s.m_key ); d && s.m_hired && d->m_seat == seat ) return d;
    return nullptr;
}

float Career::crewDoes( const CrewDef &d, const std::string &key ) const
{
    if ( const CrewState *s = crew( d.m_key ) )
        if ( auto it = s->m_set.find( key ); it != s->m_set.end() ) return it->second;
    auto it = d.m_does.find( key );
    return it != d.m_does.end() ? it->second : 0.0f;
}

float Career::crewLuck( const CrewDef &d ) const
{
    const CrewState *s = crew( d.m_key );
    return 1.5f - ( s ? s->m_loyalty : 50 ) * 0.01f;
}

float Career::crewSum( const std::string &key ) const
{
    float sum = 0;
    for ( const CrewState &s : m_crew )
        if ( const CrewDef *d = g_data.crew( s.m_key ); d && s.m_hired && s.m_rest <= 0 ) sum += crewDoes( *d, key );
    return sum;
}

float Career::crewFactor( const std::string &key ) const
{
    float f = 1;
    for ( const CrewState &s : m_crew )
        if ( const CrewDef *d = g_data.crew( s.m_key ); d && s.m_hired && s.m_rest <= 0 && ( d->m_does.count( key ) || s.m_set.count( key ) ) )
            f *= crewDoes( *d, key );
    return f;
}

// ---------------------------------------------------------------------------------------------------- hiring

int Career::crewWage( const CrewDef &d ) const { return std::max( 5, (int)std::lround( d.m_wage * purse() / 5.0f ) * 5 ); }

int Career::crewWages() const
{
    int sum = 0;
    for ( const CrewState &s : m_crew )
        if ( const CrewDef *d = g_data.crew( s.m_key ); d && s.m_hired ) sum += crewWage( *d );
    return sum;
}

bool Career::crewFree( const CrewDef &d ) const
{
    const CrewState *s = crew( d.m_key );
    return m_league <= d.m_from && !( s && ( s->m_hired || s->m_gone || m_day < s->m_back ) );
}

bool Career::hire( const std::string &key )
{
    const CrewDef *d = g_data.crew( key );
    if ( !d || !crewFree( *d ) || m_money < crewFee( *d ) ) return false;
    m_money -= crewFee( *d );
    if ( const CrewDef *old = hired( d->m_seat ) ) dismiss( old->m_key );
    CrewState &s = crewState( key );
    s.m_hired = true;
    s.m_next = std::max( s.m_next, m_day + 2 );
    return true;
}

void Career::dismiss( const std::string &key )
{
    CrewState &s = crewState( key );
    if ( !s.m_hired ) return;
    s.m_hired = false;
    s.m_back = m_day + 3;
    s.m_loyalty = std::min( s.m_loyalty, 40 );
    if ( const ChapterDef *c = g_data.chapter( m_chapter ); c && c->m_who == key ) m_chapter.clear();
    // Friends take it badly.
    for ( CrewState &o : m_crew )
        if ( const CrewDef *d = g_data.crew( o.m_key ); d && o.m_hired && d->m_likes == key ) o.m_loyalty = std::max( 1, o.m_loyalty - 5 );
}

// ---------------------------------------------------------------------------------------------------- a day

void Career::crewNote( const CrewDef &d, const std::string &text, bool bad )
{
    if ( !text.empty() ) m_crewNotes.push_back( { d.m_key, text, bad } );
}

void Career::crewLeaves( CrewState &s, const CrewDef &d )
{
    long long take = std::clamp<long long>( (long long)( m_money * TipShare ), 0, purse() / 2 );
    m_money -= take;
    s.m_hired = false;
    s.m_back = m_day + HandBack;
    s.m_loyalty = 40;
    std::string text = d.line( "leave", (uint32_t)m_day );
    if ( take > 0 ) text += " (" + formatMoney( -take ) + ")";
    crewNote( d, text, true );
}

void Career::crewDay( RaceReport &rep )
{
    m_crewNotes.clear();
    m_tip.clear();
    Rng  r = rng( 4711 );
    bool good = !rep.m_wrecked;
    // The rivals of the league, for whoever has dealings with them.
    std::vector<RivalState *> league;
    for ( RivalState &s : m_rivals )
        if ( s.m_active && s.m_alive && s.m_league == m_league && s.m_key != "_player" ) league.push_back( &s );
    auto named = []( const RivalState &s ) { const RivalDef *d = g_data.rival( s.m_key ); return d ? d->m_name : s.m_key; };
    for ( CrewState &s : m_crew )
    {
        const CrewDef *d = g_data.crew( s.m_key );
        if ( !d || !s.m_hired ) continue;
        ++s.m_days;
        // Wages, and what they think of the day, of the company.
        int gain = 0, wage = crewWage( *d );
        if ( m_money >= wage )
        {
            m_money -= wage;
            rep.m_wages += wage;
            gain += 1;
        }
        else if ( crewDoes( *d, "pride" ) > 0 )
        {
            crewLeaves( s, *d );
            continue;
        }
        else
        {
            gain -= 15;
            crewNote( *d, tf( "%s hat heute keinen Lohn bekommen.", d->m_name.c_str() ), true );
        }
        gain += !good ? -3 : rep.m_place == 1 ? 3 : rep.m_place <= 3 ? 1 : 0;
        if ( const CrewState *o = crew( d->m_likes ); o && o->m_hired ) gain += 1;
        if ( const CrewState *o = crew( d->m_hates ); o && o->m_hired ) gain -= 2;
        if ( s.m_loyalty >= 80 ) gain = std::min( gain, 1 );
        s.m_loyalty = std::min( 100, s.m_loyalty + gain );
        if ( s.m_loyalty <= 0 )
        {
            crewLeaves( s, *d );
            continue;
        }
        if ( s.m_rest > 0 )
        {
            if ( --s.m_rest == 0 ) crewNote( *d, tf( "%s ist wieder da.", d->m_name.c_str() ), false );
            continue;
        }
        // Their work.
        float luck = crewLuck( *d );
        auto  strikes = [&]( const char *key ) { return r.chance( crewDoes( *d, key ) * luck ); };
        auto  strike = [&]() { return d->line( "strike", (uint32_t)( m_day + s.m_days ) ); };
        float heal = crewDoes( *d, "heal" );
        if ( heal > 0 )
        {
            if ( strikes( "skip" ) ) crewNote( *d, strike(), true );
            else
            {
                float before = m_damage;
                m_damage *= 1.0f - heal;
                if ( before - m_damage > 0.015f ) crewNote( *d, tf( "%s flickt über Nacht: %d %% weniger Schaden.", d->m_name.c_str(), percent( before - m_damage ) ), false );
            }
        }
        std::vector<std::string> gifts;
        for ( const auto &q : d->m_does ) gifts.push_back( q.first );
        for ( const auto &q : s.m_set )
            if ( !d->m_does.count( q.first ) ) gifts.push_back( q.first );
        for ( const std::string &g : gifts )
            if ( g.rfind( "gift_", 0 ) == 0 && r.chance( crewDoes( *d, g ) ) && addGear( g.substr( 5 ), 1 ) > 0 )
                crewNote( *d, tf( "%s bringt etwas mit: %s.", d->m_name.c_str(), g_data.gear( g.substr( 5 ) )->m_title.get().c_str() ), false );
        if ( r.chance( crewDoes( *d, "tip" ) ) && m_tip.empty() && !league.empty() && m_league > 0 )
        {
            const RivalState &v = *league[(size_t)r.below( (int)league.size() )];
            m_tip = v.m_key;
            crewNote( *d, tf( "%s weiß: %s startet beim nächsten Rennen angeschlagen.", d->m_name.c_str(), named( v ).c_str() ), false );
        }
        if ( r.chance( crewDoes( *d, "calm" ) ) )
            for ( RivalState *v : league )
                if ( v->m_grudge > 0 )
                {
                    --v->m_grudge;
                    crewNote( *d, tf( "%s hat mit %s geredet. Die Fehde kühlt ab.", d->m_name.c_str(), named( *v ).c_str() ), false );
                    break;
                }
        // What goes wrong.
        if ( strikes( "mishap" ) && m_damage < 0.9f )
        {
            m_damage = std::min( 0.9f, m_damage + crewDoes( *d, "mishapsize" ) );
            crewNote( *d, strike(), true );
        }
        if ( strikes( "leak" ) && !league.empty() )
        {
            RivalState &v = *league[(size_t)r.below( (int)league.size() )];
            if ( v.m_grudge < 3 )
            {
                ++v.m_grudge;
                crewNote( *d, strike(), true );
            }
        }
        if ( strikes( "raid" ) )
        {
            std::vector<std::string> have;
            for ( const std::string &g : g_data.m_gearOrder )
                if ( gearCount( g ) > 0 ) have.push_back( g );
            if ( !have.empty() )
            {
                addGear( have[(size_t)r.below( (int)have.size() )], -1 );
                crewNote( *d, strike(), true );
            }
        }
        if ( strikes( "loss" ) && m_money > 100 )
        {
            long long lost = std::clamp<long long>( (long long)( m_money * crewDoes( *d, "losssize" ) ), 5, std::max( 10, purse() / 2 ) );
            m_money -= lost;
            crewNote( *d, strike() + " (" + formatMoney( -lost ) + ")", true );
        }
        if ( rep.m_prize > 0 && crewDoes( *d, "tithe" ) > 0 && r.chance( 0.3f ) ) crewNote( *d, strike(), true );
    }
    // The next chapter of whoever has waited longest.
    if ( !m_chapter.empty() || !rep.m_story.empty() || rep.m_promoted || m_over || m_day + 1 < m_chapterDay ) return;
    const CrewState *next = nullptr;
    for ( const CrewState &s : m_crew )
        if ( s.m_hired && s.m_rest <= 0 && s.m_step < 3 && m_day + 1 >= s.m_next && ( !next || s.m_next < next->m_next ) ) next = &s;
    if ( !next ) return;
    const ChapterDef *best = nullptr;
    for ( const auto &[key, c] : g_data.m_chapters )
    {
        if ( c.m_who != next->m_key || c.m_step != next->m_step + 1 ) continue;
        bool marked = !c.m_needs.empty() && std::find( next->m_marks.begin(), next->m_marks.end(), c.m_needs ) != next->m_marks.end();
        if ( marked || ( c.m_needs.empty() && !best ) ) best = &c;
        if ( marked ) break;
    }
    if ( best ) m_chapter = best->m_key;
}

// ---------------------------------------------------------------------------------------------------- the stories

ChapterEnd Career::choose( int choice )
{
    ChapterEnd        out;
    const ChapterDef *c = g_data.chapter( m_chapter );
    const CrewDef    *d = c ? g_data.crew( c->m_who ) : nullptr;
    if ( !d || choice < 0 || choice >= (int)c->m_choices.size() ) return out;
    const ChoiceDef &ch = c->m_choices[(size_t)choice];
    int              cost = (int)( ch.m_cost * purse() );
    if ( cost > 0 && m_money < cost ) return out;
    m_money -= cost;
    CrewState &s = crewState( d->m_key );
    Rng        r = rng( salted( m_chapter ) + (uint32_t)choice * 7919u );
    out.m_good = ch.m_chance >= 1.0f || r.chance( ch.m_chance );
    out.m_end = out.m_good ? &ch.m_good : &ch.m_bad;
    std::vector<RivalState *> league;
    for ( RivalState &v : m_rivals )
        if ( v.m_active && v.m_alive && v.m_league == m_league && v.m_key != "_player" ) league.push_back( &v );
    if ( cost > 0 ) out.m_changes.push_back( formatMoney( -cost ) );
    for ( const auto &[key, v] : out.m_end->m_does )
    {
        if ( key == "loyal" )
        {
            s.m_loyalty = std::clamp( s.m_loyalty + (int)std::lround( v ), 1, 100 );
            out.m_changes.push_back( tf( "Loyalität %+d", (int)std::lround( v ) ) );
        }
        else if ( key == "money" )
        {
            long long sum = (long long)std::lround( v * purse() / 5.0f ) * 5;
            if ( sum < 0 ) sum = std::max( sum, -std::max( 0LL, m_money ) );
            m_money += sum;
            if ( sum ) out.m_changes.push_back( ( sum > 0 ? "+" : "" ) + formatMoney( sum ) );
        }
        else if ( key == "damage" )
        {
            float before = m_damage;
            m_damage = v > 0 ? std::max( m_damage, std::min( 0.9f, m_damage + v ) ) : std::max( 0.0f, m_damage + v );
            if ( int p = percent( m_damage - before ) ) out.m_changes.push_back( tf( "Schaden am Wagen %+d %%", p ) );
        }
        else if ( key == "grudge" )
        {
            // So many rivals more (picked), or fewer, that want the player's head; -9 and below: nobody any more.
            int n = (int)std::lround( v );
            for ( ; n > 0 && !league.empty(); --n )
            {
                RivalState     &w = *league[(size_t)r.below( (int)league.size() )];
                const RivalDef *wd = g_data.rival( w.m_key );
                if ( w.m_grudge < 3 ) ++w.m_grudge;
                out.m_changes.push_back( tf( "%s ist wütend auf dich", wd ? wd->m_name.c_str() : "?" ) );
            }
            if ( n < 0 )
            {
                int calmed = 0;
                for ( RivalState *w : league )
                    if ( w->m_grudge > 0 && calmed < -n )
                    {
                        w->m_grudge = n <= -9 ? 0 : w->m_grudge - 1;
                        ++calmed;
                    }
                if ( calmed ) out.m_changes.push_back( calmed == 1 ? std::string( T( "Eine Fehde kühlt ab" ) ) : tf( "%d Fehden kühlen ab", calmed ) );
            }
        }
        else if ( key == "rest" )
        {
            s.m_rest = (int)std::lround( v );
            out.m_changes.push_back( s.m_rest == 1 ? tf( "%s fehlt einen Tag", d->m_name.c_str() ) : tf( "%s fehlt %d Tage", d->m_name.c_str(), s.m_rest ) );
        }
        else if ( key == "leave" )
        {
            s.m_hired = false;
            s.m_gone = true;
            out.m_changes.push_back( tf( "%s verlässt die Crew", d->m_name.c_str() ) );
        }
        else if ( key.rfind( "gift_", 0 ) == 0 )
        {
            int n = addGear( key.substr( 5 ), (int)std::lround( v ) );
            if ( n > 0 ) out.m_changes.push_back( tf( "+%d %s", n, g_data.gear( key.substr( 5 ) )->m_title.get().c_str() ) );
        }
        else if ( key.rfind( "set_", 0 ) == 0 )
        {
            std::string what = key.substr( 4 );
            s.m_set[what] = v;
            out.m_changes.push_back( crewEffect( what, v, crewDoes( *d, what == "loss" ? "losssize" : "mishapsize" ) ) );
        }
    }
    if ( !out.m_end->m_mark.empty() ) s.m_marks.push_back( out.m_end->m_mark );
    ++s.m_step;
    s.m_next = m_day + 3 + r.below( 3 );
    m_chapterDay = m_day + ChapterRest;
    m_chapter.clear();
    return out;
}

}   // namespace grave
