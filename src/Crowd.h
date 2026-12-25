/**
 * @file Crowd.h
 * @brief The spectators on the stands and in the groups by the road: eleven MakeHuman bodies in race-goers' and
 *        mourners' clothes (tools/make_people_mpfb.py), their clips baked into a texture of bone matrices
 *        (CrowdBake.cpp, assets/models/people3d/crowd.bin), drawn with GPU instancing in three levels of detail, and
 *        what they carry (caps, ear defenders, flags, phones, umbrellas ...) as instanced meshes on the same bones.
 *
 * What everybody does is decided here, a few times a second a head: sitting and chatting while nothing happens, up on
 * their feet clapping, cheering, filming, waving flags when a fast car comes by or a race ends, and now and then a wave
 * (la ola) along the whole stand. Only pictures: the race knows nothing of it. The technique is that of the winter
 * sports game "Cold Gold" (its Crowd.h, Fans.h).
 * @author Rene Weller
 */
#pragma once

#include "Forge.h"

#include <raylib.h>

#include <map>
#include <string>
#include <vector>

namespace grave
{

struct World;

/** @brief The crowd's clips, in the order they are baked. */
enum class CrowdClip : int
{
    STAND,       ///< standing, the arms hanging
    CHAT,        ///< talking to the neighbour
    FOLD,        ///< arms folded
    CALL,        ///< on the phone
    FILM,        ///< filming, the phone or the camera held up
    BINO,        ///< looking through binoculars
    CLAP,        ///< clapping
    CHEER,       ///< both arms up, waving
    JUMP,        ///< jumping for joy
    WAVE,        ///< waving with one hand
    FIST,        ///< a fist pumped into the air
    POINT,       ///< pointing at a car
    HOLD,        ///< something held upright in front (a flag, an umbrella, a cup)
    FLAG,        ///< a flag swung over the head
    BANNER,      ///< a banner held in both hands
    BANNER_UP,   ///< ... over the head
    OLA,         ///< the wave: up with the arms and down again (once)
    SIT,         ///< sitting
    SIT_CHAT,    ///< sitting and talking
    SIT_LEAN,    ///< sitting, the elbows on the knees
    SIT_CLAP,    ///< sitting and clapping
    SIT_FILM,    ///< sitting and filming
    SIT_HOLD,    ///< sitting, something held upright
    MOURN,       ///< standing, the head bowed, the hands folded
    COUNT
};

constexpr int CrowdClips = (int)CrowdClip::COUNT;
constexpr int CrowdBones = 24;     ///< twenty of the body, and four that carry things (CrowdBoneE)
constexpr int CrowdLevels = 3;     ///< near, middle, far
constexpr int CrowdBodies = 11;    ///< the looks (crowdBodyNames)
constexpr float CrowdSeat = 0.42f; ///< a bench's height over the floor before it (m)

/** @brief The bones that carry things: a matrix from the thing's own space (metres, it faces -z) to the figure's. */
enum CrowdBoneE
{
    CROWD_HAT = 20,    ///< the crown of the head
    CROWD_FORE = 21,   ///< the right fist, y along the forearm (a flag's pole); a banner between the hands
    CROWD_UP = 22,     ///< the right fist, y upright (a phone and a camera: between the hands before the eyes)
    CROWD_NECK = 23    ///< the neck's root
};

/** @brief What a vertex is (its colour's alpha): which of the instance's colours it takes. */
enum CrowdRoleE
{
    CROWD_KEEP = 0,     ///< its own colour
    CROWD_TOP = 40,     ///< the shirt's or the jacket's; a thing's first colour
    CROWD_LEGS = 80,    ///< the trousers'; a thing's third colour
    CROWD_HAIR = 120,   ///< the hair's
    CROWD_SKIN = 160,   ///< the skin's
    CROWD_ACCENT = 200, ///< the shirt's second colour
    CROWD_CLOTH = 240   ///< a flag's or a banner's cloth: r, g are its texture coordinates
};

/** @brief A vertex of a body or a thing. */
struct CrowdVertex
{
    float         m_pos[3];   ///< rest pose
    signed char   m_nrm[4];   ///< normal * 127
    unsigned char m_col[4];   ///< its brightness against its role's mean (times 170), or its colour; the role
    unsigned char m_ids[4];   ///< bones
    unsigned char m_wts[4];   ///< their weights
};

/** @brief A body in crowd.bin. */
struct CrowdBodyFile
{
    std::vector<CrowdVertex>    m_v;
    std::vector<unsigned short> m_i[CrowdLevels];   ///< three a triangle, a level each
    float m_top = 1.75f;       ///< the top of the skull (rest pose)
    float m_headZ = 0.0f;      ///< the middle of the head
    float m_shoulder = 1.45f;  ///< the shoulders' height
};

/** @brief What crowd.bin holds. */
struct CrowdFile
{
    std::vector<CrowdBodyFile>  m_body;
    int                         m_rows = 0;               ///< frames a body
    int                         m_first[CrowdClips] = {}; ///< a clip's first row
    int                         m_count[CrowdClips] = {}; ///< its rows (a loop's first again at its end)
    float                       m_length[CrowdClips] = {}; ///< seconds
    std::vector<unsigned short> m_bones;                  ///< half floats: body, row, bone, three rows of four
};

/** @return the bodies' names (work/crowd/looks/look_<name>.glb), men first, the mourners last */
const char *const *crowdBodyNames();

/** @brief Writes crowd.bin. @return false if it cannot */
bool saveCrowd( const std::string &file, const CrowdFile &c );
/** @brief Reads crowd.bin. @return false if it is missing or of another version */
bool loadCrowd( const std::string &file, CrowdFile &c );

/** @brief The crowd's vertex stage and what of its fragments comes before and after the light (Render.cpp adds that). */
extern const char *CrowdVs;
extern const char *CrowdFsBody;

/** @brief The people of the stands and groups. */
class Crowd
{
public:
    /** @brief Loads the bodies onto the graphics card (once). @return whether there are any */
    bool ready();
    /** @brief Frees everything on the graphics card (the GL context goes). */
    void unload();
    /**
     * @brief Whose people the calls below are about (every view has its own: a track, the podium, the editor).
     * @param[in] who  any address the caller keeps
     */
    void use( const void *who );
    /** @brief Lets go of somebody's people. @param[in] who  whose */
    void forget( const void *who );
    /** @brief Sends everybody home (a new track). */
    void clear();

    /**
     * @brief Seats a stand's or a group's people.
     * @param[in] seats  where, and what they are like
     * @param[in] xf     the model's place in the world
     * @param[in] group  a group by the road (it hops back; setGroup())
     * @return its number
     */
    int add( const std::vector<CrowdSeatSpot> &seats, const Matrix &xf, bool group );
    /** @brief Moves a group (a fright: it hops back). @param[in] g  its number @param[in] shift  by how much @param[in] scared  now */
    void setGroup( int g, Vector3 shift, bool scared );

    /**
     * @brief What everybody does next.
     * @param[in] w      the race (null: none, only joy counts)
     * @param[in] joy    0..1: a finish, the podium
     * @param[in] dt     seconds
     * @param[in] focus  where the camera looks (those far away do not move)
     * @param[in] reach  how far away
     */
    void update( const World *w, float joy, float dt, Vector2 focus, float reach );

    /**
     * @brief Draws everybody the current matrices see.
     * @param[in] lit     the program (CrowdVs with the light, or with the shadow's fragments)
     * @param[in] shadow  into a shadow map: the far level only
     * @param[in] eye     the camera
     * @param[in] px      pixels a metre at a metre's distance
     * @param[in] focus   the middle of what is drawn
     * @param[in] reach   how far round it
     */
    void draw( Shader lit, bool shadow, Vector3 eye, float px, Vector2 focus, float reach );

    /** @return people altogether */
    int count() const { return (int)m_now->m_fans.size(); }
    /** @return a stand's lively heads (camera flashes) */
    void heads( int stand, std::vector<Vector3> &out ) const;

private:
    /** @brief A mesh on the graphics card. */
    struct GpuMesh
    {
        unsigned m_vao = 0, m_vbo = 0, m_ebo[CrowdLevels] = {};
        int      m_n[CrowdLevels] = {};
    };
    /** @brief One of them as the shader reads it. */
    struct Instance
    {
        float m_place[4];           ///< feet, facing (radians, clockwise from above, 0 along -z)
        float m_anim[4];            ///< row, row fading out, its share, scale
        unsigned char m_top[4];     ///< shirt; its pattern
        unsigned char m_accent[4];  ///< its second colour; girth
        unsigned char m_legs[4];    ///< trousers; 255 a hat presses the hair down
        unsigned char m_hair[4];    ///< hair; the number on the shirt
        unsigned char m_skin[4];    ///< skin; shine (leather)
    };
    /** @brief Somebody. */
    struct Fan
    {
        Vector3 m_at = { 0, 0, 0 };
        float   m_yaw = 0, m_scale = 1, m_seed = 0, m_eager = 0.5f;
        float   m_along = 0;          ///< along the stand (the wave)
        int     m_stand = 0, m_body = 0;
        bool    m_seated = false, m_calm = false;
        int     m_item = 0, m_hat = 0;
        bool    m_ears = false, m_shades = false, m_scarf = false;
        Color   m_hatColor = WHITE, m_hatColor2 = WHITE, m_itemColor = WHITE, m_itemColor2 = WHITE;
        int     m_cloth = 0;          ///< the flag's pattern
        Instance m_look = {};
        CrowdClip m_clip = CrowdClip::STAND, m_was = CrowdClip::STAND;
        float   m_t = 0, m_wasT = 0;  ///< seconds into them
        float   m_fade = 1;           ///< 0..1 from the old to the new
        float   m_hold = 0;           ///< seconds until it thinks again
        float   m_ola = 0;            ///< seconds until it may join the wave again
    };
    struct Stand
    {
        Vector2 m_at = { 0, 0 };
        float   m_r = 5;
        int     m_first = 0, m_count = 0;
        bool    m_group = false, m_scared = false;
        Vector3 m_shift = { 0, 0, 0 };
        float   m_ola = 0;            ///< seconds until the next wave starts
        float   m_front = 1e9f;       ///< where along the stand it is
        float   m_half = 14;          ///< half the stand's length
    };

    void  dress( Fan &f, const CrowdSeatSpot &s, Rng &r );
    void  play( Fan &f, CrowdClip c, Rng &r );
    float row( const Fan &f, CrowdClip c, float t ) const;
    void  drawMesh( Shader s, const GpuMesh &m, int level, const std::vector<Instance> &list, int body );
    void  things();

    int                m_state = 0;   ///< 0 not tried, 1 loaded, -1 missing
    CrowdFile          m_file;        ///< (its big arrays let go after the upload)
    GpuMesh            m_mesh[CrowdBodies];
    std::vector<GpuMesh> m_thing;     ///< what they wear and carry
    unsigned           m_tex = 0;     ///< the bones: 72 x rows
    unsigned           m_digits = 0;  ///< 0..9 for the shirts' and flags' numbers
    int                m_texH = 1;
    unsigned           m_vbo = 0;     ///< the instances
    int                m_room = 0;    ///< how many fit
    /** @brief A view's people. */
    struct Set
    {
        std::vector<Fan>   m_fans;
        std::vector<Stand> m_stands;
    };
    std::map<const void *, Set> m_sets;
    Set               *m_now = &m_sets[nullptr];
    Rng                m_rng;
    float              m_time = 0;
};

/** @return the crowd (one for the game) */
Crowd &crowd();

}   // namespace grave
