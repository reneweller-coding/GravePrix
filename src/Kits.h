/**
 * @file Kits.h
 * @brief What a car shows of its upgrades: pipes and scoops, wide wheels under flared arches, plates, bars, a plough.
 *        The parts are measured to the car's own body and built by the Forge the first time somebody drives them.
 * @author Rene Weller
 */
#pragma once

#include "Data.h"
#include "Forge.h"

#include <string>

namespace grave
{

struct CarSetup;

/** @brief How far a car was rebuilt, each in stages 0 (as it left the factory) .. 3. */
struct KitLook
{
    int  m_engine = 0, m_tires = 0, m_armor = 0;
    bool m_ram = false;   ///< the ram plate (gear)

    /** @return whether there is anything to see (the wheels apart) */
    bool any() const { return m_engine || m_tires || m_armor || m_ram; }
};

/** @brief The groups of a kit: each comes off with the panel it sits on. */
enum class KitE : int
{
    FIX,      ///< pipes under the sills, arches, the roof: stays
    FRONT,    ///< the bar or the plough on the front bumper
    BONNET,   ///< scoops
    LEFT,     ///< the plates on the left door
    RIGHT,
    REAR,     ///< the plate on the tail
    COUNT
};

/** @return the panel (a bit of Car::m_panels) a group goes with, -1 none */
int kitPanel( KitE k );

/** @return what a car brought to a race looks like */
KitLook kitLook( const CarSetup &s );

/** @return the name of a group's model */
std::string kitName( const CarDef &d, const KitLook &look, KitE part );

/**
 * @brief Builds a group.
 * @param[in] d      the car
 * @param[in] m      its meshes (the wheels)
 * @param[in] box    half width, roof, half length, where the bonnet ends (Renderer::carBox)
 * @param[in] look   how far it was rebuilt
 * @param[in] part   the group
 * @return its model (no parts: nothing to see)
 */
ModelDef kitModel( const CarDef &d, const ModelMesh &m, const Vector4 &box, const KitLook &look, KitE part );

/** @brief A wheel of a tuned car: wider, its new width outwards. */
WheelSpot kitWheel( const WheelSpot &w, int tireLevel );

}   // namespace grave
