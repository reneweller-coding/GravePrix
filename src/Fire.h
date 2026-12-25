/**
 * @file Fire.h
 * @brief Fire and smoke with a body: a book of pictures (fireballs, tongues of flame, billows of smoke) that the graphics
 *        card draws once, and the shader that lights them (docs/DESIGN.md "Fire").
 * @author Rene Weller
 */
#pragma once

#include <raylib.h>

namespace grave
{

/** @brief Where each kind begins in the book of 8 x 8 pictures. */
enum FirePageE : int
{
    FIRE_BLAST = 0,    ///< 32 pictures: a ball that swells, tears open, cools to soot
    FIRE_FLAME = 32,   ///< 16 pictures, going round: a tongue of flame, its foot below
    FIRE_SMOKE = 48    ///< 16 pictures: a billow that spreads and thins
};

/**
 * @brief Draws the book. Red: how dense, green: how hot (smoke: bulge or crease), blue and alpha: which way it faces.
 * @param[in] size   points across the whole book (a picture has an eighth)
 * @param[in] noise  random values, 256 x 256, repeating
 * @return the book, with its smaller sizes
 */
RenderTexture2D makeFireBook( int size, Texture2D noise );

/** @return the vertex shader's code after `#version` and the shared lighting (LightGlsl) */
const char *fireVs();
/** @return the whole fragment shader; it writes premultiplied colour */
const char *fireFs();

/** @brief One corner of a fire or smoke sheet for rlgl (the shader unpacks it again). */
struct FireSheet
{
    Vector3 m_at, m_right, m_up;   ///< its middle, half its width, half its height
    float   m_rot = 0.0f;          ///< how it is turned
    float   m_picture = 0.0f;      ///< which picture of the book (fractions lie between two)
    float   m_boost = 1.0f;        ///< how bright it burns
    Color   m_color = WHITE;       ///< smoke: its colour, fire: a tint
};

/** @brief Adds a sheet to the running rlBegin( RL_QUADS ). @param[in] s the sheet */
void fireSheet( const FireSheet &s );

}   // namespace grave
