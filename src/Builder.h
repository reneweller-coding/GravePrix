/**
 * @file Builder.h
 * @brief Tracks of one's own: a few points on a grid, the place, the width and the dice for the rest. The game rounds
 *        the corners, checks the road and dresses it; a short code of letters and digits holds the whole track, so it
 *        can be sent to somebody else. The screens are in AppBuilder.cpp.
 * @author Rene Weller
 */
#pragma once

#include "Track.h"

#include <cstdint>
#include <string>
#include <vector>

namespace grave
{

/** @brief A track of one's own. */
struct OwnTrack
{
    /** @brief A corner of the drawing, on a grid of OwnCell metres. */
    struct Cell
    {
        int  m_x = 0, m_y = 0;
        bool operator==( const Cell & ) const = default;
    };
    std::string       m_venue = "cemetery";
    int               m_laps = 4;                          ///< 1..9
    int               m_width = 1;                         ///< 0 narrow, 1 as usual there, 2 wide, 3 very wide
    int               m_danger = 1;                        ///< 0 none .. 3 insane
    int               m_weather = 0;                       ///< 0 as usual there, 1 a shower, 2 fog, 3 rain to the end
    bool              m_ramps = true, m_cuts = true;       ///< ramps, a side way where one fits
    int               m_dice = 0;                          ///< 0..63: how it is dressed
    std::vector<Cell> m_p;                                 ///< the corners in the driving direction (the last joins the first)
};

constexpr float OwnCell = 8.0f;                    ///< the drawing's grid (metres)
constexpr int   OwnCols = 90, OwnRows = 56;        ///< the drawing board
constexpr int   OwnMin = 3, OwnMax = 31;           ///< corners

/** @return the code ("GP-XXXX-XXXX-..."; the same track always gives the same one) */
std::string ownCode( const OwnTrack &o );

/**
 * @brief Reads a code (small letters, O for 0, I and L for 1, blanks and dashes do not matter).
 * @param[in]  code  the code
 * @param[out] o     the track, in the middle of the drawing board
 * @return false when it is none, or has a typing error
 */
bool ownRead( const std::string &code, OwnTrack &o );

/** @return a track's name, made from its code ("Witwenschleife") */
Text ownTitle( const OwnTrack &o );

/**
 * @brief Makes the track and puts it into the catalogue as "own_<code>".
 * @param[in] o      the drawing
 * @param[in] draft  only the road, quickly, as "own_draft" (the drawing board's picture)
 * @return its name ("" with fewer corners than OwnMin); whether it can be driven says Track::m_faults
 */
std::string ownTrack( const OwnTrack &o, bool draft = false );

/** @brief The same dressing beside a track that was made another way (the random ones). @param[in] first  the start's straight */
void ownDecor( TrackDef &t, uint32_t seed, float length, float first );

/** @brief Throws the dice for a closed line that passes the checks. @param[in,out] o  its corners change */
void ownDice( OwnTrack &o, uint32_t seed );

}   // namespace grave
