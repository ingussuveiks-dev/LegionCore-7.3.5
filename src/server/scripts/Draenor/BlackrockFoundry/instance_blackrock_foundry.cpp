#include "blackrock_foundry.h"
#include "FoundryQuestVault.h"
#include "GameObjectAI.h"

namespace
{
    struct IronMaiden
    {
        uint32 Entry;
        uint32 Spawn;
        ObjectGuid Guid;
        bool Defeated = false;
    };
}

struct go_foundry_shatari_vault final : GameObjectAI
{
    explicit go_foundry_shatari_vault(GameObject* object) : GameObjectAI(object) {}

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        Player const* player = viewer ? viewer->ToPlayer() : nullptr;
        return !FoundryQuestVault::IsVault(*go) || (player && FoundryQuestVault::CanSee(*go, *player));
    }

    bool GossipHello(Player* player, bool) override
    {
        return FoundryQuestVault::IsVault(*go) && (!player || !FoundryQuestVault::CanOpen(*go, *player));
    }
};

class instance_blackrock_foundry : public InstanceMapScript
{
public:
    instance_blackrock_foundry() : InstanceMapScript("instance_blackrock_foundry", 1205) {}

    struct instance_blackrock_foundry_InstanceMapScript : public InstanceScript
    {
        instance_blackrock_foundry_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        WorldLocation loc_res_pla;
        ObjectGuid QuestVault;
        std::array<IronMaiden, 3> IronMaidens{{
            {77231, 502372, {}},
            {77477, 502370, {}},
            {FoundryQuestVault::AdmiralGaran, 502369, {}}
        }};

        void Initialize() override
        {
            SetHeaders(DataHeader);
            SetBossNumber(MaxBossData);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            for (auto& maiden : IronMaidens)
                if (creature->GetEntry() == maiden.Entry && creature->GetDBTableGUIDLow() == maiden.Spawn)
                {
                    maiden.Guid = creature->GetGUID();
                    maiden.Defeated = false;
                    break;
                }
        }

        void OnGameObjectCreate(GameObject* gameObject) override
        {
            if (FoundryQuestVault::IsVault(*gameObject))
                QuestVault = gameObject->GetGUID();
        }

        void OnUnitDeath(Unit* unit) override
        {
            auto* creature = unit->ToCreature();
            if (!creature || FoundryQuestVault::HasVictory(*this))
                return;

            auto defeated = std::find_if(IronMaidens.begin(), IronMaidens.end(),
                [creature](IronMaiden const& maiden) { return maiden.Guid == creature->GetGUID(); });
            if (defeated == IronMaidens.end() || !creature->IsDamageEnoughForLootingAndReward() || !creature->GetLootRecipient())
                return;
            defeated->Defeated = true;

            for (auto& maiden : IronMaidens)
            {
                if (auto const* member = instance->GetCreature(maiden.Guid); member && member->IsAlive())
                    maiden.Defeated = false;
                if (!maiden.Defeated)
                    return;
            }

            CreditScriptedEncounter(FoundryQuestVault::AdmiralGaran, creature, nullptr);
            if (FoundryQuestVault::HasVictory(*this))
                if (auto* vault = instance->GetGameObject(QuestVault))
                    vault->UpdateObjectVisibility();
        }

        void SetData(uint32 type, uint32 data) override {}

        uint32 GetData(uint32 entry) const override
        {
            auto source = std::find_if(IronMaidens.begin(), IronMaidens.end(),
                [entry](IronMaiden const& maiden) { return maiden.Entry == entry; });
            if (source == IronMaidens.end())
                return 0;

            return std::all_of(IronMaidens.begin(), IronMaidens.end(), [this, entry](IronMaiden const& maiden) {
                if (maiden.Entry == entry)
                    return true;
                auto const* creature = instance->GetCreature(maiden.Guid);
                return maiden.Defeated && (!creature || !creature->IsAlive());
            });
        }

        ObjectGuid GetGuidData(uint32 type) const
        {
            return ObjectGuid::Empty;
        }

        WorldLocation* GetClosestGraveYard(float x, float y, float z) override
        {
            uint32 graveyardId = 4778;

            if (WorldSafeLocsEntry const* gy = sWorldSafeLocsStore.LookupEntry(graveyardId))
            {
                loc_res_pla.WorldRelocate(gy->MapID, gy->Loc.X, gy->Loc.Y, gy->Loc.Z);
            }

            return &loc_res_pla;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_blackrock_foundry_InstanceMapScript(map);
    }
};

void AddSC_instance_blackrock_foundry()
{
    new instance_blackrock_foundry();
    RegisterGameObjectAI(go_foundry_shatari_vault);
}
