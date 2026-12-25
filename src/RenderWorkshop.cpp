/**
 * @file RenderWorkshop.cpp
 * @brief Lazarus' workshop behind the paddock and the garage (docs/DESIGN.md "The workshop"): the player's car on the
 *        lift as the last race left it, Lazarus and whoever is hired at work round it.
 * @author Rene Weller
 */
#include "Gpu.h"
#include "People.h"
#include "Render.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace grave
{

namespace
{

// The particles' textures (Render.cpp's list).
constexpr int TexSoft = 0, TexSmoke = 1, TexSpark = 2;
constexpr float LiftHeight = 0.52f;   ///< how high the wheels hang (metres)
constexpr float LampHeight = 2.92f;

/** @brief A thing standing in the room: its model, where, which way its front looks. */
struct Thing
{
    const char *m_model;
    Vector2     m_at;
    float       m_head;
    float       m_y;
    bool        m_throws;   ///< whether its shadow is worth drawing
};

const Thing Things[] = {
    { "shop_bench", { 3.3f, -3.36f }, 3.1416f, 0, true },     { "shop_trolley", { -2.95f, -0.75f }, 2.3f, 0, true },
    { "shop_shelf", { 4.36f, -1.15f }, -1.5708f, 0, true },   { "shop_hoist", { -4.7f, -1.6f }, 2.4f, 0, true },
    { "shop_bottles", { -1.55f, -3.3f }, 3.3f, 0, true },     { "tire_stack", { -6.4f, -2.7f }, 0.4f, 0, true },
    { "barrel_oil", { 1.35f, -3.3f }, 0.6f, 0, true },        { "barrel_oil", { 0.62f, -3.38f }, 2.1f, 0, true },
    { "coffin_stack", { -7.9f, -0.4f }, 1.2f, 0, true },      { "shop_lamp", { -1.35f, -0.2f }, 0, LampHeight, false },
    { "shop_lamp", { 0.72f, -0.2f }, 0, LampHeight, false },  { "shop_lamp", { -4.7f, -0.6f }, 0, LampHeight, false },
};

/** @brief Where somebody stands and what they do there. */
struct Spot
{
    Vector2     m_at;
    float       m_head;
    PersonAct   m_act;
    const char *m_hand;   ///< what is in their hand there (nullptr: what they carry anyway)
};

Matrix at( Vector2 p, float head, float y = 0.0f )
{
    return MatrixMultiply( MatrixRotateY( -head ), MatrixTranslate( p.x, y, p.y ) );
}

/** @return the way from one point to another as a heading */
float towards( Vector2 from, Vector2 to ) { return headingOf( sub( to, from ) ); }

}   // namespace

void Renderer::shopSpark()
{
    m_shopParts.swap( m_parts );
    for ( int side = -1; side <= 1; side += 2 )
        puff( { side * 1.0f, LiftHeight + 0.5f, 0.6f }, 24, 5.0f, 0.1f, { 255, 220, 130, 255 }, { 255, 90, 20, 0 }, 0.7f, TexSpark, true );
    m_shopParts.swap( m_parts );
    m_shopFlash = 1.0f;
}

void Renderer::workshop( World &w, const Shop &s, float dt )
{
    if ( w.m_cars.empty() ) return;
    m_timer.begin();
    dt = clampf( dt, 0.0f, 0.05f );
    m_time += dt;
    m_shopTime += dt;
    m_shopFlash = std::max( 0.0f, m_shopFlash - dt * 1.6f );
    // Its own sparks, dirt and sticker: the race behind the other menus keeps its own.
    m_shopParts.swap( m_parts );
    std::vector<Grime> grime;
    grime.swap( m_grime );
    int            sticker = m_stickerCar, coffin = m_roofCoffin;
    float          hurt = m_hurt, fade = m_fade, wet = m_wetRace, out = m_lightsOut;
    const VenueDef *venue = m_venue;
    m_stickerCar = m_roofCoffin = -1;
    m_hurt = m_fade = m_wetRace = m_lightsOut = 0.0f;
    m_venue = nullptr;

    // The car turns to where it is wanted, or on and on.
    Car &car = w.m_cars[0];
    if ( m_shopFresh ) m_shopYaw = s.m_yaw;
    if ( s.m_turn )
        m_shopYaw = wrapRad( m_shopYaw + dt * 0.45f );
    else
    {
        float d = wrapRad( s.m_yaw - m_shopYaw );
        m_shopYaw = wrapRad( m_shopYaw + clampf( d * 3.0f, -1.4f, 1.4f ) * dt );
    }
    car.m_pos = { 0, 0 };
    car.m_head = m_shopYaw;
    car.m_y = LiftHeight;
    Vector2 f = headingDir( m_shopYaw ), r = { -f.y, f.x };
    auto    byCar = [&]( float right, float back ) { return add( mul( r, right ), mul( f, -back ) ); };
    float   half = car.m_wid * 0.5f, axle = car.m_len * 0.3f;
    bool    still = !s.m_turn && std::fabs( wrapRad( s.m_yaw - m_shopYaw ) ) < 0.1f;

    // Who is there, where, at what.
    Spot spots[5];
    {
        Vector2 knee = byCar( -half - 0.6f, axle + 0.52f ), hood = byCar( half + 0.32f, -axle - 0.15f );
        bool    work = s.m_busy && still;
        spots[0] = work ? Spot{ hood, towards( hood, byCar( 0, -axle - 0.15f ) ), std::fmod( m_shopTime, 17.0f ) < 11.0f ? PersonAct::BENCH : PersonAct::FOLD, "" }
                        : Spot{ { -2.7f, -1.5f }, 0, PersonAct::FOLD, "" };
        spots[1] = work ? Spot{ knee, towards( knee, byCar( 0, axle ) ), PersonAct::WRENCH, nullptr } : Spot{ { 2.42f, 1.3f }, 0, PersonAct::HOLD, nullptr };
        if ( !work )
            for ( int k = 0; k < 2; ++k ) spots[k].m_head = towards( spots[k].m_at, { 0, 0 } );
        spots[2] = { { -2.95f, -3.05f }, 2.7f, PersonAct::PHONE, "hold_phone" };
        spots[3] = { { 2.85f, -1.15f }, -2.7f, PersonAct::HOLD, nullptr };
        spots[4] = { { 3.0f, -2.45f }, -2.9f, PersonAct::HOLD, nullptr };
        if ( s.m_who[2] == "crew_pia" ) spots[2] = { { -2.95f, -2.8f }, 2.7f, PersonAct::HOLD, nullptr };
        if ( s.m_who[2] == "crew_perpetua" ) spots[2] = { { -2.95f, -2.8f }, 2.6f, PersonAct::FOLD, "" };
        if ( s.m_who[4] == "crew_val" ) spots[4].m_act = std::fmod( m_shopTime, 13.0f ) < 7.0f ? PersonAct::TALK : PersonAct::IDLE;
        if ( s.m_who[4] == "crew_bart" ) spots[4] = { { 2.7f, -2.72f }, 0.15f, PersonAct::BENCH, "" };
    }
    if ( s.m_near >= 0 && s.m_near < 5 && s.m_act >= 0 ) spots[s.m_near] = { { 0, 0 }, 2.6f, (PersonAct)s.m_act, (PersonAct)s.m_act == PersonAct::PHONE ? "hold_phone" : (PersonAct)s.m_act == PersonAct::FOLD ? "" : nullptr };
    float t = std::floor( m_shopTime * 30.0f ) / 30.0f;
    for ( int k = 0; k < 5; ++k )
    {
        ShopHand &h = m_shopHands[k];
        if ( m_shopFresh || h.m_who != s.m_who[k] ) h = { s.m_who[k], spots[k].m_at, spots[k].m_head, 0.0f };
        // On foot from one place to the next, round the car's nose rather than through it.
        Vector2 way = sub( spots[k].m_at, h.m_at );
        float   far = len( way );
        h.m_walk = far > 0.06f ? std::min( 1.0f, h.m_walk + dt * 5.0f ) : 0.0f;
        if ( far > 0.06f )
        {
            Vector2 dir = mul( way, 1.0f / far );
            if ( float c = len( h.m_at ); c < 2.5f && s.m_turn && c > 0.1f ) dir = add( dir, mul( h.m_at, 1.2f / c ) );   // out of its way first
            float l = std::max( 0.01f, len( dir ) );
            h.m_at = add( h.m_at, mul( dir, std::min( far, 1.35f * dt ) / l ) );
            h.m_head += wrapRad( headingOf( dir ) - h.m_head ) * std::min( 1.0f, dt * 9.0f );
        }
        else
            h.m_head += wrapRad( spots[k].m_head - h.m_head ) * std::min( 1.0f, dt * 7.0f );
    }
    m_shopFresh = false;

    // Sparks from Gertie's torch, a thread of smoke from under a battered bonnet.
    float hurtCar = 1.0f - clampf( s.m_health, 0.0f, 1.0f ), weld = 0.0f;
    Vector3 seam = { 0, 0, 0 };
    if ( m_shopHands[1].m_who == "crew_gertie" && spots[1].m_act == PersonAct::WRENCH && m_shopHands[1].m_walk <= 0 )
    {
        Vector2 q = byCar( -half - 0.12f, axle - 0.1f );
        seam = { q.x, LiftHeight + 0.36f, q.y };
        // On for a few seconds, off for a few.
        if ( std::fmod( m_shopTime, 6.5f ) < 4.2f ) weld = 0.6f + 0.4f * std::sin( m_shopTime * 47.0f ) * std::sin( m_shopTime * 31.0f + 1.0f );
        for ( float n = weld > 0 ? dt * 70.0f : 0.0f; n > 0 && m_rng.chance( std::min( 1.0f, n ) ); n -= 1.0f )
        {
            Particle p;
            p.m_pos = seam;
            Vector2 away = mul( r, -m_rng.range( 0.4f, 2.6f ) );
            p.m_vel = { away.x + m_rng.range( -1.0f, 1.0f ), m_rng.range( 0.2f, 2.4f ), away.y + m_rng.range( -1.0f, 1.0f ) };
            p.m_size0 = m_rng.range( 0.03f, 0.07f );
            p.m_size1 = 0.01f;
            p.m_c0 = { 255, 226, 150, 255 };
            p.m_c1 = { 255, 90, 20, 0 };
            p.m_life = m_rng.range( 0.3f, 0.9f );
            p.m_tex = TexSpark;
            p.m_rise = -7.0f;
            p.m_drag = 0.6f;
            p.m_boost = 3.0f;
            spawn( p );
        }
    }
    if ( hurtCar > 0.45f && m_rng.chance( dt * 9.0f * hurtCar ) )
    {
        Vector2 q = byCar( m_rng.range( -0.3f, 0.3f ), -car.m_len * 0.34f );
        puff( { q.x, LiftHeight + 0.95f, q.y }, 1, 0.12f, 0.24f, { 70, 68, 66, (unsigned char)( 60 + 90 * hurtCar ) }, { 96, 94, 92, 0 }, 2.6f, TexSmoke, false );
    }
    for ( Particle &p : m_parts )
    {
        p.m_age += dt;
        p.m_vel = Vector3Scale( p.m_vel, std::max( 0.0f, 1.0f - p.m_drag * dt ) );
        p.m_vel.y += p.m_rise * dt;
        p.m_pos = Vector3Add( p.m_pos, Vector3Scale( p.m_vel, dt ) );
        p.m_rot += p.m_spin * dt;
        if ( p.m_pos.y < 0.02f && p.m_tex == TexSpark ) p.m_pos.y = 0.02f, p.m_vel = { p.m_vel.x * 0.5f, -p.m_vel.y * 0.35f, p.m_vel.z * 0.5f };
    }
    m_parts.erase( std::remove_if( m_parts.begin(), m_parts.end(), []( const Particle &p ) { return p.m_age >= p.m_life; } ), m_parts.end() );

    // The light: the lamps over the lift and the bench, the evening through the window, the neon sign, the torch.
    m_dark = false;
    m_night = 0.0f;
    m_sunDir = Vector3Normalize( { 0.22f, -0.9f, -0.34f } );
    m_frameLights.clear();
    m_frameColors.clear();
    m_spotPos.clear();
    m_spotDir.clear();
    m_spotCol.clear();
    for ( float &on : m_lampOn ) on = 0.0f;
    m_fireLight = -1;
    m_waveNow.clear();
    m_heatNow.clear();
    float tube = std::fmod( m_shopTime, 11.0f ) < 0.4f && std::sin( m_shopTime * 70.0f ) > 0 ? 0.35f : 1.0f;   // the sign's bad contact
    for ( const Thing &q : Things )
        if ( std::string( q.m_model ) == "shop_lamp" )
        {
            // The cone under a shade, and a little of it all round.
            m_spotPos.push_back( { q.m_at.x, LampHeight, q.m_at.y, 7.5f } );
            m_spotDir.push_back( { 0, -1, 0, std::cos( 1.02f ) } );
            m_spotCol.push_back( { 1.0f, 0.86f, 0.64f, 0.95f } );
            addLight( { q.m_at.x, LampHeight - 0.3f, q.m_at.y + 0.4f }, { 255, 222, 170, 255 }, 5.0f, 0.55f );
        }
    addLight( { 3.05f, 1.32f, -3.2f }, { 255, 210, 140, 255 }, 2.6f, 1.8f );
    addLight( { 3.27f, 2.9f, -3.2f }, { 255, 60, 44, 255 }, 3.6f, 1.6f * tube );
    addLight( { -0.2f, 2.7f, -3.1f }, { 240, 150, 110, 255 }, 3.4f, 0.8f );
    if ( weld > 0 ) addLight( seam, { 170, 210, 255, 255 }, 5.0f, 5.0f * weld );
    if ( m_shopFlash > 0 ) addLight( { 0, 1.6f, 1.4f }, { 255, 210, 140, 255 }, 7.0f, 4.0f * m_shopFlash );
    if ( !car.m_def->m_model.empty() ) livery( 0, *car.m_def, car.m_setup.m_paint, std::max( 0, car.m_setup.m_paint.m_tally ), false );

    // The things in it, for its shadows and for the picture.
    auto scene = [&]( bool shadow ) {
        if ( !shadow ) figureThing( "shop_room", MatrixIdentity(), false );
        if ( s.m_near >= 0 && s.m_near < 5 )
        {
            const ShopHand &h = m_shopHands[s.m_near];
            figure( 3000 + s.m_near, h.m_who, spots[s.m_near].m_act, t, 0.3f, at( h.m_at, h.m_head ), shadow, spots[s.m_near].m_hand );
            return;
        }
        figureThing( "shop_lift", MatrixIdentity(), shadow );
        figureThing( "shop_lift_top", at( { 0, 0 }, m_shopYaw, LiftHeight + 0.17f ), shadow );
        for ( const Thing &q : Things )
            if ( q.m_throws || !shadow ) figureThing( q.m_model, at( q.m_at, q.m_head, q.m_y ), shadow );
        if ( !m_shopHands[3].m_who.empty() ) figureThing( "shop_goods", at( { 3.42f, -0.35f }, -2.75f ), shadow );
        if ( m_shopHands[4].m_who == "crew_ruth" )
        {
            // Her dog.
            Matrix body = MatrixMultiply( MatrixScale( 0.62f, 0.62f, 0.62f ), at( { 3.5f, -1.75f }, -2.2f, 0.0f ) );
            figureThing( "dog_body", body, shadow );
            for ( int k = 0; k < 4; ++k )
                figureThing( "dog_leg", MatrixMultiply( MatrixTranslate( ( k & 1 ? -0.1f : 0.1f ) * 1.35f, 0.42f * 1.35f, ( k < 2 ? -0.28f : 0.28f ) * 1.35f ), body ), shadow );
        }
        for ( int k = 0; k < 5; ++k )
        {
            const ShopHand &h = m_shopHands[k];
            if ( h.m_who.empty() ) continue;
            bool walks = h.m_walk > 0;
            figure( 3000 + k, h.m_who, walks ? PersonAct::WALK : spots[k].m_act, t, 0.17f * k + 0.05f, at( h.m_at, h.m_head ), shadow, walks ? nullptr : spots[k].m_hand );
        }
        drawCar( w, 0, shadow );
    };
    // The shadows: the lamps hang close, so they are drawn as if the light came from one side.
    Camera3D lc = {};
    lc.position = Vector3Scale( m_sunDir, -14.0f );
    lc.target = { 0, 0, 0 };
    lc.up = { 0, 1, 0 };
    lc.fovy = 10.5f;
    lc.projection = CAMERA_ORTHOGRAPHIC;
    BeginTextureMode( m_shadow );
    rlViewport( 0, 0, m_shadowSize, m_shadowSize );
    ClearBackground( WHITE );
    rlSetClipPlanes( 1.0, 40.0 );
    BeginMode3D( lc );
    m_lightVP = MatrixMultiply( rlGetMatrixModelview(), rlGetMatrixProjection() );
    sight().off();
    rlDisableBackfaceCulling();
    scene( true );
    EndMode3D();
    EndTextureMode();

    m_view.m_focus = { 0, 0 };
    m_view.m_height = 9.0f;
    m_cam.target = { -1.62f, 1.06f, 0 };
    m_cam.position = { -1.62f, 2.4f, 10.6f };
    m_cam.up = { 0, 1, 0 };
    m_cam.fovy = 29.0f;
    if ( s.m_near >= 0 && s.m_near < 5 )
    {
        // Somebody from close by (the pictures' tests).
        const ShopHand &h = m_shopHands[s.m_near];
        Vector2         d = headingDir( h.m_head + 0.45f );
        m_cam.target = { h.m_at.x, 1.3f, h.m_at.y };
        m_cam.position = { h.m_at.x + d.x * 2.6f, 1.65f, h.m_at.y + d.y * 2.6f };
        m_cam.fovy = 27.0f;
    }
    BeginTextureMode( m_hdr );
    smoothBegin( m_smooth );
    ClearBackground( { 12, 11, 12, 255 } );
    rlSetClipPlanes( 0.5, 60.0 );
    BeginMode3D( m_cam );
    setLookUniforms();
    indoors( { 0.17f, 0.162f, 0.175f }, { 0.85f, 0.76f, 0.62f } );
    rlActiveTextureSlot( 9 );
    rlEnableTexture( m_lampMap.depth.id );
    rlActiveTextureSlot( 10 );
    rlEnableTexture( m_shadow.depth.id );
    rlActiveTextureSlot( 0 );
    rlDisableBackfaceCulling();
    scene( false );
    drawParticles();
    rlEnableBackfaceCulling();
    EndMode3D();
    rlSetClipPlanes( RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR );
    smoothEnd( m_smooth, m_hdr.id );
    EndTextureMode();
    Grade grade = m_grade;
    m_grade = Grade();
    m_tiltNow = false;
    post();
    // Everything back to the race behind the other menus.
    m_grade = grade;
    m_venue = venue;
    m_stickerCar = sticker, m_roofCoffin = coffin;
    m_hurt = hurt, m_fade = fade, m_wetRace = wet, m_lightsOut = out;
    grime.swap( m_grime );
    m_shopParts.swap( m_parts );
    m_timer.end();
}

}   // namespace grave
