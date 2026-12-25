/**
 * @file Career.h
 * @brief The career without a window (docs/DESIGN.md "Career"): five leagues of rivals and their tables, race days
 *        with three offers (small, main, big; now and then a derby), the showdown with a league's champion and the
 *        final race against Mortimer Graves; the money (prizes, bounties, cash on the track, fees, repairs), the
 *        garage (cars, upgrades, guns, paint), the black market (gear, sabotage), the loan shark, the sponsors;
 *        rivals who die and the rookies who take their seats; the crew of four seats with its quirks and stories
 *        (Crew.cpp); the tabloid after every race day. Kept as a text file in the player's folder.
 * @author Rene Weller
 */
#pragma once

#include "Data.h"
#include "Sim.h"

#include <map>
#include <string>
#include <vector>

namespace grave
{

/** @return an amount of money as the player reads it ("12.345 $", "$12,345") */
std::string formatMoney( long long m );

/** @brief The race days of a season: then the table starts afresh. */
constexpr int SeasonDays = 8;

/** @brief A rival's career. */
struct RivalState
{
    std::string m_key;
    bool        m_active = false;   ///< in a league's roster
    bool        m_alive = true;
    int         m_league = 5;
    int         m_points = 0;
    int         m_wins = 0, m_races = 0, m_wrecks = 0;
    int         m_died = 0;         ///< the day they died
    int         m_cause = -1;       ///< what killed them (Car::m_lastSource)
    std::string m_killer;           ///< "_player", a rival's key or "" (nobody in particular)
    std::string m_where;            ///< the track
    std::string m_words;            ///< their last words
    int         m_grudge = 0;       ///< 0..3: a feud with the player
};

/** @brief Someone of data/crew.txt in this career. */
struct CrewState
{
    std::string                  m_key;
    bool                         m_hired = false;
    bool                         m_gone = false;    ///< left for good
    int                          m_loyalty = 50;    ///< 0..100: at 0 they leave; the more, the less goes wrong
    int                          m_days = 0;        ///< race days with the player
    int                          m_step = 0;        ///< chapters of their story told
    int                          m_rest = 0;        ///< days they are still out
    int                          m_back = 0;        ///< the day from which they can be hired again
    int                          m_next = 0;        ///< the day from which the next chapter may come
    std::vector<std::string>     m_marks;           ///< what earlier choices left behind
    std::map<std::string, float> m_set;             ///< what they do, changed by their story
};

/** @brief What a crew member did on the last race day. */
struct CrewNote
{
    std::string m_who, m_text;
    bool        m_bad = false;
};

/** @brief How a choice went. */
struct ChapterEnd
{
    bool                     m_good = true;
    const OutcomeDef        *m_end = nullptr;
    std::vector<std::string> m_changes;   ///< what it changed, in words
};

/** @return what an effect means in words ("" a detail of another); "size" is a mishap's damage */
std::string crewEffect( const std::string &key, float v, float size );
/** @return whether an effect is a drawback */
bool crewDrawback( const std::string &key );

/** @brief Graves' jobs (docs/DESIGN.md "Jobs"): a race with a task of his, paid apart, no league points. */
enum class JobE : int
{
    NONE,
    COFFIN,    ///< a coffin on the roof: to the finish with at most CoffinLimit of the armour lost
    DEBTOR,    ///< a rival owes Graves & Sons: wreck their car yourself
    ESCORT,    ///< Graves' hearse must reach the finish; the rivals go for it
    WREATHS,   ///< wreaths lie on the track: pick up WreathsNeeded of them
};

constexpr float CoffinLimit = 0.4f;    ///< the coffin falls off beyond this share of the armour lost
constexpr int   WreathsNeeded = 6;     ///< of the nine on the track

/** @return a job's key ("coffin", "debtor", "escort", "wreaths"; "" none) */
const char *jobKey( JobE j );

/** @brief A race on offer. */
struct Offer
{
    std::string              m_track;
    bool                     m_reverse = false;
    int                      m_tier = 1;          ///< 0 small, 1 main, 2 big
    ModeE                    m_mode = ModeE::RACE;   ///< RACE, DERBY, LAST or HEIST
    bool                     m_showdown = false;  ///< against the league's champion
    bool                     m_final = false;     ///< against Graves
    std::vector<std::string> m_rivals;
    int                      m_purse = 0, m_fee = 0, m_laps = 3;
    JobE                     m_job = JobE::NONE;   ///< Graves' job (NONE: a race)
    int                      m_pay = 0;            ///< what the job pays when done
    std::string              m_target;             ///< the debtor (a rival's key)
};

constexpr float SackShare = 0.15f;   ///< what a sack from the money truck is worth, in shares of the purse

/** @return the money truck of a heist (ModeE::HEIST): it goes first in the field */
CarSetup moneyTruck();

/** @return the hearse of a procession (ModeE::CORTEGE), its side set by World */
CarSetup processionHearse();

/**
 * @brief Two sides out of an ordinary field of six, and the hearse in front.
 * @param[in]     field    the drivers
 * @param[in,out] player   who the player is (moves up by one)
 * @param[in]     second   the second player (-1 none): on the player's side
 * @return the seven cars
 */
std::vector<CarSetup> processionField( std::vector<CarSetup> field, int &player, int second = -1 );

/** @return how many laps the hearse has to go in each half: some two kilometres */
int processionLaps( const TrackDef &t );

/** @return a side's name (1 Graves & Sons, 2 Prunk & Pomp) */
const char *sideName( int team );

/** @brief One line of a race's result. */
struct ResultLine
{
    std::string m_name, m_car, m_rival;
    int         m_place = 0, m_prize = 0, m_points = 0, m_wrecks = 0;
    bool        m_wrecked = false, m_player = false, m_died = false;
    bool        m_collected = false;   ///< the last one of a lap (ModeE::LAST)
    int         m_loot = 0;            ///< sacks (ModeE::HEIST)
    int         m_team = 0;            ///< the side (ModeE::CORTEGE)
    float       m_time = 0.0f;
};

/** @brief What a race brought. */
struct RaceReport
{
    std::vector<ResultLine>  m_lines;
    int                      m_place = 0;
    bool                     m_wrecked = false;
    int                      m_prize = 0, m_bounty = 0, m_cash = 0, m_lap = 0, m_sponsor = 0, m_points = 0;
    int                      m_applause = 0;         ///< what the stands threw for the show
    int                      m_total = 0;            ///< all the money it brought
    std::vector<std::string> m_dead;                 ///< rivals who died
    bool                     m_promoted = false;
    int                      m_promoBonus = 0;      ///< Graves' money for the move up
    bool                     m_seasonOver = false;   ///< the table was reset after this race
    bool                     m_won = false;          ///< the career is won
    std::string              m_story;                ///< a story to show now ("" none)
    JobE                     m_job = JobE::NONE;     ///< the job it was
    bool                     m_jobDone = false;
    int                      m_jobPay = 0;
    int                      m_crew = 0;             ///< what the crew added to the prize (or gave away)
    int                      m_wages = 0;            ///< what the crew was paid
};

/** @return what the stands pay for a pot of applause: a share of the purse, at most a quarter */
int applausePay( int purse, float pot );

/** @brief A piece of the tabloid. */
struct NewsItem
{
    std::string m_head, m_text;
    bool        m_ad = false;
    std::string m_event;   ///< what it reports (the photo goes by it)
};

/** @brief The upgrades. */
enum class UpE : int
{
    ENGINE, TIRES, ARMOR, GUN, COUNT
};

/** @brief The career. */
class Career
{
public:
    /** @brief A new career. */
    void start( const std::string &name, const Paint &paint, int difficulty, uint32_t seed );

    /** @brief Makes the day's offers (and the collectors' visit when a loan is overdue). */
    void newDay();

    /**
     * @brief The field of an offer: the rivals (best in the table first) and the player, at their place on the grid.
     * @param[in]  o       the offer
     * @param[out] player  the player's index
     * @return the setups
     */
    std::vector<CarSetup> field( const Offer &o, int &player ) const;

    /** @return whether the day passes during this race (about one in three of the longer ones, the same all day long) */
    bool dayPasses( const Offer &o ) const;

    /** @return an offer's entry fee (a forger in the crew writes the permits) */
    int fee( const Offer &o ) const;

    /** @brief Pays the fee (false: too poor). */
    bool enter( const Offer &o );

    /**
     * @brief Books a finished race: money, points, the dead, the rookies, the other results, the news, the next day.
     * @param[in] o       the offer
     * @param[in] w       the finished race
     * @param[in] player  the player's index in it
     * @return what it brought
     */
    RaceReport finish( const Offer &o, const World &w, int player );

    /** @return the player's league's table: name, points, rival key ("" the player), best first */
    std::vector<std::tuple<std::string, int, std::string>> table() const;
    /** @return the player's place in the table (1 the top) */
    int rank() const;
    /** @return whether the showdown is open (first place and enough points) */
    bool showdownReady() const;
    /** @return the points the showdown asks for now: the league's, less with every season spent in it */
    int showdownPoints() const;
    /** @return the place in the table the showdown asks for now: second, third after two seasons, fourth after four */
    int showdownRank() const;
    /** @return the showdown (or in the final league the race against Graves) */
    Offer showdown() const;

    /** @return the player's car as it races */
    CarSetup playerSetup() const;
    /** @return the purse of the league's main event */
    int purse() const;

    // The garage.
    int  carPrice( const std::string &car ) const;
    int  sellValue() const;
    bool buyCar( const std::string &car );
    int  upgradeLevels( UpE u ) const;
    int  upgradeLevel( UpE u ) const;
    int  upgradeCost( UpE u ) const;   ///< -1 at the top
    bool upgrade( UpE u );
    int  repairCost() const;
    bool repair();
    int  gunPrice( const std::string &gun ) const;
    bool buyGun( const std::string &gun );

    // The black market.
    int  gearPrice( const std::string &gear ) const;
    int  gearCount( const std::string &gear ) const;
    int  gearMax( const std::string &gear ) const;
    bool buyGear( const std::string &gear );
    int  sabotagePrice() const;
    /** @brief Buys today's used car (cheap, a third broken, from a dead rival's estate when there is one). */
    bool buyUsed();

    /** @return whether a rival wrecked today dies of it (the same answer in the race and after it) */
    bool dies( const std::string &rival, bool byPlayer ) const;
    /** @return a rival's last words for today ("" none) */
    std::string lastWords( const std::string &rival ) const;
    bool sabotage( const std::string &rival );

    // The loan shark.
    int  loanLimit() const;
    bool borrow( int amount );
    bool repay( int amount );

    // Sponsors.
    std::vector<std::string> sponsors() const;
    void                     sign( const std::string &sponsor );

    // The crew (Crew.cpp).
    /** @return someone's state in this career (nullptr never met) */
    const CrewState *crew( const std::string &key ) const;
    /** @return who has a seat (nullptr nobody) */
    const CrewDef *hired( SeatE seat ) const;
    /** @return what someone does now: the data's value or what their story made of it (0 nothing) */
    float crewDoes( const CrewDef &d, const std::string &key ) const;
    /** @return the chance that a drawback strikes: less with loyalty */
    float crewLuck( const CrewDef &d ) const;
    /** @return an effect of everyone at work, summed */
    float crewSum( const std::string &key ) const;
    /** @return a price's factors of everyone at work, multiplied (1 nobody has a hand in it) */
    float crewFactor( const std::string &key ) const;
    /** @return a day's wage */
    int crewWage( const CrewDef &d ) const;
    /** @return a day's wages of everyone hired */
    int crewWages() const;
    /** @return what hiring costs: two days' wages in hand */
    int crewFee( const CrewDef &d ) const { return 2 * crewWage( d ); }
    /** @return whether someone could be hired today (money aside) */
    bool crewFree( const CrewDef &d ) const;
    /** @brief Hires someone; whoever had the seat goes. @return false: too poor or not to be had */
    bool hire( const std::string &key );
    /** @brief Sends someone away (they may come back in a few days). */
    void dismiss( const std::string &key );
    /**
     * @brief Answers the waiting chapter.
     * @param[in] choice  which choice
     * @return how it went (m_end nullptr: too poor or no chapter waiting)
     */
    ChapterEnd choose( int choice );

    /** @return whether a finished race did the job (the race's own rules: see JobE) */
    static bool jobDone( const Offer &o, const World &w, int player );

    /** @return whether the player can go on (false: broke with a wreck and no credit) */
    bool solvent() const;

    /** @return a rival's state (nullptr none) */
    const RivalState *rival( const std::string &key ) const;

    /** @brief Writes it. */
    bool save( const std::string &path ) const;
    /** @brief Reads it. */
    bool load( const std::string &path );

    // The state.
    std::string m_name = "Fahrer";
    Paint       m_paint;
    int         m_difficulty = 2;
    int         m_league = 5;          ///< 5 lowest .. 1 top, 0 the final
    int         m_day = 1;
    int         m_leagueDay = 0;       ///< days in this league
    long long   m_money = 1500;
    std::string m_car = "rustbucket";
    int         m_carPaid = 0;         ///< what the car cost
    int         m_up[(int)UpE::COUNT] = {};
    int         m_upPaid = 0;          ///< what the upgrades cost
    std::string m_gun;                 ///< "" the car's own
    float       m_damage = 0.0f;       ///< 0 whole .. 1 a wreck
    int         m_rear[(int)RearE::COUNT] = {};
    int         m_front[(int)FrontE::COUNT] = {};   ///< rockets, harpoons, wreaths
    int         m_nitro = 0;
    bool        m_ram = false;
    int         m_plating = 0;
    long long   m_loan = 0;
    int         m_loanDue = 0;         ///< the day it must be paid back
    std::string m_sponsor;
    std::string m_sabotaged;           ///< a rival of the next race
    std::string m_used;                ///< today's used car at the dealer ("" none)
    int         m_usedPrice = 0;
    std::string m_usedFrom;            ///< whose estate it comes from (a rival's key)
    std::vector<RivalState> m_rivals;
    std::vector<Offer>      m_offers;
    std::vector<NewsItem>   m_news;
    std::string             m_story;   ///< a story waiting to be shown
    std::vector<CrewState>  m_crew;
    std::vector<CrewNote>   m_crewNotes;   ///< the last race day's
    std::string             m_chapter;     ///< a crew member's chapter waiting for an answer
    int                     m_chapterDay = 0;   ///< the day from which the next one may come
    std::string             m_tip;         ///< a rival of the next race who starts battered (an informer's tip)
    int  m_races = 0, m_wins = 0, m_wrecks = 0, m_wrecked = 0, m_earned = 0;
    int  m_jobsDone = 0;               ///< Graves' jobs done
    int  m_finalsLost = 0;             ///< finals lost to Graves (each one slows him: his rheumatism)
    bool m_over = false;               ///< won or bankrupt
    bool m_won = false;
    uint32_t m_seed = 1;

private:
    void news( const std::string &event, const std::string &rival, const std::string &track, int place, long long money );
    void ads( int n );
    std::string fill( const std::string &text, const std::string &rival, const std::string &track, int place,
                      long long money ) const;
    std::vector<std::string> roster( int league ) const;
    float rivalStrength( const std::string &key ) const;
    CarSetup rivalSetup( const std::string &key, int tier ) const;
    void promote();
    Rng  rng( uint32_t salt ) const;
    int  addGear( const std::string &gear, int n );
    CrewState &crewState( const std::string &key );
    /** @brief The crew's day after a race: wages, loyalty, what they mend, bring, know and break, the next chapter. */
    void crewDay( RaceReport &rep );
    void crewNote( const CrewDef &d, const std::string &text, bool bad );
    void crewLeaves( CrewState &s, const CrewDef &d );
};

}   // namespace grave
