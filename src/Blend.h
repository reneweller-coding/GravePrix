/**
 * @file Blend.h
 * @brief The picture between two steps of the race: the race steps 60 times a second whatever the screen does. In slow
 *        motion, at a slower game speed and on faster screens the cars would jump from step to step; this puts them in
 *        between for the picture and back where they truly are before the next step (docs/DESIGN.md "Weight").
 * @author Rene Weller
 */
#pragma once

#include "Sim.h"

#include <vector>

namespace grave
{

/** @brief Moves a race's things between its last step and this one, for the picture only. */
class Blend
{
public:
    /** @brief Remembers where everything is (before a step). */
    void before( const World &w );

    /**
     * @brief Puts everything between the remembered step and the race's.
     * @param[in,out] w  the race (restore() puts it back)
     * @param[in]     t  0 the remembered step .. 1 the race's
     */
    void apply( World &w, float t );

    /** @brief Everything back where it truly is (nothing when apply() was not called). */
    void restore( World &w );

    /** @brief Forgets the last step (another race). */
    void forget();

private:
    /** @brief What of a car the picture moves. */
    struct Pose
    {
        Vector2 m_pos = { 0, 0 };
        float   m_head = 0, m_y = 0, m_lean = 0, m_pitch = 0, m_wheel = 0, m_steer = 0;
    };
    static Pose pose( const Car &c );
    static void set( Car &c, const Pose &p );
    static void shift( World &w, float seconds );   ///< bullets, rockets and loose things along their way

    std::vector<Pose> m_was, m_true;
    float             m_shift = 0.0f;
    bool              m_on = false;
};

}   // namespace grave
