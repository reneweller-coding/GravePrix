/**
 * @file RenderTool.cpp
 * @brief The tools that need a (hidden) window: --shot (a picture of a race) and --deckcheck (frame times at the
 *        Steam Deck's resolution). They refuse while another session holds the graphics card
 *        (G:/Tools/Games/GPU_BELEGT.txt).
 * @author Rene Weller
 */
#include "Gpu.h"
#include "Career.h"
#include "Pace.h"
#include "People.h"
#include "Render.h"
#include "Tools.h"
#include "Ui.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace grave
{

namespace fs = std::filesystem;

namespace
{

void hiddenWindow( const Options &opt, int w, int h )
{
    SetConfigFlags( FLAG_WINDOW_HIDDEN | FLAG_WINDOW_UNFOCUSED );
    InitWindow( w, h, "Grave Prix tool" );
    ui::init( opt.m_root + "/assets" );   // the words painted on the road, the banners
}

Paint paintOf( int k )
{
    static const Color a[] = { { 160, 30, 30, 255 }, { 30, 70, 150, 255 }, { 200, 160, 30, 255 }, { 40, 120, 60, 255 },
                               { 120, 40, 140, 255 }, { 210, 210, 210, 255 }, { 30, 30, 34, 255 }, { 220, 110, 30, 255 } };
    Paint p;
    p.m_c[0] = a[k % 8];
    p.m_c[1] = a[( k + 3 ) % 8];
    p.m_c[2] = { 220, 220, 210, 255 };
    return p;
}

/** @return whether another session holds the graphics card (then the tools wait for later) */
bool gpuBusy( const Options &opt )
{
    std::string flag = ( fs::path( opt.m_root ).parent_path() / "GPU_BELEGT.txt" ).string();
    if ( fs::exists( flag ) && !opt.has( "--force" ) )
    {
        printf( "GPU busy (%s): try again later\n", flag.c_str() );
        return true;
    }
    return false;
}

/** @return --kit ENGINE,TYRES,ARMOUR[,RAM]: the upgrade levels to show */
CarSetup kitOf( const Options &opt )
{
    CarSetup s;
    int      ram = 0;
    sscanf( opt.value( "--kit", "0,0,0,0" ).c_str(), "%d,%d,%d,%d", &s.m_engine, &s.m_tires, &s.m_armor, &ram );
    s.m_ram = ram != 0;
    return s;
}

std::vector<CarSetup> testField( const std::string &only )
{
    std::vector<CarSetup>    field;
    std::vector<std::string> cars;
    for ( const std::string &c : g_data.m_carOrder )
        if ( only.empty() || ( "," + only + "," ).find( "," + c + "," ) != std::string::npos ) cars.push_back( c );   // one, or several with commas
    for ( int k = 0; k < 6; ++k )
    {
        CarSetup s;
        s.m_car = cars.empty() ? "?" : cars[(size_t)k % cars.size()];
        s.m_driver = "AI";
        s.m_paint = paintOf( k );
        for ( const std::string &r : g_data.m_rivalOrder )   // in the livery of somebody who drives it
            if ( const RivalDef &d = g_data.m_rivals.at( r ); d.m_car == s.m_car )
            {
                s.m_paint = d.m_paint;
                s.m_paint.m_tally = 3 + k * 5;
                break;
            }
        s.m_skill = 0.7f;
        s.m_weapons = 0.8f;
        s.m_aggression = 0.6f;
        s.m_rear[0] = 3;
        s.m_front[(int)FrontE::ROCKET] = 2;
        field.push_back( s );
    }
    return field;
}

}   // namespace

int toolDeckCheck( const Options &opt )
{
    if ( gpuBusy( opt ) ) return 2;
    if ( opt.has( "--oldpeople" ) ) people().disable();
    // The Deck: 1280 x 800, the game's automatic quality there (0), and the next one up for comparison. Tracks with
    // night, rain, neon and the most props, the hardest pictures.
    std::vector<std::string> tracks = { "dwn_welle", "cem_overcoat", "ref_oelung", "fair_lastride", "est_finale" };
    if ( opt.has( "--deckcheck" ) && !opt.value( "--deckcheck" ).empty() ) tracks = { opt.value( "--deckcheck" ) };
    static const float scale[] = { 0.67f, 0.85f, 1.0f, 1.5f };   // App.cpp's QualityScale
    int                frames = (int)opt.num( "--frames", 600 );
    hiddenWindow( opt, 1280, 800 );
    SetTargetFPS( (int)opt.num( "--cap", 0 ) );   // (as the game does, for what it takes from the battery)
    float share = opt.num( "--scale", 1.0f );
    printf( "track            quality  cpu ms (avg/p99)   frame ms (avg/p99)\n" );
    for ( const std::string &name : tracks )
    {
        const TrackDef *def = g_data.track( name );
        if ( !def ) continue;
        std::vector<std::string> errors, warnings;
        Track                    t;
        if ( !t.build( *def, g_data.venue( def->m_venue ), false, false, errors, warnings ) ) continue;
        for ( int q = opt.has( "--quality" ) ? std::clamp( (int)opt.num( "--quality", 0 ), 0, 3 ) : 0; q <= ( opt.has( "--quality" ) ? (int)opt.num( "--quality", 0 ) : 1 ); ++q )
        {
            Renderer r;
            r.init( (int)( 1280 * scale[q] ), (int)( 800 * scale[q] ), q );
            r.setTrack( t );
            r.resize( (int)( 1280 * scale[q] * share ), (int)( 800 * scale[q] * share ) );
            r.m_miniature = opt.num( "--miniature", 1 ) != 0;
            World home;
            if ( opt.has( "--workshop" ) )
            {
                CarSetup own;
                own.m_car = "rustbucket";
                home.parade( own );
            }
            Renderer::Shop shop;
            const char    *crew[] = { "crew_lazarus", "crew_gertie", "crew_walt", "crew_colin", "crew_ruth" };
            for ( int k = 0; k < 5; ++k ) shop.m_who[k] = crew[k];
            double gpu = 0;
            // --adapt: the picture's size follows the load as in a race (Pace.h).
            PictureSize size;
            size.reset( 0 );
            bool   adapt = opt.has( "--adapt" );
            double shares = 0;
            int    changes = 0, late = 0;
            World                 world;
            std::vector<CarSetup> field = testField( "" );
            world.init( t, field, t.m_arena ? ModeE::DERBY : ModeE::RACE, 2, 11 );
            std::vector<CarInput> none( field.size() );
            std::vector<double>   cpu, frame;
            std::vector<std::string> told;   // the events of each picture
            if ( opt.has( "--passes" ) ) gpuClock().enable( true );
            using Clock = std::chrono::steady_clock;
            for ( int f = 0; f < frames + 60; ++f )
            {
                auto t0 = Clock::now();
                world.step( none );
                r.events( world );
                r.update( world, Dt );
                View v;
                v.m_focus = world.m_cars[world.m_leader].m_pos;
                if ( home.m_cars.empty() ) r.render( world, v );
                else r.workshop( home, shop, Dt );
                gpu += f >= 60 ? r.gpuMs() : 0;
                auto t1 = Clock::now();
                BeginDrawing();
                DrawTexturePro( r.texture(), { 0, 0, (float)r.m_w, -(float)r.m_h }, { 0, 0, 1280, 800 }, { 0, 0 }, 0, WHITE );
                EndDrawing();
                auto t2 = Clock::now();
                float took = (float)std::chrono::duration<double>( t2 - t0 ).count(), beat = opt.num( "--cap", 60 );
                if ( adapt && f >= 20 && size.frame( took, r.gpuMs(), beat ) )
                {
                    float s = scale[q] * share * PictureSize::share( size.level() );
                    r.resize( (int)( 1280 * s ), (int)( 800 * s ) );
                    ++changes;
                }
                if ( f >= 60 ) shares += PictureSize::share( size.level() ), late += took > 1.25f / beat;
                if ( f < 60 ) continue;   // the first second: shaders and chunks being made
                cpu.push_back( std::chrono::duration<double, std::milli>( t1 - t0 ).count() );
                frame.push_back( std::chrono::duration<double, std::milli>( t2 - t0 ).count() );
                std::string what;
                for ( const Event &e : world.m_events ) what += " " + std::to_string( (int)e.m_type ) + "/" + std::to_string( e.m_kind );
                told.push_back( what );
            }
            auto stat = []( std::vector<double> v ) {
                std::sort( v.begin(), v.end() );
                double sum = 0;
                for ( double x : v ) sum += x;
                return std::pair<double, double>( sum / std::max<size_t>( 1, v.size() ), v.empty() ? 0.0 : v[v.size() * 99 / 100] );
            };
            auto c = stat( cpu ), fr = stat( frame );
            printf( "%-16s %7d  %6.2f / %6.2f    %6.2f / %6.2f   card %6.2f\n", name.c_str(), q, c.first, c.second, fr.first, fr.second, gpu / frames );
            // The five longest ones: number, whole time and the processor's share (a hitch is something made late).
            std::vector<size_t> order( frame.size() );
            for ( size_t k = 0; k < order.size(); ++k ) order[k] = k;
            std::sort( order.begin(), order.end(), [&]( size_t a, size_t b ) { return frame[a] > frame[b]; } );
            printf( "    longest:" );
            for ( size_t k = 0; k < std::min<size_t>( 5, order.size() ); ++k ) printf( "  #%d %.1f (%.1f)%s", (int)order[k], frame[order[k]], cpu[order[k]], order[k] > 0 ? ( " [" + told[order[k] - 1] + " |" + told[order[k]] + " ]" ).c_str() : "" );
            printf( "\n" );
            if ( adapt ) printf( "    size %.2f on average, %d changes, %.1f %% late, now %.1f\n", shares / frames, changes, 100.0 * late / frames, PictureSize::share( size.level() ) );
            if ( opt.has( "--passes" ) )
            {
                printf( "    gpu ms:" );
                double sum = 0;
                for ( const auto &[step, ms] : gpuClock().result() )
                {
                    printf( " %s %.2f", step.c_str(), ms );
                    sum += ms;
                }
                printf( " = %.2f\n", sum );
                gpuClock().enable( false );
            }
            r.shutdown();
        }
    }
    CloseWindow();
    return 0;
}

int toolShot( const Options &opt )
{
    // One GPU user at a time across all sessions: while another session's GPU job runs, no picture.
    if ( gpuBusy( opt ) ) return 2;
    std::string name = opt.value( "--shot" ), file = opt.value2( "--shot", "work/shot.png" );
    if ( opt.has( "--oldpeople" ) ) people().disable();
    ensureTrack( name );
    const TrackDef *def = g_data.track( name );
    if ( !def )
    {
        printf( "error: no track \"%s\"\n", name.c_str() );
        return 1;
    }
    int w = (int)opt.num( "--w", 1600 ), h = (int)opt.num( "--h", 900 );
    hiddenWindow( opt, 320, 240 );
    std::vector<std::string> errors, warnings;
    Track                    t;
    if ( !t.build( *def, g_data.venue( def->m_venue ), opt.has( "--reverse" ), false, errors, warnings ) )
    {
        CloseWindow();
        return 1;
    }
    Renderer r;
    r.init( w, h, (int)opt.num( "--quality", 2 ) );
    r.setTrack( t, opt.has( "--day" ) );   // --day SHARE: the passing day at that share of the race
    r.m_dayTest = opt.num( "--day", -1.0f );
    r.m_miniature = opt.num( "--miniature", 1 ) != 0;
    if ( opt.has( "--sky" ) ) r.skyTest( (int)opt.num( "--sky", 0 ) );   // 0 the airship, 1 the helicopter, 2 lightning
    World                 world;
    std::vector<CarSetup> field = testField( opt.value( "--car" ) );
    for ( CarSetup &s : field ) s.m_hpShare = opt.num( "--hurt", 1.0f );   // every car this damaged from the start
    if ( opt.has( "--kit" ) )
        for ( CarSetup &s : field )
        {
            CarSetup own = kitOf( opt );
            s.m_engine = own.m_engine, s.m_tires = own.m_tires, s.m_armor = own.m_armor, s.m_ram = own.m_ram;
        }
    if ( opt.has( "--gunner" ) )
        for ( CarSetup &s : field ) s.m_gunner = 2;   // somebody at a gun on every roof
    if ( std::string boss = opt.value( "--boss" ); !boss.empty() )
    {
        field[0].m_car = boss;
        field[0].m_boss = true;
        field[0].m_gun.clear();
        for ( const auto &[key, d] : g_data.m_rivals )
            if ( d.m_boss == boss || d.m_car == boss )
                field[0].m_paint = d.m_paint;
        if ( field.size() > 1 ) field[1].m_player = true;
    }
    std::string mode = opt.value( "--mode" ), weapon = opt.value( "--weapon" );
    if ( mode == "heist" ) field.insert( field.begin(), moneyTruck() );
    if ( mode == "cortege" )
    {
        field.resize( 6 );
        int me = 0;
        field = processionField( field, me );
    }
    world.init( t, field, t.m_arena ? ModeE::DERBY : mode == "heist" ? ModeE::HEIST : mode == "cortege" ? ModeE::CORTEGE : mode == "last" ? ModeE::LAST : ModeE::RACE, 2, 11 );
    float seconds = opt.num( "--time", 6.0f );
    // --boss CAR [--stage N] [--fall SECONDS]: a champion's monster among them in its N-th stage, which it reaches that
    // long before the picture.
    if ( int stage = (int)opt.num( "--stage", 1 ); world.m_boss >= 0 )
        for ( int k = 1; k < stage - ( opt.has( "--fall" ) ? 1 : 0 ); ++k )
        {
            Car &c = world.m_cars[(size_t)world.m_boss];
            c.m_hp = c.m_st->m_until * c.m_maxHp;
            world.hurt( world.m_boss, 1.0f, c.m_pos );
        }
    world.m_lost.clear();
    std::vector<CarInput> none( field.size() );
    const LooseSpot *knocked = nullptr;   // --knock: what was run over
    for ( int k = 0; k < (int)( seconds * 60 ); ++k )
    {
        world.step( none );
        // --bust SECONDS: that long before the picture the first car drives at the wall of --spot break|roof|across.
        if ( opt.has( "--bust" ) && k == (int)( ( seconds - opt.num( "--bust", 1.0f ) ) * 60 ) )
            for ( const BreakSpot &b : t.m_breaks )
                if ( std::string kind = opt.value( "--spot" ); ( kind == "break" && !b.m_across ) || ( kind == "across" && b.m_across ) || ( kind == "roof" && b.m_roof ) )
                {
                    Car    &c = world.m_cars[0];
                    Vector2 mid = b.m_roof ? b.m_pos : add( b.m_pos, mul( perp( b.m_dir ), 1.3f - b.m_lat ) );
                    c.m_pos = sub( mid, mul( b.m_dir, b.m_roof ? 20.0f : 13.0f ) );
                    c.m_head = headingOf( b.m_dir );
                    c.m_vel = mul( b.m_dir, 25.0f );
                    c.m_yaw = 0;
                    c.m_hint = t.locate( c.m_pos, -1 ).m_i;
                    break;
                }
        if ( opt.has( "--bust" ) && k > (int)( ( seconds - opt.num( "--bust", 1.0f ) ) * 60 ) && k % 6 == 0 )
            printf( "bust %5.2f s: %5.1f m/s\n", k / 60.0f - seconds + opt.num( "--bust", 1.0f ), len( world.m_cars[0].m_vel ) );
        if ( opt.has( "--fall" ) && world.m_boss >= 0 && k == (int)( ( seconds - opt.num( "--fall", 0.5f ) ) * 60 ) )
        {
            Car &c = world.m_cars[(size_t)world.m_boss];
            c.m_hp = c.m_st->m_until * c.m_maxHp;
            world.hurt( world.m_boss, 1.0f, c.m_pos );
        }
        // --smash SECONDS: that long before the picture the leading cars are hit hard from all sides, the first wrecked.
        if ( opt.has( "--smash" ) && k == (int)( ( seconds - opt.num( "--smash", 0.6f ) ) * 60 ) )
            for ( int i = 0; i < 4 && i < (int)world.m_cars.size(); ++i )
            {
                Car &c = world.m_cars[(size_t)i];
                for ( int n = 0; n < 8; ++n )
                    world.hurt( i, c.m_maxHp * ( i == 0 ? 0.2f : 0.03f * ( i + 1 ) ),
                                add( c.m_pos, mul( headingDir( n * 0.785f + i ), 2.0f ) ) );
            }
        // --mode heist: the money truck hit hard, its sacks fly.
        if ( world.m_mode == ModeE::HEIST && world.m_truck >= 0 && k == (int)( ( seconds - 0.9f ) * 60 ) )
            for ( int n = 0; n < 5; ++n ) world.hurt( world.m_truck, world.m_cars[(size_t)world.m_truck].m_maxHp * 0.08f, world.m_cars[(size_t)world.m_truck].m_pos );
        // --weapon harpoon|wreath|coffin: the leader and a car set behind it, the gear at work between them.
        if ( !weapon.empty() && k == (int)( ( seconds - ( weapon == "coffin" ? 0.12f : 0.7f ) ) * 60 ) && world.m_cars.size() > 1 )
        {
            int  lead = world.m_leader, tail = lead == 0 ? 1 : 0;
            Car &a = world.m_cars[(size_t)lead], &b = world.m_cars[(size_t)tail];
            b.m_pos = t.pointAt( t.wrap( a.m_s - ( weapon == "coffin" ? 34.0f : 15.0f ) ), t.locate( a.m_pos, a.m_hint ).m_lat );
            b.m_hint = -1;
            b.m_head = a.m_head;
            b.m_vel = a.m_vel;
            b.m_front[0] = 0;
            b.m_front[(int)( weapon == "harpoon" ? FrontE::HARPOON : FrontE::WREATH )] = 2;
            b.m_frontSel = (int)( weapon == "harpoon" ? FrontE::HARPOON : FrontE::WREATH );
            if ( weapon == "harpoon" )
            {
                Rope rope;
                rope.m_from = tail;
                rope.m_to = lead;
                rope.m_life = 5.0f;
                rope.m_rest = 12.0f;
                world.m_ropes.push_back( rope );
            }
            else if ( weapon == "wreath" ) a.m_bomb = 2.6f;
            else
            {
                Hazard z;
                z.m_kind = Hazard::COFFIN;
                z.m_owner = lead;
                z.m_pos = sub( a.m_pos, mul( a.fwd(), 4.0f ) );
                z.m_dir = mul( a.fwd(), -1.0f );
                z.m_vel = mul( z.m_dir, 6.0f );
                z.m_hint = a.m_hint;
                z.m_life = 9.0f;
                z.m_r = 0.9f;
                world.m_hazards.push_back( z );
                for ( Car &c : world.m_cars )   // the rest of the field out of its way
                    if ( &c != &a && &c != &b )
                    {
                        c.m_pos = t.pointAt( t.wrap( a.m_s - 90.0f - 9.0f * (float)( &c - world.m_cars.data() ) ), 0.0f );
                        c.m_hint = -1;
                    }
            }
        }
        if ( opt.has( "--panels" ) )   // --panels BITS: without those (1 front, 2 rear bumper, 4 bonnet, 8 and 16 doors, 32 boot)
            for ( Car &c : world.m_cars ) c.m_panels = (int)opt.num( "--panels", 63 );
        // --blast SECONDS R: that long before the picture something blew up beside the first car, R metres wide.
        if ( opt.has( "--tip" ) && k == (int)( ( seconds - opt.num( "--tip", 0.5f ) ) * 60 ) )
        {
            // The leader rolls over so many seconds before the picture; with a second number 1 as a wreck, 2 over its nose, 3 a wreck on its roof, 4 on its side.
            int  how = (int)std::atof( opt.value2( "--tip", "0" ).c_str() );
            Car &c = world.m_cars[(size_t)world.m_leader];
            if ( how == 1 || how >= 3 )
            {
                c.m_wrecked = true;
                c.m_hp = 0;
            }
            c.m_tip = 0;
            c.m_tipAt = -100;
            world.roll( world.m_leader, how == 2 ? c.fwd() : c.right(), how == 2 ? 7.0f : 5.4f );
            if ( how >= 3 ) c.m_tipGoal = ( how == 3 ? 3.0f : 2.5f ) * 3.14159265f;   // on its roof, on its side
        }
        if ( opt.has( "--blast" ) && k == (int)( ( seconds - opt.num( "--blast", 0.3f ) ) * 60 ) )
        {
            const Car &c = world.m_cars[(size_t)world.m_leader];
            Event      e;
            e.m_type = EvE::EXPLODE;
            e.m_pos = add( c.m_pos, add( mul( c.right(), 5.0f ), mul( c.m_vel, opt.num( "--blast", 0.3f ) ) ) );
            e.m_power = (float)std::atof( opt.value2( "--blast", "6" ).c_str() );
            world.m_events.push_back( e );
        }
        // --knock MODEL SECONDS: the leader ran the first one of those over that long before the picture.
        if ( opt.has( "--knock" ) && k == (int)( ( seconds - (float)std::atof( opt.value2( "--knock", "0.3" ).c_str() ) - 0.4f ) * 60 ) )
        {
            for ( const LooseSpot &l : t.m_loose )
            {
                if ( l.m_model != opt.value( "--knock" ) ) continue;
                Car    &c = world.m_cars[(size_t)world.m_leader];
                Vector2 way = t.sampleAt( t.locate( l.m_pos, -1 ).m_s ).m_dir;
                c.m_pos = sub( l.m_pos, mul( way, 11.0f ) );
                c.m_hint = -1;
                c.m_head = headingOf( way );
                c.m_vel = mul( way, 24.0f );
                knocked = &l;
                break;
            }
        }
        // --walk SECONDS: the leader came past the funeral on foot that long before the picture (0: nobody did).
        if ( float ago = opt.num( "--walk", 0.0f ); ago > 0 && !t.m_walk.empty() && k == (int)( ( seconds - ago ) * 60 ) )
        {
            Car  &c = world.m_cars[(size_t)world.m_leader];
            float s = t.locate( r.funeralAt(), -1 ).m_s;
            c.m_pos = t.pointAt( t.wrap( s - 12.0f ), 0.0f );
            c.m_hint = -1;
            c.m_head = headingOf( t.sampleAt( t.wrap( s - 12.0f ) ).m_dir );
            c.m_vel = mul( c.fwd(), 25.0f );
        }
        r.events( world );
        r.update( world, Dt );
        // --wheel CORNER: the leader has lost that wheel a second before the picture (0 front left .. 3 rear right).
        if ( opt.has( "--wheel" ) && k == (int)( ( seconds - 1.0f ) * 60 ) )
        {
            Car &c = world.m_cars[(size_t)world.m_leader];
            c.m_hp = std::min( c.m_hp, c.m_maxHp * 0.3f );
            c.m_wheelOff = (int)opt.num( "--wheel", 0 );
            r.throwWheel( c, c.m_wheelOff );
        }
        // --piece SECONDS: what breaks on this track began that long before the picture.
        if ( opt.has( "--piece" ) && k == (int)( ( seconds - opt.num( "--piece", 3.0f ) ) * 60 ) && !t.m_pieces.empty() )
        {
            if ( world.m_pieces.empty() ) world.m_pieces.assign( t.m_pieces.size(), Piece() );
            world.m_pieces[0].m_phase = Piece::WARN;
            printf( "piece at s %.0f (%s), open %.1f\n", t.m_pieces[0].m_s, t.m_pieces[0].m_model.c_str(), t.m_pieces[0].m_free );
        }
    }
    View v;
    // --free YAW TILT: the photo mode's camera (degrees).
    if ( opt.has( "--free" ) )
    {
        v.m_free = true;
        v.m_yaw = opt.num( "--free", 0 ) * Deg;
        v.m_tilt = (float)std::atof( opt.value2( "--free", "55" ).c_str() );
    }
    if ( opt.has( "--at" ) )
        v.m_focus = t.pointAt( opt.num( "--at", 0 ), 0 );
    else
        v.m_focus = world.m_cars[(size_t)( world.m_truck >= 0 ? world.m_truck : world.m_leader )].m_pos;
    if ( opt.has( "--piece" ) && !t.m_pieces.empty() ) v.m_focus = t.pointAt( t.m_pieces[0].m_s, 0 );
    if ( opt.has( "--spot" ) )
    {
        // A mover of a kind (train, plane, blast ...) or "ice": the thin place that has carried most.
        std::string kind = opt.value( "--spot" );
        for ( const MoverSpot &m : t.m_movers )
            if ( m.m_kind == kind ) v.m_focus = m.m_pos;
        for ( const BreakSpot &b : t.m_breaks )
            if ( ( kind == "break" && !b.m_across ) || ( kind == "across" && b.m_across ) || ( kind == "roof" && b.m_roof ) )
            {
                v.m_focus = b.m_pos;
                break;
            }
        float most = -1.0f;
        for ( size_t k = 0; k < world.m_ice.size() && kind == "ice"; ++k )
            if ( float is = world.m_ice[k].m_open ? 2.0f : world.m_ice[k].m_load; is > most )
            {
                most = is;
                v.m_focus = t.m_ice[k].m_pos;
            }
    }
    if ( knocked ) v.m_focus = add( knocked->m_pos, mul( sub( v.m_focus, knocked->m_pos ), 0.4f ) );
    if ( opt.has( "--walk" ) && !t.m_walk.empty() ) v.m_focus = r.funeralAt();
    if ( world.m_boss >= 0 ) v.m_focus = world.m_cars[(size_t)world.m_boss].m_pos;
    if ( opt.has( "--on" ) ) v.m_focus = world.m_cars[(size_t)std::clamp( (int)opt.num( "--on", 0 ), 0, (int)world.m_cars.size() - 1 )].m_pos;   // a car
    v.m_height = opt.num( "--height", 80.0f );
    // --mark [N], --mark NAME [N]: the N-th landmark or moving scene (of that name), from the road beside it (as the race
    // sees it).
    if ( opt.has( "--mark" ) && !t.m_marks.empty() )
    {
        size_t which = (size_t)std::clamp( (int)opt.num( "--mark", 0 ), 0, (int)t.m_marks.size() - 1 );
        int    skip = (int)std::atof( opt.value2( "--mark", "0" ).c_str() );
        for ( size_t i = 0; i < t.m_marks.size(); ++i )
            if ( t.m_marks[i].m_name == opt.value( "--mark" ) && skip-- >= 0 ) which = i;
        const MarkSpot &m = t.m_marks[which];
        v.m_focus = add( mul( t.pointAt( m.m_s, 0 ), 0.45f ), mul( m.m_pos, 0.55f ) );
        printf( "%s at s %.0f\n", m.m_name.c_str(), m.m_s );
    }
    // --near MODEL [N]: the view on the N-th prop of that model by the road (the people, to look at them).
    if ( opt.has( "--near" ) )
    {
        int want = (int)std::atof( opt.value2( "--near", "0" ).c_str() ), seen = 0;
        for ( const PropSpot &p : t.m_props )
        {
            if ( p.m_model != opt.value( "--near" ) ) continue;
            TrackPos tp = t.locate( p.m_pos, -1 );
            if ( std::fabs( tp.m_lat ) - t.m_s[(size_t)tp.m_i].m_half > 22.0f ) continue;
            if ( seen++ < want ) continue;
            v.m_focus = p.m_pos;
            printf( "%s at s %.0f\n", p.m_model.c_str(), tp.m_s );
            break;
        }
    }
    if ( opt.has( "--tow" ) && !t.m_arena )
    {
        // Graves & Sons collecting a wreck: the car nearest to the view wrecked, the hook --tow seconds in (the
        // marshals wave beside it), a little of the pictures' time run on so their flags move.
        size_t near = 0;
        for ( size_t i = 0; i < world.m_cars.size(); ++i )
            if ( dist2( world.m_cars[i].m_pos, v.m_focus ) < dist2( world.m_cars[near].m_pos, v.m_focus ) ) near = i;
        Car &c = world.m_cars[near];
        c.m_wrecked = world.m_mode != ModeE::LAST;
        c.m_collected = !c.m_wrecked;
        c.m_wreckTime = World::TowAfter + 1.0f;
        c.m_tow = opt.num( "--tow", 3.0f );
        c.m_towAt = c.m_pos;
        c.m_vel = { 0, 0 };
        v.m_focus = c.m_pos;
        for ( int k = 0; k < 20; ++k ) r.update( world, Dt );
    }
    if ( opt.has( "--mark" ) )
    {
        // Smoke, steam and water where one looks now: two seconds of the picture's time.
        r.render( world, v );
        for ( int k = 0; k < 120; ++k ) r.update( world, 1.0f / 60.0f );
    }
    for ( int k = 0; k < 3; ++k ) r.render( world, v );   // the wet road mirrors the picture before
    Image img = LoadImageFromTexture( r.texture() );
    ImageFlipVertical( &img );
    std::error_code ec;
    fs::create_directories( fs::path( file ).parent_path(), ec );
    ExportImage( img, file.c_str() );
    UnloadImage( img );
    r.shutdown();
    CloseWindow();
    printf( "%s -> %s\n", name.c_str(), file.c_str() );
    return 0;
}

int toolShowroom( const Options &opt )
{
    if ( gpuBusy( opt ) ) return 2;
    std::string name = opt.value( "--showroom" ), file = opt.value2( "--showroom", "work/showroom.png" );
    Paint paint = paintOf( (int)opt.num( "--paint", 0 ) );
    if ( const RivalDef *rd = g_data.rival( name ) )   // a rival's car in their livery
    {
        paint = rd->m_paint;
        paint.m_tally = (int)opt.num( "--tally", 0 );
        name = rd->m_car;
    }
    if ( const CarDef *cd = g_data.car( name ) ) name = cd->m_model;
    if ( !g_data.model( name ) )
    {
        printf( "error: no model \"%s\"\n", name.c_str() );
        return 1;
    }
    int                w = (int)opt.num( "--w", 800 ), h = (int)opt.num( "--h", 600 );
    std::vector<float> yaws;
    std::string        list = opt.value( "--yaws", "240,60" );
    for ( size_t at = 0; at < list.size(); )
    {
        size_t comma = list.find( ',', at );
        yaws.push_back( (float)atof( list.substr( at, comma - at ).c_str() ) * Deg );
        at = comma == std::string::npos ? list.size() : comma + 1;
    }
    hiddenWindow( opt, 320, 240 );
    Renderer r;
    r.init( w, h, 2 );
    Image all = GenImageColor( w * (int)yaws.size(), h, BLACK );
    for ( size_t k = 0; k < yaws.size(); ++k )
    {
        CarSetup own = kitOf( opt );
        r.showroom( name, paint, yaws[k], opt.num( "--dist", 7.5f ), &own );
        Image img = LoadImageFromTexture( r.texture() );
        ImageFlipVertical( &img );
        ImageDraw( &all, img, { 0, 0, (float)w, (float)h }, { (float)( w * k ), 0, (float)w, (float)h }, WHITE );
        UnloadImage( img );
    }
    std::error_code ec;
    fs::create_directories( fs::path( file ).parent_path(), ec );
    ExportImage( all, file.c_str() );
    UnloadImage( all );
    r.shutdown();
    CloseWindow();
    printf( "%s -> %s\n", name.c_str(), file.c_str() );
    return 0;
}

int toolWorkshop( const Options &opt )
{
    if ( gpuBusy( opt ) ) return 2;
    std::string file = opt.value( "--workshop", "work/workshop.png" );
    CarSetup    own = kitOf( opt );
    own.m_car = opt.value( "--car", "rustbucket" );
    own.m_paint = paintOf( (int)opt.num( "--paint", 0 ) );
    own.m_paint.m_tally = (int)opt.num( "--tally", 3 );
    own.m_hpShare = std::max( 0.05f, 1.0f - opt.num( "--damage", 0.0f ) );
    World w;
    w.parade( own );
    Renderer::Shop s;
    s.m_who[0] = "crew_lazarus";
    std::string crew = opt.value( "--crew", "gertie,walt,colin,ruth" );
    for ( int k = 1; k < 5 && !crew.empty(); ++k )
    {
        size_t      c = crew.find( ',' );
        std::string who = crew.substr( 0, c );
        if ( who != "-" ) s.m_who[k] = "crew_" + who;
        crew = c == std::string::npos ? "" : crew.substr( c + 1 );
    }
    s.m_health = own.m_hpShare;
    s.m_turn = opt.has( "--turn" );
    if ( opt.has( "--yaw" ) ) s.m_yaw = opt.num( "--yaw", 0 ) * Deg;
    int width = (int)opt.num( "--w", 1280 ), height = (int)opt.num( "--h", 720 );
    hiddenWindow( opt, 320, 240 );
    Renderer r;
    r.init( width, height, (int)opt.num( "--quality", 2 ) );
    // (A look is read a picture: the first ones until everybody is there; then half a second for the sparks.)
    s.m_near = (int)opt.num( "--near", -1 );
    r.shopClock( std::max( 0.0f, opt.num( "--time", 2.0f ) - 0.5f ) );
    if ( opt.has( "--lineup" ) )
    {
        // Everyone who can be there, one after the other, side by side: --lineup ACT (a PersonAct's number).
        static const char *all[] = { "lazarus", "gertie", "otto", "viola", "walt", "pia", "perpetua", "colin", "fizz", "stamps", "bart", "val", "ruth" };
        const int          cols = 7;
        Image              sheet = GenImageColor( width * cols, height * 2, BLACK );
        for ( int k = 0; k < 13; ++k )
        {
            Renderer::Shop one;
            one.m_who[0] = std::string( "crew_" ) + all[k];
            one.m_near = 0;
            one.m_act = (int)opt.num( "--lineup", (float)(int)PersonAct::HOLD );
            r.shopOpen();
            for ( int q = 0; q < 2; ++q ) r.workshop( w, one, 0.0f );
            Image img = LoadImageFromTexture( r.texture() );
            ImageFlipVertical( &img );
            ImageDraw( &sheet, img, { 0, 0, (float)width, (float)height }, { (float)( k % cols * width ), (float)( k / cols * height ), (float)width, (float)height }, WHITE );
            UnloadImage( img );
        }
        std::error_code ec;
        fs::create_directories( fs::path( file ).parent_path(), ec );
        ExportImage( sheet, file.c_str() );
        UnloadImage( sheet );
        r.shutdown();
        CloseWindow();
        return 0;
    }
    for ( int k = 0; k < 15; ++k ) r.workshop( w, s, k < 5 ? 0.0f : 0.05f );
    // --after SECONDS: then the car shows its side (or turns) and they have walked that long out of its way.
    if ( opt.has( "--after" ) )
    {
        s.m_busy = false;
        s.m_yaw = -1.0f;
        for ( float t = 0; t < opt.num( "--after", 0 ); t += 0.05f ) r.workshop( w, s, 0.05f );
    }
    Image img = LoadImageFromTexture( r.texture() );
    ImageFlipVertical( &img );
    std::error_code ec;
    fs::create_directories( fs::path( file ).parent_path(), ec );
    ExportImage( img, file.c_str() );
    UnloadImage( img );
    r.shutdown();
    CloseWindow();
    printf( "workshop -> %s\n", file.c_str() );
    return 0;
}

int toolPodium( const Options &opt )
{
    if ( gpuBusy( opt ) ) return 2;
    std::string file = opt.value( "--podium" );
    if ( opt.has( "--oldpeople" ) ) people().disable();
    if ( file.empty() ) file = "work/podium.png";
    int w = (int)opt.num( "--w", 1600 ), h = (int)opt.num( "--h", 900 );
    hiddenWindow( opt, 320, 240 );
    Renderer r;
    r.init( w, h, (int)opt.num( "--quality", 2 ) );
    r.m_peopleLineup = opt.has( "--lineup" );
    std::vector<Renderer::PodiumCar> cars;
    for ( size_t k = 0; k < g_data.m_carOrder.size() && cars.size() < 3; ++k )
    {
        const CarDef *d = g_data.car( g_data.m_carOrder[k] );
        if ( !d ) continue;
        Renderer::PodiumCar pc;
        pc.m_model = d->m_model;
        pc.m_paint = paintOf( (int)k );
        cars.push_back( pc );
    }
    // The podium's own clock: --time seconds into it (the figures move, the confetti falls).
    float seconds = opt.num( "--time", 2.0f );
    for ( int k = 0; k < (int)( seconds * 60 ); ++k ) r.podium( cars, Dt );
    Image img = LoadImageFromTexture( r.texture() );
    ImageFlipVertical( &img );
    std::error_code ec;
    fs::create_directories( fs::path( file ).parent_path(), ec );
    ExportImage( img, file.c_str() );
    UnloadImage( img );
    r.shutdown();
    CloseWindow();
    printf( "podium -> %s\n", file.c_str() );
    return 0;
}

}   // namespace grave
