/**
 * @file Daily.h
 * @brief The race of the day: the date alone decides the track, the car, the rivals and a house rule, so it needs no net.
 * @author Rene Weller
 */
#pragma once
#include "Sim.h"

#include <cstdint>
#include <string>
#include <vector>

namespace grave
{

/** @brief The house rules a day can have. */
enum class TwistE : int { RAMS, CRATES, NITRO, SOAP, RAIN, FOG, MOON, GLASS, FEUD, ONE_CAR, GHOST, COUNT };

/** @brief What a date stands for. */
struct DailyRace
{
    uint32_t    m_day = 0;   ///< YYYYMMDD
    std::string m_track, m_venue, m_car;
    bool        m_reverse = false;
    TwistE      m_twist = TwistE::RAMS;
    int         m_laps = 3;
    uint32_t    m_seed = 1;  ///< the race's own dice
    ModeE       mode() const { return m_twist == TwistE::GHOST ? ModeE::TRIAL : ModeE::RACE; }
};

/** @return the race of a date (YYYYMMDD); its track may be a new random one */
DailyRace dailyRace( uint32_t day );
/** @return the rule's name and what it means (the texts' keys) */
const char *twistName( TwistE t );
const char *twistRule( TwistE t );
/** @return the grid: the day's rivals and, last, "me" in the day's car, all fitted out for the rule */
std::vector<CarSetup> dailyField( const DailyRace &d, CarSetup me );
/** @return what the rule changes in the race itself */
HouseRules dailyRules( TwistE t );
/** @brief The rule's weather, on the track as built. */
void dailyWeather( TwistE t, Track &track );

}   // namespace grave
