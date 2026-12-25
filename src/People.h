/**
 * @file People.h
 * @brief The skinned people: MakeHuman bodies in real clothes (MPFB, CC0; tools/make_people_mpfb.py), a few
 *        looks (a suit, overalls, a jacket over jeans, a blouse and a skirt, T-shirts) whose textures were baked into
 *        their vertex colours; an outfit tints a look's top, legs, hair and skin. What they do (idle, cheer, clap,
 *        wave, a flag, a microphone, a dive aside) comes from Quaternius' CC0 animation libraries with the arms set by
 *        IK on top. Skinned on the CPU into a mesh per figure, so the lit and the shadow shaders, the
 *        contact shadows and the fog treat them like every other model.
 * @author Rene Weller
 */
#pragma once

#include "Skin.h"

#include <raylib.h>

#include <map>
#include <string>
#include <vector>

namespace grave
{

/** @brief What a figure does. */
enum class PersonAct
{
    IDLE,    ///< standing, the weight shifting
    CHEER,   ///< both arms up, hopping
    CLAP,    ///< clapping in front of the chest
    WAVE,    ///< the right hand waving above the head
    FLAG,    ///< a flag swung wide over the head
    TALK,    ///< the right hand at the mouth (a microphone), the left one talking
    DIVE,    ///< thrown aside and down, then up again (the time from the start)
    WALK,    ///< walking on the spot (whoever draws it moves it on; the workshop's people, others after needWalk())
    RUN,     ///< the same with both arms in the air (the time goes faster)
    // The workshop's people only (their looks are named crew_...).
    WRENCH,  ///< on one knee, working at a wheel
    BENCH,   ///< standing at a bench or over an engine, both hands busy
    PHONE,   ///< on the telephone
    HOLD,    ///< standing, what is in the right hand held up before the chest
    FOLD,    ///< the arms folded
};

/** @brief What a figure wears: a look (a body in its clothes), the colours it gives the look, a hat, something in the
 *         right hand. */
struct Outfit
{
    std::string m_name;
    std::string m_body;              ///< the look (assets/models/people3d/look_<body>.glb)
    std::string m_other;             ///< the look's counterpart of the other sex ("" none)
    bool        m_female = false;
    Color       m_top = { 80, 80, 90, 255 }, m_legs = { 40, 40, 46, 255 }, m_hair = { 40, 30, 24, 255 },
          m_skin = { 224, 184, 154, 255 };
    bool        m_tintTop = false, m_tintLegs = false, m_tintSkin = false;   ///< which colours it gives the look
    bool        m_tintHair = true;
    bool        m_stripes = false;   ///< the look's reflective tape lit (else it is cloth like the legs)
    std::string m_hat;               ///< a model on the head ("" none)
    std::string m_hand;              ///< a model in the right hand ("" none)
    std::string m_face;              ///< a model on the face: a moustache, spectacles ("" none)
    bool        m_late = false;      ///< its look is read when it is first drawn (the workshop's people)
    PersonAct   m_excited = PersonAct::CHEER;   ///< what it does when a car passes
};

/** @brief Where the hat and the thing in the hand go (the figure's model space, facing -z like the Forge's people). */
struct PersonPose
{
    Matrix m_hat = {};    ///< the hat's model (its origin on the crown of the head)
    Matrix m_hand = {};   ///< the held model (its origin in the fist, +y along it)
    Matrix m_face = {};   ///< what the face wears (its origin on the tip of the nose)
};

/** @brief The bodies, the outfits, a skinned mesh per figure. */
class People
{
public:
    /** @return whether the bodies are there (loads them on the first call; false if the files are missing) */
    bool ready();

    /** @brief Teaches the looks of the race's people to walk (reads the clip the first time). */
    void needWalk();

    /** @return an outfit's index by its name, or -1 */
    int outfit( const std::string &name ) const;
    /** @return an outfit */
    const Outfit &outfitAt( int i ) const { return m_outfits[(size_t)i]; }

    /**
     * @brief Poses and skins one figure.
     * @param[in]  slot    the figure's own mesh (any number the caller keeps for it)
     * @param[in]  o       the outfit
     * @param[in]  act     what it does
     * @param[in]  t       seconds (into the act for a dive, else a running clock)
     * @param[in]  seed    0..1, shifts the figure's phases
     * @param[out] out     where its hat and the thing in its hand go
     * @return the mesh in the figure's model space (feet at 0, facing -z), nullptr if there are no bodies (or a late
     *         look is not read yet: one is read a call, the others wait for the next picture)
     */
    const Mesh *pose( int slot, int o, PersonAct act, float t, float seed, PersonPose &out );

    /** @brief The Forge's old figures instead (--oldpeople, for before/after pictures). */
    void disable() { m_state = -1; }

    /** @brief Looks that are read when first needed come at once, however many a picture asks for (tests). */
    void hurry() { m_hurry = true; }

    /** @brief Frees the meshes (the GL context goes). */
    void unload();

private:
    friend struct CrowdBaker;   ///< poses the crowd's bodies as it poses these
    struct Body
    {
        SkinModel                  m_skin;
        std::vector<float>         m_pos, m_nrm, m_wts;   ///< rest pose, 3 / 3 / 4 per vertex
        std::vector<unsigned char> m_ids;                 ///< 4 per vertex
        std::vector<unsigned short> m_idx;
        std::vector<int>           m_dominant;            ///< the bone each vertex follows most
        std::vector<unsigned char> m_col;                 ///< the texture's colour, 4 per vertex
        std::vector<unsigned char> m_role;                ///< 0 kept, 1 top, 2 legs, 3 hair, 4 skin, 5 tape
        float                      m_lum[6] = {};         ///< each role's mean brightness (the tints keep the folds)
        float                      m_headTop = 1.8f;
        Vector3                    m_headAt = { 0, 1.65f, 0 };
        Vector3                    m_nose = { 0, 1.65f, 0.1f };   ///< the tip of the nose in the rest pose
        int m_idle = -1, m_idle2 = -1, m_talk = -1, m_fall = -1, m_rise = -1;
        int m_fix = -1, m_walk = -1, m_phone = -1;   ///< the workshop's clips
        int m_head = -1, m_chest = -1, m_upperL = -1, m_upperR = -1, m_lowerL = -1, m_lowerR = -1, m_handL = -1,
            m_handR = -1;
        int m_thigh[2] = { -1, -1 }, m_calf[2] = { -1, -1 }, m_foot[2] = { -1, -1 };   ///< left, right
        std::vector<int> m_fingers;   ///< the finger bones, each after its parent
    };
    struct Slot
    {
        Mesh  m_mesh = {};
        int   m_outfit = -1;
        int   m_act = -1;
        float m_t = -1e9f, m_seed = -1.0f;
        PersonPose m_pose;
    };

    bool loadBody( Body &b, const std::string &file, const std::string &dir, bool shop = false );
    Body &body( const Outfit &o ) { return m_body[o.m_body]; }
    void colour( const Body &b, const Outfit &o, unsigned char *out ) const;
    void posed( Body &b, PersonAct act, float t, float seed, std::vector<Transform> &pose, PersonPose &out,
                const Outfit &of ) const;
    void stand( const Body &b, std::vector<Transform> &pose ) const;
    void relaxArm( const Body &b, std::vector<Transform> &pose, bool right ) const;
    void relaxHands( const Body &b, std::vector<Transform> &pose ) const;

    int                  m_state = 0;   ///< 0 not tried, 1 loaded, -1 missing
    std::string          m_dir;           ///< where the looks lie
    bool                 m_hurry = false;   ///< late looks are read at once, however many a picture
    double               m_lateAt = -1;   ///< when a late look was last read
    std::map<std::string, Body> m_body;   ///< the looks by name
    std::vector<Outfit>  m_outfits;
    std::map<int, Slot>  m_slots;
};

/** @return the people (one for the game) */
People &people();

}   // namespace grave
