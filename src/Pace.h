/**
 * @file Pace.h
 * @brief How large the race's picture is drawn while it runs (docs/DESIGN.md "The picture's size follows the load"): a
 *        little smaller while the graphics card does not keep up, full again as soon as it does; and whether the machine
 *        runs from its battery.
 * @author Rene Weller
 */
#pragma once

#include <cstdint>

namespace grave
{

/** @brief Chooses the picture's size from how its frames come. */
class PictureSize
{
public:
    static constexpr int Levels = 5;

    /** @return what a level draws of the full width and height @param[in] level 0 (all) .. Levels - 1 */
    static float share( int level );

    /** @brief Starts afresh at a level that is never exceeded. @param[in] floor 0 the full size .. */
    void reset( int floor );

    /**
     * @brief One frame of the race.
     * @param[in] dt      how long it took, seconds
     * @param[in] cardMs  what the card worked on a picture a moment ago, milliseconds; below 0: unknown
     * @param[in] target  the frames a second to hold
     * @return whether the size changed
     */
    bool frame( float dt, float cardMs, float target );

    /** @return the level now */
    int level() const { return m_level; }

private:
    int      m_level = 0, m_floor = 0;
    uint32_t m_late = 0;           ///< the last frames, a bit each: late, and the card was busy
    int      m_rest = 0;           ///< frames after a change that do not count
    float    m_calm = 0.0f;        ///< seconds without a late one
    float    m_wait = 4.0f;        ///< that long until the next try upwards; doubled when a try failed
    float    m_since = 1000.0f;    ///< seconds since the last try upwards
};

/** @return whether the machine runs from its battery right now (asks the system: not every frame) */
bool onBattery();

}   // namespace grave
