/**
 * @file App.h
 * @brief The game: the window, the menus (App.cpp), the race with its HUD, sound and results (AppRace.cpp) and the
 *        career's screens (AppCareer.cpp). Behind the menus a race of computer drivers runs on a random track.
 * @author Rene Weller
 */
#pragma once

#include "Daily.h"
#include "Audio.h"
#include "Blend.h"
#include "Builder.h"
#include "Career.h"
#include "Input.h"
#include "Pace.h"
#include "Render.h"
#include "Save.h"
#include "Sim.h"
#include "Tools.h"
#include "Track.h"

#include <map>
#include <string>
#include <vector>

namespace grave
{

/** @brief The screens. */
enum class ScreenE : int
{
    TITLE, NEWGAME, HUB, OFFERS, GARAGE, PAINT, MARKET, SHARK, SPONSOR, CREW, CHAPTER, NEWS, TABLE, STORY, RACE, RESULTS, QUICK, SHELF, BUILDER, OPTIONS,
    CONTROLS, GRAVEYARD, CRYPT, SLOTS, CREDITS, SCHOOL, BENCH, REPLAY, COUNT
};

/** @return a mode's rule in a sentence (the text's key) */
Color sideColor( int team );   ///< a side's colour in the display (ModeE::CORTEGE)
const char *modeRule( ModeE m );

/** @brief The game. */
class App
{
public:
    /** @brief Opens the window and the sound, reads the settings. */
    bool init( const Options &o );
    /** @brief Runs until the player quits. */
    void run();
    /** @brief Closes everything. */
    void shutdown();
    /** @return the app test's result (0 passed) */
    int testResult() const { return m_testFails; }

private:
    // App.cpp: the flow and the menus.
    void frame( float dt );
    void go( ScreenE s );
    void title();
    void newGame();
    void story();
    void quick();
    void options();
    void controls();
    void showStory( const std::string &key, ScreenE after );
    void slots();     ///< the three careers: which to go on with, or where a new one goes
    void readSlots();
    void credits();   ///< the credits roll (from the title, and after Graves is beaten)
    /** @return a career slot's file (0 is the old single career.txt) */
    static std::string careerFile( int slot );
    struct SlotInfo
    {
        bool                     m_used = false;
        std::string              m_name;
        std::vector<std::string> m_lines;
    };
    SlotInfo m_slotInfo[3];
    int      m_slot = 0;            ///< the career's slot
    bool     m_slotsNew = false;    ///< the slot screen picks a place for a new career
    int      m_slotConfirm = -1;    ///< a taken slot chosen once (choose it again to overwrite)
    float    m_creditsTime = 0.0f;
    ScreenE  m_creditsAfter = ScreenE::TITLE;
    std::vector<std::pair<int, std::string>> m_creditLines;   ///< 0 the title, 1 a heading, 2 a line, 3 small, 4 a gap
    void attract( float dt );
    void backdrop();
    /** @brief What the workshop behind the career's screens shows (docs/DESIGN.md "The workshop"). */
    struct Home
    {
        CarSetup m_car;             ///< the car on the lift
        bool     m_turn = false;    ///< it turns
        float    m_yaw = HomeYaw;   ///< else its nose points there
        bool     m_busy = true;     ///< somebody works at it
    };
    static constexpr float HomeYaw = -2.29f;   ///< the nose to the picture's lower left
    Home        m_home;
    World       m_homeWorld;        ///< that car
    std::string m_homeKey;          ///< what it was made of
    bool        m_atHome = false;   ///< the last picture behind the menus was the workshop
    bool        home() const;       ///< whether the workshop belongs behind this screen (else the race)
    void        workshop( float dt );
    /** @brief The workshop full and bright, only the menu's side darker (backdrop() has it dim behind everything). */
    void homeBackdrop();
    int  quality() const;
    void applySettings();
    PictureSize m_size;             ///< how large the race's picture is drawn now
    bool  m_battery = false;        ///< the machine ran from its battery when last asked
    float m_batteryAt = -100.0f;    ///< when that was
    int   m_fpsNow = -1;            ///< the frame limit as last set
    /** @return whether to go easy on the battery (the option, and running from it) */
    bool  saving() const { return m_set.m_resolution == 2 && m_battery; }
    void  sizeViews( bool fresh );  ///< the renderers' size: quality, two players, m_size; fresh: starting over at its floor
    void  frameLimit();             ///< the option's; 30 in the menus while saving; none in the benchmark
    void saveSettings();
    int  m_optTab = 0;            ///< the options' tab: 0 picture, 1 sound, 2 display, 3 driving
    /** @return whether the miniature look is on now (on, or automatic while the frame rate holds) */
    bool miniatureOn() const { return m_set.m_miniature == 1 || ( m_set.m_miniature == 2 && !m_set.m_lookDropped ); }

    // AppRace.cpp: the race.
    void startRace( const std::string &track, bool reverse, const std::vector<CarSetup> &field, ModeE mode, int laps,
                    int player, bool dayRuns = false );
    void race( float dt );
    void raceStep();
    void raceEvents();
    void raceSound( float dt );
    void raceHud();
    void raceHudPanels();
    void racePause();
    void endRace();
    void results();
    void bubble( const std::string &who, const std::string &text, Color c );
    bool paintShop( Paint &p, int &sel, Rectangle area );   ///< the paint shop's rows; @return whether something changed
    void paintScreen();
    // The crew (AppCrew.cpp).
    void crewScreen();      ///< the four seats and who could take them
    void chapterScreen();   ///< a chapter with its choices, then how the one taken ended
    const Texture2D *face( const std::string &key );   ///< a person's portrait (nullptr none)
    bool drawFace( const std::string &key, Rectangle r, bool grey = false );   ///< @return false if there is no portrait
    /** @brief The header of a counter: who stands behind it and what they say (m_greeting). */
    void counter( const std::string &title, const std::string &who );
    std::string m_crewSure;     ///< who is about to be dismissed (pressed once)
    std::string m_chapterKey;   ///< the chapter shown
    ChapterEnd  m_chapterEnd;   ///< how it went (m_end nullptr: not answered yet)
    // The track builder (AppBuilder.cpp).
    struct Own
    {
        OwnTrack m_track;
        unsigned m_faults = 0;   ///< Track::FaultE, 0: it can be driven
    };
    void        loadOwns();
    void        saveOwns();
    unsigned    ownFaults( const OwnTrack &o );   ///< checks a drawing and makes its picture (m_ownMap)
    std::string ownWords( const OwnTrack &o, unsigned faults ) const;
    void        drawOwn( Rectangle box, const OwnTrack &o, bool board );
    void        shelfScreen();
    void        typeCode();
    void        openBuilder( const OwnTrack &o, int at );
    bool        keepOwn();
    void        builderScreen();
    bool        drawPoints( Rectangle box, float cell );   ///< @return whether the drawing changed
    std::vector<Own> m_owns;                    ///< the shelf
    OwnTrack         m_own;                     ///< on the drawing board
    unsigned         m_ownFault = 0;
    int              m_ownAt = -1;              ///< its place on the shelf (-1 new)
    Track            m_ownMap;                  ///< the picture's road (if m_ownPath)
    bool             m_ownPath = false, m_ownRows = false, m_ownMoved = false, m_ownHeld = false, m_ownTyping = false;
    Vector2          m_ownCur = { 45, 28 };     ///< the cursor, in cells
    int              m_ownGrab = -1, m_ownPen = -1, m_ownKey = 0;
    std::string      m_ownShown, m_ownTyped, m_ownNote;
    void gunSight();   ///< the cross of the second person at the gun
    float m_bossFlash = 0.0f;   ///< seconds since the monster's last stage fell, counting down
    void announce( const std::string &event, const std::string &name );
    bool speak( const std::string &event );   ///< Ricky Rattle says a line of his own (false: no recording)
    bool quip( const std::string &event );    ///< a short cry of his at a rival's moment
    void goHot();                             ///< the venue's hotter take (last lap, close fights)
    void jobWatch();                          ///< Graves' job during the race: done, failed, the coffin falling
    void jobHud();
    int  m_jobState = 0;                      ///< 0 open, 1 done, -1 failed
    int  m_jobCar = -1;                       ///< the debtor or the hearse
    float m_heat = 0.0f;       ///< what the race does to the music's drums (musicHeat), 0..1
    float m_heatHold = 0.0f;   ///< seconds a kill keeps them up
    int   m_gearHeard[8] = {};   ///< the gear each car's engine sounds in (raceSound)
    void  musicHeat( float dt );
    bool  m_hot = false;
    float m_closeTime = 0.0f, m_lastQuip = -10.0f;
    bool m_saidTrain = false, m_saidBridge = false, m_saidOpen = false;
    std::map<std::string, Texture2D> m_photos;   ///< the tabloid's pictures, loaded when first shown
    const Texture2D *photo( const std::string &event, uint32_t pick );

    // AppCareer.cpp: between the races.
    void hub();
    void offers();
    void garage();
    void market();
    void shark();
    void sponsor();
    void newsScreen();
    void tableScreen();
    void graveyard();
    void saveCareer();
    void processionHud( int player, Rectangle r, bool small );   ///< ModeE::CORTEGE: the task, the hearse's way and armour
    void processionPanel();                                      ///< .. and who does what, on the grid and in the break
    void carCard();   ///< the player's car in words and numbers, under the lift

    // AppAwards.cpp: the epitaphs, the crypt, the test drive.
    void award( const std::string &key );
    int  countUp( const std::string &key, int n = 1 );
    void awardsEvents();   ///< after every race step: what its events earn
    void awardsRace();     ///< at the end of a race
    void awardsCareer();   ///< after a career race was booked
    void toasts();
    void crypt();
    void startTutorial();
    void tutorial();
    void tutorialHud();
    struct Toast
    {
        std::string m_text;
        float       m_time;
    };
    std::vector<Toast> m_toasts;
    int     m_worstPlace = 0;          ///< the race's worst place once the first lap was done
    bool    m_slipped = false;         ///< the player slid on oil this race
    float   m_moverSeen = -100.0f;     ///< the last train that hit the player
    bool    m_tutorialOn = false;
    int     m_tutStep = 0, m_tutSaid = -1, m_tutCount = 0;
    float   m_tutTime = 0.0f;
    ScreenE m_tutFrom = ScreenE::TITLE;
    bool    m_hubTutorial = false;   ///< the paddock offered the test drive last frame

    // The driving school (AppSchool.cpp): three exercises on the proving ground, timed, with medals.
    void  school();                ///< the screen: the exercises, their best times and medals
    void  startSchool( int k );    ///< starts exercise k (0 slalom, 1 hairpins, 2 esses)
    void  schoolStep();            ///< every race step: the gates, the penalties
    void  schoolHud();
    void  schoolFinish();          ///< at the end: the time, the medal, the record
    void  schoolResults();         ///< the results screen after an exercise
    bool  m_schoolOn = false;
    int   m_schoolEx = 0;          ///< the exercise running
    int   m_schoolGate = 0;        ///< the next slalom gate
    int   m_schoolMissed = 0, m_schoolCones = 0;
    float m_schoolTime = 0.0f;     ///< the result: the time with the penalties
    int   m_schoolMedal = 0;       ///< 0 none, 1 bronze, 2 silver, 3 gold
    bool  m_schoolBest = false;    ///< a new best time

    // The benchmark (AppSchool.cpp): half a minute on the heaviest track, with and without the miniature look.
    void  startBenchmark();
    void  bench();                 ///< the screen: the drive, then the verdict
    Track m_benchTrack;
    World m_benchWorld;
    View  m_benchCam;
    float m_benchTime = 0.0f;
    int   m_benchPhase = 0;        ///< 0 with the look, 1 without, 2 the verdict
    std::vector<float> m_benchFrames[2];
    std::string        m_benchVerdict;
    /** @brief The automatic miniature look: off for good when the frame rate does not hold in a race. */
    void  watchFrameRate( float dt );
    float m_slowFrames = 0.0f, m_frameWatch = 0.0f, m_frameCount = 0.0f;
    int   m_slowWindows = 0;       ///< windows of five seconds in a row in which the frame rate did not hold
    bool  m_schoolCareer = false;  ///< the driving school was started from the career (it is left aside meanwhile)

    // The crowd's voices (AppRace.cpp): its roar near the stands, cheers when cars pass, a gasp at a crash.
    void               crowdSound();
    void               crowdGasp( Vector2 at );   ///< a crash there: the stands near it gasp
    std::vector<float> m_standCheer;   ///< per stand: seconds until it may cheer again
    float              m_lastGasp = -10.0f;
    /** @brief A trick the stands applauded, shown over the speed for a moment. */
    struct Trick
    {
        std::string m_text;
        float       m_time = 0.0f;
        Color       m_color = WHITE;
    };
    std::vector<Trick>  m_tricks;
    float               m_potShown = 0.0f;   ///< the pot in the display, counting up
    void                applauseHud();
    float              m_gripSing = 0.0f;   ///< the tyres' warning this frame (0..1)

    // The replay (AppRace.cpp): the last seconds of the race kept, the finish played again in slow motion from
    // cameras at the track.
    std::vector<World> m_replayBuf;    ///< a ring of the last steps
    size_t             m_replayHead = 0, m_replayCount = 0;
    std::vector<World> m_replayClip;   ///< what is played: the steps round the moment, in order
    float              m_replayAt = 0.0f;   ///< steps into the clip
    size_t             m_replayMoment = 0;  ///< the clip's step of the moment (the finish, the wreck)
    int                m_replayCar = -1;    ///< the car the cameras watch
    bool               startReplay();       ///< false: nothing to show
    void               replay( float dt );  ///< the screen
    View               m_replayCam;
    int                m_replayFreeze = -1;    ///< steps the ring still records after the moment (-1 not yet, 0 stopped)
    bool               m_replaySaid = false;   ///< the moment's sound played
    bool               m_testReplay = false;   ///< the app test asked for the replay ("replayon")
    bool               m_testSplit = false;    ///< the app test's two players without a pad ("split")

    // Two players on one screen (AppRace.cpp): side by side, each with a camera and a display of their own.
    int      m_player2 = -1;             ///< the second human's car (-1 alone)
    int      m_qPlayers = 1;             ///< the quick race's players
    Renderer m_view2;
    View     m_cam2;
    Vector2  m_camCar2 = { 0, 0 }, m_camAnchor2 = { 0, 0 }, m_camLead2 = { 0, 0 };
    void     splitViews( bool on );
    void     splitHud( int player, Rectangle area );
    void     miniMap( Rectangle box );   ///< the track and the cars, the feed under it (two players)
    int      m_splitWas = -1;            ///< the second player of a race whose replay runs full screen

    // The dead rivals' ghosts (AppRace.cpp): along the racing line on the cemetery's tracks and at the final.
    struct Spirit
    {
        std::string m_rival;
        float       m_s = 0.0f, m_wait = 0.0f, m_said = -100.0f, m_lane = 0.0f;
    };
    std::vector<Spirit> m_spiritList;
    std::vector<float>  m_spiritV;   ///< the ghosts' speed at each sample of the track
    bool                m_spiritSeen = false;
    void                spirits();

    // The race camera (AppRace.cpp): it leads the car the way it goes, never turning.
    Vector2 m_camCar = { 0, 0 };      ///< the car's place in the last frame
    Vector2 m_camAnchor = { 0, 0 };   ///< the point the camera keeps with the car (it glides after a jump)
    Vector2 m_camLead = { 0, 0 };     ///< metres it looks ahead of the car (damped)
    void    raceCamera( float dt );
    /** @brief One player's camera: it leads the car the way it goes (raceCamera for each player). */
    void    leadCamera( float dt, int player, View &cam, Vector2 &car, Vector2 &anchor, Vector2 &lead );
    /** @brief The podium's picture taken for the tabloid: cut as shown, turned into newsprint. */
    void      startPhoto();
    void      photoMode( float dt );
    void      takePhoto( const Texture2D &t, Rectangle src );
    Texture2D m_racePhoto = {};       ///< the podium of the last race, for the tabloid (newsprint)
    int       m_racePhotoDay = -1;    ///< the career's day it was taken
    Rectangle m_photoSrc = {};        ///< the podium's part the results show (the photo's frame)
    float     m_resultsTime = 0.0f;   ///< seconds on the results screen (the photo waits for the confetti)

    // Pace notes (AppRace.cpp): the bends of the racing line ahead, as arrows in the display.
    struct Bend
    {
        float m_s0 = 0.0f, m_s1 = 0.0f;   ///< where it begins and ends along the lap
        float m_turn = 0.0f;              ///< how far it turns (radians, > 0 to the right)
        float m_radius = 0.0f;            ///< the racing line's tightest radius in it (metres)
        float m_head = 0.0f;              ///< the way of travel where it begins (radians, 0 up the screen)
        int   m_grade = 1;                ///< 1 fast .. 4 a hairpin
    };
    std::vector<Bend> m_bends;
    void              findBends();
    /**
     * @brief Draws the pace notes in the middle of the display.
     * @param[in] y      their top (low: their bottom)
     * @param[in] low    at the bottom of the screen, growing upwards
     * @param[in] alpha  0..1
     * @return the height they took (0: no bend ahead)
     */
    float paceNotes( float y, bool low, float alpha );
    /**
     * @brief The racing line on the road ahead of a player's car (the option, or the driving school), coloured by
     *        what its speed now would need there: green fine, yellow lift, red brake.
     * @param[in,out] view    the renderer that draws it
     * @param[in]     player  the car
     */
    void               racingLine( Renderer &view, int player );
    std::vector<float> m_plan[2];          ///< per player: World::speedPlan along the lap
    float              m_planWet[2] = { -1.0f, -1.0f };
    bool  m_hudLow = false;     ///< the messages in the middle sit at the bottom (the car drives high on the screen)
    float m_hudFade = 1.0f;     ///< their fade while they change sides
    float m_stuckTime = 0.0f;   ///< seconds the player stood still trying to drive, or drove the wrong way (the hint)

    // Drawing helpers.
    void header( const std::string &title, const std::string &sub = "" );
    void hints( const std::string &text );
    int  menu( const std::vector<std::string> &items, int &sel, Rectangle area, float size = 40.0f,
               const std::vector<bool> *enabled = nullptr );
    void moneyBox();
    void sound( SfxE s );

    // The app test: a script of menu words; "expect <screen>" checks, "race" lets a computer driver finish the race.
    bool                     m_test = false;
    std::vector<std::string> m_testWords;
    size_t                   m_testAt = 0;
    int                      m_testWait = 0;
    /** @return whether an app test only waits: then the scene is drawn every tenth frame (each step still runs) */
    bool testIdle() const { return m_test && ( m_testRace ? m_testFrames % 10 != 0 : m_testWait > 2 && m_testWait % 10 != 0 ); }
    int                      m_testFrames = 0;
    int                      m_testFails = 0;
    bool                     m_testRace = false;
    std::string              m_testShot;   ///< "shot NAME": this frame goes to work/screens/NAME.png
    void                     testStep();

    Options  m_opt;
    Settings m_set;
    Records  m_rec;
    Input    m_in;
    Audio    m_audio;
    Renderer m_view;
    Renderer m_podium;   ///< the results screen's podium
    bool     m_deck = false;
    bool     m_quit = false;
    float    m_time = 0.0f;
    ScreenE  m_screen = ScreenE::TITLE;
    int      m_sel[(int)ScreenE::COUNT] = {};
    int      m_tab = 0;

    // The career.
    Career      m_career;
    bool        m_inCareer = false;
    std::string m_greeting;      ///< the line of the person behind the counter
    float       m_greetTime = 0.0f;

    // The race.
    Track             m_track;
    World             m_world;
    ModeE             m_mode = ModeE::RACE;
    int               m_player = 0;
    Offer             m_offer;
    bool              m_racing = false;
    bool              m_paused = false;
    int               m_pauseSel = 0;
    float             m_flight = -1.0f;    ///< seconds into the flight before the race (below zero: none), AppFlight.cpp
    bool              m_again = false;     ///< the race about to start is the last one once more
    float             m_flightLen = 6.0f;  ///< how long it takes
    float             m_flightDip = 0.0f;  ///< skipped: the picture dips to black, seconds left
    float             m_flightYaw = 0.0f;  ///< the way it looks at first (radians)
    Vector2           m_flightFrom = { 0, 0 }, m_flightOver = { 0, 0 };   ///< where it begins, what bends its way
    /** @brief Readies the flight over the venue. @param[in] again  the same race once more: none */
    void startFlight( bool again );
    /** @brief Flies on and draws it. @return false when there is none (any more) */
    bool flight( float dt );
    /** @return its camera after a share of its time */
    View flightView( float t ) const;
    /** @brief The rest of the dip to black over the race's first pictures. */
    void flightDip() const;
    bool              m_photoOn = false;   ///< the photo mode (out of the pause)
    View              m_photoCam;
    bool              m_photoBare = false;     ///< its help hidden
    float             m_photoFlash = 0.0f;     ///< the white of the shutter, then the saved file's name
    std::string       m_photoFile;             ///< the last photo saved
    float             m_pausedAt = 0.0f;
    float             m_acc = 0.0f;
    Blend             m_blend;              ///< the cars between two steps, for the picture
    float             m_slowTime = 0.0f;    ///< seconds of slow motion left (a kill)
    float             m_hitStop = 0.0f;     ///< seconds time still holds its breath (a hard hit)
    float             m_hitWait = 0.0f;     ///< seconds until it may again
    /** @brief How fast the race runs right now (the game speed, a hit, a kill); counts both down. */
    float pace( float dt );
    /** @return whether time may play with the player's race: the option, one player, no lesson */
    bool  punchy() const { return m_set.m_punch == 2 && m_player2 < 0 && !m_schoolOn && !m_tutorialOn; }
    View              m_cam;
    float             m_shake = 0.0f;
    float             m_endTimer = 0.0f;
    RaceReport        m_report;
    std::string       m_trackName;
    bool              m_trackReverse = false;
    std::vector<CarSetup> m_field;
    struct Bubble
    {
        std::string m_who, m_text;
        Color       m_color;
        float       m_time;
    };
    std::vector<Bubble> m_bubbles;
    std::string         m_announce;
    float               m_announceTime = 0.0f;
    std::vector<std::pair<std::string, float>> m_feed;
    std::string m_center;           ///< a big word in the middle (3, 2, 1, GO, LAST LAP)
    float       m_centerTime = 0.0f;
    float       m_lastBest = 0.0f;
    float       m_rumbleLow = 0.0f, m_rumbleHigh = 0.0f;
    std::vector<Vector3> m_ghostRec, m_ghost;   ///< x, z, heading per step: this lap, the best lap
    size_t               m_ghostAt = 0;
    std::vector<float>   m_ghostWayRec, m_ghostWay;   ///< the race of the day: how far it had come, per step
    uint32_t             m_daily = 0;            ///< the race of the day under way (YYYYMMDD, 0 none) ...
    uint32_t             m_dailyNext = 0;        ///< ... or about to start
    DailyRace            m_dayRace;              ///< .. and what that date stands for
    int                  m_dayRank = -1;         ///< the last one's place among the day's best (-1 not kept)
    uint32_t             m_testDay = 0;          ///< an app test's date
    const DailyRace     &dayRace( uint32_t day );
    /** @return seconds ahead of the ghost (below zero: behind it); the race of the day */
    float                ghostGap() const;
    void                 dailyPanel();                              ///< the rule, before the lights
    void                 dailyList( Rectangle r, uint32_t day, int mark );   ///< the day's best and the days before
    float                m_ghostTime = 0.0f;
    std::string ghostPath() const;
    void                 loadGhost();
    void                 saveGhost();

    // The race behind the menus.
    Track m_atTrack;
    World m_atWorld;
    bool  m_atReady = false;
    float m_atTime = 0.0f;
    View  m_atCam;

    // Quick race and new game.
    int  m_qVenue = 0, m_qTrack = 0, m_qCar = 0, m_qLaps = 3, m_qCars = 6, m_qDiff = 2, m_qColor = 0;
    bool m_qReverse = false;
    bool m_qDay = false;      ///< quick race: the day passes
    bool m_dayRuns = false;   ///< it passes in this race (Renderer::passDay)
    int  m_qMode = 0;   ///< 0 race, 1 derby, 2 trial, 3 endless tournament, 4 the race of the day, 5 the last one goes, 6 the heist, 7 the procession
    uint32_t m_qSeed = 1;           ///< the random track's number
    int      m_tour = 0;            ///< the endless tournament's round (0: none running)
    uint32_t m_tourSeed = 1;
    void     startTourRound();
    std::vector<CarSetup> quickField( const VenueDef *vd, const std::string &car, int opponents, int level );
    uint32_t dailySeed() const;
    std::string m_newName;
    int         m_newDiff = 2, m_newColor = 0;
    bool        m_naming = false;

    // Stories.
    std::string m_storyKey;
    int         m_storyPage = 0;
    ScreenE     m_afterStory = ScreenE::HUB;
    int         m_bindAct = -1;     ///< the action being rebound (-1 none)
    bool        m_bindPad = false;
};

}   // namespace grave
