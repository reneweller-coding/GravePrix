/**
 * @file Audio.h
 * @brief The sound: effects synthesised at the start (no sample files), loops whose volume and pitch the race sets
 *        every frame (tyres, scraping, gravel, flames, rain, a venue's ambience), up to eight engine voices that
 *        follow each car's revs and load, and the music, streamed from assets/music/<name>.ogg with a crossfade.
 *        Without an audio device (--mute) every call does nothing.
 * @author Rene Weller
 */
#pragma once

#include <raylib.h>

#include <string>

namespace grave
{

/** @brief The sound effects. */
enum class SfxE : int
{
    // guns and weapons
    MG, TWINMG, CANNON, FLAME_START, RICOCHET, BULLET_HIT, HARPOON, HARPOON_HIT, WREATH, WREATH_STICK, COFFIN_DROP, COFFIN_BREAK,
    ROCKET_LAUNCH, MINE_DROP, MINE_ARM, SPIKES_DROP, OIL_DROP, SMOKE_DROP, NITRO, TIRE_BURST,
    // impacts
    CRASH_LIGHT, CRASH_HEAVY, CRASH_WALL, METAL_CRUNCH, GLASS,
    EXPLOSION_SMALL, EXPLOSION_BIG, WRECK, BARREL,
    // the race
    COUNT_BEEP, COUNT_GO, LAP, FINAL_LAP, FINISH, WRONG_WAY, BELL, FUNERAL_MARCH,
    // the crowd on the stands
    CHEER, GASP, APPLAUSE,
    // the roadside
    BIRDS_UP, DOG_BARK,
    // the sky (the storm's lightning)
    THUNDER_NEAR, THUNDER_FAR, CREAK,
    // the lake's ice, the underground's power, what cars drive through
    ICE_CRACK, ICE_BREAK, SPLASH, POWER_DOWN, POWER_UP, WOOD_BREAK, BRICK_BREAK, SPRAY, STRAW, CART, BEES,
    // pickups
    PICK_CASH, PICK_WRENCH, PICK_AMMO, PICK_NITRO, PICK_WEAPON, PICK_MYSTERY,
    // horns (one per horn kind in the car data)
    HORN_PLAIN, HORN_TRUCK, HORN_DIXIE, HORN_ICE, HORN_FUNERAL, HORN_SIREN, HORN_KLAXON,
    // the menus
    UI_MOVE, UI_OK, UI_BACK, UI_BUY, UI_DENY, UI_CASH, UI_PAPER, UI_STAMP,
    COUNT
};

/** @brief The loops: the race sets their volume (0: silent) and pitch every frame. */
enum class LoopE : int
{
    SKID,           ///< tyres squealing on hard ground
    SKID_LOOSE,     ///< sliding on dirt, sand, snow
    SCRAPE,         ///< metal along a wall
    GRAVEL,         ///< rolling over gravel, off the road
    FLAMER,         ///< the flamethrower
    FIRE,           ///< burning wrecks nearby
    RAIN,           ///< rain on the car
    WIND,           ///< wind (snow, desert, storms)
    ROTOR,          ///< the news helicopter overhead
    AIRSHIP,        ///< the airship's engines overhead
    TYRE_SING,      ///< tyres near their limit: a thin whine before the squeal (the warning)
    CROWD,          ///< the crowd on a stand nearby: many voices
    JET,            ///< a plane's engines, or one on its stand, nearby
    // one ambience per venue
    AMB_JUNKYARD, AMB_CEMETERY, AMB_DOCKS, AMB_DESERT, AMB_REFINERY, AMB_SWAMP, AMB_DOWNTOWN, AMB_PASS,
    AMB_FAIRGROUND, AMB_PROVING, AMB_ESTATE, AMB_METRO, AMB_LAKE, AMB_AIRPORT,
    COUNT
};

/** @brief The kinds of engine voice (the cars' "engine" value). */
enum class EngineE : int
{
    TIN,        ///< a tiny three-cylinder, buzzy
    I4,         ///< an ordinary four-cylinder
    BOXER,      ///< a rally boxer, burbling, turbo whistle
    V6,
    V8,         ///< a muscle-car V8, deep and lumpy
    V12,        ///< a supercar, smooth and screaming
    DIESEL,     ///< a van or truck, clattering
    ROTARY,     ///< a high buzzing rotary
    TURBINE,    ///< a jet-like whine (prototypes, the boss)
    ELECTRIC,   ///< a whine with no explosions
    COUNT
};

/** @brief What the place does to a sound: how it comes back from walls, rocks and trees. */
enum class RoomE : int
{
    NONE,     ///< menus: nothing comes back
    OPEN,     ///< a plain: next to nothing
    WOOD,     ///< trees and hedges: short and dull
    YARD,     ///< containers, tanks, pressed cars: a few hard answers close by
    STREET,   ///< between tall houses: the walls answer in turn, left and right
    HALL,     ///< the underground: tiles and concrete, it rings for seconds
    VALLEY,   ///< mountains and a frozen lake: late, soft echoes from far away
    COUNT
};

/** @brief The sound. */
class Audio
{
public:
    /**
     * @brief Synthesises the effects, loops and engine voices (the audio device must be open).
     * @param[in] on      false: stay silent (every call does nothing)
     * @param[in] assets  the assets folder (music)
     */
    void init( bool on, const std::string &assets );

    /** @brief Lets go of everything. */
    void shutdown();

    /**
     * @brief Plays an effect.
     * @param[in] s       the effect
     * @param[in] pan     -1 left .. 1 right
     * @param[in] volume  0..1
     * @param[in] pitch   1 as made
     */
    void play( SfxE s, float pan = 0.0f, float volume = 1.0f, float pitch = 1.0f );

    /**
     * @brief Plays an effect out in the world: from further away it comes later, duller, and with more of the place in it.
     * @param[in] s       the effect
     * @param[in] metres  how far away it happens
     * @param[in] pan     -1 left .. 1 right
     * @param[in] volume  0..1 (distance already applied)
     * @param[in] pitch   1 as made
     */
    void playAt( SfxE s, float metres, float pan, float volume, float pitch = 1.0f );

    /** @brief Says where the race is (every frame; without it nothing comes back from anywhere). @param[in] r the place */
    void room( RoomE r );

    /**
     * @brief Sets a loop (call every frame while it should sound; 0 volume fades it out).
     * @param[in] l       the loop
     * @param[in] volume  0..1
     * @param[in] pitch   1 as made
     */
    void loop( LoopE l, float volume, float pitch = 1.0f );

    /**
     * @brief Sets an engine voice (call every frame for every audible car; volume 0 fades it out).
     * @param[in] slot    0..7
     * @param[in] kind    the engine
     * @param[in] rpm     0 idle .. 1 the limiter
     * @param[in] load    0 coasting .. 1 full throttle
     * @param[in] volume  0..1 (distance already applied)
     * @param[in] pan     -1 left .. 1 right
     * @param[in] metres  how far away (duller, more of the place in it)
     * @param[in] bend    the pitch of its coming and going (1: it keeps its distance)
     * @param[in] tune    0..1 how far the engine was tuned: a freer exhaust, more pops, from a half on a turbo
     */
    void engine( int slot, EngineE kind, float rpm, float load, float volume, float pan, float metres = 0.0f, float bend = 1.0f,
                 float tune = 0.0f );

    /** @brief A gear change: a gap and a bang going up, a blip of the throttle going down. */
    void shift( int slot, bool up );

    /** @brief Silences every engine and loop (pause, end of a race). */
    void quiet();

    /**
     * @brief Changes the music (with a crossfade); "" fades it out.
     * @param[in] name  a file in assets/music without its ending
     */
    void music( const std::string &name );

    /**
     * @brief Lowers the music for a moment (a big explosion, a funeral march over it).
     * @param[in] seconds  how long it stays down
     * @param[in] depth    0..1 how far (1 silent)
     */
    void duck( float seconds, float depth );

    /**
     * @brief Drives the music (pieces in two layers, <name>.ogg and <name>.drums.ogg): called every frame of a race;
     *        without a call the piece sounds as it was made.
     * @param[in] heat   0 (the drums far back) .. 1 (up front)
     * @param[in] pitch  1 as made, less in slow motion
     */
    void drive( float heat, float pitch );

    /** @brief Takes the drums away for a moment; they come back with the beat. @param[in] seconds how long */
    void drop( float seconds );

    /** @return whether a piece of music exists in assets/music (any of its takes) */
    bool hasMusic( const std::string &name ) const;

    /**
     * @brief Plays a spoken line (the announcer), the music lowered while it lasts; a new line cuts the old one.
     * @param[in] file  the sound file
     * @return whether it plays
     */
    bool voice( const std::string &file );

    /** @brief Keeps the music, loops and engines running (every frame). */
    void update( float dt );

    /**
     * @brief Writes every effect, every loop (4 s) and every engine kind (a rev sweep, 6 s) as WAV.
     * @param[in] dir  the folder
     */
    static void dump( const std::string &dir );

    /** @return the engine kind of a name ("v8"; TIN for unknown names) */
    static EngineE engineKind( const std::string &name );

    /** @return the horn effect of a name ("funeral"; HORN_PLAIN for unknown names) */
    static SfxE hornOf( const std::string &name );

    /** @return the ambience loop of a venue key ("cemetery"; AMB_JUNKYARD for unknown keys) */
    static LoopE ambienceOf( const std::string &venue );

    /** @return the kind of place a venue key stands for ("metro": HALL; OPEN for unknown keys) */
    static RoomE roomOf( const std::string &venue );

    float m_musicVolume = 0.7f;
    float m_effectVolume = 0.8f;
    bool  m_on = false;

private:
    struct Impl;
    Impl *m_impl = nullptr;
};

}   // namespace grave
