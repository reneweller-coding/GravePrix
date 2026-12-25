/**
 * @file Render.h
 * @brief Draws a race: the ground and the road with their surfaces (procedural asphalt, cobble, dirt, snow, ice,
 *        wood, water ...), the walls in their styles, the venue's props baked into a few big meshes, the cars with
 *        turning wheels, their guns and gear, pickups, mines, slicks, bullets, rockets, smoke, fire, sparks,
 *        explosions, skid marks, rain and snow; lit by the sun with shadows, the lamps, the fires and at night the
 *        cars' headlights; then bloom and the tone curve. Several renderers may live at once (split screen, the
 *        showroom); the shaders are shared.
 * @author Rene Weller
 */
#pragma once

#include "Forge.h"
#include "Gpu.h"
#include "Growth.h"
#include "Sim.h"
#include "Track.h"

#include <raylib.h>

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace grave
{

/** @brief Where the camera looks. */
struct View
{
    Vector2 m_focus = { 0, 0 };   ///< the ground point it looks at
    float   m_height = 80.0f;     ///< metres above it
    float   m_shake = 0.0f;       ///< 0..1
    bool    m_free = false;       ///< the photo mode's free camera: m_yaw and m_tilt hold
    float   m_yaw = 0.0f;         ///< where it looks (radians, 0 up the screen, clockwise)
    float   m_tilt = 67.0f;       ///< degrees above the ground (90 straight down)
};

/** @brief The particles' pictures (T_SMOKE, T_FLAME, T_BLAST: the book of fire and smoke, Fire.h). */
enum TexE : int
{
    T_SOFT, T_SMOKE, T_SPARK, T_FLARE, T_STREAK, T_RING, T_FLAME, T_DROP, T_CHIP, T_BLAST, T_COUNT
};

/** @brief A bit of light, smoke or fire. */
struct Particle
{
    Vector3 m_pos = { 0, 0, 0 }, m_vel = { 0, 0, 0 };
    float   m_age = 0.0f, m_life = 0.5f;
    float   m_size0 = 1.0f, m_size1 = 0.3f;
    Color   m_c0 = WHITE, m_c1 = { 255, 80, 20, 0 };
    int     m_tex = 0;
    bool    m_add = true;     ///< added light; else blended (smoke)
    float   m_drag = 0.0f;
    float   m_rise = 0.0f;    ///< upwards acceleration (smoke rises)
    float   m_rot = 0.0f, m_spin = 0.0f;
    float   m_boost = 1.5f;   ///< brightness for the bloom
    /** @return whether fire and smoke's own shader draws it (Fire.h); an age below zero: it has yet to begin */
    bool body() const { return m_tex == T_SMOKE || m_tex == T_FLAME || m_tex == T_BLAST; }
};

/** @brief A burning piece an explosion threw: it trails flames, falls, bounces, burns down where it lies. */
struct Brand
{
    Vector3 m_pos = { 0, 0, 0 }, m_vel = { 0, 0, 0 };
    float   m_size = 0.3f, m_age = 0.0f, m_life = 2.0f;
    bool    m_down = false;
};

/** @brief A fire on the ground (only seen, it hurts nobody). */
struct Blaze
{
    Vector2 m_at = { 0, 0 };
    float   m_r = 0.6f, m_age = 0.0f, m_life = 3.0f;
};

/** @brief A short-lived light. */
struct GlowLight
{
    Vector3 m_pos = { 0, 0, 0 };
    Color   m_color = WHITE;
    float   m_radius = 20.0f, m_power = 2.0f;
    float   m_age = 0.0f, m_life = 0.3f;
};

/** @brief A mark on the ground (skids, scorch). */
struct Mark
{
    Vector2 m_a = { 0, 0 }, m_b = { 0, 0 };
    float   m_w = 0.25f;
    float   m_alpha = 0.5f;
    Color   m_color = { 10, 10, 10, 255 };
};

enum class PersonAct;

/** @brief The picture of a race. */
class Renderer
{
public:
    /**
     * @brief Makes the targets for a picture size (the shaders are shared and made once).
     * @param[in] w, h     pixels
     * @param[in] quality  0 fast (the Steam Deck), 1 balanced, 2 fine, 3 ultra (every light throws shadows)
     */
    void init( int w, int h, int quality );

    /** @brief Lets go of everything it made. */
    void shutdown();

    /** @brief Builds the static scene of a track (the ground, road, walls, props, lamps). */
    void setTrack( const Track &t, bool dayRuns = false );

    float m_dayTest = -1.0f;   ///< a picture of the passing day at this share of the race (tools)

    /** @brief Spawns the effects of the World's last step (call after every step). */
    void events( const World &w );

    /** @brief Ages the effects and leaves skid marks (once a frame). */
    void update( const World &w, float dt );

    /** @brief Draws the race into the target. */
    void render( const World &w, const View &v );

    /**
     * @brief Draws one model, lit, turning on a dark floor (the garage, the gallery).
     * @param[in] model  the model
     * @param[in] paint  its colours
     * @param[in] yaw    its turn (radians)
     * @param[in] dist   the camera's distance (metres)
     * @param[in] own    how it was tuned (nullptr: as it left the factory)
     */
    void showroom( const std::string &model, const Paint &paint, float yaw, float dist, const CarSetup *own = nullptr );

    /** @return the finished picture */
    const Texture2D &texture() const { return m_out.texture; }

    /** @return where a world point lands in the picture (pixels of the target) */
    Vector2 project( Vector3 p ) const;

    /** @brief A sound the pictures ask for (a flock taking off, a dog barking): the race plays them and clears the list. */
    struct Cue
    {
        int     m_kind = 0;   ///< 0 birds, 1 a bark, 2 thunder close by, 3 thunder far away, 4 people cry out
        Vector2 m_pos = { 0, 0 };
    };
    std::vector<Cue> m_cues;

    /** @return where the coffin of the funeral on foot is */
    Vector2 funeralAt() const { return m_funeral.m_box; }

    int m_roofCoffin = -1;   ///< the car carrying Graves' coffin on its roof (-1 none)
    /** @brief The coffin comes off the roof and lands on the road. */
    void dropCoffin( const World &w, int car );

    /** @brief The time trial's ghost: the best lap's car, drawn pale. */
    struct Ghost
    {
        bool        m_on = false;
        Vector2     m_pos = { 0, 0 };
        float       m_head = 0.0f;
        std::string m_model;
        Paint       m_paint;
    } m_ghost;
    std::vector<Ghost> m_spirits;   ///< the dead rivals' ghosts (the race moves them), drawn pale green

    /** @brief A point of the racing line on the road (the option): where, and its colour (green, yellow, red). */
    struct GuidePoint
    {
        Vector2 m_pos = { 0, 0 };
        Color   m_color = WHITE;
    };
    std::vector<GuidePoint> m_guide;   ///< the race sets it every frame (empty: none), drawn under the cars

    /** @brief The sponsor's sticker on a car's roof (text "" none). */
    void setSticker( const std::string &text, Color back, Color ink, int car );

    /** @brief Graves & Sons' slogan for the banners on the stands (the sponsor's name comes with the sticker). */
    void setSlogan( const std::string &text );

    /** @brief A car on the podium. */
    struct PodiumCar
    {
        std::string m_model;
        Paint       m_paint;
        bool        m_wreck = false;   ///< drawn as a smoking wreck (a derby's runners-up)
    };

    /**
     * @brief The podium after a race: the first three cars on stacked coffins, the crowd cheering behind, Graves and
     *        Ricky Rattle beside them, confetti and fireworks (the results screen; this renderer's own picture).
     * @param[in] cars  first, second, third (fewer: empty steps)
     * @param[in] dt    seconds since the last picture
     */
    void podium( const std::vector<PodiumCar> &cars, float dt );

    /** @brief Who is in the workshop and what the car does on its lift. */
    struct Shop
    {
        std::string m_who[5];          ///< outfits (People): Lazarus, the hired mechanic, informer, fence, gunner ("" nobody)
        bool        m_turn = false;    ///< the car turns; else its nose points along m_yaw
        float       m_yaw = -2.29f;    ///< a heading (0 away from the camera, towards the back wall)
        bool        m_busy = true;     ///< somebody works at the car while it stands
        float       m_health = 1.0f;   ///< the car's condition 0..1
        int         m_near = -1;       ///< a picture of one of them alone from close by (tools)
        int         m_act = -1;        ///< ... doing this (PersonAct)
    };

    /**
     * @brief The workshop behind the paddock and the garage (RenderWorkshop.cpp): the car on the lift with its damage and
     *        its upgrades, Lazarus and the crew round it. It borrows this renderer between two pictures of a race.
     * @param[in,out] w  a world with the one car (World::parade; it is put onto the lift)
     * @param[in]     s  who is there
     * @param[in]     dt seconds since the last picture
     */
    void workshop( World &w, const Shop &s, float dt );
    /** @brief Sparks fly: something was bought or mended. */
    void shopSpark();
    /** @brief Sets the workshop's clock (tools). @param[in] t seconds */
    void shopClock( float t ) { m_shopTime = t; }
    /** @brief The next picture of the workshop starts afresh: everybody where they belong, the car turned as asked. */
    void shopOpen() { m_shopFresh = true; }

    /**
     * @brief Another size for the picture, at once: everything else (track, shadows, liveries) stays, and the targets of
     *        the sizes it had are kept (docs/DESIGN.md "The picture's size follows the load").
     * @param[in] w  its width
     * @param[in] h  its height
     */
    void resize( int w, int h );
    /** @return how long the card took for a picture a moment ago, in milliseconds; below 0: unknown */
    float gpuMs() const { return m_timer.ms(); }

    int   m_w = 0, m_h = 0;
    float m_hurt = 0.0f;    ///< a red edge (the player was hit)
    float m_fade = 0.0f;    ///< 0 .. 1 black
    bool  m_warp = true;    ///< blasts and fires bend the picture (the option "Wucht")
    float m_time = 0.0f;
    Camera3D m_cam = {};

    // The look (RenderLook.cpp, docs/DESIGN.md "The miniature look, the sky and contact shadows").
    bool m_peopleLineup = false;   ///< the podium shows every outfit and act in a row instead of its fans (--lineup)
    bool m_miniature = true;   ///< the tilt-shift blur at the top and bottom of the picture (the option)
    /** @brief What flies over the track, for the race's sound: loudness 0..1 of each and the Doppler pitch. */
    struct Hum
    {
        float m_rotor = 0.0f, m_airship = 0.0f, m_pitch = 1.0f;
    } m_hum;
    /**
     * @brief Sends something over the track at once (the pictures' tests).
     * @param[in] kind  0 the airship, 1 the helicopter, 2 a lightning strike in view
     */
    void skyTest( int kind );

    /** @return the shared Forge (models built once for every renderer) */
    static Forge &forge();

    /** @brief The stands, for the race's sound: how many, where each stands, how far it reaches. */
    int     standCount() const { return (int)m_stands.size(); }
    Vector2 standAt( int k ) const { return m_stands[(size_t)k].m_at; }
    float   standReach( int k ) const { return m_stands[(size_t)k].m_r; }
    /** @return the stands' joy after a finish (1 just then, fading over eight seconds) */
    float   joy() const { return m_joy; }

    /** @brief A car's wheel rolls away by itself. @param[in] c the car @param[in] corner 0 front left .. 3 rear right (Car::m_wheelOff) */
    void throwWheel( const Car &c, int corner );
private:
    struct Chunk
    {
        Mesh      m_mesh = {};
        Vector3   m_lo = { 0, 0, 0 }, m_hi = { 0, 0, 0 };   ///< the box round it
        bool      m_anim = false;   ///< its vertices carry marks (crowds, trees, flags: they move in the shader)
    };
    struct StaticLight
    {
        Vector3 m_pos;
        Color   m_color;
        float   m_radius, m_power;
    };

    /** @brief Adds a piece of the scene with the box round its vertices. @param[in] m the mesh @param[in] anim whether its vertices carry marks */
    void addChunk( const Mesh &m, bool anim );
    void clearTrack();
    void buildGround();
    void buildRoad();
    void buildWalls();
    void buildWays( MeshBuilder &mb );   ///< the side ways' fences, the ramps
    void buildProps();
    void buildSticker();
    std::string     m_sticker;
    Color           m_stickerBack = WHITE, m_stickerInk = BLACK;
    int             m_stickerCar = -1;
    bool            m_stickerDirty = false;
    RenderTexture2D m_stickerTex = {};
    void buildLife();
    void life( const World &w, float dt );
    void drawLife( bool shadow );
    void lights( const World &w );
    void shadowPass( const World &w );
    void lampShadows( const World &w );   ///< what the headlights, the searchlight and the strongest fire throw
    void drawScene( const World &w, bool shadow );
    /**
     * @brief What breaks on this track (World::m_pieces): standing, going, lying there.
     * @param[in] w    the race
     * @param[in] mat  the material (the picture's or a shadow's)
     */
    void drawPieces( const World &w, const Material &mat );
    void pieceEffects( const World &w, float dt );   ///< its dust, its fire, its warning light
    void drawCar( const World &w, int i, bool shadow );
    void figureThing( const std::string &model, const Matrix &xf, bool shadow );   ///< a model of the data, lit or as a shadow
    /** @brief A skinned person (People.h) lit or as a shadow; hand: a model instead of what the outfit holds. */
    bool figure( int slot, const std::string &outfit, PersonAct act, float t, float seed, const Matrix &xf, bool shadow, const char *hand = nullptr );
    void indoors( Vector3 ambient, Vector3 key );   ///< the light under a roof, after setLookUniforms()
    /** @brief Somebody in the workshop: where they are on their way. */
    struct ShopHand
    {
        std::string m_who;
        Vector2     m_at = { 0, 0 };
        float       m_head = 0.0f, m_walk = 0.0f;
    };
    ShopHand              m_shopHands[5];
    std::vector<Particle> m_shopParts;   ///< its sparks and smoke
    float                 m_shopTime = 0.0f, m_shopYaw = 0.0f, m_shopFlash = 0.0f;
    bool                  m_shopFresh = true;
    void drawDecals( const World &w );
    void drawParticles();
    void drawBullets( const World &w );
    void post();
    void gatherWarp( const World &w );   ///< the shock waves and the hot air of this picture, for the final shader
    void spawn( const Particle &p );
    void puff( Vector3 at, int n, float speed, float size, Color c0, Color c1, float life, int tex, bool add );
    void setLookUniforms();

    const Track            *m_track = nullptr;
    const VenueDef         *m_venue = nullptr;
    RenderTexture2D         m_hdr = {}, m_out = {}, m_shadow = {};
    SmoothTarget            m_smooth;   ///< the scene is drawn here, several samples a pixel, then averaged into m_hdr
    std::vector<RenderTexture2D> m_bloom;
    /** @brief The targets of a size the picture had: kept, so that going back to it costs nothing (resize). */
    struct Sizes
    {
        int                          m_w = 0, m_h = 0;
        RenderTexture2D              m_hdr = {}, m_out = {}, m_blur[2] = {};
        SmoothTarget                 m_smooth;
        std::vector<RenderTexture2D> m_bloom;
    };
    std::vector<Sizes> m_spare;
    GpuTimer           m_timer;
    void               makeSized();        ///< the targets that hang on m_w and m_h
    void               swapSized( Sizes &s );
    static void        freeSized( Sizes &s );
    int                     m_quality = 1;
    int                     m_shadowSize = 2048;
    Matrix                  m_lightVP = {};
    Vector3                 m_sunDir = { -0.4f, -0.8f, -0.3f };
    Mesh                    m_ground = {}, m_road = {};
    bool                    m_hasScene = false;
    bool     m_fieldBuilt = false;   ///< the cars of this race have their models (else the first sight of one costs 20-30 ms)
    std::vector<Chunk>      m_chunks;
    std::vector<Mesh>       m_spills;      ///< per Track::m_pieces: what runs over the road (its middle at the origin)
    std::vector<StaticLight> m_lamps;
    std::vector<Particle>   m_parts;
    std::vector<GlowLight>  m_glows;
    std::vector<Brand>      m_brands;
    std::vector<Blaze>      m_blazes;
    /** @brief A blast's wave running out through the picture. */
    struct Wave
    {
        Vector3 m_pos;
        float   m_power, m_age, m_life;
    };
    std::vector<Wave>       m_waves;
    Growth                  m_growth;    ///< grass, reeds, ferns beside this track
    /** @brief Draws what grows, pushed aside by cars, blasts and the helicopter. */
    void drawGrowth( const World &w );
    /** @brief Tells the ground's water where the cars are. */
    void wakes( const World &w );
    static constexpr int    MaxWaves = 4, MaxHeat = 8;
    std::vector<Vector4>    m_waveNow;   ///< on the picture: where (texture u, v), its radius and strength (heights)
    std::vector<Vector4>    m_heatNow;   ///< hot air: where, its radius, its strength
    std::vector<Mark>       m_marks;
    size_t                  m_markNext = 0;
    // The ground remembers (docs/DESIGN.md "The ground's memory"): a map of the track, what the tyres dug into it.
    /** @brief A stroke of a wheel (or a blast's hole: both ends the same) that waits to be drawn into the map. */
    struct Dig
    {
        Vector2 m_a, m_b;
        float   m_w, m_deep;
    };
    RenderTexture2D         m_ruts = {};
    Rectangle               m_rutRect = { 0, 0, 1, 1 };
    std::vector<Dig>        m_digs;
    void digRuts();
    std::vector<Vector2>    m_lastWheel;   ///< per car, per rear wheel: where its last mark ended
    std::vector<float>      m_smokeTimer;
    std::vector<Vector4>    m_frameLights;   ///< xyz, radius
    std::vector<Vector4>    m_frameColors;   ///< rgb, power
    std::vector<Vector4>    m_spotPos, m_spotDir, m_spotCol;
    std::vector<int>        m_spotCar;       ///< whose headlights each spot is (-1 the helicopter's)
    // The lamps' shadows (docs/DESIGN.md "What the headlights throw"): one depth picture cut into tiles.
    static constexpr int    LampTiles = 12;  ///< eight spots, four sides of a fire
    RenderTexture2D         m_lampMap = {};
    int                     m_lampTile = 512, m_lampCols = 2, m_lampSpots = 2;
    bool                    m_lampFire = false;                ///< the strongest fire throws shadows too
    Matrix                  m_lampVP[LampTiles] = {};
    float                   m_lampOn[LampTiles] = {};
    int                     m_fireLight = -1;                  ///< which of the frame's lights is that fire
    bool                    m_dark = false;
    float                   m_night = 0.0f;       ///< 0 day .. 1 night: how much the lamps count (a fixed venue: one or the other)
    bool                    m_dayRuns = false;    ///< the day passes during the race (passDay)
    float                   m_dayAt = -1.0f;      ///< how far it has come (the race's share, followed smoothly)
    VenueDef                m_now;                ///< the venue in the light of the moment (m_dayRuns; m_venue points to it)
    void                    passDay( const World &w );
    float                   lampOn( float at ) const;   ///< 0..1: a lamp that comes on at this share of the night, flickering first
    float                   m_wet = 0.0f;
    /** @brief What the race leaves on a car's paint: dirt of one colour, scratches at its four sides (docs/DESIGN.md "Dirt"). */
    struct Grime
    {
        Vector3 m_col = { 0.2f, 0.15f, 0.1f };
        float   m_amt = 0.0f;                    ///< 0 clean .. 1 all over
        float   m_scar[4] = { 0, 0, 0, 0 };      ///< front, right, rear, left
        void    add( Vector3 col, float by );    ///< some more of a colour
    };
    std::vector<Grime>      m_grime;             ///< per car
    Texture2D               m_dryTex = {};       ///< the road's cells that the wheels have dried (World::m_dried)
    float                   m_dryTimer = 0.0f;
    void                    grime( const World &w, float dt );
    void                    scratch( const World &w, int car, Vector2 at, float by );
    void                    dryLine( const World &w, float dt );
    float                   m_rainRace = 0.0f;   ///< how hard a shower falls now
    float                   m_wetRace = 0.0f, m_fogRace = 0.0f;   ///< weather that came during the race
    std::vector<std::pair<std::string, Matrix>> m_turning;          ///< props whose spin group turns (wheels, carousels)
    // Props that move by themselves, and what comes out of them (RenderMoves.cpp).
    struct Moving
    {
        std::string m_model;
        Matrix      m_xf = {};
        Vector2     m_at = { 0, 0 };
        float       m_r = 5.0f, m_phase = 0.0f;   ///< how far it reaches; its clock is ahead by so many seconds
    };
    struct Vent
    {
        VentSpot m_v;
        Matrix   m_xf = {};
        int      m_moving = -1;    ///< the moving prop it belongs to
        float    m_owed = 0.0f;    ///< parts of a puff still to come
    };
    std::vector<Moving>              m_moving;
    std::vector<Vent>                m_vents;
    std::vector<std::vector<Matrix>> m_moveAt;   ///< room for moveParts()
    void addMoving( const PropSpot &p, const ModelMesh &m, const Matrix &xf );
    void drawMoving( const Material &mat, Vector2 focus, float reach );
    static const ModelMesh &propMesh( const std::string &name );   ///< a prop's meshes on the graphics card
    void ventLife( float dt );
    // What cars run over by the road goes to pieces (RenderSmash.cpp).
    /** @brief A sheet round a car's nose: it flaps for a while, then the wind takes it. */
    struct Stuck
    {
        std::string m_model;
        int         m_car = 0;
        float       m_t = 0.0f, m_side = 0.0f;
    };
    /** @brief Bees: after the car that knocked their hive over, then home. */
    struct Swarm
    {
        int     m_car = 0;
        float   m_t = 0.0f;
        Vector2 m_home = { 0, 0 }, m_pos = { 0, 0 };
    };
    std::vector<Stuck> m_stuck;
    std::vector<Swarm> m_swarms;
    // The funeral on foot (RenderWalk.cpp).
    /** @brief One of the procession. */
    struct Walker
    {
        Vector2 m_pos = { 0, 0 };
        float   m_head = 0.0f, m_clock = 0.0f, m_seed = 0.0f;
        int     m_state = 0;                                  ///< 0 in the line, 1 running, 2 watching, 3 on the way back
        float   m_wait = 0.0f, m_run = 0.0f, m_goal = 0.0f;   ///< seconds until it runs, seconds it runs, which way
    };
    /** @brief The procession: its way (closed), how far it is, the coffin and who is in it. */
    struct Funeral
    {
        std::vector<Vector2> m_way;
        std::vector<float>   m_at;   ///< metres along the way at each point
        std::vector<Walker>  m_walkers;
        float                m_u = 0.0f, m_t = -1.0f, m_quiet = 0.0f;   ///< metres walked; seconds since the fright (< 0 none); without a car
        Vector2              m_box = { 0, 0 };
        float                m_boxHead = 0.0f, m_boxY = 0.0f, m_boxVy = 0.0f, m_lid = 0.0f, m_sit = 0.0f;   ///< the lid's and the dead man's way, 0..1
    };
    Funeral m_funeral;
    /** @brief The procession for this track, if it has one (Track::m_walk). */
    void buildFuneral();
    /** @brief Where one of them belongs. @param[in] back metres behind the first @param[in] side metres beside the line
     *         @param[out] way the line's way there @return the place */
    Vector2 funeralAt( float back, float side, Vector2 &way ) const;
    /** @brief They walk, run, come back. @param[in] w the race @param[in] dt seconds */
    void funeralLife( const World &w, float dt );
    /** @brief Draws them. @param[in] shadow into the shadow map @param[in] mat the material @return how many figures were drawn */
    int drawFuneral( bool shadow, const Material &mat );
    /** @brief Its torches light the graves. */
    void funeralLights();
    /** @brief A little dust. @param[in] p where */
    void puffAt( Vector3 p );
    /** @brief Something went to pieces. @param[in] e the event (EvE::LOOSE) @param[in] w the race */
    void smashEvent( const Event &e, const World &w );
    /** @brief The sheets and the swarms move on. @param[in] w the race @param[in] dt seconds */
    void smashLife( const World &w, float dt );
    /** @brief Draws the sheets and the swarms. @param[in] w the race @param[in] mat the material (lit or depth) */
    void drawSmash( const World &w, const Material &mat );
    struct Debris
    {
        std::string m_model;
        Vector3     m_pos, m_vel;
        float       m_rot = 0, m_spin = 0, m_age = 0;
        Color       m_paint = WHITE;
        // A panel of a car (m_model empty): whose, which (Panels: a wheel), how it tumbles and comes to lie.
        const CarDef *m_car = nullptr;
        Paint         m_paints;
        int           m_panel = -1;
        float         m_air = 0.5f, m_flips = 1.0f, m_rest = 0.0f;   ///< seconds in the air, turns over, the roll it ends with
        Vector2       m_wheel = { 0.2f, 0.33f };                     ///< a wheel's width and radius
        float         m_roll = 0.0f, m_fall = 0.0f;                  ///< how far it rolled (radians), tipped over (0..1)
        bool          m_slide = false, m_kicked = false, m_tumble = false;
        float         m_ball = 0.0f, m_rolled = 0.0f;                ///< a melon: its radius, how far it rolled (radians)
    };
    std::vector<Debris> m_debris;   ///< parts that came off the cars: thrown, then lying on the road
    /** @brief A car's panel as a mesh of its own. */
    struct Panel
    {
        Mesh    m_mesh = {};
        Vector3 m_mid = { 0, 0, 0 };
        bool    m_ok = false;
    };
    static constexpr int         Panels = PanelCount;
    std::map<std::string, Panel> m_panelMeshes;   ///< by car model, panel and paint
    /**
     * @brief Where a car's panels are, as the lit shader's panelOf() reads it: a box each for the body and (up to the
     *        window over it) for the panes; its middle and how much wider it gets towards the rear, half its size.
     */
    struct PanelBoxes
    {
        Vector4 m_mid[2][Panels] = {};
        Vector3 m_half[2][Panels] = {};
        bool    m_own = false;   ///< from assets/cars/<model>.panels: the car has a cabin and bays behind them
    };
    std::map<std::string, PanelBoxes> m_panelBoxes;   ///< by car model
    const PanelBoxes &panelBoxes( const CarDef &d );
    static int        panelAt( Vector3 l, const PanelBoxes &box );
    void              setPanels( const CarDef &d, bool panes = false );   ///< the shader's panels for the next body
    // The liveries (Livery.cpp): a cell for each car in one texture.
    RenderTexture2D          m_decals = {};
    Texture2D                m_emblems = {};
    std::vector<std::string> m_liveryKey;         ///< what each cell shows
    static constexpr int     LiveryCells = 12;
    /**
     * @brief Paints a car's cell if something on it changed.
     * @param[in] slot       the cell (the car in the race)
     * @param[in] d          the car
     * @param[in] p          its paint
     * @param[in] tally      wrecks to show on the doors
     * @param[in] roofTaken  something stands on the roof: the number goes behind it
     */
    void livery( int slot, const CarDef &d, const Paint &p, int tally, bool roofTaken );
    void wearLivery( int slot, const CarDef &d, const Paint &p, float gloss );   ///< for the next body drawn; slot -1: none again
    float          floorOf( const std::string &model, const ModelMesh &m, const Vector4 &box );   ///< how high its floor is
    std::map<std::string, float> m_floors;
    void drawKit( const CarDef &d, const ModelMesh &m, const CarSetup &s, int lost, const Material &mat, const Matrix &base );   ///< its upgrades
    static Vector4 carBox( const CarDef &d );   ///< half width, roof, half length, the bonnet's end (z)
    const Panel   &panelMesh( const CarDef &d, const Paint &paint, int panel );
    void           throwPanel( const Car &c, int panel );
    void           trimDebris();   ///< room for one more: the oldest goes
    void           ageDebris( const World &w, float dt );
    void           drawDebris( bool shadow );
    // What is painted on the road.
    struct RoadAd
    {
        float m_s = 0, m_len = 20, m_lat = 0, m_wid = 4;
        int   m_row = 0, m_up = 0;
    };
    std::vector<RoadAd> m_roadAds;
    RenderTexture2D     m_paintTex = {};
    void                placeRoadAds();
    void                buildPaint();
    void                paintUniforms();
    void                blast( Vector3 at, float r );   ///< a fireball r metres wide, soot, dust, brands, fires (RenderFire.cpp)
    void                ageFires( float dt );
    void                drawBodies( Shader s, Texture2D book, Vector3 right, Vector3 up, Vector3 toCam );
    void                buildKerbs( MeshBuilder &mb );   ///< kerbstones, red and white strips (into the road's mesh)
    std::vector<std::pair<Vector3, float>> m_fountains;   ///< broken hydrants: where, seconds left
    // Life by the road (docs/DESIGN.md "Life by the road"): only pictures, the race knows nothing of it.
    struct Person
    {
        std::string m_model;
        Vector2     m_pos = { 0, 0 }, m_away = { 1, 0 };   ///< where, and the way from the road
        float       m_rot = 0.0f, m_scale = 1.0f;          ///< radians
        bool        m_crowd = false;                       ///< a group (they hop back) or one (dives flat)
        int         m_group = -1;                          ///< the group's number in the crowd (Crowd::setGroup)
        float       m_t = -1.0f;                           ///< seconds into the fright (< 0 calm)
        float       m_cheer = 0.0f;                        ///< seconds of cheering left (a car passing near)
    };
    std::vector<Person> m_people;
    struct Bird
    {
        Vector3 m_pos = { 0, 0, 0 }, m_vel = { 0, 0, 0 };
        float   m_head = 0.0f, m_phase = 0.0f;
    };
    struct Flock
    {
        Vector2           m_home = { 0, 0 };
        float             m_t = -1.0f;   ///< seconds since it flew up (< 0 sitting)
        float             m_size = 1.0f; ///< against the venue's birds
        std::vector<Bird> m_birds;
    };
    std::vector<Flock> m_flocks;
    Color              m_birdTint = { 40, 38, 42, 255 };
    float              m_birdSize = 1.0f, m_birdFlap = 14.0f;
    struct Dog
    {
        Vector2 m_home = { 0, 0 }, m_pos = { 0, 0 }, m_along = { 0, 1 };   ///< its kennel, where it is, the road's way
        float   m_head = 0.0f, m_speed = 0.0f, m_phase = 0.0f, m_bark = 0.0f, m_calm = 0.0f;
        Color   m_tint = WHITE;
    };
    std::vector<Dog> m_dogs;
    // The stands (docs/DESIGN.md "The crowd"): their people are the crowd's (Crowd.h); here the camera flashes at
    // night, confetti and fireworks at a finish, the banners, the wind.
    struct Stand
    {
        Vector2              m_at = { 0, 0 };
        float                m_r = 10.0f;
        std::vector<Vector3> m_heads;   ///< the lively fans' heads
    };
    std::vector<Stand>      m_stands;
    std::vector<BannerSpot> m_banners;            ///< in the world
    RenderTexture2D         m_bannerTex = {};     ///< two rows: the sponsor (or Graves & Sons), the slogan
    bool                    m_bannerDirty = true;
    std::string             m_slogan;
    struct Shell
    {
        Vector3 m_pos = { 0, 0, 0 }, m_vel = { 0, 0, 0 };
        float   m_wait = 0.0f, m_fuse = 1.2f;   ///< seconds to the launch, then to the burst
        Color   m_color = WHITE;
    };
    std::vector<Shell> m_shells;                  ///< fireworks in the air
    float              m_joy = 0.0f;              ///< 1 after a finish, fading: every fan cheers
    float              m_windBase = 0.3f;         ///< the venue's wind (0 calm .. 1 storm)
    float              m_podiumTime = 0.0f;
    void setAnimUniforms();
    void drawCrowd( bool shadow, Vector2 focus, float reach );   ///< the spectators (Crowd.h)
    void setAnimOn( bool shadow, bool on );
    void crowdLife( const World &w, float dt );
    void celebrate();
    void ageShells( float dt );
    void buildBanners();
    void drawBanners();
    float                   m_flash = 0.0f;      ///< lightning
    float                   m_flashTimer = 8.0f;
    View                    m_view;
    Rng                     m_rng;

    // The look (RenderLook.cpp): the venue's grade and the miniature's blur in the post pass, things flying over the
    // track (their shadows only: they fly above the camera), lightning, baked contact shadows.
    void lookInit();
    void lookShutdown();
    void blurTargets();   ///< the miniature's blur at the picture's size
    void lookTrack();
    void lookFrame( const World &w );
    void miniaturePasses( bool tilt );
    void setPostUniforms( Shader &f, bool tilt );
    void sky( const World &w, float dt );
    void strike( bool inView, const Vector2 *where = nullptr );
    void spawnFlyer( const World &w, int kind, float at );
    void skyLights( const World &w );
    void drawFlyer( bool shadow );
    // What only one place has (RenderPlaces.cpp).
    void placeLights( const World &w );                                  ///< a train's and a plane's lights, the power cut, the ice near the view
    void placeParticles( const World &w, float dt );                     ///< the engines' jets, drops from the tunnel's roof
    void drawPlane( const World &w, const MoverSpot &m, const Material &mat );   ///< a plane on its way, an engine on its stand
    void drawFloes( const World &w, const Material &mat );
    void iceEvent( const Event &e, const World &w );
    void drawBreaks( const World &w, const Material &mat, bool shadow );   ///< walls, sheds and hoardings, and what is left of them
    void bossParticles( const World &w, float dt );                     ///< burning fuel, a lost tank's fuse, a burning hearse
    void stageEvent( const Event &e, const World &w );                  ///< a champion's monster loses its armour
    void breakEvent( const Event &e, const World &w );                     ///< one bursts: boards, bricks, dust
    void drawModel( const std::string &name, Matrix xf, const Material &mat );   ///< a model by its name
    void addLight( Vector3 p, Color c, float r, float power );           ///< a light of this picture, while there is room
    float                m_lightsOut = 0.0f;   ///< 0..1: the lamps are off (World::lightsOut)
    std::vector<Vector4> m_iceAt;              ///< the thin places near the view, for the ground's shader
    void drawBolt();
    void drawBeam();                         ///< the helicopter's searchlight as a cone of light in the air (night)
    /** @brief A mesh lit like the cars and props (the helicopter in the picture: its colours' alpha is their glow). */
    void drawLit( const Mesh &m, Matrix xf );
    void drawTow( const World &w, bool shadow );   ///< Graves & Sons' hook and cable over a wreck; the marshals
    float m_tiltHalf = 0.2f;                 ///< the sharp band's half height (wider while a stand is in view)
    Vector3 m_beamFrom = { 0, 0, 0 }, m_beamTo = { 0, 0, 0 };   ///< the searchlight this frame (skyLights)
    float   m_beamOn = 0.0f;
    void bakeContact();
    void setContactUniforms( Shader &s, float up );
    /** @brief Remembers what glows in a baked piece of the scene. @param[in] m its triangles (still in memory) */
    void gatherGlow( const Mesh &m );
    /** @brief The light all of it throws on the ground around it, once per track (docs/DESIGN.md "Spilled light"). */
    void bakeSpill();
    void setSpillUniforms( Shader &s );
    /** @brief What glows within a metre and looks the same way. */
    struct Glow
    {
        Vector3 m_at = { 0, 0, 0 }, m_n = { 0, 0, 0 };   ///< sums, weighted by m_w
        Vector3 m_light = { 0, 0, 0 };                   ///< colour times area
        float   m_w = 0.0f;
    };
    std::unordered_map<uint64_t, Glow> m_glowing;
    Texture2D                          m_glowMap = {};
    Vector4                            m_spillRect = { 0, 0, 0, 0 };
    struct Grade
    {
        Vector3 m_lo = { 0.92f, 0.96f, 1.08f }, m_hi = { 1.06f, 1.0f, 0.92f };   ///< tints of the darks and the lights
        float   m_amount = 0.6f, m_sat = 1.0f, m_contrast = 1.0f, m_vignette = 0.7f;
    } m_grade;
    RenderTexture2D m_blur[2] = {};          ///< the picture at a half and a quarter of its size (tilt-shift)
    float           m_tiltCentre = 0.45f;    ///< where the sharp band lies (texture v), following the player's car
    bool            m_tiltNow = false;       ///< this picture gets the blur (not the showroom)
    struct Flyer
    {
        int     m_kind = -1;                 ///< -1 none, 0 the airship, 1 the helicopter
        float   m_t = 0.0f, m_life = 0.0f;   ///< seconds since it came, how long it stays
        Vector2 m_ground = { 0, 0 };         ///< where its shadow falls
        Vector2 m_from = { 0, 0 }, m_to = { 0, 0 };   ///< the airship's straight way (its shadow's)
        Vector2 m_vel = { 0, 0 };
        float   m_head = 0.0f, m_rotor = 0.0f;
        int     m_car = -1;                  ///< the car the helicopter films
        float   m_side = 1.0f;               ///< which way it crosses
    } m_flyer;
    float m_flyerTimer = 18.0f;              ///< seconds until the next one
    int   m_skyTest = -1;                    ///< skyTest's wish, served by the next picture
    struct Bolt
    {
        float                m_t = -1.0f;    ///< seconds since it struck (< 0 none)
        Vector2              m_at = { 0, 0 };
        std::vector<Vector3> m_pts;          ///< the channel and its branches as segments (pairs)
        std::vector<float>   m_width;        ///< per segment
    } m_bolt;
    float m_flashT = -1.0f;                  ///< seconds into the flash sequence (< 0 none)
    float m_flashPeak = 1.0f;
    float m_thunderIn = -1.0f;               ///< seconds until the thunder (< 0 none)
    bool  m_thunderNear = false;
    RenderTexture2D m_contact = {};          ///< the baked contact shadows (r beside things, g under tall ones)
    Vector4         m_contactRect = { 0, 0, 0, 0 };   ///< x0, z0, 1 / size, on
};

}   // namespace grave
