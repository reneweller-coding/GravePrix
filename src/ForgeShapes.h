/**
 * @file ForgeShapes.h
 * @brief The Forge's round and grown parts: smooth cylinders, balls and rings, boxes with their edges broken, and the
 *        shapes for what is neither (lathe, tube, tyre, rock, leaves, fir) (docs/DESIGN.md "Round parts").
 * @author Rene Weller
 */
#pragma once

#include "Forge.h"

namespace grave
{

/** @brief A part's place and turn: applied to its own points. */
struct Xf
{
    Vector3 m_at = { 0, 0, 0 };
    float   m_yaw = 0.0f;     ///< degrees about y
    float   m_pitch = 0.0f;   ///< degrees about x
    float   m_roll = 0.0f;    ///< degrees about z
    bool    m_flip = false;   ///< mirrored to -x

    /** @return a direction turned as the part is */
    Vector3 turn( Vector3 p ) const
    {
        if ( m_roll != 0 ) p = Vector3RotateByAxisAngle( p, { 0, 0, 1 }, m_roll * Deg );
        if ( m_pitch != 0 ) p = Vector3RotateByAxisAngle( p, { 1, 0, 0 }, m_pitch * Deg );
        if ( m_yaw != 0 ) p = Vector3RotateByAxisAngle( p, { 0, 1, 0 }, -m_yaw * Deg );
        if ( m_flip ) p.x = -p.x;
        return p;
    }
    Vector3 operator()( Vector3 p ) const
    {
        p = Vector3Add( turn( p ), m_flip ? Vector3{ -m_at.x, m_at.y, m_at.z } : m_at );
        return p;
    }
};

/**
 * @brief How many sides a round part of a radius gets: enough that its outline is never more than 6 mm off.
 * @param[in] p      the part ("seg" of five or fewer is a shape of its own, "flat=1" keeps any number)
 * @param[in] r      its radius
 * @param[in] scale  the model's scale
 */
int roundSegs( const Line &p, float r, float scale );

/**
 * @brief Builds a round, bevelled or grown part.
 * @param[in,out] mb     where it goes
 * @param[in]     p      the part
 * @param[in]     xf     its place
 * @param[in]     col    its colour (alpha: its glow)
 * @param[in]     scale  the model's scale
 * @param[in]     bevel  break the edges of boxes (small models)
 * @return false if it is none of these (nothing built)
 */
bool buildShape( MeshBuilder &mb, const Line &p, const Xf &xf, Color col, float scale, bool bevel );

/** @return smooth noise at a point (one bump per unit), 0..1 */
float smoothNoise( Vector3 p, uint32_t seed );

}   // namespace grave
