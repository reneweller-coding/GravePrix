/**
 * @file Motion.h
 * @brief How the parts of a prop move by themselves (docs/DESIGN.md "Moving props"): groups that turn, swing, slide by a
 *        time table or run along a path, one hung on another; and the vents that smoke, steam, burn and spray.
 * @author Rene Weller
 */
#pragma once

#include "Data.h"

#include <raylib.h>

#include <string>
#include <utility>
#include <vector>

namespace grave
{

/** @brief A moving group of a model ("move NAME key=value ..." in its block). */
struct MoveDef
{
    std::string m_name;
    int         m_on = -1;                                     ///< the group it hangs on (-1 the model)
    Vector3     m_at = { 0, 0, 0 }, m_axis = { 0, 1, 0 };      ///< what it turns round
    float       m_speed = 0.0f;                                ///< degrees a second, for ever
    float       m_swing = 0.0f, m_period = 0.0f, m_phase = 0.0f;   ///< to and fro by so many degrees, in so many seconds
    float       m_nod = 0.0f;                                  ///< to and fro along m_dir by so many metres
    Vector3     m_dir = { 0, 1, 0 };
    /** @brief A time table: seconds and the value reached then, eased in between; it begins anew after the last. */
    using Keys = std::vector<std::pair<float, float>>;
    Keys                 m_turn, m_slide, m_run;               ///< degrees, metres along m_dir, shares of the path
    std::vector<Vector3> m_path;                               ///< where it runs, its nose (-z) ahead
    std::vector<float>   m_dist, m_when;                       ///< the path's metres and (on rails) seconds at each point
    bool                 m_open = false, m_flat = false;       ///< not closed (it starts over); it does not nose up and down
    int                  m_cars = 1;                           ///< how many run one behind the other
    float                m_gap = 2.0f, m_v = 4.0f, m_fall = 0.0f, m_first = 0.0f;   ///< m apart, m/s, how much a slope speeds it up, m the first is ahead
    std::vector<std::pair<float, float>> m_show;               ///< seconds of the time table it is there (empty: always)

    /** @return the time table's length (seconds), 0 none */
    float loop() const;
};

/**
 * @brief Reads a "move" line.
 * @param[in] l         the line
 * @param[in] earlier   the model's groups before it (for on=)
 * @param[in] scale     the model's scale
 * @param[out] warning  what is wrong with it ("" nothing)
 * @return the group
 */
MoveDef readMove( const Line &l, const std::vector<MoveDef> &earlier, float scale, std::string &warning );

/**
 * @brief Where the groups are.
 * @param[in] moves  a model's groups
 * @param[in] t      seconds
 * @param[out] out   for each group where its parts stand (several on a path, none while it is away)
 */
void moveParts( const std::vector<MoveDef> &moves, float t, std::vector<std::vector<Matrix>> &out );

/** @brief Where something comes out of a model ("part vent"). */
struct VentSpot
{
    enum KindE : int { SMOKE, STEAM, FIRE, SPRAY, WISP, GLOW, SPARK, BUBBLE } m_kind = SMOKE;
    Vector3 m_pos = { 0, 0, 0 };
    Vector3 m_dir = { 0, 1, 0 };                 ///< where it goes, metres a second
    float   m_r = 1.0f;                          ///< how large a puff is
    float   m_rate = 6.0f;                       ///< puffs a second
    float   m_wide = 0.2f;                       ///< metres round the spot
    Color   m_color = { 150, 150, 150, 160 };
    int     m_move = -1;                         ///< the moving group it sits on
    float   m_from = 0.0f, m_to = 0.0f, m_every = 0.0f;   ///< only from .. to seconds of every so many (0: always)
};

/** @return a vent from its part line @param[in] p the line @param[in] scale the model's */
VentSpot readVent( const Line &p, float scale );

}   // namespace grave
