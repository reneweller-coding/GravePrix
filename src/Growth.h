/**
 * @file Growth.h
 * @brief What grows beside the road: tufts of grass, reeds, ferns, dry scrub and flowers, thousands of them in one draw
 *        call each. They bend in the wind and before the cars, and what a wheel ran over stays down (docs/DESIGN.md
 *        "What grows").
 * @author Rene Weller
 */
#pragma once

#include "Track.h"

#include <raylib.h>

#include <vector>

namespace grave
{

/** @brief Something that pushes the growth aside for a moment: a car, a blast. */
struct GrowthPush
{
    Vector4 m_at = { 0, 0, 0, 0 };    ///< x, z, how far it reaches (m), how strongly
    Vector4 m_way = { 0, 0, 0, 0 };   ///< x, z: the draught it leaves; z: how flat it lies under it
};

/** @brief The growth of a track. */
class Growth
{
public:
    static constexpr int Pushes = 10;   ///< what the shader takes

    /** @return the vertex shader's code after the shared lighting code (it lights every blade by its corners) */
    static const char *vs();
    /** @return the fragment shader: the colour that came in */
    static const char *fs();

    /** @brief Makes the tufts' meshes. */
    void init();
    /** @brief Forgets what grew and, with all, the meshes. */
    void clear( bool all );
    /**
     * @brief Scatters the venue's growth beside a track.
     * @param[in] t      the track
     * @param[in] v      its venue (VenueDef::m_growth)
     * @param[in] share  how much of it (the graphics' quality)
     */
    void scatter( const Track &t, const VenueDef &v, float share );
    /** @brief Draws what the view sees. @param[in] s  the shader, its uniforms set @param[in] push  what pushes it aside */
    void draw( Shader s, const std::vector<GrowthPush> &push );
    /** @return whether anything grows here */
    bool any() const { return !m_beds.empty(); }

private:
    struct Tuft
    {
        float m_x, m_z, m_yaw, m_h;
    };
    struct Patch
    {
        Vector3 m_lo, m_hi;
        int     m_first = 0, m_count = 0;
    };
    /** @brief One kind of plant in one venue. */
    struct Bed
    {
        GrowthDef          m_def;
        std::vector<Tuft>  m_tufts;
        std::vector<Patch> m_patches;
    };
    struct Plant
    {
        unsigned m_vao = 0, m_vbo = 0, m_ebo = 0;
        int      m_n = 0;
    };
    std::vector<Bed>  m_beds;
    Plant             m_plant[(int)GrowthE::COUNT];
    unsigned          m_stream = 0;
    std::vector<Tuft> m_seen;
};

}   // namespace grave
