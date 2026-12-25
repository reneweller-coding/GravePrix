/**
 * @file Data.h
 * @brief Everything the game is made of, read from the text files in data/ (docs/DESIGN.md): models, cars, guns,
 *        gear, upgrades, venues, tracks, rivals, characters, leagues, difficulties, news, adverts, stories and
 *        sponsors.
 * @author Rene Weller
 */
#pragma once

#include "Parse.h"

#include <map>
#include <string>
#include <vector>

namespace grave
{

/** @brief A text in both languages. */
struct Text
{
    std::string m_de;
    std::string m_en;

    /** @return the one of the chosen language (German where English is missing) */
    const std::string &get() const;
    /** @return whether there is no text at all */
    bool empty() const { return m_de.empty() && m_en.empty(); }
};

/** @brief How a small thing by the road goes to pieces when a car hits it (a model's "smash" line, docs/DESIGN.md "Loose
 *         things"). */
struct SmashDef
{
    /** @brief Dust, straw, sprinkles: a puff of one colour. */
    struct Dust
    {
        Color       m_color = WHITE;
        int         m_n = 8;
        std::string m_how;   ///< "smoke", "soft" or "chip"
    };
    bool                                    m_on = false;
    int                                     m_kind = 4;        ///< as LooseSpot::m_kind
    float                                   m_points = 0.0f;   ///< applause for it
    float                                   m_slow = 0.985f;   ///< what is left of the car's speed
    float                                   m_r = 0.0f, m_h = 0.0f;   ///< its size in metres (0: from its parts)
    float                                   m_d = 0.0f;               ///< half its depth, its front to the road (0: as m_r)
    std::vector<std::pair<std::string, int>> m_shed;           ///< the models that fly off, how many of each
    std::string                             m_left;            ///< the model that stays instead of it ("" nothing)
    std::string                             m_sound;           ///< wood, splash, cart, straw, jingle, bees, glass, metal
    std::string                             m_stick;           ///< a model that wraps itself round the car's nose
    bool                                    m_bees = false;    ///< a swarm comes after the car
    std::vector<Dust>                       m_dust;
    Color                                   m_spill = { 0, 0, 0, 0 };   ///< a puddle of it stays (alpha 0: none)
    Text                                    m_say;                      ///< what the applause calls it
};

/** @brief How a model is built: its parts. The Forge turns it into meshes. */
struct ModelDef
{
    std::string       m_name;
    float             m_scale = 1.0f;   ///< all of it larger or smaller
    bool              m_lamp = false;   ///< its light parts shine at night
    float             m_sway = 0.0f;    ///< > 0: all of it bends with the wind, the top most (how pliant, 0..1)
    std::vector<Line> m_parts;          ///< "part <kind> key=value ..."
    std::vector<Line> m_moves;          ///< "move <group> key=value ...": how its groups move (Motion.h)
    SmashDef          m_smash;          ///< "smash key=value ...": what is left of it
    std::string       m_where;          ///< file:line
};

/** @brief A car (data/cars). */
struct CarDef
{
    std::string m_name;
    Text        m_title, m_desc;
    std::string m_model;
    int         m_class = 1;
    int         m_price = 0;
    int         m_league = 5;
    float       m_mass = 1200.0f;
    float       m_power = 11.0f;
    float       m_top = 36.0f;
    float       m_grip = 1.0f;
    float       m_brake = 1.0f;
    float       m_steer = 1.0f;
    float       m_offroad = 1.0f;
    float       m_armor = 100.0f;
    float       m_length = 4.4f, m_width = 1.8f;
    std::string m_engine = "i4", m_horn = "plain", m_gun = "mg";
    Vector3     m_mountFront = { 0, 0.9f, -1.6f }, m_mountRoof = { 0, 1.4f, 0.3f }, m_mountRear = { 0, 0.6f, 2.0f };
    int         m_upEngine = 4, m_upTires = 4, m_upArmor = 4, m_upGun = 4;
    float       m_upgradeCost = 1.0f;
    float       m_regen = 0.0f, m_bounty = 1.0f, m_ramproof = 1.0f, m_ammo = 1.0f;
    int         m_scare = 0, m_nitro = 0, m_mines = 0, m_slick = 0;
    std::string m_where;
};

/** @brief A front gun (data/guns.txt). */
struct GunDef
{
    std::string m_name;
    Text        m_title, m_desc;
    int         m_price = 0;
    Range       m_damage = { 4, 8 }, m_rate = { 10, 14 }, m_ammo = { 150, 300 };
    float       m_speed = 170.0f, m_spread = 1.5f, m_range = 80.0f, m_heat = 0.0f;
    std::string m_kind = "bullet";   ///< bullet | flame | shell
    std::string m_sound = "mg";
    Color       m_color = { 255, 210, 110, 255 };
};

/** @brief A stage of a champion's monster in the showdown (data/cars/bosses.txt, Boss.cpp). */
struct StageDef
{
    struct Loss
    {
        std::string m_model;
        Vector3     m_at = { 0, 0, 0 };
        bool        m_burst = false;   ///< it lies there and blows up (else it is only thrown off)
    };
    std::string       m_name, m_car, m_model;
    Text              m_title;
    float             m_armor = 1.0f, m_until = 0.0f;                    ///< its armour (the first stage), down to which share it lasts
    float             m_front = 1.0f, m_side = 1.0f, m_rear = 1.0f;      ///< the damage that gets through from there
    float             m_near = 0.0f, m_chase = 1.0f, m_temper = -1.0f;   ///< metres ahead of the player it likes to be
    float             m_pass = 0.0f;                                     ///< and where by turns, that the other gets a shot too (0 no turns)
    std::string       m_gun, m_turret, m_look;                           ///< "" the car's own gun, "-" none
    int               m_throw = -1, m_drop = -1;                         ///< FrontE, RearE
    float             m_throwEvery = 6.0f, m_dropEvery = 4.0f, m_nitroEvery = 0.0f;
    float             m_deal = 1.0f;                                     ///< its guns' and rockets' damage, times the usual
    float             m_scythe = 0.0f, m_regen = 0.0f, m_mass = 0.0f, m_length = 0.0f;
    bool              m_ram = false, m_trail = false, m_burning = false;
    bool              m_hasFront = false, m_hasRoof = false;             ///< its own mounts
    Vector3           m_mountFront = { 0, 0, 0 }, m_mountRoof = { 0, 0, 0 };
    std::vector<Loss> m_losses;                                          ///< what falls off when it begins
};

/** @brief What the black market sells. */
enum class GearE : int
{
    MINE, ROCKET, SPIKES, OIL, SMOKE, NITRO, RAM, PLATING, HARPOON, WREATH, COFFIN, COUNT
};

/** @brief A good of the black market (data/gear.txt). */
struct GearDef
{
    std::string m_name;
    Text        m_title, m_desc;
    GearE       m_kind = GearE::MINE;
    int         m_price = 100, m_pack = 1, m_max = 9;
    float       m_damage = 40.0f, m_radius = 4.0f, m_arm = 0.6f, m_life = 60.0f;
    float       m_speed = 70.0f, m_turn = 120.0f, m_cone = 30.0f, m_slow = 2.0f;
    float       m_pull = 9000.0f;   ///< a harpoon's rope: newtons
    float       m_boost = 14.0f, m_dur = 2.0f, m_mult = 2.0f, m_self = 0.5f, m_hp = 50.0f;
    int         m_league = 5;   ///< on sale from this league on
};

/** @brief A kind of upgrade (data/upgrades.txt). */
struct UpgradeDef
{
    std::string      m_name;   ///< engine tires armor gun
    Text             m_title, m_desc;
    std::vector<int> m_cost;
    float            m_power = 0, m_top = 0, m_grip = 0, m_brake = 0, m_offroad = 0, m_hp = 0;
    float            m_slip = 0, m_drag = 0, m_mass = 0;   ///< the price on the road: rear grip under power, top speed, weight
};

/** @brief The ground's kinds (grip and drag, docs/DESIGN.md). */
enum class SurfaceE : int
{
    ASPHALT, CONCRETE, COBBLE, DIRT, GRAVEL, SAND, MUD, SNOW, ICE, METAL, WOOD, WATER, GRASS, OIL, COUNT
};

/** @return a surface by its name (-1 unknown) */
int surfaceOf( const std::string &name );
/** @return a surface's name */
const char *surfaceName( SurfaceE s );
/** @return how well tyres hold on it (1 asphalt) */
float surfaceGrip( SurfaceE s );
/** @return how much it holds a car back (m/s² per m/s) */
float surfaceDrag( SurfaceE s );
/** @return whether it is loose (dirt, sand, snow: rally cars like it, dust flies) */
bool surfaceLoose( SurfaceE s );

/** @brief One thing of a scene: a model, a real car (whole or a wreck) or a figure, in the scene's frame. */
struct ScenePiece
{
    enum KindE : int { MODEL, CAR, WRECK } m_kind = MODEL;
    std::string m_what;            ///< a model, or a car key ("any": one of the venue's league or below)
    float       m_x = 0, m_z = 0;  ///< metres: x along the road, z away from it
    float       m_rot = 0;         ///< degrees; 0: its nose towards the road
    float       m_scale = 1.0f;
    float       m_tilt = 0;        ///< degrees of roll (a wreck on its side)
};

/** @brief A composed set piece by the road (data/scenes/<venue>.txt): placed whole, facing the track. */
struct SceneDef
{
    std::string             m_name, m_venue;
    float                   m_weight = 1.0f;
    float                   m_size = 12.0f;   ///< its radius on the ground
    float                   m_near = 4.0f;    ///< metres between the road's edge and its front
    std::vector<ScenePiece> m_pieces;
    // Landmarks and moving scenes (Marks.cpp): placed last, in a box of their own.
    bool                    m_mark = false;   ///< a landmark: only where a track names it
    int                     m_extra = 0;      ///< up to so many of it on every track of the venue
    float                   m_wide = 0.0f, m_deep = 0.0f;   ///< its box: metres along its front, away from it
    float                   m_tall = 6.0f;    ///< its height (a tall one must not hide the road)
    bool                    m_over = false;   ///< it spans the road: z = 0 is the middle of the road
    bool                    m_centre = false;   ///< it stands inside the lap, where most room is (the arenas')
};

/** @brief The kinds of plants beside a road (Growth.cpp). */
enum class GrowthE : int { GRASS, FLOWERS, REEDS, FERN, SCRUB, COUNT };

/** @brief A plant of a venue and how much of it grows there. */
struct GrowthDef
{
    GrowthE m_kind = GrowthE::GRASS;
    float   m_density = 0.5f;                     ///< plants per square metre
    float   m_height = 0.4f;                      ///< metres
    Color   m_color = { 40, 60, 30, 255 };        ///< at the root
    Color   m_tip = { 90, 120, 60, 255 };         ///< at the tips
    Color   m_bloom = { 230, 220, 200, 255 };     ///< the flowers
};

/** @brief A place with its own look (data/venues.txt). */
struct VenueDef
{
    std::string m_name;
    Text        m_title, m_desc;
    int         m_league = 5;
    std::string m_time = "day", m_weather = "clear";
    float       m_sunDir = 40.0f, m_sunHeight = 45.0f, m_sunPower = 1.0f;
    Color       m_sunColor = { 255, 244, 220, 255 };
    Color       m_ambient = { 90, 100, 120, 255 };
    float       m_ambientPower = 0.6f;
    Color       m_fog = { 120, 130, 140, 255 };
    float       m_fogDensity = 0.004f;
    SurfaceE    m_ground = SurfaceE::GRASS, m_road = SurfaceE::ASPHALT, m_shoulder = SurfaceE::GRAVEL;
    Color       m_groundColor = { 60, 80, 50, 255 }, m_groundColor2 = { 80, 70, 50, 255 };
    Color       m_roadColor = { 60, 60, 66, 255 }, m_lineColor = { 210, 210, 190, 255 };
    Color       m_shoulderColor = { 90, 84, 70, 255 };
    /** @brief How the road is worn and what lies at its edges (docs/DESIGN.md "Relief"). */
    struct Wear
    {
        float m_worn = 0.5f;        ///< cracks, broken edges, holes: 0 new .. 1 falling apart
        float m_drift = 0.4f;       ///< how much of the shoulder's sand, gravel, dirt lies on the road's edge
        int   m_kerb = 0;           ///< 0 none, 1 kerbstones, 2 red and white strips in the bends
        float m_covers = 0.0f;      ///< manholes 0 .. 1
        float m_gullies = 0.0f;     ///< drains by the kerb 0 .. 1
        float m_seals = 0.4f;       ///< cracks closed with tar 0 .. 1
    } m_wear;
    std::vector<GrowthDef> m_growth;   ///< what grows beside the road
    std::string m_wall = "concrete";
    std::vector<std::pair<std::string, float>> m_props;   ///< model, weight
    std::vector<std::pair<std::string, float>> m_litter;  ///< small things in a band by the road: model, weight
    std::vector<std::pair<std::string, float>> m_loose;   ///< things on the shoulders that cars knock over: model, weight
    std::vector<std::pair<std::string, float>> m_smash;   ///< the larger ones that go to pieces, here and there: model, weight
    bool        m_mourners = false;   ///< a funeral on foot walks beside its roads
    float       m_density = 1.0f;
    std::string m_music, m_ambience;
    std::string m_gantry;                              ///< the model over its start lines ("" the plain one)
    Color       m_gantryBack = { 232, 230, 224, 255 }, m_gantryInk = { 18, 18, 20, 255 };   ///< the track's name on it
    bool        m_indoor = false;   ///< underground: no sky, no birds, no wind, no airship, and the day does not pass
    /** @return whether a race in which the day passes goes from the night into the morning here (else into the night) */
    bool        dawns() const { return m_time == "night" || m_time == "dawn" || m_weather == "storm"; }
    std::vector<Line> m_extra;   ///< other lines (the renderer's own values)
};

/** @brief A piece of a track's path. */
struct TrackPiece
{
    enum KindE : int { STRAIGHT, LEFT, RIGHT, POINT } m_kind = STRAIGHT;
    float       m_len = 0.0f;       ///< straight: metres
    float       m_deg = 0.0f;       ///< arcs: degrees
    float       m_r = 30.0f;        ///< arcs: radius
    Vector2     m_point = { 0, 0 }; ///< POINT: a control point (x z)
    float       m_width = -1.0f;    ///< the width at its end (-1 unchanged)
    float       m_shoulder = -1.0f;
    int         m_surface = -1;     ///< SurfaceE (-1 unchanged)
    std::string m_wall;             ///< "" unchanged
    std::string m_wallL, m_wallR;   ///< one side only ("" as m_wall)
    std::string m_where;
};

/** @brief A thing placed along a track (pickups, hazards, obstacles, patches, props, rows, lamps, bridges). */
struct TrackItem
{
    std::string m_type;     ///< pickup hazard obstacle patch prop row place lamps bridge gate
    std::string m_what;     ///< its kind or model
    Line        m_line;     ///< the line itself (at lat r len w side off rot every x z model)
};

/** @brief A track (data/tracks). */
struct TrackDef
{
    std::string             m_name;
    Text                    m_title;
    std::string             m_venue;
    int                     m_laps = 4;
    float                   m_width = 13.0f, m_shoulder = 3.0f;
    Vector2                 m_start = { 0, 0 };
    float                   m_startHeading = 0.0f;   ///< degrees
    std::vector<TrackPiece> m_pieces;
    std::vector<TrackItem>  m_items;
    bool                    m_closed = false;   ///< ends with "close"
    bool                    m_reverse = false, m_mirror = false, m_arena = false;
    float                   m_density = 1.0f;   ///< the venue's scattered props
    bool                    m_shortcuts = true, m_ramps = true;   ///< the track may look for a side way and ramps
    bool                    m_piece = true;                       ///< and for a place where something breaks
    std::vector<std::string> m_marks;                             ///< its landmarks (scenes with "mark 1")
    std::string             m_motif;                              ///< the small thing that is this track's own, all round the lap
    std::string             m_say;                                ///< what the place painted on the road ("" the venue's)
    std::string             m_house;                              ///< what stands over its side way ("crypt"; "" the venue's)
    std::string             m_where;
    std::string             m_weatherTo;      ///< the weather turns to (rain, fog) ...
    int                     m_weatherDry = -1;   ///< the rain stops when the leader starts this lap (-1 the next but one, 0 never)
    int                     m_weatherLap = 0; ///< ... when the leader starts this lap (0 never)
    float                   m_medals[3] = { 0, 0, 0 };   ///< a driving school exercise: bronze, silver, gold (seconds)
};

/** @brief Lines said on events: event -> lines. */
using Says = std::map<std::string, std::vector<std::string>>;

/** @brief What a car wears (Livery.cpp): the driver's three colours and what the paint shop puts on them. */
struct Paint
{
    Color m_c[3] = { { 150, 40, 36, 255 }, { 30, 30, 34, 255 }, { 200, 200, 196, 255 } };
    int   m_pattern = 0;                       ///< patternOf: stripes, flames ... (0 none)
    Color m_mark = { 220, 210, 190, 255 };     ///< the pattern's colour
    int   m_number = 0;                        ///< the starting number, 1..99 (0 none)
    int   m_emblem = 0;                        ///< emblemOf: a skull, a coffin ... (0 none)
    Color m_ink = { 236, 230, 214, 255 };      ///< the emblem's and the tally's colour
    int   m_coat = 0;                          ///< coatOf: gloss, metallic, matt, chrome
    int   m_tally = 0;                         ///< wrecks before this race, a stroke each on the doors (-1: not shown)
};
constexpr int PatternCount = 12, EmblemCount = 17, CoatCount = 4;
/** @return a pattern, an emblem, a coat by its name (-1 unknown) */
int patternOf( const std::string &name );
int emblemOf( const std::string &name );
int coatOf( const std::string &name );
/** @return a colour that shows on the ground: the one wanted, or near black or white */
Color inkOn( Color want, Color ground );
/** @return a paint as one line of numbers (without the tally's count), and back */
std::string paintText( const Paint &p );
void        readPaint( const std::string &text, Paint &p );

/** @brief A rival driver (data/rivals.txt). */
struct RivalDef
{
    Paint       m_paint;         ///< the colours with stripes, number and emblem
    std::string m_key;
    std::string m_name;
    int         m_league = 5;
    std::string m_car;
    Color       m_colors[3] = { { 160, 40, 40, 255 }, { 30, 30, 30, 255 }, { 200, 200, 200, 255 } };
    float       m_skill = 0.5f, m_aggression = 0.5f, m_weapons = 0.5f;
    std::string m_likes = "mine";
    bool        m_champion = false, m_rookie = false;
    std::string m_boss;          ///< a champion's showdown car ("" their own)
    std::string m_portrait;
    Text        m_bio, m_obit;
    Says        m_say, m_sayEn;

    /** @return a line for an event in the chosen language ("" none) */
    std::string line( const std::string &event, uint32_t pick ) const;
};

/** @brief A person of the hub (data/characters.txt). */
struct CharacterDef
{
    std::string m_key, m_name, m_portrait;
    Text        m_role;
    Says        m_say, m_sayEn;

    /** @return a line for an event in the chosen language ("" none) */
    std::string line( const std::string &event, uint32_t pick ) const;
};

/** @brief The crew's four seats. */
enum class SeatE : int
{
    MECHANIC, INFORMER, FENCE, GUNNER, COUNT
};

/** @brief Someone who can be hired for the crew (data/crew.txt "member"). */
struct CrewDef
{
    std::string                  m_key, m_name;
    SeatE                        m_seat = SeatE::MECHANIC;
    Text                         m_role, m_about, m_quirk;
    int                          m_from = 5;       ///< the lowest league they work in
    float                        m_wage = 0.05f;   ///< a share of the league's purse a race day
    std::map<std::string, float> m_does;           ///< what they are good for and what goes wrong with them
    std::string                  m_likes, m_hates;   ///< another member's key
    Says                         m_say, m_sayEn;

    /** @return a line for an event in the chosen language ("" none) */
    std::string line( const std::string &event, uint32_t pick ) const;
};

/** @brief How a choice ends: a text and what it changes (loyal, money, damage, grudge, leave, rest, gift_ITEM, set_KEY). */
struct OutcomeDef
{
    Text                                       m_text;
    std::vector<std::pair<std::string, float>> m_does;
    std::string                                m_mark;   ///< remembered for a later chapter ("" nothing)
};

/** @brief One way to answer a chapter. */
struct ChoiceDef
{
    Text       m_text;
    float      m_cost = 0.0f;     ///< a share of the purse
    float      m_chance = 1.0f;   ///< how likely the good end is
    OutcomeDef m_good, m_bad;
};

/** @brief A crew member's chapter (data/crew.txt "chapter", the English prose in crew_en.txt). */
struct ChapterDef
{
    std::string              m_key, m_who, m_needs;   ///< whose; the mark it asks for ("" any)
    int                      m_step = 1;              ///< 1..3
    Text                     m_title;
    std::vector<std::string> m_de, m_en;
    std::vector<ChoiceDef>   m_choices;

    /** @return the paragraphs in the chosen language */
    const std::vector<std::string> &prose() const;
};

/** @brief A league (data/leagues.txt): 5 the lowest .. 1 the top, 0 the final. */
struct LeagueDef
{
    int                      m_id = 5;
    Text                     m_title, m_desc;
    std::vector<std::string> m_venues;
    int                      m_purse = 1000, m_entry = 0;
    std::vector<int>         m_points = { 10, 6, 4, 3, 2, 1 };
    int                      m_showdown = 40;
    std::string              m_intro;
    float                    m_pace = 1.0f;    ///< the rivals' engines in this league (the climb gets steeper)
    float                    m_skill = 1.0f;   ///< and their driving
};

/** @brief A difficulty (data/difficulty.txt). */
struct DifficultyDef
{
    Text  m_title, m_desc;
    float m_aiSpeed = 0.95f, m_aiSkill = 0.82f, m_aiAggression = 0.75f, m_aiWeapons = 0.75f;
    float m_damageTaken = 1.0f, m_damageDealt = 1.0f;
    float m_prize = 1.0f, m_prices = 1.0f, m_repair = 1.0f;
    float m_rubber = 0.15f, m_deaths = 0.45f, m_growth = 1.0f, m_interest = 0.2f;
};

/** @brief A piece of news (data/news). */
struct NewsDef
{
    std::string m_event, m_id;
    Text        m_head, m_text;
};

/** @brief A story (data/story). */
struct StoryDef
{
    std::string              m_key;
    Text                     m_title;
    std::vector<std::string> m_de, m_en;

    /** @return the paragraphs of the chosen language */
    const std::vector<std::string> &prose() const;
};

/** @brief A sponsor (data/sponsors.txt). */
struct SponsorDef
{
    std::string                m_key;
    Text                       m_title, m_desc;
    int                        m_league = 5;
    std::map<std::string, int> m_bonus;   ///< win podium wreck clean lap nogun -> money
};

/** @brief An epitaph (data/awards.txt): what a player can earn over all their races and careers. */
struct AwardDef
{
    std::string m_key;
    Text        m_title, m_desc;
};

/** @brief Everything read. */
class Catalog
{
public:
    /**
     * @brief Reads every data file below a folder.
     * @param[in] dir  the data folder
     * @return false if there were errors
     */
    bool load( const std::string &dir );

    /** @brief Checks the references between the data (adds warnings and errors). */
    void check();

    /**
     * @brief Reads a track made in code (a random track) into the catalogue, outside the track order.
     * @param[in]  b       its lines
     * @param[out] errors  messages (appended)
     * @return the track (nullptr: it had errors and is gone again)
     */
    TrackDef *addTrack( const Block &b, std::vector<std::string> &errors );

    const ModelDef     *model( const std::string &n ) const;
    const CarDef       *car( const std::string &n ) const;
    const GunDef       *gun( const std::string &n ) const;
    const GearDef      *gear( const std::string &n ) const;
    const UpgradeDef   *upgrade( const std::string &n ) const;
    const VenueDef     *venue( const std::string &n ) const;
    const TrackDef     *track( const std::string &n ) const;
    const RivalDef     *rival( const std::string &n ) const;
    const CharacterDef *character( const std::string &n ) const;
    const LeagueDef    *league( int id ) const;
    const StoryDef     *story( const std::string &n ) const;
    const SponsorDef   *sponsor( const std::string &n ) const;
    const AwardDef     *award( const std::string &n ) const;
    const CrewDef      *crew( const std::string &n ) const;
    const ChapterDef   *chapter( const std::string &n ) const;
    /** @return a difficulty (held to the ones there are) */
    const DifficultyDef &difficulty( int i ) const;

    /** @return the news of an event */
    std::vector<const NewsDef *> news( const std::string &event ) const;

    std::string m_dir;
    std::map<std::string, ModelDef>     m_models;
    std::map<std::string, CarDef>       m_cars;
    std::map<std::string, GunDef>       m_guns;
    std::map<std::string, std::vector<StageDef>> m_stages;   ///< by car: its stages in the showdown
    std::map<std::string, GearDef>      m_gear;
    std::map<std::string, UpgradeDef>   m_upgrades;
    std::map<std::string, VenueDef>     m_venues;
    std::map<std::string, TrackDef>     m_tracks;
    std::map<std::string, RivalDef>     m_rivals;
    std::map<std::string, SceneDef>     m_scenes;
    std::map<std::string, CharacterDef> m_characters;
    std::map<int, LeagueDef>            m_leagues;
    std::map<std::string, StoryDef>     m_stories;
    std::map<std::string, SponsorDef>   m_sponsors;
    std::map<std::string, AwardDef>     m_awards;
    std::map<std::string, CrewDef>      m_crew;
    std::map<std::string, ChapterDef>   m_chapters;
    std::vector<std::string>            m_crewOrder;   ///< as in the file (by seats)
    std::vector<std::string>            m_awardOrder;   ///< as the file has them (the crypt's order)
    std::vector<DifficultyDef>          m_difficulties;
    std::vector<NewsDef>                m_news;
    std::vector<Text>                   m_ads;
    std::vector<std::string>            m_carOrder;     ///< cars by class, then price
    std::vector<std::string>            m_trackOrder;   ///< tracks in file order
    std::vector<std::string>            m_venueOrder;   ///< venues in file order
    std::vector<std::string>            m_rivalOrder;   ///< rivals in file order
    std::vector<std::string>            m_gearOrder;
    std::vector<std::string>            m_gunOrder;

    std::vector<std::string> m_errors;
    std::vector<std::string> m_warnings;
};

/** @brief The game's data, read once at the start. */
extern Catalog g_data;

}   // namespace grave
