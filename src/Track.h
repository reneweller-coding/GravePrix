/**
 * @file Track.h
 * @brief A track built from its data (docs/DESIGN.md "Tracks"): the turtle path walked into a closed centre line,
 *        sampled every two metres with its width, shoulder, surface and wall; the racing line and how fast it can be
 *        taken; pickups, hazards, obstacles, surface patches; the props beside it; and the questions the race asks:
 *        where along the track a point lies, whether it is still on the drivable ground (the road with its shoulders,
 *        all parts of the track together, so crossings work), which surface it stands on.
 * @author Rene Weller
 */
#pragma once

#include "Data.h"

#include <string>
#include <vector>

namespace grave
{

/** @brief One sample of the centre line (every Spacing metres). */
struct TrackSample
{
    Vector2  m_pos = { 0, 0 };     ///< the centre
    Vector2  m_dir = { 0, -1 };    ///< the way of travel (unit)
    Vector2  m_right = { 1, 0 };   ///< to the right of it (unit)
    float    m_s = 0.0f;           ///< metres from the start line
    float    m_half = 6.5f;        ///< half the road's width
    float    m_shoulder = 3.0f;    ///< the strip beyond the road on each side
    float    m_curv = 0.0f;        ///< curvature of the centre line (1/m, > 0 bends right)
    SurfaceE m_surface = SurfaceE::ASPHALT;
    int      m_wall = 0;           ///< the wall style on the left (Track::m_wallStyles)
    int      m_wall2 = 0;          ///< the wall style on the right
    bool     m_wallL = true;       ///< a wall stands on the left here (false at crossings)
    bool     m_wallR = true;
    bool     m_bridge = false;     ///< drawn as a bridge
    float    m_line = 0.0f;        ///< the racing line: metres to the right of the centre
    float    m_lineCurv = 0.0f;    ///< the racing line's curvature (1/m, unsigned)
    float    m_lineGrip = 1.0f;    ///< the grip of a patch on the racing line (1: none)
    float    m_dist = 0.0f;        ///< the racing line's length to the next sample
};

/** @brief Something to pick up. */
struct PickupSpot
{
    std::string m_kind;   ///< cash wrench ammo nitro mine rocket mystery
    Vector2     m_pos = { 0, 0 };
    float       m_s = 0.0f;
    bool        m_air = false;   ///< hangs in the air behind a ramp: only a leap reaches it
};

/** @brief A ramp on the road (Shortcuts.cpp). */
struct RampSpot
{
    float   m_s = 0.0f, m_lat = 0.0f;
    Vector2 m_pos = { 0, 0 };              ///< the middle of its foot
    Vector2 m_dir = { 0, -1 }, m_right = { 1, 0 };
    float   m_w = 4.6f, m_len = 7.0f, m_h = 1.3f;
};

/** @brief A narrow side way that cuts a bend (Shortcuts.cpp). */
struct Shortcut
{
    float                m_s0 = 0.0f, m_s1 = 0.0f;       ///< where along the lap it leaves and joins
    std::vector<Vector2> m_p;                            ///< its middle, a point every two metres
    std::vector<float>   m_u;                            ///< how far along each one is
    std::vector<float>   m_radius;                       ///< how wide it bends there (metres, 400 at most)
    float                m_len = 0.0f, m_half = 4.2f;
    float                m_from = 0.0f, m_to = 0.0f;     ///< where along it the road is left and reached again
    float                m_tight = 100.0f;               ///< its tightest radius
    float                m_side = 1.0f;                  ///< it leaves to the right (1) or the left (-1)
    SurfaceE             m_surface = SurfaceE::DIRT;     ///< what the tyres feel: driven firm, whatever it looks like
    SurfaceE             m_look = SurfaceE::DIRT;        ///< what it looks like: the shoulders' ground, or dirt
    float                m_gain = 0.0f;                  ///< seconds it saves the reference car that gains least
    Rectangle            m_box = { 0, 0, 0, 0 };
};

/** @brief A hazard placed on the road (an oil slick, an explosive barrel, a live mine). */
struct HazardSpot
{
    std::string m_kind;
    Vector2     m_pos = { 0, 0 };
    float       m_r = 2.5f;
};

/** @brief A solid round thing on the road. */
struct ObstacleSpot
{
    Vector2     m_pos = { 0, 0 };
    float       m_r = 1.0f;
    std::string m_model;
    float       m_rot = 0.0f;   ///< degrees
};

/**
 * @brief Makes a random race track for a venue (RandomTrack.cpp): the same seed gives the same track. It goes into
 *        the catalogue as "rnd_<venue>_<seed>" (not into the track order, so no career offers it).
 * @return its name ("" when no track passed the checks)
 */
std::string randomTrack( const std::string &venue, uint32_t seed );

/** @brief Makes a random track named "rnd_<venue>_<seed>" if it is one and not made yet (the tools take such names). */
void ensureTrack( const std::string &name );

/** @brief A thing that moves by the race clock: a train over a level crossing, a drawbridge, a rockfall. */
struct MoverSpot
{
    std::string m_kind;                  ///< train, drawbridge, rockfall, plane, blast, blackout (the last three: Places.cpp)
    float       m_s = 0.0f;              ///< the middle (a rockfall: its start)
    float       m_len = 24.0f;           ///< a bridge's span, a rockfall's stretch
    float       m_period = 45.0f, m_offset = 0.0f;
    Vector2     m_pos = { 0, 0 };        ///< the road's centre at m_s
    Vector2     m_dir = { 0, -1 }, m_right = { 1, 0 };
    float       m_half = 8.0f;           ///< the road's half width there
    float       m_side = 1.0f;           ///< blast: the side its engine stands on (1 right)
    float       m_off = 6.0f;            ///< blast: how far from the road's edge
    float       m_blow = 4.0f;           ///< blast, blackout: how long it lasts (seconds)
    float       m_reach = 44.0f;         ///< plane: how far from the road it waits and turns
};

/** @brief A thin place of the frozen lake: it cracks under what drives over it, then a hole stays open. */
struct IceSpot
{
    Vector2 m_pos = { 0, 0 };
    float   m_s = 0.0f, m_lat = 0.0f, m_r = 2.8f;
};

/** @brief Something large beside the road that breaks once a race and then narrows it (Setpieces.cpp). */
struct PieceSpot
{
    /** @brief How it goes: it tips over its foot, it drops from a crane, it rolls across the road. */
    enum HowE : int { TOPPLE, DROP, ROLL } m_how = TOPPLE;
    std::string m_stand, m_model, m_rest;   ///< what stays ("" nothing), what falls, what is left of it ("" the same)
    std::string m_call;                     ///< what is shouted when it begins (a German key)
    float       m_s = 0.0f, m_side = 1.0f;  ///< where along the lap, on which side it stands (1 right)
    Vector2     m_foot = { 0, 0 }, m_land = { 0, 0 };          ///< where it stands, where it comes to rest
    Vector2     m_dir = { 1, 0 }, m_along = { 0, -1 };         ///< its way over the road, the way of travel there
    float       m_scale = 1.0f, m_edge = 0.0f, m_tall = 10.0f; ///< TOPPLE: its foot's edge and height; DROP: how high it hangs; ROLL: its radius
    float       m_way = 0.0f;                                  ///< ROLL: how far
    std::vector<std::pair<Vector2, float>> m_blocks;           ///< what then stands in the way (a middle, a radius)
    float       m_lat0 = 0.0f, m_lat1 = 0.0f, m_free = 0.0f;   ///< what of the road it takes (metres right of the centre), the lane left open
    SurfaceE    m_spill = SurfaceE::COUNT;                     ///< what runs over the road (COUNT nothing)
    float       m_spillR = 0.0f;
    bool        m_fire = false;

    static constexpr float RollAccel = 7.0f;   ///< m/s²
    /** @return seconds from letting go to lying there */
    float fallTime() const;
};

/** @brief A panel a car can drive through: part of a gate, a shed's wall, a hoarding across the road (Breaks.cpp). */
struct BreakSpot
{
    enum MatE : int { WOOD, BRICK, CLOTH, METAL, GLASS, ICE, HEDGE } m_mat = WOOD;
    std::string m_model, m_rest;                         ///< standing, and what is left of it
    Vector2     m_pos = { 0, 0 }, m_dir = { 0, -1 };     ///< its middle, the way through it
    float       m_lat = 0.0f, m_w = 2.6f, m_s = 0.0f;    ///< metres from its row's middle, its width, where along the lap
    int         m_cut = -1, m_wall = 0, m_house = -1;    ///< which side way it shuts, its row, its building
    bool        m_roof = false, m_across = false;        ///< a building's roof; part of a row across the road
};

/** @brief A patch of another surface on the road. */
struct PatchSpot
{
    float    m_s0 = 0.0f, m_s1 = 0.0f;   ///< along the track (s0 may be > s1 across the start)
    float    m_lat0 = -1e9f, m_lat1 = 1e9f;   ///< metres right of the centre
    SurfaceE m_surface = SurfaceE::ICE;
};

/** @brief A prop beside the track. */
struct PropSpot
{
    std::string m_model;
    Vector2     m_pos = { 0, 0 };
    float       m_rot = 0.0f;     ///< degrees
    float       m_scale = 1.0f;
    int         m_car = 0;        ///< 0 a model; 1 a parked car, 2 a wreck (m_model then is a car key)
    float       m_tilt = 0.0f;    ///< degrees of roll
    uint32_t    m_seed = 0;       ///< its paint
};

/** @brief A small thing on a shoulder that a car knocks over (a bin, a cone, a crate, a grave cross). */
/** @brief A gate of the driving school's slalom: two cones across the road, to pass between. */
struct GateSpot
{
    float m_s = 0.0f;     ///< where along the lap
    float m_lat = 0.0f;   ///< its middle across the road (metres)
    float m_w = 4.5f;     ///< its opening (metres)
};

/** @brief A landmark or a moving scene (Marks.cpp). */
struct MarkSpot
{
    std::string m_name;             ///< its scene
    Vector2     m_pos = { 0, 0 };   ///< its middle
    float       m_s = 0.0f;         ///< where along the lap
    bool        m_mark = true;      ///< a landmark, not one of the venue's moving scenes
    float       m_r = 0.0f;         ///< how far it reaches from its middle
};

struct LooseSpot
{
    std::string m_model;
    Vector2     m_pos = { 0, 0 };
    float       m_rot = 0.0f;     ///< degrees
    float       m_scale = 1.0f;
    float       m_r = 0.4f;       ///< how far it reaches from its middle
    float       m_h = 1.0f;       ///< its top
    int         m_kind = 0;       ///< 0 tips over, 1 rolls away (tumbleweed, tyre), 2 bursts (snowman), 3 breaks and spouts (hydrant),
                                  ///< 4 goes to pieces, 5 runs off on its wheels (SmashDef)
    const SmashDef *m_smash = nullptr;   ///< how it goes to pieces (nullptr: it does not)
};

/** @brief Where a point lies along the track. */
struct TrackPos
{
    int   m_i = 0;        ///< the sample before it
    float m_s = 0.0f;     ///< metres from the start line
    float m_lat = 0.0f;   ///< metres right of the centre line (on a side way: of its middle)
    int   m_cut = -1;     ///< the side way it lies on (m_s then runs from its mouth to its end), or -1
    float m_u = 0.0f;     ///< and how far along that
};

/** @brief A built track. */
class Track
{
public:
    static constexpr float Spacing = 2.0f;   ///< metres between samples

    /**
     * @brief Builds a track.
     * @param[in]  def       the track
     * @param[in]  venue     its venue (nullptr: defaults)
     * @param[in]  reverse   driven the other way round
     * @param[in]  mirror    mirrored left to right
     * @param[out] errors    what makes it unusable (appended)
     * @param[out] warnings  what should be fixed (appended)
     * @return false when it could not be built
     */
    bool build( const TrackDef &def, const VenueDef *venue, bool reverse, bool mirror,
                std::vector<std::string> &errors, std::vector<std::string> &warnings );

    /**
     * @brief Where a point lies along the track.
     * @param[in] p     the point
     * @param[in] hint  the sample it was near last time (-1: search everywhere); only a window around it is searched,
     *                  so a car at a crossing keeps to its own part
     * @return the place
     */
    TrackPos locate( Vector2 p, int hint ) const;

    /**
     * @brief How far a point lies outside the drivable ground (the road and its shoulders of all parts).
     * @param[in]  p     the point
     * @param[out] push  the way back in (unit), when outside
     * @return metres outside (<= 0: inside, by how much)
     */
    float outside( Vector2 p, Vector2 &push ) const;

    /** @return the surface at a point (the road's, a patch's, the shoulder's) */
    SurfaceE surfaceAt( Vector2 p, int hint ) const;

    /** @return the side way a point lies on (-1 none), how far along it and to its right (Shortcuts.cpp) */
    int cutAt( Vector2 p, float &u, float &lat ) const;
    /** @return a point of a side way's middle */
    Vector2 cutPoint( int k, float u ) const;
    /** @return the way of travel at a place (the side way's on one) */
    Vector2 wayAt( const TrackPos &tp ) const;
    /** @return a ramp's height under a point (0 none); way: its slope upwards along the road */
    float rampAt( Vector2 p, Vector2 &way ) const;

    /** @return the point at a distance along the track and metres to the right of the centre */
    Vector2 pointAt( float s, float lat ) const;

    /** @return the sample at a distance along the track */
    const TrackSample &sampleAt( float s ) const;

    /** @return the index of the sample at a distance along the track */
    int indexAt( float s ) const;

    /** @return a distance along the track brought into [0, length) */
    float wrap( float s ) const;

    /** @return b - a along the track, in (-length/2, length/2] */
    float delta( float a, float b ) const;

    /**
     * @brief The starting places: two columns behind the start line, or spread out in an arena.
     * @param[in] n  how many cars
     * @return per car the place and the heading (radians)
     */
    std::vector<std::pair<Vector2, float>> grid( int n ) const;

    /**
     * @brief Draws a map of the track into a picture (for the designers; no window needed).
     * @param[in] path  a .png
     * @param[in] cat   the catalog (prop sizes)
     * @return whether it was written
     */
    bool map( const std::string &path, const Catalog &cat ) const;

    std::string               m_name;
    const TrackDef           *m_def = nullptr;
    const VenueDef           *m_venue = nullptr;
    bool                      m_reverse = false, m_mirror = false, m_arena = false;
    std::vector<TrackSample>  m_s;
    float                     m_length = 0.0f;
    float                     m_step = Spacing;   ///< the samples' true spacing (the length shared out evenly)
    int                       m_laps = 4;
    std::vector<std::string>  m_wallStyles;     ///< the styles the samples name
    std::vector<PickupSpot>   m_pickups;
    std::vector<HazardSpot>   m_hazards;
    std::vector<ObstacleSpot> m_obstacles;
    std::vector<MoverSpot>    m_movers;
    std::string               m_weatherTo;      ///< the weather turns (rain, fog) ...
    int                       m_weatherDry = -1;   ///< the rain stops with this lap (TrackDef::m_weatherDry)
    int                       m_weatherLap = 0; ///< ... at this lap of the leader (0 never)
    std::vector<PatchSpot>    m_patches;
    std::vector<PropSpot>     m_props;
    /** @brief Water in a prop: a turned rectangle (its middle, its heading in degrees, half its width and depth). */
    struct Pond
    {
        Vector2 m_pos;
        float   m_rot, m_w, m_d;
    };
    std::vector<Pond>        m_ponds;        ///< the water of the props (mat=water)
    /** @return whether a point lies in a prop's water. @param[in] p the point @param[in] rim how far round it still counts */
    bool inPond( Vector2 p, float rim ) const;
    std::vector<LooseSpot>    m_loose;          ///< what stands on the shoulders and falls over
    std::vector<MarkSpot>     m_marks;          ///< its landmark and the moving scenes
    std::vector<Vector2>      m_walk;           ///< the funeral's way beside the road, closed (empty: none)
    std::vector<Shortcut>     m_cuts;           ///< side ways (at most one a track)
    std::vector<RampSpot>     m_ramps;
    std::vector<PieceSpot>    m_pieces;         ///< what breaks during a race (at most one a track)
    std::vector<IceSpot>      m_ice;            ///< the lake's thin places
    std::vector<BreakSpot>    m_breaks;         ///< what cars drive through
    std::vector<GateSpot>     m_gates;          ///< the driving school's slalom gates (their cones are in m_loose)
    std::vector<Vector2>      m_problems;       ///< where the checks found something (drawn on the map)
    /** @brief What the checks found (Builder.cpp's drawing board says it in words). */
    enum FaultE : unsigned { SHORT = 1, LONG = 2, TIGHT = 4, NEAR_ = 8 };
    unsigned                  m_faults = 0;
    int                       m_crossings = 0;
    Rectangle                 m_bounds = { 0, 0, 0, 0 };   ///< the drivable ground's box (x, z)

private:
    void walk( const TrackDef &def, const VenueDef *venue, bool mirror, std::vector<std::string> &warnings,
               std::vector<std::string> &errors );
    void resample();
    void racingLine();
    void buildGrid();
    void clipWalls();
    void check( std::vector<std::string> &warnings );
    void place( const TrackDef &def, const Catalog &cat );
    void scatter( const Catalog &cat );
    void scenes( const Catalog &cat );
    void marks( const Catalog &cat );   ///< its landmark and what moves by the road (Marks.cpp)
    void mourners( const Catalog &cat );   ///< where the funeral on foot goes (Marks.cpp)
    void ponds( const Catalog &cat );
    void litter( const Catalog &cat );
    void loose( const Catalog &cat );
    void smashable( const Catalog &cat );   ///< the market stalls, the lavatories, the ice cream carts (Data.h SmashDef)
    void findShortcuts();
    void findRamps();
    void findPiece( const Catalog &cat );
    void findIce();       ///< the lake's thin places (Places.cpp)
    void findBreaks( const Catalog &cat );   ///< gates, sheds, crypts and hoardings (Breaks.cpp)
    void clearMovers();   ///< the way of a plane, an engine's stand (Places.cpp)
    void dressShortcuts( const Catalog &cat );
    float outsideCuts( Vector2 p, Vector2 &nearest ) const;   ///< metres outside every side way
    float segDist( int i, Vector2 p, float &t ) const;

    struct Raw
    {
        Vector2 m_pos;
        float   m_half, m_shoulder;
        int     m_surface, m_wall;
        bool    m_closing;   ///< made by close (the checks treat it apart)
        int     m_wall2 = -1;  ///< the right side's style (-1: as m_wall)
    };
    std::vector<Raw>              m_raw;
    std::vector<char>             m_closing;   ///< per sample: on the closing curve
    std::vector<std::vector<int>> m_cells;
    int                           m_gw = 0, m_gh = 0;
    float                         m_cell = 16.0f;
    Vector2                       m_origin = { 0, 0 };
    float                         m_reach = 12.0f;   ///< the largest half width + shoulder
};

}   // namespace grave
