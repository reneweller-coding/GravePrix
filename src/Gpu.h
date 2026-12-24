/**
 * @file Gpu.h
 * @brief Small helpers next to raylib for the renderer: remembered uniform locations, the graphics card's own clock per
 *        drawing step (--deckcheck --passes), depth textures that compare by themselves, single-channel float targets.
 * @author Rene Weller
 */
#pragma once

#include <raylib.h>

#include <string>
#include <utility>
#include <vector>

namespace grave
{

/**
 * @brief A uniform's place in a shader, asked of the driver only once (asking costs a trip through it every time).
 * @param[in] s     the shader
 * @param[in] name  a string literal (remembered by its address)
 * @return the location, -1 if the shader has none
 */
int uniformAt( const Shader &s, const char *name );

/** @brief Forgets every location (the shaders were unloaded: the driver hands their numbers out again). */
void forgetUniforms();

/** @brief Measures how long the graphics card takes for each step between two marks. Off unless switched on. */
class GpuClock
{
public:
    /** @brief Switches the clock on or off and forgets what it measured. */
    void enable( bool on );

    /** @brief The time from here to the next mark counts as this step's; "" ends the frame. */
    void mark( const char *step );

    /** @return milliseconds per frame and step, in the order they were first seen */
    std::vector<std::pair<std::string, double>> result();

private:
    void collect( size_t frame, bool wait );
    struct Mark
    {
        unsigned    m_query = 0;
        const char *m_step = "";
    };
    static constexpr size_t Frames = 4;      ///< the card runs behind: read a frame's marks a few frames later
    std::vector<Mark>                           m_marks[Frames];
    size_t                                      m_used[Frames] = {};
    size_t                                      m_at = 0;
    int                                         m_frames = 0;
    bool                                        m_on = false;
    std::vector<std::pair<std::string, double>> m_sum;
};

/** @return the one clock */
GpuClock &gpuClock();

/** @brief Lets a depth texture be read with sampler2DShadow: compared and smoothed over four texels by the card. */
void compareDepth( unsigned texture );

/** @return a target with one 16-bit float channel (no depth), repeating at its edges */
RenderTexture2D floatTarget( int w, int h );

/**
 * @brief A picture of one byte a point to draw into, without depth (what the tyres dug into the ground).
 * @param[in] w  its width
 * @param[in] h  its height
 * @return the target (edges hold, smooth between points)
 */
RenderTexture2D byteTarget( int w, int h );

}   // namespace grave
