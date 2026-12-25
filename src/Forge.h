/**
 * @file Forge.h
 * @brief Builds the cars, props and pickups from their model lines (data/models, docs/DESIGN.md "Models"): car
 *        bodies and cabins, hulls, wings, boxes, cylinders, domes, lights, greebles. Flat-shaded facets with a little
 *        brightness noise per face; a colour's alpha carries how much it glows. Wheels are kept apart (they spin and
 *        steer); "paint", "paint2" and "paint3" take the driver's colours.
 *
 *        Model space: x to the right, y up, -z is the nose. One unit is one metre; y = 0 is the ground.
 * @author Rene Weller
 */
#pragma once

#include "Motion.h"

#include <raylib.h>
#include <raymath.h>

#include <map>
#include <string>
#include <vector>

namespace grave
{

/**
 * @brief How a vertex moves in the lit shader (docs/DESIGN.md "Life on the stands, wind"): the mark rides in the
 *        texture coordinates of the Forge's models and the baked prop chunks, uv.x = kind + a share, uv.y = a length,
 *        uv2 = the anchor on the ground (x, z) that the vertex belongs to (a figure, a tree, a flag's pole).
 */
enum MarkE : int
{
    MARK_NONE = 0,
    MARK_WIND = 1,        ///< bends with the wind, the top most: share = how pliant, uv.y = its height
    MARK_FLAG = 2,        ///< cloth that flutters: share = how loose, uv.y = its length from the pole
    MARK_FLOAT = 3,       ///< afloat: rolls, pitches and rides about its anchor, share = how much
};

/**
 * @brief What a vertex colour's alpha says besides how much it glows (docs/DESIGN.md "Rooms behind the windows").
 *        1 .. 6 are materials (paint, glass, metal, a car's inside), 7 is water.
 */
enum GlowE : int
{
    GLOW_WATER = 7,    ///< the surface of water
    GLOW_ROOM = 10,    ///< a window with a room behind it, 10 .. 17 by its shape: red and green are its u and v, blue its number
    GLOW_SHOP = 18,    ///< a shop window, 18 .. 23 by its shape
    GLOW_CHASE = 26,   ///< a bulb of a running light
    GLOW_NEON = 27,    ///< a neon tube that flickers now and then
    GLOW_FIRST = 28    ///< from here on: how much it glows, of 255
};

/** @return whether the window of that number is lit, and in what light. @param[in] shop a shop's @param[in] number its number (0 .. 255) @param[out] light its colour (0 .. 1) */
bool windowLit( bool shop, int number, Vector3 &light );

/** @brief Gathers flat-shaded triangles into a mesh (the Forge's parts, walls, batched props). */
struct MeshBuilder
{
    std::vector<float>         m_pos, m_nrm, m_uv, m_uv2;
    std::vector<unsigned char> m_col;
    Rng                        m_rng;
    float                      m_noise = 0.06f;   ///< brightness noise per face
    bool                       m_withUv = false;  ///< keep texture coordinates (vert's uv, uv2)
    Vector2                    m_mark = { 0, 0 }, m_mark2 = { 0, 0 };   ///< the uv, uv2 tri() and quad() give

    /** @brief A triangle whose normal points away from 'inside'. */
    void tri( Vector3 a, Vector3 b, Vector3 c, Color col, Vector3 inside );
    /** @brief A quad (two triangles). */
    void quad( Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, Vector3 inside );
    /** @brief One vertex as it is. */
    void vert( Vector3 p, Vector3 n, Color c, Vector2 uv = { 0, 0 }, Vector2 uv2 = { 0, 0 } );
    /** @brief A box turned by yaw (radians, clockwise from above) about its middle; taper shrinks the top. */
    void box( Vector3 center, Vector3 half, float yaw, Color col, float taper = 0.0f );
    /** @brief Another mesh's triangles, moved (its colours tinted; its marks moved along when m_withUv). */
    void append( const Mesh &m, Matrix xf, Color tint = WHITE );
    /** @return the vertices gathered */
    int count() const { return (int)( m_pos.size() / 3 ); }
    /** @return whether any vertex carries a mark (MarkE) */
    bool marked() const;
    /** @return the mesh (uploaded if asked) */
    Mesh mesh( bool upload );
    /**
     * @brief The same with each vertex once and indices to them: round shapes cost a third of the vertices.
     * @return the uploaded meshes (more than one when 16-bit indices do not reach)
     */
    std::vector<Mesh> welded();
    /**
     * @brief Cuts what was gathered into pieces by where each triangle lies, so that only those near the view are drawn.
     * @param[in] cell  the pieces' size (metres)
     * @return the uploaded pieces with their middle's cell (x, z)
     */
    std::vector<std::pair<std::pair<int, int>, Mesh>> pieces( float cell );
    /**
     * @brief The same without making meshes: each triangle goes to the builder of the cell its middle lies in.
     * @param[in]     cell   the pieces' size (metres)
     * @param[in,out] parts  a builder for each cell (added to)
     */
    void split( float cell, std::map<std::pair<int, int>, MeshBuilder> &parts ) const;
    /** @brief Starts over. */
    void clear();
};

/** @brief Where a wheel sits. */
struct WheelSpot
{
    Vector3 m_pos = { 0, 0, 0 };   ///< its middle
    float   m_r = 0.32f, m_w = 0.22f;
    bool    m_front = false;
    Color   m_hub = { 170, 172, 178, 255 };
    std::string m_style;           ///< which wheel (assets/cars/wheel_<style>.glb; "" the plain one)
};

/** @brief A light of a prop (a lamp's bulb). */
struct LightSpot
{
    Vector3 m_pos = { 0, 0, 0 };
    Color   m_color = WHITE;
};

/** @brief A board the renderer prints an advertisement on (part banner): its corners, the text's top at 2 and 3. */
struct BannerSpot
{
    Vector3 m_c[4] = {};
    int     m_ad = 0;   ///< 0 the player's sponsor (or Graves & Sons), 1 Graves & Sons' slogan
};

/** @brief Where a spectator sits or stands on a model (part crowd) and what they are like. */
struct CrowdSeatSpot
{
    Vector3  m_at = { 0, 0, 0 };   ///< the floor under the feet
    float    m_yaw = 0.0f;         ///< facing: radians, clockwise from above, 0 along -z
    uint32_t m_seed = 1;           ///< who it is
    bool     m_seated = false, m_mourner = false, m_umbrella = false, m_flag = false;
    Color    m_team[4] = {};       ///< the colours they cheer for
    int      m_teams = 0;
};

/** @brief A built model. */
struct ModelMesh
{
    Mesh                   m_base = {};
    Mesh                   m_head = {};
    Mesh                   m_spin = {};
    Mesh                   m_panes = {};            ///< a modelled car's windows and lamp covers (drawn last, see-through)
    bool                   m_hasBase = false;
    bool                   m_hasHead = false;
    bool                   m_hasSpin = false;
    bool                   m_hasPanes = false;
    Vector3                m_pivot = { 0, 0, 0 };   ///< where the head turns
    float                  m_spinSpeed = 90.0f;     ///< degrees a second
    Vector3                m_spinAxis = { 0, 1, 0 }; ///< what the spin group turns round (spin_axis=x|y|z)
    Vector3                m_spinAt = { 0, 0, 0 };   ///< and where (spin_at=x,y,z)
    float                  m_radius = 1.0f;         ///< how far it reaches from its middle on the ground
    float                  m_height = 1.0f;         ///< its top
    bool                   m_lamp = false;          ///< its lights shine at night
    std::vector<Vector3>   m_engines;               ///< nozzles (exhausts)
    std::vector<Color>     m_engineColors;
    std::vector<WheelSpot> m_wheels;
    std::vector<LightSpot> m_lights;
    std::vector<CrowdSeatSpot> m_crowd;             ///< the spectators on it (part crowd; Crowd.h draws them)
    std::vector<BannerSpot> m_banners;
    std::vector<MoveDef>   m_moves;                 ///< the groups that move by themselves (Motion.h)
    std::vector<Mesh>      m_moveMesh;              ///< and the mesh of each (none: no vertices)
    std::vector<VentSpot>  m_vents;                 ///< where it smokes, steams, burns
    float                  m_sweep = 1.0f;          ///< how far its moving groups get from its middle

    /** @brief Frees the moving groups' meshes when they were never sent to the graphics card. */
    void freeMoves();
};

/** @brief The workshop of meshes: builds a model when it is first asked for and keeps it. */
class Forge
{
public:
    /** @brief Lets go of every mesh. */
    void clear();

    /**
     * @brief A model, built on first use.
     * @param[in] cat    the catalog with the model lines
     * @param[in] name   the model's name (an unknown name gets a plain stand-in)
     * @param[in] paint  the colours for "paint", "paint2", "paint3"
     * @return the meshes
     */
    const ModelMesh &get( const Catalog &cat, const std::string &name, const Paint &paint = Paint() );

    /**
     * @brief Builds a model's meshes.
     * @param[in] def     the model
     * @param[in] upload  send to the graphics card
     * @param[in] paint   the colours for "paint", "paint2", "paint3"
     * @return the meshes
     */
    static ModelMesh build( const ModelDef &def, bool upload = true, const Paint &paint = Paint() );

    /**
     * @brief The wheel: radius 1, width 1 along x, its outer side at +x, the rim white (tint it).
     * @param[in] style  a modelled one (assets/cars/wheel_<style>.glb, tools/cars3d/make_wheels.py); "" or a missing one:
     *                   the plain one
     * @return the mesh
     */
    const Mesh &wheel( const std::string &style = "" );

    /** @return a new wheel mesh (as wheel(); the caller owns it) */
    static Mesh buildWheel( bool upload );

    /**
     * @brief Where the modelled cars are (assets/cars/<model>.glb, made by tools/cars3d/make_car.py): a model with
     *        such a file takes its body from there; its wheels, exhausts and lights stay those of its parts.
     * @param[in] dir  the assets folder ("" = the Forge's parts only)
     */
    static void setAssetDir( const std::string &dir );
    /** @return the folder of the assets ("" none) */
    static const std::string &assetDir();

    /**
     * @brief Where the people are (assets/models/people3d: the crowd's crowd.bin, Crowd.h).
     * @param[in] dir  the folder ("" none: empty stands)
     */
    static void setPeopleDir( const std::string &dir );
    /** @return the folder of the people ("" none) */
    static const std::string &peopleDir();

    /** @brief A modelled car's triangles as read (smooth normals as exported), coloured per material. */
    struct Glb
    {
        bool                     m_ok = false;
        std::vector<float>       m_pos, m_nrm;
        std::vector<signed char> m_slot;   ///< 0..2 a paint slot, -1 its own colour
        std::vector<Color>       m_col;    ///< its own colour, alpha = glow
        std::vector<unsigned char> m_ao;   ///< the soft shadows of its corners (255 none)
        std::vector<bool>        m_pane;   ///< a window or a lamp's cover
        bool                     m_open = false;   ///< it has a cabin behind its windows: they are see-through
        float                    m_radius = 0.0f, m_height = 0.0f;
    };

    /** @brief What of a modelled car goes into a mesh. */
    enum class GlbPart
    {
        ALL,    ///< everything
        BODY,   ///< all but the panes
        PANES   ///< the panes alone
    };

    /**
     * @brief Reads a modelled car (GLB: materials paint0..2, light*, anything else its base colour).
     * @param[in]  file  the .glb
     * @param[out] out   the triangles
     * @return whether it could be read
     */
    static bool readGlb( const std::string &file, Glb &out );

    /**
     * @brief A modelled vehicle that models use as a part (part shell), kept once read.
     * @param[in] name  assets/props/NAME.glb (or assets/cars)
     * @return its triangles, nullptr if there is none
     */
    static const Glb *shell( const std::string &name );

    /**
     * @brief A modelled car's mesh in a driver's colours.
     * @param[in] g       the car as read
     * @param[in] paint   the colours for paint0..2
     * @param[in] upload  send to the graphics card (then with indices: each vertex once)
     * @param[in] part    which of its triangles
     * @return the mesh (no indices unless uploaded)
     */
    static Mesh glbMesh( const Glb &g, const Paint &paint, bool upload, GlbPart part = GlbPart::ALL );

private:
    /** @return the modelled car of that model, or nullptr */
    const Glb *glb( const std::string &name );

    std::map<std::string, ModelMesh> m_cache;
    std::map<std::string, Glb>       m_glb;
    Mesh                             m_wheel = {};
    bool                             m_hasWheel = false;
    std::map<std::string, Mesh>      m_wheels;   ///< the modelled ones by style (no vertices: none such)
};

}   // namespace grave
