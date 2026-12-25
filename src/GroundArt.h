/**
 * @file GroundArt.h
 * @brief What the ground is made of up close: a stack of relief pictures (grain, stones, setts, ripples, clods, cracks),
 *        drawn once by the graphics card, and the shader code that lays them over road and land (docs/DESIGN.md "Relief").
 * @author Rene Weller
 */
#pragma once

namespace grave
{

/** @brief The layers of the relief stack; the shader's `reliefOf` picks one by the surface's kind. */
enum class ReliefE
{
    ASPHALT,    ///< fine stones in tar, pits where some broke out
    CRACK,      ///< long cracks (alpha) and a net of small ones (blue)
    SETT,       ///< rows of rounded paving stones
    GRAVEL,     ///< loose stones of three sizes
    SAND,       ///< wind ripples that fork
    TURF,       ///< blades and clumps
    MUD,        ///< clods and smooth hollows
    SNOW,       ///< soft waves carved by the wind
    CONCRETE,   ///< pores, trowel marks, hair cracks
    COUNT
};

/**
 * @brief Draws the stack: every layer repeats without a seam over eight metres and carries its smaller sizes.
 *        Red and green: which way the surface leans (x, z), blue: its height, alpha: the layer's own mark.
 * @param[in] size  points across a layer
 * @return the texture array's number, 0 if the card cannot
 */
unsigned makeRelief( int size );

/** @brief Gives the stack back. @param[in] id what makeRelief returned */
void dropRelief( unsigned id );

/** @brief Binds the stack for the shaders. @param[in] slot the texture unit @param[in] id the stack */
void bindRelief( int slot, unsigned id );

/** @return the shader code that reads the stack: `relief()`, `reliefOf()` */
const char *reliefGlsl();

}   // namespace grave
