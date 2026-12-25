/**
 * @file Daily.cpp
 * @brief The race of the day (docs/DESIGN.md "Race of the day").
 * @author Rene Weller
 */
#include "Daily.h"

#include "Data.h"
#include "Track.h"
#include "Util.h"

#include <algorithm>
#include <chrono>

namespace grave
{

namespace
{

/** @return the days since 1970 of a date YYYYMMDD: consecutive days differ by one, whatever the month */
uint32_t dayNumber( uint32_t day )
{
    using namespace std::chrono;
    year_month_day d{ year( (int)( day / 10000 ) ), month( day / 100 % 100 ), std::chrono::day( day % 100 ) };
    if ( !d.ok() ) return day;
    return (uint32_t)sys_days( d ).time_since_epoch().count();
}

uint32_t mix( uint32_t v )
{
    v = ( v ^ ( v >> 16 ) ) * 0x45d9f3bu;
    v = ( v ^ ( v >> 16 ) ) * 0x45d9f3bu;
    return v ^ ( v >> 16 );
}

/** @return whether the rule means something at that place */
bool suits( TwistE t, const VenueDef &v )
{
    if ( t == TwistE::RAIN ) return !v.m_indoor && ( v.m_weather == "clear" || v.m_weather == "dust" );
    if ( t == TwistE::FOG ) return !v.m_indoor && v.m_weather != "fog";
    return true;
}

bool hasRamps( const std::string &track, bool reverse )
{
    const TrackDef          *td = g_data.track( track );
    std::vector<std::string> e, w;
    Track                    t;
    return td && t.build( *td, g_data.venue( td->m_venue ), reverse, false, e, w ) && !t.m_ramps.empty();
}

}   // namespace

DailyRace dailyRace( uint32_t day )
{
    DailyRace      d;
    const uint32_t n = dayNumber( day ), h = mix( n * 2654435761u + 77u );
    d.m_day = day;
    d.m_seed = h | 1u;
    // Every rule comes round within eleven days and never twice in a row; the places likewise.
    d.m_twist = (TwistE)( n * 4 % (uint32_t)TwistE::COUNT );
    std::vector<std::string> venues, cars;
    for ( const std::string &v : g_data.m_venueOrder )
        if ( v != "proving" ) venues.push_back( v );
    for ( const std::string &c : g_data.m_carOrder )
        if ( g_data.m_cars.at( c ).m_class < 6 ) cars.push_back( c );
    if ( venues.empty() || cars.empty() ) return d;
    d.m_car = cars[( h >> 5 ) % cars.size()];
    for ( size_t k = 0; k < venues.size(); ++k )
    {
        const std::string &name = venues[( n * 5 + k ) % venues.size()];
        const VenueDef    *v = g_data.venue( name );
        if ( !v || !suits( d.m_twist, *v ) ) continue;
        // The place's own tracks, and every third day one from the dice.
        std::vector<std::string> tracks;
        for ( const std::string &t : g_data.m_trackOrder )
        {
            const TrackDef &td = g_data.m_tracks.at( t );
            if ( td.m_venue == name && !td.m_arena && t.rfind( "test_", 0 ) != 0 && t.rfind( "rnd_", 0 ) != 0 && t.rfind( "own_", 0 ) != 0 && td.m_medals[0] <= 0 )
                tracks.push_back( t );
        }
        if ( n % 3 == 2 || tracks.empty() )
        {
            if ( std::string t = randomTrack( name, day ); !t.empty() ) tracks.assign( 1, t );
        }
        for ( size_t i = 0; i < tracks.size(); ++i )
        {
            const std::string &t = tracks[( ( h >> 9 ) + i ) % tracks.size()];
            const TrackDef    *td = g_data.track( t );
            bool               back = td->m_reverse && ( h >> 20 ) % 3 == 0;
            // Half the gravity is for tracks with something to jump off.
            if ( d.m_twist == TwistE::MOON && !hasRamps( t, back ) ) continue;
            d.m_track = t;
            d.m_venue = name;
            d.m_reverse = back;
            d.m_laps = std::clamp( td->m_laps, 2, 4 );
            return d;
        }
    }
    return d;
}

const char *twistName( TwistE t )
{
    switch ( t )
    {
    case TwistE::RAMS: return "Nur mit dem Kopf";
    case TwistE::CRATES: return "Volle Kisten";
    case TwistE::NITRO: return "Nitro vom Fass";
    case TwistE::SOAP: return "Schmierseife";
    case TwistE::RAIN: return "Dauerregen";
    case TwistE::FOG: return "Waschküche";
    case TwistE::MOON: return "Mondnacht";
    case TwistE::GLASS: return "Glashaus";
    case TwistE::FEUD: return "Alle gegen dich";
    case TwistE::ONE_CAR: return "Einheitssarg";
    case TwistE::GHOST: return "Allein mit dem Geist";
    default: return "";
    }
}

const char *twistRule( TwistE t )
{
    switch ( t )
    {
    case TwistE::RAMS: return "Waffen und Gerät bleiben im Depot. Dafür hat jeder eine Ramme, und Stöße tun mehr weh.";
    case TwistE::CRATES: return "Jeder startet mit allem, was das Lager hergibt.";
    case TwistE::NITRO: return "Alle paar Sekunden eine neue Flasche Nitro für jeden.";
    case TwistE::SOAP: return "Die Reifen halten heute nur halb so gern. Früh bremsen, weit ausholen.";
    case TwistE::RAIN: return "Es regnet ab der ersten Runde und hört nicht mehr auf.";
    case TwistE::FOG: return "Ab der ersten Runde zieht dichter Nebel auf.";
    case TwistE::MOON: return "Halbe Schwerkraft: Wer springt, der fliegt.";
    case TwistE::GLASS: return "Jeder Treffer zählt mehr als doppelt. Für alle.";
    case TwistE::FEUD: return "Alle anderen haben heute etwas gegen dich persönlich.";
    case TwistE::ONE_CAR: return "Alle fahren denselben Wagen. Jetzt zählt nur noch, wer fährt.";
    case TwistE::GHOST: return "Keine Gegner, keine Waffen, nur dein letzter Versuch.";
    default: return "";
    }
}

HouseRules dailyRules( TwistE t )
{
    HouseRules r;
    r.m_unarmed = t == TwistE::RAMS;
    r.m_nitro = t == TwistE::NITRO ? 7.0f : 0.0f;
    r.m_grip = t == TwistE::SOAP ? 0.7f : 1.0f;
    r.m_fall = t == TwistE::MOON ? 0.6f : 1.0f;
    r.m_hurt = t == TwistE::GLASS ? 2.3f : 1.0f;
    if ( t == TwistE::RAMS )
    {
        // Without guns the cars themselves have to do it: lighter knocks count, and all of them more.
        r.m_bump = 5.0f;
        r.m_soft = 2.5f;
        r.m_nitro = 12.0f;
    }
    return r;
}

void dailyWeather( TwistE t, Track &track )
{
    if ( t != TwistE::RAIN && t != TwistE::FOG ) return;
    track.m_weatherTo = t == TwistE::RAIN ? "rain" : "fog";
    track.m_weatherLap = 1;
    track.m_weatherDry = 0;
}

std::vector<CarSetup> dailyField( const DailyRace &d, CarSetup me )
{
    std::vector<CarSetup> field;
    const VenueDef       *v = g_data.venue( d.m_venue );
    me.m_car = d.m_car;
    me.m_engine = me.m_tires = me.m_armor = me.m_gunLv = 3;
    if ( d.m_twist != TwistE::GHOST )
    {
        // Five of those who race in the place's league, or in the ones next to it.
        std::vector<std::string> pool;
        for ( const std::string &r : g_data.m_rivalOrder )
        {
            const RivalDef &rd = g_data.m_rivals.at( r );
            if ( !rd.m_rookie && r != "mortimer_graves" && g_data.car( rd.m_car ) && v && std::abs( rd.m_league - v->m_league ) <= 1 ) pool.push_back( r );
        }
        Rng rng;
        rng.seed( d.m_seed );
        for ( int i = 0; i < 5 && !pool.empty(); ++i )
        {
            size_t          at = (size_t)rng.below( (int)pool.size() );
            const RivalDef &rd = g_data.m_rivals.at( pool[at] );
            CarSetup        s;
            s.m_rival = pool[at];
            s.m_driver = rd.m_name;
            s.m_car = d.m_twist == TwistE::ONE_CAR ? d.m_car : rd.m_car;
            s.m_paint = rd.m_paint;
            s.m_skill = rd.m_skill;
            s.m_aggression = rd.m_aggression;
            s.m_weapons = rd.m_weapons;
            s.m_likes = rd.m_likes;
            s.m_engine = s.m_tires = s.m_armor = s.m_gunLv = 3;
            pool.erase( pool.begin() + (std::ptrdiff_t)at );
            field.push_back( s );
        }
    }
    field.push_back( me );
    for ( CarSetup &s : field )
    {
        bool rival = !s.m_rival.empty();
        s.m_rear[(int)RearE::MINE] = 3;
        s.m_front[(int)FrontE::ROCKET] = 3;
        s.m_nitro = 3;
        if ( d.m_twist == TwistE::RAMS )
        {
            for ( int &g : s.m_rear ) g = 0;
            for ( int &g : s.m_front ) g = 0;
            s.m_ram = true;
            if ( rival ) s.m_aggression = std::max( s.m_aggression, 0.9f );
        }
        if ( d.m_twist == TwistE::CRATES )
        {
            s.m_rear[(int)RearE::MINE] = 8;
            s.m_rear[(int)RearE::SPIKES] = 4;
            s.m_rear[(int)RearE::OIL] = 5;
            s.m_rear[(int)RearE::SMOKE] = 3;
            s.m_rear[(int)RearE::COFFIN] = 4;
            s.m_front[(int)FrontE::ROCKET] = 10;
            s.m_front[(int)FrontE::HARPOON] = 5;
            s.m_front[(int)FrontE::WREATH] = 5;
        }
        if ( d.m_twist == TwistE::FEUD && rival )
        {
            s.m_grudge = 3;
            s.m_aggression = std::max( s.m_aggression, 0.85f );
        }
    }
    return field;
}

}   // namespace grave
