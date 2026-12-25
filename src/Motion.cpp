/**
 * @file Motion.cpp
 * @brief Moving props: reading their groups and working out where they are.
 * @author Rene Weller
 */
#include "Motion.h"

#include "Util.h"

#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace grave
{

namespace
{

Vector3 vec( const std::string &s, Vector3 def )
{
    Vector3 v = def;
    return sscanf( s.c_str(), "%f,%f,%f", &v.x, &v.y, &v.z ) == 3 ? v : def;
}

MoveDef::Keys keys( const std::string &s, float scale )
{
    MoveDef::Keys     k;
    std::stringstream in( s );
    for ( std::string one; std::getline( in, one, ',' ); )
    {
        float t = 0, v = 0;
        if ( sscanf( one.c_str(), "%f:%f", &t, &v ) == 2 ) k.push_back( { t, v * scale } );
    }
    return k;
}

/** @return a time table's value (eased between its lines) */
float valueAt( const MoveDef::Keys &k, float t )
{
    if ( k.empty() ) return 0.0f;
    float end = k.back().first;
    if ( end > 0 ) t = std::fmod( t, end );
    for ( size_t i = 0; i + 1 < k.size(); ++i )
        if ( t < k[i + 1].first )
        {
            float u = clampf( ( t - k[i].first ) / std::max( 1e-3f, k[i + 1].first - k[i].first ), 0, 1 );
            return k[i].second + ( k[i + 1].second - k[i].second ) * u * u * ( 3 - 2 * u );
        }
    return k.back().second;
}

/** @return a table's value between its lines, straight (the path's run: its lines are close together) */
float straightAt( const MoveDef::Keys &k, float t )
{
    float end = k.back().first;
    if ( end > 0 ) t = std::fmod( t, end );
    for ( size_t i = 0; i + 1 < k.size(); ++i )
        if ( t < k[i + 1].first ) return k[i].second + ( k[i + 1].second - k[i].second ) * clampf( ( t - k[i].first ) / std::max( 1e-3f, k[i + 1].first - k[i].first ), 0, 1 );
    return k.back().second;
}

/** @return a point of the path and its direction @param[in] m the group @param[in] d metres along @param[out] dir */
Vector3 onPath( const MoveDef &m, float d, Vector3 &dir )
{
    float long_ = m.m_dist.back();
    if ( !m.m_open )
    {
        d = std::fmod( d, long_ );
        if ( d < 0 ) d += long_;
    }
    size_t i = (size_t)( std::upper_bound( m.m_dist.begin(), m.m_dist.end(), d ) - m.m_dist.begin() );
    i = std::clamp( i, (size_t)1, m.m_dist.size() - 1 );
    float   u = ( d - m.m_dist[i - 1] ) / std::max( 1e-3f, m.m_dist[i] - m.m_dist[i - 1] );
    size_t  n = m.m_path.size();
    Vector3 a = m.m_path[( i - 1 ) % n], b = m.m_path[i % n];
    // The direction turns from one corner's to the next one's, so a car does not jerk round.
    auto corner = [&]( size_t k ) {
        Vector3 p = m.m_path[m.m_open && k == 0 ? 0 : ( k + n - 1 ) % n], q = m.m_path[m.m_open && k + 1 >= n ? n - 1 : ( k + 1 ) % n];
        return Vector3Normalize( Vector3Subtract( q, p ) );
    };
    dir = Vector3Normalize( Vector3Lerp( corner( i - 1 ), corner( i % n == 0 && m.m_open ? n - 1 : i % n ), clampf( u, 0, 1 ) ) );
    return Vector3Lerp( a, b, clampf( u, 0, 1 ) );
}

}   // namespace

float MoveDef::loop() const
{
    float t = m_period;
    for ( const Keys *k : { &m_turn, &m_slide, &m_run } )
        if ( !k->empty() ) t = std::max( t, k->back().first );
    return t;
}

MoveDef readMove( const Line &l, const std::vector<MoveDef> &earlier, float scale, std::string &warning )
{
    MoveDef m;
    m.m_name = l.arg( 0 );
    if ( l.has( "on" ) )
    {
        for ( size_t k = 0; k < earlier.size(); ++k )
            if ( earlier[k].m_name == l.str( "on" ) ) m.m_on = (int)k;
        if ( m.m_on < 0 ) warning = "no group \"" + l.str( "on" ) + "\" before it";
    }
    std::string ax = l.str( "axis", "y" );
    m.m_axis = ax == "x" ? Vector3{ 1, 0, 0 } : ax == "z" ? Vector3{ 0, 0, 1 } : ax == "y" ? Vector3{ 0, 1, 0 } : Vector3Normalize( vec( ax, { 0, 1, 0 } ) );
    m.m_at = Vector3Scale( vec( l.str( "at" ), { 0, 0, 0 } ), scale );
    m.m_dir = Vector3Normalize( vec( l.str( "dir" ), { 0, 1, 0 } ) );
    m.m_speed = l.num( "speed", 0 );
    m.m_swing = l.num( "swing", 0 );
    m.m_nod = l.num( "nod", 0 ) * scale;
    m.m_period = l.num( "period", m.m_swing != 0 || m.m_nod != 0 ? 4.0f : 0.0f );
    m.m_phase = l.num( "phase", 0 );
    m.m_turn = keys( l.str( "turn" ), 1.0f );
    m.m_slide = keys( l.str( "slide" ), scale );
    m.m_run = keys( l.str( "run" ), 1.0f );
    m.m_open = l.integer( "open", 0 ) != 0;
    m.m_flat = l.integer( "flat", 0 ) != 0;
    m.m_cars = std::clamp( (int)l.num( "cars", 1 ), 1, 60 );
    m.m_gap = l.num( "gap", 2.0f ) * scale;
    m.m_v = l.num( "v", 4.0f ) * scale;
    m.m_fall = l.num( "fall", 0.0f );
    m.m_first = l.num( "first", 0.0f ) * scale;
    std::stringstream pts( l.str( "path" ) );
    for ( std::string one; std::getline( pts, one, ';' ); ) m.m_path.push_back( Vector3Scale( vec( one, { 0, 0, 0 } ), scale ) );
    if ( m.m_path.size() == 1 ) warning = "a path needs two points";
    if ( m.m_path.size() >= 2 )
    {
        // How far along each point lies, and when a car gets there (faster the lower it is).
        size_t n = m.m_path.size(), legs = m.m_open ? n - 1 : n;
        float  top = -1e9f, d = 0, t = 0;
        for ( const Vector3 &p : m.m_path ) top = std::max( top, p.y );
        m.m_dist = { 0 };
        m.m_when = { 0 };
        for ( size_t k = 0; k < legs; ++k )
        {
            Vector3 a = m.m_path[k], b = m.m_path[( k + 1 ) % n];
            float   far = Vector3Distance( a, b ), low = std::max( 0.0f, top - ( a.y + b.y ) * 0.5f );
            d += far;
            t += far / std::max( 0.1f, m.m_v + m.m_fall * std::sqrt( 19.6f * low ) );
            m.m_dist.push_back( d );
            m.m_when.push_back( t );
        }
    }
    std::stringstream show( l.str( "show" ) );
    for ( std::string one; std::getline( show, one, ',' ); )
    {
        float a = 0, b = 0;
        if ( sscanf( one.c_str(), "%f:%f", &a, &b ) == 2 ) m.m_show.push_back( { a, b } );
    }
    if ( !m.m_show.empty() && m.loop() <= 0 ) warning = "show= needs a time table or a period";
    return m;
}

void moveParts( const std::vector<MoveDef> &moves, float t, std::vector<std::vector<Matrix>> &out )
{
    out.assign( moves.size(), {} );
    for ( size_t k = 0; k < moves.size(); ++k )
    {
        const MoveDef &m = moves[k];
        const float    clock = t + m.m_phase * m.loop();   // the time tables' own clock
        if ( !m.m_show.empty() )
        {
            float at = std::fmod( clock, m.loop() );
            bool  here = false;
            for ( const auto &[a, b] : m.m_show ) here = here || ( at >= a && at < b );
            if ( !here ) continue;
        }
        float  wave = m.m_period > 0 ? std::sin( ( t / m.m_period + m.m_phase ) * 2 * Pi ) : 0.0f;
        float  angle = m.m_speed * t + m.m_swing * wave + valueAt( m.m_turn, clock );
        float  far = m.m_nod * wave + valueAt( m.m_slide, clock );
        Matrix own = MatrixMultiply( MatrixMultiply( MatrixTranslate( -m.m_at.x, -m.m_at.y, -m.m_at.z ), MatrixRotate( m.m_axis, std::fmod( angle, 360.0f ) * Deg ) ),
                                     MatrixTranslate( m.m_at.x + m.m_dir.x * far, m.m_at.y + m.m_dir.y * far, m.m_at.z + m.m_dir.z * far ) );
        std::vector<Matrix> mine;
        if ( m.m_path.size() < 2 )
            mine.push_back( own );
        else
        {
            float whole = m.m_dist.back(), lead;
            if ( !m.m_run.empty() ) lead = straightAt( m.m_run, clock ) * whole;
            else
            {
                float  at = std::fmod( t + m.m_phase * m.m_when.back(), m.m_when.back() );
                size_t i = std::clamp( (size_t)( std::upper_bound( m.m_when.begin(), m.m_when.end(), at ) - m.m_when.begin() ), (size_t)1, m.m_when.size() - 1 );
                lead = lerpf( m.m_dist[i - 1], m.m_dist[i], clampf( ( at - m.m_when[i - 1] ) / std::max( 1e-4f, m.m_when[i] - m.m_when[i - 1] ), 0, 1 ) );
            }
            for ( int c = 0; c < m.m_cars; ++c )
            {
                float d = lead + m.m_first - c * m.m_gap;
                if ( m.m_open )
                {
                    d = std::fmod( d, whole );
                    if ( d < 0 ) d += whole;
                }
                Vector3 dir, p = onPath( m, d, dir );
                Matrix  turn = MatrixRotateY( std::atan2( -dir.x, -dir.z ) );
                if ( !m.m_flat ) turn = MatrixMultiply( MatrixRotateX( std::asin( clampf( dir.y, -1, 1 ) ) ), turn );
                mine.push_back( MatrixMultiply( MatrixMultiply( own, turn ), MatrixTranslate( p.x, p.y, p.z ) ) );
            }
        }
        if ( m.m_on < 0 )
            out[k] = std::move( mine );
        else
            for ( const Matrix &up : out[(size_t)m.m_on] )
                for ( const Matrix &q : mine ) out[k].push_back( MatrixMultiply( q, up ) );
    }
}

VentSpot readVent( const Line &p, float scale )
{
    VentSpot    v;
    std::string kind = p.str( "kind", "smoke" );
    static const std::pair<const char *, VentSpot> kinds[] = {
        { "smoke", { VentSpot::SMOKE, {}, { 0, 2.0f, 0 }, 1.6f, 5.0f, 0.3f, { 62, 58, 54, 170 } } },
        { "steam", { VentSpot::STEAM, {}, { 0, 1.8f, 0 }, 1.8f, 5.0f, 0.3f, { 225, 230, 236, 110 } } },
        { "fire", { VentSpot::FIRE, {}, { 0, 1.6f, 0 }, 1.2f, 16.0f, 0.5f, { 255, 170, 70, 255 } } },
        { "spray", { VentSpot::SPRAY, {}, { 0, 7.0f, 0 }, 0.3f, 30.0f, 0.05f, { 200, 225, 255, 190 } } },
        { "wisp", { VentSpot::WISP, {}, { 0, 0.5f, 0 }, 0.7f, 3.0f, 1.2f, { 120, 255, 150, 150 } } },
        { "glow", { VentSpot::GLOW, {}, { 0, 0, 0 }, 9.0f, 0.0f, 0.0f, { 255, 190, 110, 255 } } },
        { "spark", { VentSpot::SPARK, {}, { 0, 3.0f, 0 }, 0.25f, 14.0f, 0.1f, { 255, 220, 140, 255 } } },
        { "bubble", { VentSpot::BUBBLE, {}, { 0, 1.2f, 0 }, 0.3f, 4.0f, 0.8f, { 190, 230, 200, 170 } } } };
    for ( const auto &[n, d] : kinds )
        if ( kind == n ) v = d;
    v.m_pos = Vector3Scale( { p.num( "x" ), p.num( "y" ), p.num( "z" ) }, scale );
    v.m_dir = Vector3Scale( vec( p.str( "dir" ), v.m_dir ), scale );
    v.m_r = p.num( "r", v.m_r ) * scale;
    v.m_rate = p.num( "rate", v.m_rate );
    v.m_wide = p.num( "wide", v.m_wide ) * scale;
    unsigned char a = v.m_color.a;
    v.m_color = p.color( "color", v.m_color );
    if ( p.has( "color" ) ) v.m_color.a = (unsigned char)( p.num( "alpha", a / 255.0f ) * 255.0f );
    std::stringstream when( p.str( "when" ) );   // when=from:to:every
    char              c;
    if ( p.has( "when" ) ) when >> v.m_from >> c >> v.m_to >> c >> v.m_every;
    return v;
}

}   // namespace grave
