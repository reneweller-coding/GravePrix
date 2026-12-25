/**
 * @file CareerSim.cpp
 * @brief --careersim: a career played by the computer without a window (the player's car driven by a computer
 *        driver of middling skill): it repairs, upgrades, buys cars and gear, picks offers, takes the showdowns, and
 *        reports per league how long it took and how the money went. The test that the economy holds together.
 * @author Rene Weller
 */
#include "Career.h"
#include "Tools.h"

#include <algorithm>
#include <cstdio>
#include <tuple>

namespace grave
{

namespace
{

/** @brief Spends money as a sensible player would. */
void shop( Career &c )
{
    long long reserve = c.purse() / 2;
    if ( c.m_damage > 0.25f ) c.repair();
    if ( c.m_loan > 0 && c.m_money > c.purse() ) c.repay( (int)( c.m_money - c.purse() ) );
    // A better car when it can be paid with money to spare.
    std::string best;
    int         bestClass = g_data.car( c.m_car ) ? g_data.car( c.m_car )->m_class : 0;
    for ( const std::string &k : g_data.m_carOrder )
    {
        const CarDef &d = g_data.m_cars.at( k );
        if ( d.m_class <= bestClass || d.m_class >= 6 || d.m_league < c.m_league ) continue;
        if ( c.carPrice( k ) + c.purse() <= c.m_money + c.sellValue() )
        {
            best = k;
            bestClass = d.m_class;
        }
    }
    // Today's used car when it is a class up and leaves half a purse.
    if ( const CarDef *u = g_data.car( c.m_used ) )
        if ( u->m_class > bestClass && c.m_usedPrice + c.purse() / 2 <= c.m_money + c.sellValue() )
        {
            c.buyUsed();
            return;
        }
    if ( !best.empty() ) c.buyCar( best );
    // An outclassed car gets no upgrades: the money goes into the next car.
    const CarDef *now = g_data.car( c.m_car );
    bool          outclassed = now && c.m_league > 0 && now->m_class < 6 - c.m_league;
    for ( int round = 0; round < 8 && !outclassed; ++round )
    {
        // Armour and gun first while they lag behind, then the cheapest.
        int cheapest = -1, cost = 1 << 30;
        for ( int u = 0; u < (int)UpE::COUNT; ++u )
        {
            int k = c.upgradeCost( (UpE)u );
            if ( k < 0 ) continue;
            bool first = ( u == (int)UpE::ARMOR || u == (int)UpE::GUN ) && c.upgradeLevel( (UpE)u ) < 2;
            int  score = first ? k / 4 : k;
            if ( score < cost )
            {
                cost = score;
                cheapest = u;
            }
        }
        if ( cheapest >= 0 ) cost = c.upgradeCost( (UpE)cheapest );
        if ( cheapest < 0 || cost + reserve > c.m_money ) break;
        c.upgrade( (UpE)cheapest );
    }
    for ( const char *g : { "mine", "nitro", "rocket", "oil", "wreath", "harpoon", "coffin" } )
        if ( !outclassed && g_data.gear( g ) && c.gearPrice( g ) + reserve * 2 < c.m_money && c.gearCount( g ) < 3 ) c.buyGear( g );
}

}   // namespace

int toolCareerSim( const Options &opt )
{
    int      difficulty = (int)opt.num( "--difficulty", 2 );
    int      maxDays = (int)opt.num( "--days", 160 );
    uint32_t seed = (uint32_t)opt.num( "--seed", 5 );
    Career   c;
    Paint    paint;
    c.start( "Bot", paint, difficulty, seed );
    // --final CAR: straight into the final against Graves in that car, fully upgraded and rich, until it is won (the
    // final's balance without a whole career before it).
    if ( opt.has( "--final" ) )
    {
        const CarDef *fc = g_data.car( opt.value( "--final", "reaper" ) );
        if ( !fc )
        {
            printf( "error: no car \"%s\"\n", opt.value( "--final" ).c_str() );
            return 1;
        }
        c.m_car = fc->m_name;
        c.m_up[(int)UpE::ENGINE] = fc->m_upEngine;
        c.m_up[(int)UpE::TIRES] = fc->m_upTires;
        c.m_up[(int)UpE::ARMOR] = fc->m_upArmor;
        c.m_up[(int)UpE::GUN] = fc->m_upGun;
        c.m_league = (int)opt.num( "--from", 0 );   // --from LEAGUE: that league's race days instead of the final
        c.m_money = 3000000;
    }
    std::string off = opt.value( "--without" );
    static const std::pair<const char *, int> parts[] = {
        { "draft", World::NO_DRAFT }, { "gear", World::NO_NEW_GEAR }, { "cuts", World::NO_CUTS }, { "ramps", World::NO_RAMPS }, { "pieces", World::NO_PIECES }, { "wheels", World::NO_WHEELS } };
    for ( const auto &p : parts )
        if ( off.find( p.first ) != std::string::npos ) World::s_without |= p.second;
    if ( c.m_offers.empty() )
    {
        printf( "error: no offers on day 1 (no tracks or leagues?)\n" );
        return 1;
    }
    int  leagueStart = 1, lastLeague = c.m_league;
    int  dead = 0, wins = 0, showdowns = 0;
    // --crew KEY,KEY ... or --crew all (the first of every seat): hired as soon as the money is there; their chapters
    // are answered by the dice.
    std::vector<std::string> crew;
    if ( opt.has( "--crew" ) )
    {
        std::string list = opt.value( "--crew" ), word;
        if ( list == "all" ) list = "gertie,walt,colin,bart";
        for ( char ch : list + "," )
            if ( ch != ',' ) word += ch;
            else if ( !word.empty() ) crew.push_back( word ), word.clear();
    }
    long long wages = 0;
    int       chapters = 0, left = 0;
    Rng       dice;
    dice.seed( seed * 31 + 7 );
    long long minMoney = c.m_money;
    printf( "day league   money    debt  car            rank  pts  event\n" );
    while ( !c.m_over && c.m_day <= maxDays )
    {
        if ( const ChapterDef *ch = g_data.chapter( c.m_chapter ) )
        {
            int n = (int)ch->m_choices.size(), pick = dice.below( n );
            while ( ch->m_choices[(size_t)pick].m_cost * c.purse() * 2 > c.m_money && ch->m_choices[(size_t)pick].m_cost > 0 ) pick = ( pick + 1 ) % n;
            std::string key = c.m_chapter;
            ChapterEnd  end = c.choose( pick );
            ++chapters;
            if ( opt.has( "--tell" ) )
            {
                printf( "    chapter %s, choice %d, %s:", key.c_str(), pick + 1, end.m_good ? "good" : "bad" );
                for ( const std::string &q : end.m_changes ) printf( " %s;", q.c_str() );
                printf( "\n" );
            }
        }
        for ( const std::string &k : crew )
            if ( const CrewDef *d = g_data.crew( k ); d && !c.hired( d->m_seat ) && c.m_money > c.purse() / 2 + 2 * c.crewFee( *d ) ) c.hire( k );
        shop( c );
        if ( c.m_damage >= 0.95f )
        {
            // Too broke to repair: the loan shark.
            c.borrow( std::max( 0, std::min( c.repairCost() - (int)c.m_money, c.loanLimit() - (int)c.m_loan ) ) );
            c.repair();
        }
        Offer o;
        // --duels (with --final CAR --from LEAGUE): nothing but duels with that league's champion.
        bool  only = opt.has( "--duels" );
        if ( only ) c.m_league = lastLeague = (int)opt.num( "--from", 1 );
        bool  duel = only || ( c.showdownReady() && !opt.has( "--from" ) );
        if ( duel )
        {
            o = c.showdown();
            ++showdowns;
        }
        else
        {
            if ( c.m_offers.empty() ) break;
            int pick = 1;
            if ( c.m_damage > 0.5f || c.m_money < c.m_offers[1].m_fee ) pick = 0;
            else if ( c.m_money > c.purse() * 3 && c.m_money >= c.m_offers[2].m_fee ) pick = 2;
            if ( c.m_offers[(size_t)pick].m_mode == ModeE::DERBY ) pick = pick == 0 ? 1 : 0;   // derbies are for the brave
            // --jobs: Graves' job now and then (the economy's measurements leave them out).
            if ( opt.has( "--jobs" ) && c.m_offers.size() > 3 && c.m_day % 2 == 0 ) pick = 3;
            o = c.m_offers[(size_t)std::min( pick, (int)c.m_offers.size() - 1 )];
            if ( !c.enter( o ) ) o = c.m_offers[0];
        }
        const TrackDef *def = g_data.track( o.m_track );
        if ( !def ) break;
        Track                    t;
        std::vector<std::string> e, w;
        if ( !t.build( *def, g_data.venue( def->m_venue ), o.m_reverse, false, e, w ) ) break;
        if ( o.m_mode != ModeE::DERBY ) t.m_laps = o.m_laps;
        int  player = 0;
        auto field = c.field( o, player );
        field[player].m_human = false;   // driven by a computer driver of middling skill
        field[player].m_skill = (float)opt.num( "--skill", 0.85f );
        field[player].m_novice = (float)opt.num( "--novice", 0.0f );
        field[player].m_hands = (float)opt.num( "--hands", 0.0f );
        field[player].m_assist = std::clamp( (int)opt.num( "--assist", 1.0f ), 0, 2 );   // 0 off, 1 on, 2 brake help
        if ( opt.has( "--gunner" ) ) field[player].m_gunner = 2, field[player].m_gunnerSkill = (float)opt.num( "--gunner", 0.6f );
        field[player].m_fighter = opt.has( "--fight" );   // goes for the champion's monster instead of only racing it
        field[player].m_aggression = 0.5f;
        field[player].m_weapons = 0.7f;
        World world;
        world.init( t, field, o.m_mode, difficulty, seed + (uint32_t)c.m_day * 77 );
        std::vector<CarInput> none( field.size() );
        float nearTime = 0.0f;   // how long a champion's monster was within sight
        float styled[(int)StyleE::COUNT] = {};   // the applause by its kinds
        while ( world.m_phase != World::PhaseE::DONE && world.m_time < 600 )
        {
            world.step( none );
            if ( world.m_boss >= 0 && len( sub( world.m_cars[(size_t)world.m_boss].m_pos, world.m_cars[(size_t)player].m_pos ) ) < 40.0f ) nearTime += 1.0f / 60.0f;
            if ( opt.has( "--trace" ) && world.m_boss >= 0 && world.m_time > 1.0f && std::fmod( world.m_time, (float)opt.num( "--trace", 6 ) ) < 1.0f / 60.0f )
            {
                const Car &b = world.m_cars[(size_t)world.m_boss], &p = world.m_cars[(size_t)player];
                printf( "    %5.0fs gap %6.1f hunt %.2f v %4.1f/%4.1f top %4.1f/%4.1f grip %.2f/%.2f power %.1f/%.1f stage %d hp %.0f%% me %.0f%% s %.0f lat %.1f cut %d stuck %.1f back %.1f\n", world.m_time, b.m_dist - p.m_dist, b.m_hunt,
                        b.speed(), p.speed(), b.m_top, p.m_top, b.m_grip, p.m_grip, b.m_power, p.m_power, b.m_stage + 1, 100 * b.m_hp / b.m_maxHp, 100 * p.m_hp / p.m_maxHp, b.m_s, world.m_track->locate( b.m_pos, b.m_hint ).m_lat, b.m_ai.m_cut, b.m_ai.m_stuck, b.m_ai.m_reverse );
            }
            for ( const Event &ev : world.m_events )
                if ( ev.m_type == EvE::STYLE && ev.m_car == player ) styled[std::clamp( ev.m_kind, 0, (int)StyleE::COUNT - 1 )] += ev.m_power;
        }
        int        before = c.m_league;
        RaceReport r = c.finish( o, world, player );
        dead += (int)r.m_dead.size();
        if ( r.m_place == 1 ) ++wins;
        wages += r.m_wages;
        for ( const CrewNote &n : c.m_crewNotes )
        {
            if ( const CrewState *s = c.crew( n.m_who ); s && !s->m_hired ) ++left;
            if ( opt.has( "--tell" ) ) printf( "    %s: %s\n", n.m_who.c_str(), n.m_text.c_str() );
        }
        minMoney = std::min( minMoney, c.m_money );
        const CarDef *cd = g_data.car( c.m_car );
        std::string kind = duel ? "SHOWDOWN" : o.m_job != JobE::NONE ? std::string( "job_" ) + jobKey( o.m_job ) + ( r.m_jobDone ? "(done)" : "(failed)" )
                         : o.m_mode == ModeE::DERBY ? "derby" : o.m_mode == ModeE::LAST ? "last" : o.m_mode == ModeE::HEIST ? "heist" : o.m_mode == ModeE::CORTEGE ? "cortege" : o.m_tier == 0 ? "small" : o.m_tier == 1 ? "main" : "big";
        // How far behind the winner (a race the player finished and did not win): the balance's finer measure.
        const Car &me = world.m_cars[(size_t)player];
        float      gap = 0;
        if ( me.m_finished && !world.m_finishOrder.empty() && world.m_finishOrder[0] != player )
            gap = me.m_finishTime - world.m_cars[(size_t)world.m_finishOrder[0]].m_finishTime;
        printf( "%3d %6d %8lld %7lld  %-14s %4d %4d  %s %s place %d%s%s +%d", c.m_day - 1, before, c.m_money, c.m_loan,
                cd ? cd->m_name.c_str() : "?", c.rank(), [&] {
                    for ( auto &e : c.table() )
                        if ( std::get<2>( e ).empty() ) return std::get<1>( e );
                    return 0;
                }(), kind.c_str(), o.m_track.c_str(), r.m_place, r.m_wrecked ? " (wrecked)" : "", r.m_dead.empty() ? "" : " +dead", r.m_total );
        if ( gap > 0 ) printf( "  %.1f s behind", gap );
        if ( duel && world.m_cars.size() == 2 )
        {
            const Car &b = world.m_cars[(size_t)( 1 - player )];
            printf( "  stage %d (at %.0f s) near %.0f%% ", b.m_stage + 1, b.m_stageAt, 100.0f * nearTime / std::max( 1.0f, world.m_time ) );
            printf( "  boss %.0f%% in %.0f s, me %.0f%%", 100.0f * std::max( 0.0f, b.m_hp ) / b.m_maxHp, world.m_time, 100.0f * std::max( 0.0f, me.m_hp ) / me.m_maxHp );
        }
        printf( "  applause %d (pot %.0f:", r.m_applause, me.m_pot );
        for ( float s : styled ) printf( " %.0f", s );
        printf( ")" );
        printf( "\n" );
        if ( c.m_league != lastLeague && !only )
        {
            printf( "    league %d done in %d days\n", lastLeague, c.m_day - leagueStart );
            leagueStart = c.m_day;
            lastLeague = c.m_league;
        }
    }
    if ( !crew.empty() ) printf( "crew: %lld in wages, %d chapters, %d left in anger\n", wages, chapters, left );
    printf( "%s after %d days: league %d, money %lld, debt %lld, %d wins, %d showdowns, %d rivals dead, lowest money %lld\n",
            c.m_won ? "WON" : c.m_over ? "BANKRUPT" : "STOPPED", c.m_day - 1, c.m_league, c.m_money, c.m_loan, wins, showdowns, dead, minMoney );
    return c.m_won || ( !c.m_over && opt.has( "--days" ) ) ? 0 : 1;
}

}   // namespace grave
