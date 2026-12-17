#include "GameObjectAI.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"

namespace
{
constexpr uint32 QuestId = 30277;
constexpr uint32 MapId = 870;
constexpr uint32 VaultArea = 6503;
constexpr uint32 SpiritWallCredit = 65286;
constexpr uint32 SpiritWall = 214473;
constexpr uint32 Artifact = 214394;
constexpr uint32 ArtifactItem = 87790;
constexpr uint32 SwitchSpawn = 97135;
constexpr float VaultRange = 80.0f;
Position const WallPosition{1772.67f, 1964.33f, 240.349f, 1.18791f};
Position const ArtifactPosition{1770.61f, 1958.77f, 242.026f, 0.0f};

bool NeedsWall(Player const& player)
{
    return player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(QuestId, SpiritWallCredit);
}

bool NeedsArtifact(Player const& player)
{
    return player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(QuestId, SpiritWallCredit) && player.HasQuestForItem(ArtifactItem);
}

bool CanInteract(Player& player, GameObject const& object)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.IsInMap(&object) && player.InSamePhase(&object) && object.isSpawned() &&
        object.CanTargetQuestObject(&player) && object.IsWithinDistInMap(&player, object.GetInteractionDistance()) &&
        player.IsWithinLOSInMap(&object);
}

struct go_crumbling_hall_switch : GameObjectAI
{
    explicit go_crumbling_hall_switch(GameObject* object) : GameObjectAI(object) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer->ToPlayer();
        return player && NeedsWall(*player);
    }

    bool GossipUse(Player*) override { return true; }

    bool GossipHello(Player* player, bool openingCompleted) override
    {
        if (!openingCompleted || !IsFinalSwitch() || !CanInteract(*player, *go) || !NeedsWall(*player))
            return true;

        auto const guid = player->GetGUID();
        Reconcile(*player);
        auto const found = _objects.find(guid);
        if (found == _objects.end() || found->second.Entry != SpiritWall)
            return true;

        player->KilledMonsterCredit(SpiritWallCredit);
        Reconcile(*player);
        player->UpdateVisibilityOf(go);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!IsFinalSwitch())
            return;
        if (_updateTimer > diff)
        {
            _updateTimer -= diff;
            return;
        }
        _updateTimer = 500;

        for (auto object = _objects.begin(); object != _objects.end();)
        {
            auto* player = ObjectAccessor::GetPlayer(*go, object->first);
            if (player && InVault(*player))
            {
                ++object;
                continue;
            }
            RemoveObject(object->second.Guid);
            object = _objects.erase(object);
        }

        std::list<Player*> nearby;
        go->GetPlayerListInGrid(nearby, VaultRange);
        for (auto* player : nearby)
            if (InVault(*player))
                Reconcile(*player);
    }

private:
    struct VaultObject
    {
        uint32 Entry;
        ObjectGuid Guid;
    };

    bool IsFinalSwitch() const { return go->GetMapId() == MapId && go->GetDBTableGUIDLow() == SwitchSpawn; }

    bool InVault(Player const& player) const
    {
        return player.IsInMap(go) && player.GetAreaId() == VaultArea && player.InSamePhase(go) &&
            player.IsWithinDistInMap(go, VaultRange) && !player.IsSpectator();
    }

    void RemoveObject(ObjectGuid guid) const
    {
        if (auto* object = go->GetMap()->GetGameObject(guid); object && object->isSpawned())
            object->Delete();
    }

    void Reconcile(Player& player)
    {
        uint32 entry = 0;
        if (NeedsWall(player))
            entry = SpiritWall;
        else if (NeedsArtifact(player))
            entry = Artifact;
        auto found = _objects.find(player.GetGUID());
        if (found != _objects.end())
        {
            auto* object = go->GetMap()->GetGameObject(found->second.Guid);
            if (entry == found->second.Entry && object && object->isSpawned() && !object->IsQuestObjectExpired() &&
                object->getLootState() != GO_JUST_DEACTIVATED && object->InSamePhase(&player))
                return;

            RemoveObject(found->second.Guid);
            _objects.erase(found);
        }

        if (!entry || !InVault(player))
            return;

        auto object = std::make_unique<GameObject>();
        auto* map = go->GetMap();
        Position const& position = entry == SpiritWall ? WallPosition : ArtifactPosition;
        float const halfTurn = position.GetOrientation() * 0.5f;
        map->LoadGrid(position.GetPositionX(), position.GetPositionY());
        if (!object->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, map,
                player.GetPhaseMask(), position, G3D::Quat(0, 0, std::sin(halfTurn), std::cos(halfTurn)), 255, GO_STATE_READY))
            return;

        object->SetPhaseId(player.GetPhases(), false);
        object->SetRespawnTime(0);
        player.BindQuestObject(QuestId, object.get());
        // A newly published relic can be opened before its first world update.
        if (entry == Artifact)
            object->SetLootState(GO_READY);
        if (!object->HasQuestObjectScope() || (entry == SpiritWall && !object->EnableQuestScopedCollision()) ||
            !map->AddToMap(object.get()))
        {
            object->CleanupsBeforeDelete();
            return;
        }

        player.AddGameObject(object.get());
        _objects.emplace(player.GetGUID(), VaultObject{entry, object->GetGUID()});
        object.release();
    }

    uint32 _updateTimer = 0;
    std::unordered_map<ObjectGuid, VaultObject> _objects;
};

struct go_crumbling_hall_artifact : GameObjectAI
{
    explicit go_crumbling_hall_artifact(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player*) override { return true; }

    bool GossipHello(Player* player, bool openingCompleted) override
    {
        return !openingCompleted || go->GetMapId() != MapId || go->GetOwnerGUID() != player->GetGUID() ||
            !CanInteract(*player, *go) || !NeedsArtifact(*player);
    }
};
}

void AddSC_crumbling_hall()
{
    RegisterGameObjectAI(go_crumbling_hall_switch);
    RegisterGameObjectAI(go_crumbling_hall_artifact);
}
