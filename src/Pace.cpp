/**
 * @file Pace.cpp
 * @brief See Pace.h. (No raylib here: windows.h and it do not get along.)
 * @author Rene Weller
 */
#include "Pace.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace grave
{

float PictureSize::share( int level )
{
    static const float s[Levels] = { 1.0f, 0.9f, 0.8f, 0.7f, 0.6f };
    return s[std::clamp( level, 0, Levels - 1 )];
}

void PictureSize::reset( int floor )
{
    *this = PictureSize();
    m_level = m_floor = std::clamp( floor, 0, Levels - 1 );
}

bool PictureSize::frame( float dt, float cardMs, float target )
{
    const float budget = 1.0f / std::clamp( target, 24.0f, 60.0f );   // beyond 60 a sharp picture is worth more
    m_since += dt;
    if ( dt > 0.25f ) return false;   // the game was away
    if ( m_rest > 0 )
    {
        --m_rest;
        return false;
    }
    // Late, and it was the card: its own clock says so. Only that counts: a card that slows down to save power needs
    // nearly the whole frame for anything (the Deck 15.6 of 16.7 ms), so its time alone says nothing about what it could do.
    float card = cardMs * 1e-3f;
    bool  late = dt > budget * 1.25f && ( cardMs < 0 || card > budget * 0.6f );
    m_late = ( m_late << 1 ) | ( late ? 1u : 0u );
    m_calm = late ? 0.0f : m_calm + dt;
    int n = 0;
    for ( uint32_t b = m_late & 0xFFFFFu; b; b &= b - 1 ) ++n;   // of the last twenty
    if ( n >= 3 && m_level < Levels - 1 )
    {
        if ( m_since < 4.0f ) m_wait = std::min( 120.0f, m_wait * 2.0f );   // the last step up was one too many
        ++m_level;
        m_late = 0;
        m_calm = 0.0f;
        m_rest = 8;
        return true;
    }
    if ( m_level > m_floor && m_calm > m_wait )
    {
        if ( m_since > 20.0f ) m_wait = 4.0f;   // the last one held
        --m_level;
        m_since = 0.0f;
        m_late = 0;
        m_calm = 0.0f;
        m_rest = 8;
        return true;
    }
    return false;
}

bool onBattery()
{
#ifdef _WIN32
    SYSTEM_POWER_STATUS s;
    return GetSystemPowerStatus( &s ) && s.ACLineStatus == 0;
#else
    std::error_code ec;
    bool            drains = false;
    for ( const auto &e : std::filesystem::directory_iterator( "/sys/class/power_supply", ec ) )
    {
        std::string what, now;
        std::ifstream( e.path() / "type" ) >> what;
        if ( what == "Mains" )
        {
            std::ifstream( e.path() / "online" ) >> now;
            if ( now == "1" ) return false;
        }
        if ( what == "Battery" )
        {
            std::ifstream( e.path() / "status" ) >> now;
            drains = drains || now == "Discharging";
        }
    }
    return drains;
#endif
}

}   // namespace grave
