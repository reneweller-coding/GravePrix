/**
 * @file Save.h
 * @brief What is kept between runs: the settings and the records (best laps, quick races won), plain "key value"
 *        text files in the player's folder. The career keeps its own file (Career::save).
 * @author Rene Weller
 */
#pragma once

#include "Data.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace grave
{

/** @brief The options. */
struct Settings
{
    float       m_music = 0.7f;
    float       m_effects = 0.8f;
    bool        m_fullscreen = false;
    int         m_width = 0, m_height = 0;   ///< the window (0: by the screen)
    int         m_fps = 60;                  ///< 0: no limit
    bool        m_vsync = true;
    int         m_quality = -1;              ///< 0 fast, 1 balanced, 2 fine (-1: by the machine)
    int         m_miniature = 2;             ///< the miniature look (top and bottom blurred): 0 off, 1 on, 2 on while the
                                             ///< frame rate holds
    std::string m_language;                  ///< de, en ("" the system's)
    float       m_textSize = 1.0f;
    bool        m_rumble = true;
    float       m_shake = 1.0f;
    float       m_zoom = 1.0f;               ///< the camera's height
    bool        m_speech = true;             ///< the rivals' and the announcer's lines
    float       m_hud = 1.0f;                ///< the race display's size
    int         m_palette = 0;               ///< colour vision: 0 as made, 1 red-green, 2 blue-yellow
    bool        m_tags = false;              ///< names over the rivals' cars
    int         m_assist = 1;                ///< the player's driving assist: 0 off, 1 on, 2 on with the brake help
    std::vector<std::string> m_binds;        ///< Input's lines
    int         m_flight = 1;                ///< the flight over the venue before the race: 0 off, 1 on, 2 in scripted runs as well (tests)
    bool        m_paceNotes = true;          ///< the corner arrows in the race (pace notes)
    Paint       m_paint;                     ///< the quick race's own paint (App::paintScreen)
    bool        m_gunner = false;            ///< in the career a second person fires the gun on the roof (Input::gunner)
    bool        m_stickAims = false;         ///< the pad's stick points the way (else it turns the wheels)
    bool        m_racingLine = false;        ///< the racing line on the road, coloured where to brake
    bool        m_gripWarn = true;           ///< the tyres sing (and the pad hums) just before they slide
    float       m_speed = 1.0f;              ///< the race's pace: 0.7 .. 1 (everything slower, the same race)
    bool        m_lookDropped = false;       ///< the automatic miniature look was turned off: the frame rate did not hold
    int         m_resolution = 1;            ///< the picture's size: 0 fixed, 1 follows the load, 2 also saves the battery
    bool        m_replay = true;             ///< the finish again in slow motion after a race
    int         m_punch = 2;                 ///< hits with weight: 0 off, 1 blasts bend the picture, 2 also time catches its breath

    /** @brief Reads them (missing values stay at their defaults). */
    void load( const std::string &path );
    /** @brief Writes them. */
    bool save( const std::string &path ) const;
};

/** @brief One finished race of the day. */
struct DayRun
{
    uint32_t m_day = 0;     ///< YYYYMMDD
    float    m_time = 0.0f;
    int      m_place = 1, m_wrecks = 0, m_difficulty = 2;
};

/** @brief The records. */
struct Records
{
    std::map<std::string, float> m_bestLap;   ///< track (with ":r" reversed) -> seconds
    int m_quickWins = 0, m_derbyWins = 0, m_careersWon = 0;
    int m_tourBest = 0;   ///< the endless tournament: most rounds survived
    std::set<std::string>      m_awards;            ///< the epitaphs earned (data/awards.txt)
    std::map<std::string, int> m_count;             ///< what the epitaphs count over all races: wins, wrecks, mines ...
    std::set<std::string>      m_seen;              ///< venues ("v:name") and tracks ("t:name") raced on
    std::vector<DayRun>        m_days;              ///< the races of the day: today's best eight, of every older day the best (newest day first)
    static constexpr size_t    DayRuns = 8;
    /** @brief Another race of the day. @return its rank among that day's (0 the best), -1 not among the kept ones */
    int addDay( const DayRun &r );
    bool                       m_tutorial = false;  ///< the test drive passed

    void load( const std::string &path );
    bool save( const std::string &path ) const;
};

}   // namespace grave
