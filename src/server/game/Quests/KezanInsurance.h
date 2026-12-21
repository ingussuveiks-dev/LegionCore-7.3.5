#ifndef KEZAN_INSURANCE_H
#define KEZAN_INSURANCE_H

#include "Define.h"
#include <array>

class Player;

namespace KezanInsurance
{
constexpr uint32 Map = 648, Zone = 4737, Quest = 14125, Properties = 942;
constexpr uint32 Panel = 201736, PanelSpawn = 63315, PanelSpell = 70253;
constexpr uint32 Gasbot = 37598, GasbotSummon = 70252;
constexpr uint32 GasbotMaster = 70254, GasStream = 70256, Burst = 70259, ReportFire = 70260, Fire = 70262;
constexpr uint32 GasbotFinished = 1;

struct Appliance
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Actor;
    uint32 Summon;
    uint32 Visual;
};

constexpr std::array<Appliance, 3> Appliances{{
    {201735, 63312, 37561, 70198, 70226},
    {201733, 63313, 37590, 70241, 70236},
    {201734, 63314, 37594, 70249, 70250}
}};

inline bool IsSceneActor(uint32 entry, uint32 spell)
{
    if (entry == Gasbot)
        return spell == GasbotSummon;
    for (Appliance const& appliance : Appliances)
        if (appliance.Actor == entry && appliance.Summon == spell)
            return true;
    return false;
}

bool Prepared(Player const& player);
bool HasGasbotReceipt(Player& player);
void RestoreLegacyProgress(Player& player);
}

#endif
