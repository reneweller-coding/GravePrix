/**
 * @file Sim.h
 * @brief The race itself, without a window: the cars (arcade physics on the ground plane: grip, slides, the
 *        surfaces, walls and each other), their guns and gear (bullets, flames, rockets, mines, spikes, oil, smoke,
 *        nitro), the pickups, the barrels, the laps and places, wrecks that stay on the track, and the computer
 *        drivers (Ai.cpp). It steps 60 times a second; the same seed and inputs give the same race everywhere.
 *        What happened in a step is told in m_events (the sound, the pictures and the commentator read them).
 * @author Rene Weller
 */
#pragma once

#include "Data.h"
#include "Forge.h"
#include "Track.h"

#include <array>
#include <string>
#include <vector>

namespace grave
{

/** @brief What a race is. */
enum class ModeE : int
{
    RACE,       ///< laps; the first across the line wins
    DERBY,      ///< an arena; the last car driving wins
    TRIAL,      ///< alone against the clock
    LAST,       ///< "Der Letzte wird abgeholt": whoever crosses the line last is hooked up by Graves' airship
    HEIST,      ///< "Sterbekasse": the money truck loses sacks when hit; the most sacks win
    CORTEGE,    ///< "Trauerzug": three guard a hearse, three stop it, then the other way round (Cortege.cpp)
};

/** @brief What a driver does in a step. */
struct CarInput
{
    float m_throttle = 0.0f;   ///< 0..1
    float m_brake = 0.0f;      ///< 0..1 (also reverse when slow)
    float m_steer = 0.0f;      ///< -1 left .. 1 right
    bool  m_handbrake = false;
    bool  m_fire = false;      ///< the front gun (held)
    bool  m_drop = false;      ///< the rear gear (pressed: one)
    bool  m_rocket = false;    ///< a rocket (pressed: one)
    bool  m_nitro = false;     ///< a nitro canister (pressed: one)
    bool  m_cycle = false;     ///< the next rear gear (pressed)
    bool  m_cycleFront = false;   ///< the next front gear (pressed)
    bool  m_horn = false;      ///< pressed
    // The second person on the roof (CarSetup::m_gunner 1): then fire and gear are theirs.
    bool  m_aimed = false;     ///< they point somewhere
    float m_aim = 0.0f;        ///< the way on the ground (as Car::m_head)
};

/** @brief A car's panels that come off: front bumper, rear bumper, bonnet, left door, right door, boot lid. */
constexpr int PanelCount = 6;

/** @brief The rear gear a car can drop. */
enum class RearE : int
{
    MINE, SPIKES, OIL, SMOKE, COFFIN, COUNT
};

/** @brief The front gear a car can fire (CarInput::m_rocket fires the chosen one). */
enum class FrontE : int
{
    ROCKET, HARPOON, WREATH, COUNT
};

/** @brief What a car brings to a race. */
struct CarSetup
{
    std::string m_car;                 ///< CarDef name
    std::string m_driver;              ///< the name shown
    std::string m_rival;               ///< RivalDef key ("" the player or a nobody)
    Paint       m_paint;
    bool        m_human = false;
    bool        m_player = false;   ///< the player's car: the difficulty's factors apply, even when a computer drives it
    int         m_assist = 0;       ///< the driving assist: 0 off, 1 on (grippy tyres), 2 also the brake help
    int         m_pad = 0;             ///< which player (0 or 1) for humans
    int         m_engine = 0, m_tires = 0, m_armor = 0, m_gunLv = 0;   ///< upgrade levels
    std::string m_gun;                 ///< "" the car's own
    int         m_rear[(int)RearE::COUNT] = {};     ///< mines, spikes, oil, smoke, coffins
    int         m_front[(int)FrontE::COUNT] = {};   ///< rockets, harpoons, wreaths
    int         m_nitro = 0;
    bool        m_ram = false;         ///< a ram plate
    int         m_plating = 0;         ///< armour plates
    float       m_hpShare = 1.0f;      ///< starts damaged (sabotage)
    float       m_skill = 0.6f, m_aggression = 0.5f, m_weapons = 0.5f;   ///< computer drivers
    int         m_gunner = 0;      ///< somebody at a gun on the roof that turns: 1 the second person (or a computer for them), 2 a hired one
    float       m_gunnerSkill = 0.6f;   ///< how well a computer aims it
    bool        m_boss = false;    ///< a champion's monster in the showdown: it fights in stages (Boss.cpp)
    int         m_grudge = 0;      ///< 0..3: how much this rival wants the player dead (a feud)
    float       m_novice = 0.0f;   ///< 0..1: a beginner's late, wide steering and misjudged corners (tests)
    float       m_hands = 0.0f;    ///< 0..1: a person at a keyboard (0.3 practised, 1 a beginner): late hands, all-or-nothing keys (tests)
    bool        m_fighter = false;   ///< against a champion's monster: lets it pass and stays in its back, shooting (tests)
    bool        m_flatOut = false; ///< a driver who never lifts for a bend, only steers (the brake help's test)
    float       m_pace = 1.0f;     ///< a computer driver's engine: its league's share (LeagueDef::m_pace)
    bool        m_escort = false;  ///< Graves' hearse in an escort job: the rivals go for it
    int         m_team = 0;        ///< ModeE::CORTEGE: 1 Graves & Sons (the player's), 2 Prunk & Pomp; 0 none
    std::string m_likes = "mine";
};

/** @brief What a day's rule changes for everybody (Daily.h); as made, nothing. */
struct HouseRules
{
    float m_grip = 1.0f;       ///< the tyres' hold
    float m_fall = 1.0f;       ///< the fall after a leap
    float m_hurt = 1.0f;       ///< what every hit costs
    float m_bump = 1.0f;       ///< what cars do to each other by driving into one another ...
    float m_soft = 6.0f;       ///< ... from this closing speed on (m/s)
    float m_nitro = 0.0f;      ///< seconds until everybody gets another canister (0 never)
    bool  m_unarmed = false;   ///< no guns, and nothing to pick up for them
};

/** @brief What a computer driver keeps between steps. */
struct AiState
{
    float m_lane = 0.0f;         ///< metres off the racing line it aims for
    float m_laneGoal = 0.0f;
    float m_stuck = 0.0f;        ///< seconds without moving
    float m_reverse = 0.0f;      ///< seconds left backing out
    float m_wobble = 0.0f;       ///< a mistake in its steering
    float m_wobbleTime = 0.0f;
    float m_fireHold = 0.0f;     ///< seconds it keeps shooting
    float m_think = 0.0f;        ///< seconds to the next decision about gear
    float m_ram = 0.0f;          ///< seconds it goes for a ram
    int   m_target = -1;         ///< the car it is after (derby, ramming)
    float m_mistake = 0.0f;      ///< a late brake
    float m_gearWait = 0.0f;     ///< seconds before it drops or fires gear again
    int   m_cut = -1;            ///< the side way it means to take (-1 none)
    bool  m_cutAsked = false;    ///< it has made up its mind about the one ahead
    int   m_rampFor = -1;        ///< the ramp it means to take, or (-2) none this time
    int   m_stuckRow = 0;        ///< how often in a row it had to back out
    float m_stuckLast = -100.0f; ///< the race time of the last one
    CarInput m_late[32];         ///< the hands: what the eyes decided, played back a reaction time later
    int      m_lateAt = 0;
    float    m_tapOwed = 0.0f;    ///< the keys: steering owed, tapped out in tenths of a second
    float    m_tapOut = 0.0f;
    int      m_tapLeft = 0;
};

/** @brief A car in the race. */
struct Car
{
    CarSetup      m_setup;
    const CarDef *m_def = nullptr;
    const GunDef *m_gun = nullptr;
    // What it can do (the car, its upgrades, the difficulty).
    float m_power = 11, m_top = 36, m_grip = 1, m_brakeF = 1, m_steerF = 1, m_offroad = 1, m_maxHp = 100;
    float m_mass = 1200, m_inertia = 2000, m_len = 4.4f, m_wid = 1.8f;
    float m_slip = 0.0f;           ///< a tuned engine's nervous rear: grip lost under full throttle
    float m_dmgTaken = 1.0f, m_dmgDealt = 1.0f;   ///< the difficulty's
    // Where it is.
    Vector2 m_pos = { 0, 0 }, m_vel = { 0, 0 };
    float   m_head = 0.0f, m_yaw = 0.0f;   ///< heading (radians, 0 north, clockwise) and its rate
    float   m_y = 0.0f, m_vy = 0.0f;       ///< metres over the road (a ramp, a leap) and their rate
    bool    m_air = false;                 ///< in the air: the tyres do nothing
    float   m_airTime = 0.0f;              ///< seconds of this leap
    int     m_cut = -1;                    ///< the side way it is on (Track::m_cuts), -1 the road
    // The race.
    float m_hp = 100.0f;
    bool  m_wrecked = false;
    float m_wreckTime = 0.0f;
    bool    m_collected = false;    ///< ModeE::LAST: the last one across the line, out of the race
    float   m_outTime = 0.0f;       ///< the race time it was wrecked or collected
    int     m_loot = 0;             ///< ModeE::HEIST: the sacks it holds (the truck: how many it has lost)
    float   m_tow = -1.0f;          ///< Graves & Sons collect the wreck: seconds since their hook came down (< 0 not yet)
    Vector2 m_towAt = { 0, 0 };     ///< where the wreck lay when the hook took it
    bool    m_gone = false;         ///< lifted away: no longer on the track (its m_pos far off)
    int   m_hint = -1;            ///< the track sample it was near
    int   m_rutAt = -1;           ///< the ground's cell it last drove over (World::m_ruts)
    float m_s = 0.0f;             ///< where along the lap
    float m_lat = 0.0f;           ///< and metres right of the centre line
    float m_dist = 0.0f;          ///< how far raced (laps x length + s, from the start line)
    int   m_lap = 0;              ///< laps completed
    bool  m_finished = false;
    float m_finishTime = 0.0f;
    int   m_place = 0;            ///< 1 = leading
    float m_lapStart = 0.0f, m_lastLap = 0.0f, m_bestLap = 0.0f;
    float m_wrongWay = 0.0f;
    float m_ghostUntil = -1.0f;   ///< put back on the track (World::resetCar): it passes through cars until then
    float m_resetAt = -100.0f;    ///< the race time it was last put back
    // Guns and gear.
    float m_ammo = 0.0f, m_maxAmmo = 0.0f, m_heat = 0.0f;
    float m_fireTimer = 0.0f;
    bool  m_firing = false;
    int   m_rear[(int)RearE::COUNT] = {};
    int   m_rearSel = 0;
    int   m_front[(int)FrontE::COUNT] = {};
    int   m_frontSel = 0;
    int   m_nitro = 0;
    float m_bomb = 0.0f;          ///< a wreath with a fuse sticks to the car: seconds until it goes off (0 none)
    int   m_bombBy = -1;          ///< who gets the credit for it
    float m_bombPass = -100.0f;   ///< the race time it was last passed on
    int   m_bombHops = 0;         ///< how often it went from roof to roof (three times at most: then it stays)
    float m_nitroTime = 0.0f;
    float m_oilSlip = 0.0f, m_spiked = 0.0f, m_smoked = 0.0f;
    float m_dropTimer = 0.0f, m_rocketTimer = 0.0f;
    // How it feels (sound and pictures).
    float    m_rpm = 0.0f, m_load = 0.0f, m_skid = 0.0f, m_scrape = 0.0f, m_steerVis = 0.0f, m_wheelTurn = 0.0f;
    float    m_lean = 0.0f, m_pitch = 0.0f, m_hitFlash = 0.0f;
    float    m_lock = 0.0f;     ///< the steering held, smoothed over a quarter of a second (0..1): what scrubs
    float    m_gripUse = 0.0f;  ///< how much of the tyres' side grip the turn asks (1: they start to slide; smoothed)
    float    m_throttle = 0.0f, m_brakeLight = 0.0f, m_reverseLight = 0.0f;
    int      m_gear = 1;
    SurfaceE m_surface = SurfaceE::ASPHALT;
    bool     m_offRoad = false;
    // Who did what.
    int   m_lastHitBy = -1;
    float m_lastHitTime = -100.0f;
    int   m_wreckedBy = -1;
    float m_moverHit = -100.0f;      ///< when a train last threw it
    float m_dunk = 0.0f;           ///< seconds it still sinks in a hole in the ice (0: not in one)
    float m_brokeAt = -10.0f;      ///< when it last drove through a wall
    // A champion's monster (Boss.cpp): which stage it fights in (-1 an ordinary car), since when, how hard it goes after the
    // player (1 its own pace), where its turret points, its clocks.
    int             m_stage = -1;
    const StageDef *m_st = nullptr;
    float           m_turretHead = 0.0f, m_gunBurst = 0.0f;   ///< the car's heading when the turret last turned; the hired gunner's bursts
    int             m_gunLock = -1;                           ///< the car it is on
    bool            m_gunOrder = false;                       ///< the driver's trigger is down: a hired gunner fires straight ahead
    bool    turret() const { return m_setup.m_gunner > 0 || ( m_st && !m_st->m_turret.empty() ); }   ///< the gun turns by itself
    Vector3 roof() const { return m_st && m_st->m_hasRoof ? m_st->m_mountRoof : m_def->m_mountRoof; }
    const std::string &model() const { return m_st ? m_st->m_model : m_def->m_model; }   ///< what it looks like now
    float           m_stageAt = -100.0f, m_hunt = 1.0f, m_turret = 0.0f;
    float           m_dropIn = 3.0f, m_throwIn = 4.0f, m_nitroIn = 6.0f, m_burst = 0.0f, m_scytheIn = 0.0f, m_trailAt = 0.0f;
    float           m_burnt = 0.0f;    ///< seconds until the fire it stands in hurts again
    float m_blown = 0.0f;          ///< 0..1: in an engine's jet (pictures, rumble)
    bool  m_under = false;         ///< under a taxiing plane's belly
    int   m_partsLost = 0;         ///< how many panels came off so far
    int   m_panels = 0;            ///< which ones, a bit each (PanelCount)
    int   m_wheelOff = -1;         ///< the wheel it has lost: 0 front left, 1 front right, 2 rear left, 3 rear right, -1 none
    int   m_lastSource = -1;       ///< what did the last damage: 0 guns, 1 explosions, 2 crashes, 3 walls, 4 spikes, 5 other
    // Rolling over (Tumble.cpp).
    int   m_tip = 0;               ///< 0 on its wheels, 1 over its side (or lying so), 2 over its nose or tail
    float m_tipAngle = 0.0f;       ///< how far round (radians; 1: to the right, 2: over the nose)
    float m_tipGoal = 0.0f, m_tipFor = 0.0f, m_tipTime = 0.0f, m_tipHop = 0.0f;   ///< where it ends, when, since when, the last hop
    float m_tipAt = -100.0f;       ///< the race time it last began
    int   m_tumbles = 0;           ///< how often
    int   m_wrecks = 0;            ///< cars it wrecked
    int   m_shots = 0, m_hits = 0;
    float m_damage = 0.0f;         ///< damage taken
    float m_dealt = 0.0f;          ///< and damage done to others
    int   m_cash = 0;              ///< cash picked up
    float m_draft = 0.0f;          ///< 0..1: in another car's slipstream (less drag: a higher top speed, more pull)
    // The applause (humans and the player's car): the stands pay for a show at the finish, a wreck loses it all.
    float m_pot = 0.0f;            ///< the points waiting
    float m_chain = 1.0f;          ///< 1..5: tricks close together count more
    float m_chainTime = 0.0f;      ///< seconds the chain still holds
    int   m_lastTrick = -1;        ///< the last trick (StyleE): the same again counts less and does not lengthen the chain
    float m_driftPts = 0.0f, m_driftGap = 0.0f;   ///< the slide going on, seconds since the tyres last slid
    std::array<float, 12> m_passed = {};   ///< per car: how far ahead of it (metres, its frame) a step ago
    std::array<float, 12> m_touched = {};  ///< per car: the race time of the last contact
    int   m_wreaths = 0;           ///< wreaths picked up (Graves' job)
    AiState m_ai;
    CarInput m_in;                 ///< the last input

    /** @return the forward direction */
    Vector2 fwd() const { return headingDir( m_head ); }
    /** @return the right-hand direction */
    Vector2 right() const { return headingRight( m_head ); }
    /** @return the speed along its heading */
    float speed() const { return dot( m_vel, fwd() ); }
    /** @return whether it still races */
    bool racing() const { return !m_wrecked && !m_finished && !m_collected; }
};

/** @brief A bullet or a lick of flame. */
struct Bullet
{
    Vector2 m_pos = { 0, 0 }, m_vel = { 0, 0 };
    float   m_life = 1.0f, m_age = 0.0f, m_damage = 4.0f;
    int     m_owner = -1;
    int     m_kind = 0;   ///< 0 bullet, 1 flame, 2 shell
    Color   m_color = { 255, 210, 110, 255 };
};

/** @brief A rocket, a harpoon's hook or a funeral wreath in the air. */
struct Rocket
{
    FrontE  m_kind = FrontE::ROCKET;
    Vector2 m_pos = { 0, 0 }, m_vel = { 0, 0 };
    float   m_head = 0.0f, m_life = 4.0f, m_damage = 50.0f, m_radius = 5.0f, m_turn = 2.0f, m_speed = 70.0f;
    int     m_owner = -1, m_target = -1;
};

/** @brief A harpoon's rope between two cars: it pulls the one in front back and the one behind forward. */
struct Rope
{
    int   m_from = -1, m_to = -1;
    float m_life = 3.0f, m_rest = 8.0f, m_pull = 9000.0f;   ///< seconds left, the length it lets them (m), its force (N)
};

/** @brief Something on the track: a mine, an oil slick, spikes, a smoke cloud, a coffin rolling down the road. */
struct Hazard
{
    enum KindE : int { MINE, OIL, SPIKES, SMOKE, COFFIN, FIRE } m_kind = MINE;
    std::string m_look;            ///< a "coffin" that is something else: its model (scrap, a tyre, a bottle)
    Vector2 m_vel = { 0, 0 };      ///< a coffin's
    int     m_hint = -1;           ///< a coffin's place on the track
    bool    m_wreath = false;      ///< a mine that is a wreath nobody caught
    Vector2 m_pos = { 0, 0 };
    Vector2 m_dir = { 1, 0 };      ///< spikes: across the road
    float   m_r = 2.0f;
    float   m_life = 60.0f, m_age = 0.0f, m_arm = 0.6f;
    float   m_roll = 0.0f;         ///< metres a "coffin" has gone (tyres and bottles roll)
    float   m_damage = 40.0f, m_radius = 4.0f, m_slow = 2.0f;
    int     m_owner = -1;          ///< -1 placed by the track
    bool    m_gone = false;
};

/** @brief A pickup on the track. */
struct Pickup
{
    std::string m_kind;
    Vector2     m_pos = { 0, 0 };
    float       m_respawn = 0.0f;   ///< > 0: gone for so long
    float       m_spin = 0.0f;
    bool        m_air = false;      ///< hangs behind a ramp: only a car in the air reaches it
    bool        m_once = false;     ///< what a monster lost: taken once
    bool        m_gone = false;     ///< a sack that was taken: it does not come back
};

/** @brief An explosive barrel. */
struct Barrel
{
    Vector2 m_pos = { 0, 0 };
    float   m_hp = 12.0f;
    bool    m_gone = false;
};

/** @brief What happened (for the sound, the pictures, the commentator, the rumble). */
enum class EvE : int
{
    SHOT, HIT, RICOCHET, FLAME, CRASH, WALL, SCRAPE, EXPLODE, WRECK, PICKUP, MINE_DROP, MINE_ARM, ROCKET, NITRO, OIL,
    SPIKES, SMOKE, TIRE_BURST, LAP, FINAL_LAP, FINISH, OVERTAKE, BARREL, COUNTDOWN, GO, HORN, WRONG_WAY, SAY,
    TRAIN, BRIDGE, ROCK, WEATHER, PART, LOOSE, STYLE, JUMP,
    WHEEL,     ///< m_car lost a wheel (m_kind Car::m_wheelOff), or -1: a new one is on
    PIECE,     ///< something large breaks (Track::m_pieces): m_kind 0 it begins (m_text what is shouted), 1 it goes, 2 it is down
    HARPOON,   ///< m_kind 0 fired, 1 hooked (m_other the hooked car), 2 the rope let go
    WREATH,    ///< m_kind 0 thrown, 1 stuck to m_car, 2 its fuse ticks, 3 passed on to m_car by m_other
    COFFIN,    ///< m_kind 0 rolled out, 1 broke apart (m_car whom it hit, -1 none)
    COLLECTED, ///< m_car was the last across the line; m_kind how many still race
    PLANE,     ///< m_kind 0 its engines wake, 1 it rolls (the airport)
    BLAST,     ///< m_kind 0 an engine on its stand spools up, 1 it blows
    BLACKOUT,  ///< m_kind 0 the light flickers, 1 it is dark, 2 it is back (the underground)
    STAGE,     ///< a champion's monster loses a stage: m_kind the new one (1, 2), m_other who did it
    BREAK,     ///< a panel bursts: m_kind what it is made of (BreakSpot::MatE), m_other which, m_power 1 the first of its row, 2 a roof
    ICE,       ///< m_kind 0 a crack (m_car which place), 1 it breaks, 2 m_car goes in; m_power how wide
    HALF,      ///< ModeE::CORTEGE: the hearse was stopped (m_kind 0) or arrived (1), m_power how far it got; 2 the second half's grid
    BACK,      ///< ModeE::CORTEGE: the airship puts m_car down again
    TUMBLE,    ///< m_car rolls over: m_kind 0 it begins (m_power how hard it is thrown), 1 it touches the ground, 2 it ends
    LOOT,      ///< m_kind 0 a sack falls off the truck, 1 m_car takes one, 2 the truck is cracked, 3 it is home safe
    COUNT
};

/** @brief What the stands applaud (Event::m_kind of EvE::STYLE; m_power the points it brought). */
enum class StyleE : int
{
    DRIFT, NEAR_MISS, RAM, WRECK, OVERTAKE, JUMP, LANDED, HOOKED, PASSED_ON, LOST, UNDER, THROUGH, STAGE, ROLLED, SMASHED, COUNT
};

/** @brief A small thing from the shoulders (Track::m_loose): standing, knocked flying, lying. */
struct Loose
{
    int     m_spot = 0;                    ///< its Track::m_loose
    Vector2 m_pos = { 0, 0 }, m_vel = { 0, 0 };
    float   m_rot = 0.0f, m_spin = 0.0f;   ///< its heading (radians) and how fast it turns
    float   m_fall = 0.0f;                 ///< 0 standing .. 1 lying
    Vector2 m_fallDir = { 0, 1 };          ///< where it falls to
    float   m_roll = 0.0f;                 ///< how far it rolled (radians)
    float   m_y = 0.0f, m_vy = 0.0f;       ///< thrown up
    bool    m_hit = false, m_gone = false;
    bool    m_tip = false;                 ///< on wheels: it ran into something and falls over
};

/** @brief A rock from a rockfall. */
struct Rock
{
    Vector2 m_pos = { 0, 0 };
    float   m_r = 1.3f;
    float   m_age = 0.0f;   ///< < 0: still falling (seconds to the ground)
    bool    m_piece = false;   ///< part of what broke (Track::m_pieces): not drawn, it stays
};

/** @brief How far a thin place of the ice is with breaking (Track::m_ice). */
struct Ice
{
    float m_load = 0.0f;    ///< 0..1: how much it has carried
    bool  m_open = false;   ///< a hole
    float m_t = 0.0f;       ///< seconds since
};

/** @brief A large piece a champion's monster lost: it slides, lies there with its fuse burning, and blows up. */
struct Lost
{
    std::string m_model;
    Vector2     m_pos = { 0, 0 }, m_vel = { 0, 0 };
    float       m_y = 0.0f, m_vy = 0.0f, m_head = 0.0f, m_spin = 0.0f, m_fuse = 1.8f;
    int         m_car = -1, m_by = -1, m_hint = -1;
};

/** @brief A panel that cars drive through (Track::m_breaks). */
struct Break
{
    float   m_hp = 0.0f;             ///< the damage it has taken
    bool    m_gone = false;
    float   m_at = 0.0f;             ///< when it burst
    Vector2 m_vel = { 0, 0 };        ///< what burst it was this fast
};

/** @brief How far a track's large thing is with breaking. */
struct Piece
{
    enum PhaseE : int { IDLE, WARN, FALL, DOWN } m_phase = IDLE;
    float m_t = 0.0f;                        ///< seconds in this phase
    static constexpr float Warn = 2.2f;      ///< seconds it creaks before it goes
};

/** @brief One thing that happened. */
struct Event
{
    EvE         m_type = EvE::HIT;
    int         m_car = -1;       ///< who it happened to or who did it
    int         m_other = -1;     ///< the other one
    Vector2     m_pos = { 0, 0 };
    float       m_power = 1.0f;   ///< how strong (damage, speed)
    int         m_kind = 0;       ///< what kind (gun kind, pickup, lap number)
    std::string m_text;           ///< SAY: the event of the rival's line; PICKUP: the kind
};

/** @brief The race. */
class World
{
public:
    /** @brief The race's phase. */
    enum class PhaseE : int
    {
        COUNTDOWN, RACE, DONE
    };

    /**
     * @brief Starts a race.
     * @param[in] track       the track (kept by reference: it must live as long as the race)
     * @param[in] cars        the field (the first ones are usually the humans)
     * @param[in] mode        race, derby or trial
     * @param[in] difficulty  0..4
     * @param[in] seed        the random seed
     */
    void init( const Track &track, const std::vector<CarSetup> &cars, ModeE mode, int difficulty, uint32_t seed );

    /** @brief No race: one car by itself, as it would come to one (the workshop shows it). @param[in] car its setup */
    void parade( const CarSetup &car );

    /**
     * @brief One step (Dt).
     * @param[in] inputs  per car: the humans' inputs (computer drivers ignore theirs)
     */
    void step( const std::vector<CarInput> &inputs );

    /** @return the cars in race order (indices) */
    std::vector<int> order() const;

    /**
     * @brief How firmly the ground is driven down (docs/DESIGN.md "The ground's memory").
     * @param[in] sample  the track sample
     * @param[in] lat     metres right of the centre line
     * @return 0 untouched .. 1 a firm track: loose ground then holds up to RutGrip more
     */
    float rut( int sample, float lat ) const;
    /** @return the water on the road there, 0..1: since the rain stopped the driven line dries first */
    float wetAt( int sample, float lat ) const;
    static constexpr float WetGrip = 0.16f;      ///< how much less a wet road holds
    static constexpr float RutGrip = 0.12f;      ///< how much more a firm track holds

    /** @return where to drive at a place of the lap instead of a lane that something broken blocks (Setpieces.cpp) */
    float pieceLane( float s, float lat ) const;
    /** @return the ground at a point, or what ran over it when something broke */
    SurfaceE spilled( Vector2 p, SurfaceE under ) const;
    /** @return how far what runs out has spread, 0..1, that many seconds after */
    static float spillShare( float t ) { return t >= 3.0f ? 1.0f : t <= 0 ? 0.0f : 1.0f - ( 1.0f - t / 3.0f ) * ( 1.0f - t / 3.0f ); }

    /** @return a mover's phase in its period at a time */
    float moverPhase( const MoverSpot &m, float t ) const;
    /**
     * @brief A train's or a bridge's state.
     * @param[in]  m       the mover
     * @param[out] amount  how far along (a train's passage, a bridge's rise) 0..1
     * @param[in]  ahead   seconds from now
     * @return 0 calm, 1 the bells, 2 a train passing or a bridge up
     */
    int moverState( const MoverSpot &m, float &amount, float ahead = 0.0f ) const;
    /** @brief A taxiing plane at a moment (Places.cpp). */
    struct PlaneAt
    {
        Vector2 m_pos = { 0, 0 }, m_dir = { 0, -1 };   ///< its middle, the way its nose points
        float   m_v = 0.0f, m_speed = 0.0f;            ///< metres along its way from the road's centre, m/s
        float   m_thrust = 0.0f;                       ///< 0..1: its engines
        int     m_state = 0;                           ///< 0 waiting, 1 its engines wake, 2 rolling
    };
    static constexpr float MoverWarn = 5.0f;   ///< seconds of warning before a train, a bridge, a plane
    /** @return where a plane is, seconds from now */
    PlaneAt planeAt( const MoverSpot &m, float ahead = 0.0f ) const;
    /** @return an engine on its stand: 0 calm, 1 spooling up, 2 blowing (amount: how hard, 0..1) */
    int blastState( const MoverSpot &m, float &amount ) const;
    /** @return 0..1: how dark it is because the power has failed (the underground) */
    float lightsOut( float ahead = 0.0f ) const;
    /** @return where to drive instead of a lane that leads into a hole in the ice */
    float holeLane( float s, float lat, float half ) const;
    /** @return whether the gate across a side way still stands (Breaks.cpp) */
    bool cutShut( int cut ) const;

    /** @return where a passing train's front is, metres along the crossing from the road's centre */
    float trainFront( const MoverSpot &m ) const;
    /** @return whether a driver should stop before it (seconds from now) */
    bool moverBlocks( const MoverSpot &m, float ahead ) const;

    /** @return whether every human has finished or is wrecked (or the race is done) */
    bool humansDone() const;

    /**
     * @brief One step of a car's driving alone on open ground: no walls, no weapons (--handling).
     * @param[in] i   the car
     * @param[in] in  its input
     */
    void drive( int i, const CarInput &in );

    /** @brief Hurts a car as a hit at a point would (the pictures' tests). */
    void hurt( int i, float amount, Vector2 at ) { damage( i, amount, -1, at ); }
    /** @brief Throws a car over (the picture tool). */
    void roll( int i, Vector2 push, float up ) { tumble( i, push, up, -1 ); }

    static constexpr float WheelAt = 0.35f;     ///< under this share of its armour a heavy blow costs a car a wheel
    static constexpr float WheelGrip = 0.84f, WheelTop = 0.9f, WheelPull = 0.085f;   ///< what is left of the grip and the top speed; radians a second it pulls aside
    static constexpr float TowAfter = 10.0f;    ///< seconds a wreck lies before Graves & Sons' hook comes (not in a derby)
    /** @brief What the simulations leave out, to see what it does to the balance (--without draft,gear,cuts,ramps), and
     *         a side way taken every lap (--cuts always). */
    enum WithoutE : int { NO_DRAFT = 1, NO_NEW_GEAR = 2, NO_CUTS = 4, NO_RAMPS = 8, ALL_CUTS = 16, NO_PIECES = 32, NO_WHEELS = 64, NO_TUMBLE = 128 };
    static inline int s_without = 0;
    static inline float s_hearse = 0.36f;    ///< a procession: the hearse's armour, in cars of its field (--mode cortege --level N tries others)
    static constexpr int   Sacks = 12;         ///< a heist: sacks the truck loses on the way to a wreck
    static constexpr int   SacksBurst = 5;     ///< a heist: sacks that burst out of the wreck
    /** @return the sacks lying on the road (a heist) */
    int lootLeft() const;
    static constexpr float TowLift = 3.5f;      ///< seconds from the hook to the wreck leaving the ground
    static constexpr float ResetWait = 5.0f;    ///< seconds between two resets of a car
    static constexpr float ResetGhost = 2.5f;   ///< seconds a reset car passes through the others

    /**
     * @brief Puts a car back on the track (the player's key when stuck or lost): on the racing line a few metres
     *        behind where it is along the lap, facing the way of travel, standing; in an arena on the freest spot.
     *        For ResetGhost seconds it passes through the other cars; the next reset waits ResetWait seconds.
     * @param[in] i  the car
     * @return false when not now (the countdown, wrecked, finished, too soon after the last one)
     */
    bool resetCar( int i );

    /**
     * @brief The speed a car may have at every sample of the lap on the racing line: what each bend's curvature
     *        allows its tyres' side grip (and the ground there, and the rain), braked down to in time for the next
     *        one (the racing line's colours on the road).
     * @param[in]  i       the car
     * @param[in]  corner  the share of the side grip to plan with
     * @param[out] plan    m/s per Track sample
     */
    void speedPlan( int i, float corner, std::vector<float> &plan ) const;

    const Track          *m_track = nullptr;
    ModeE                 m_mode = ModeE::RACE;
    int                   m_round = 2;     ///< ModeE::LAST: the lap that decides next (the first one sorts the field)
    int                   m_truck = -1;    ///< ModeE::HEIST: the money truck; ModeE::CORTEGE: the hearse
    // ModeE::CORTEGE (Cortege.cpp)
    int                   m_half = 0;                ///< 0 the first half, 1 the second
    size_t                m_truckChasers = 5;        ///< ModeE::HEIST: how many are after the truck
    int                   m_guard = 1;               ///< the team that guards the hearse now
    float                 m_share[2] = { 0, 0 };     ///< how far the hearse got in each half, 0..1
    float                 m_left[2] = { 0, 0 };      ///< and with how much armour, if it arrived
    float                 m_breakTime = -1.0f;       ///< seconds of the break at half time (< 0: none)
    int                   m_teamWon = 0;             ///< who has won (0: still open)
    /** @return whether two cars are on the same side (their weapons and rams do nothing to each other) */
    bool                  mates( int a, int b ) const;
    /** @return the hearse's colours, by whose it is */
    static Paint          hearsePaint( int team );
    float                 m_crackTime = -1.0f;   ///< ModeE::HEIST: when the truck was wrecked (< 0: not yet)
    int                   m_difficulty = 2;
    PhaseE                m_phase = PhaseE::COUNTDOWN;
    float                 m_time = 0.0f;        ///< seconds since the green light
    float                 m_countdown = 3.5f;
    float                 m_doneTime = 0.0f;    ///< seconds since the phase became DONE
    int                   m_laps = 3;
    /** @return how much of the race is over, 0..1 (its leader's way; a derby: its first two and a half minutes) */
    float                 progress() const;
    std::vector<Car>      m_cars;
    std::vector<Bullet>   m_bullets;
    std::vector<Rocket>   m_rockets;
    std::vector<Rope>     m_ropes;
    std::vector<Hazard>   m_hazards;
    std::vector<Pickup>   m_pickups;
    std::vector<Barrel>   m_barrels;
    std::vector<Rock>     m_rocks;               ///< from rockfalls: falling (age < 0) or lying on the road
    std::vector<Piece>    m_pieces;              ///< what breaks, one per Track::m_pieces
    std::vector<Lost>     m_lost;                ///< what the monster lost, about to blow up
    bool                  m_bossDone = false;    ///< it is wrecked, the last lap has been shortened to this one
    int                   m_boss = -1;           ///< the champion's monster in a showdown (-1 none)
    std::vector<Break>    m_breaks;              ///< the walls to drive through, one per Track::m_breaks
    std::vector<Ice>      m_ice;                 ///< the lake's thin places, one per Track::m_ice
    bool                  m_noPieces = false;    ///< nothing breaks (lessons)
    HouseRules            m_rules;               ///< set before init(), which leaves them alone
    std::vector<Loose>    m_loose;               ///< the shoulders' small things
    std::vector<int>      m_moverCycle;          ///< each rockfall's last rock
    static constexpr int  RutLanes = 10;         ///< how many lanes across the road and its shoulders the ground remembers
    std::vector<uint8_t>  m_ruts;                ///< per track sample and lane: how firmly loose ground is driven down (0..255)
    float                 m_wetness = 0.0f;      ///< 0..1: water on the road from rain that came during the race
    float                 m_rain = 0.0f;         ///< 0..1: how hard that rain falls now
    float                 m_rainEnd = -1.0f;     ///< when it stopped (-1 not yet)
    std::vector<uint8_t>  m_dried;               ///< as m_ruts: how dry the wheels have driven the road since
    float                 m_fogAdd = 0.0f;       ///< fog that came during the race (added density)
    bool                  m_weatherTurned = false;
    std::vector<Event>    m_events;              ///< this step's
    std::vector<int>      m_finishOrder;
    int                   m_leader = 0;
    float                 m_bestLap = 0.0f;
    int                   m_bestLapCar = -1;
    uint32_t              m_seed = 1;
    Rng                   m_rng;
    bool                  m_noAi = false;       ///< computer drivers stand still (tests)
    float                 m_dmgBy[6] = {};      ///< damage dealt by: guns, explosions, crashes, walls, spikes, other
    int                   m_source = 5;         ///< what the next damage() comes from

private:
    Car  prepare( const CarSetup &s, int i, Vector2 at, float head );   ///< a car as it comes to the race
    float fieldArmor() const;                       ///< the mean armour of the cars round the hearse
    void cortege();                                 ///< ModeE::CORTEGE's rules
    void secondHalf();
    void renew( int i, Vector2 at, float head );    ///< a wreck whole again, with what it did so far
    void comeBack( int i );
    std::vector<std::pair<Vector2, float>> cortegeGrid() const;
    void stepCar( int i, const CarInput &in );
    void physics( Car &c, const CarInput &in, float dt );
    void walls( Car &c, int i );
    void collide( int a, int b );
    void obstacles( Car &c, int i );
    void weapons( int i, const CarInput &in );
    void bullets();
    void rockets();
    void fire( int i );                           ///< the chosen front gear
    void ropes();                                 ///< the harpoons' ropes pull
    void bomb( int i );                           ///< a wreath's fuse on a car
    void coffin( Hazard &h );                     ///< a coffin rolls on
    void stick( int i, int by, float fuse );      ///< a wreath sticks to a car
    void hazards();
    void pickups();
    void movers();
    void venueThings();   ///< planes, engines, the ice, the light (Places.cpp)
    void gunner( int i, CarInput &in );   ///< the gun on the roof follows a stick, a mouse or a computer
    // The champions' monsters (Boss.cpp).
    void  bossInit( int i );
    void  bossMatch();   ///< the monster is about as quick as the player's car, whatever that is
    void  bossStage( Car &c, int k );
    void  bossDrive( int i, CarInput &in );
    float bossArmor( const Car &c, Vector2 at ) const;
    void  bossFalls( int i, int by );
    void  lostThings();
    void breakThrough( Car &c, int i );
    void burst( int k, int by, Vector2 vel );
    bool hitPanel( Vector2 at, float dmg, int by, Vector2 way );
    void blastPanels( Vector2 at, float radius, int by );
    void rollThrough( const Loose &l );   ///< a trolley at a gate or a door
    void ice();
    void blow( Vector2 from, Vector2 dir, float wide, float force );   ///< an engine's jet (m/s²)
    void pieces();
    void looseThings();
    /** @return whether a car may roll over now (not a monster, not the money truck, not one that just did) */
    bool canTumble( const Car &c ) const;
    /** @brief Throws a car over. @param[in] push which way @param[in] up how fast it leaves the ground (m/s) @param[in] by who did it, -1 */
    void tumble( int i, Vector2 push, float up, int by );
    void tumbleOn( int i );                   ///< a step of it
    void tumbleLand( int i, float ground );   ///< it touches the ground: up again, or the end
    void vertical( int i );   ///< ramps, leaps, coming down (on the road or on a roof)
    /** @return the height of what a car stands on at a point (a ramp, a drawbridge's raised leaf); way: its slope */
    float groundAt( Vector2 p, Vector2 &way ) const;
    void draft( int i );    ///< the slipstream behind another car
    void style( int i );    ///< what the stands applaud: slides, near misses
    /** @brief The stands applaud a car: the points go into its pot, times its chain. */
    void applaud( int i, StyleE what, float points, const std::string &thing = "" );
    void knock( Loose &l, Vector2 vel, Vector2 away, int by );
    void rules();                                        ///< what ends the elimination race and the heist
    void dropLoot( Vector2 at, int hint, int n );        ///< sacks onto the road (a heist)
    void progress( int i );
    void press( Car &c, const TrackPos &tp );            ///< its tyres press loose ground down
    void places();
    void damage( int victim, float amount, int by, Vector2 at );
    void explode( Vector2 at, float radius, float damage, int by );
    void wreck( int i, int by );
    void losePanel( int i, Vector2 at );   ///< the panel nearest to a hit comes off
    void event( EvE type, int car, Vector2 pos, float power = 1.0f, int kind = 0, int other = -1,
                const std::string &text = "" );
    CarInput ai( int i );
    CarInput hands( int i, const CarInput &want );
    /**
     * @brief The speed the bends ahead allow a car: the racing line's curvature against its tyres' side grip on the
     *        ground there, with room to brake (the computer drivers' plan, and the brake help's).
     * @param[in]  i       the car
     * @param[in]  tp      where it is on the track
     * @param[in]  corner  the share of the side grip it dares to use
     * @param[out] decel   the braking it can count on where it is (m/s²)
     * @return the speed (m/s)
     */
    float cornerSpeed( int i, const TrackPos &tp, float corner, float &decel ) const;
    /**
     * @brief The brake help (assist level 2): lifts the throttle and brakes when the car is faster than the bends
     *        ahead allow. It only ever takes away; the driver's own brake works as before.
     * @param[in] i    the car
     * @param[in] own  what the driver does
     * @return what the car does
     */
    CarInput brakeHelp( int i, const CarInput &own );
};

/** @brief The race's derived numbers for a car (its class, upgrades and gear): what the garage shows too. */
struct CarStats
{
    float m_power = 0, m_top = 0, m_grip = 0, m_brake = 0, m_steer = 0, m_offroad = 0, m_hp = 0;
    float m_ammo = 0, m_damage = 0, m_rate = 0;
    float m_mass = 0, m_slip = 0;   ///< the weight (armour adds), the rear's nervousness (the engine adds)
};

/** @return a setup's numbers */
CarStats carStats( const CarSetup &s );

/** @return the most a car's tyres hold sideways on ground of grip 1 (m/s², its assist level's tyres) */
float sideGrip( const Car &c );

/** @return the turn (radians a second) a car's full lock asks of the nose at a speed */
float fullLock( const Car &c, float speed );

}   // namespace grave
