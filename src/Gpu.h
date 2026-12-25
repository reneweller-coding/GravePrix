/**
 * @file Gpu.h
 * @brief Small helpers next to raylib for the renderer: remembered uniform locations, the graphics card's own clock per
 *        drawing step (--deckcheck --passes), depth textures that compare by themselves, single-channel float targets,
 *        what a pass can see (Sight), so that nothing outside its picture is sent to the card.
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

/** @brief How long the graphics card took for a whole picture, known a few pictures later; asking never waits. */
class GpuTimer
{
public:
    /** @brief The picture begins. */
    void begin();
    /** @brief The picture ends. */
    void end();
    /** @return milliseconds of the last picture known, below 0 while there is none (or the card has no clock) */
    float ms() const { return m_ms; }
    /** @brief Frees the queries. */
    void clear();

private:
    static constexpr size_t Ring = 5;
    unsigned m_query[Ring][2] = {};
    bool     m_open[Ring] = {};
    size_t   m_at = 0;
    bool     m_begun = false;
    float    m_ms = -1.0f;
};

/**
 * @brief What the pass being drawn can see: the sides of its picture. Whatever lies outside is left out before it
 *        costs the card a vertex. Without sides (off) everything counts as seen.
 */
class Sight
{
public:
    /**
     * @brief Adds the four sides of a view: from now on only what is inside all sides added is seen.
     * @param[in] viewProj  the view times the projection
     * @param[in] sun       not zero: things count as seen when their shadow this way, down to the ground, may be
     */
    void add( const Matrix &viewProj, Vector3 sun = { 0, 0, 0 } );
    /** @brief Everything is seen again. */
    void off() { m_sides.clear(); }
    /** @return whether a ball may be in the picture @param[in] at its middle @param[in] r its radius */
    bool ball( Vector3 at, float r ) const;
    /** @return whether a box may be in the picture @param[in] lo its lowest corner @param[in] hi its highest */
    bool box( Vector3 lo, Vector3 hi ) const;

private:
    struct Side
    {
        Vector3 m_n;       ///< to the inside, length 1
        float   m_d;
        Vector3 m_sun;     ///< where shadows fall
    };
    std::vector<Side> m_sides;
};

/** @return the one sight */
Sight &sight();

/**
 * @brief DrawMesh, unless the mesh lies outside what the pass sees (its ball is taken from its vertices once).
 * @param[in] m    a mesh whose vertices never change
 * @param[in] mat  its material
 * @param[in] xf   where
 */
void drawMesh( const Mesh &m, const Material &mat, const Matrix &xf );

/** @brief UnloadMesh, and drawMesh forgets the mesh's ball. @param[in] m the mesh */
void dropMesh( const Mesh &m );

/**
 * @brief Fills a vertex buffer with this pass's data in storage of its own: what the card still draws from keeps the old
 *        one, and nobody waits (writing into a buffer in use stops the card at every draw).
 * @param[in,out] vbo    the buffer (made when 0)
 * @param[in]     data   the bytes
 * @param[in]     bytes  how many
 */
void streamBuffer( unsigned &vbo, const void *data, size_t bytes );

/** @return whether a program on the processor plays the graphics card (Mesa's llvmpipe and the like) */
bool softwareCard();

/** @brief Lets a depth texture be read with sampler2DShadow: compared and smoothed over four texels by the card. */
void compareDepth( unsigned texture );

/** @brief A target that keeps several samples for each pixel, so that edges and thin blades come out smooth. */
struct SmoothTarget
{
    unsigned m_id = 0, m_color = 0, m_depth = 0;
    int      m_w = 0, m_h = 0;
};

/**
 * @brief Makes a many-sample target (half-float colour, depth); left empty if the card cannot.
 * @param[in] w        its width in pixels
 * @param[in] h        its height
 * @param[in] samples  samples a pixel; below 2 there is none
 * @return the target, m_id 0 if there is none
 */
SmoothTarget smoothTarget( int w, int h, int samples );

/** @brief Frees it. @param[in,out] t the target */
void dropSmooth( SmoothTarget &t );

/** @brief What is drawn from here on goes to it (after BeginTextureMode of the target it ends in). @param[in] t the target */
void smoothBegin( const SmoothTarget &t );

/**
 * @brief Averages the samples into an ordinary target and leaves that one bound.
 * @param[in] t   the many-sample target
 * @param[in] to  the other's framebuffer
 */
void smoothEnd( const SmoothTarget &t, unsigned to );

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
