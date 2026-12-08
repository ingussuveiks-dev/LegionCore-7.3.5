#ifndef LEGION_HERBALISM_OFFERING_H
#define LEGION_HERBALISM_OFFERING_H

#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "Map.h"
#include "Player.h"

struct HerbalismOffering
{
    uint32 Quest;
    uint32 Item;
    uint32 Stone;
    uint64 Spawn;
    uint32 Menu;
    uint32 Option;
    uint32 Boss;
    Position Arrival;
    TempSummonType SummonType;
    uint32 SummonLifetime = 60000;
};

class HerbalismOfferingAI : public GameObjectAI
{
public:
    HerbalismOfferingAI(GameObject* object, HerbalismOffering const& offering)
        : GameObjectAI(object), _offering(offering) { }

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        constexpr uint32 RequiredHerbs = 20;
        if (menu != _offering.Menu || option != _offering.Option || go->GetEntry() != _offering.Stone ||
            go->GetDBTableGUIDLow() != _offering.Spawn || go->GetMapId() != 1220 ||
            !player->IsAlive() || player->GetQuestStatus(_offering.Quest) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(_offering.Item, RequiredHerbs, false) || !go->isSpawned() ||
            !player->canSeeOrDetect(go) || !player->IsWithinLOSInMap(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()))
            return false;

        GossipMenu const& shown = player->PlayerTalkClass->GetGossipMenu();
        if (shown.GetMenuId() != menu || !shown.GetItem(option))
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->SendCloseGossip();
        if (Creature* existing = go->GetMap()->GetCreature(_summon))
            if (existing->IsAlive())
                return true;

        // The encounter is shared. Let the original creature and group kill rules award credit.
        if (go->FindNearestCreature(_offering.Boss, 70.0f))
            return true;

        if (Creature* summon = go->SummonCreature(_offering.Boss, _offering.Arrival, _offering.SummonType, _offering.SummonLifetime))
        {
            _summon = summon->GetGUID();
            player->DestroyItemCount(_offering.Item, RequiredHerbs, true);
        }
        return true;
    }

private:
    HerbalismOffering const& _offering;
    ObjectGuid _summon;
};

#endif
