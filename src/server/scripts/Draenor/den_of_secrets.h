#ifndef DRAENOR_DEN_OF_SECRETS_H
#define DRAENOR_DEN_OF_SECRETS_H

#include "EventObject.h"
#include "GameObjectAI.h"
#include "KhadgarTask.h"

namespace DenOfSecrets
{
constexpr uint32 MapId = 1116, Area = 7460, DiscoveryEvent = 2657, DiscoverySpawn = 400714;
constexpr uint32 DiscoverySpell = 180144, ShadowWarQuest = 37835;
constexpr uint32 OrbItem = 122155;
Position const Entry{1972.f, -1481.f, -2.72f};

bool IsInside(Player const& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && !player.IsSpectator() && !player.IsFlying() && !player.HasPendingTeleport() &&
        player.GetMap()->GetAreaId(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 0.5f) == Area;
}

bool CanDiscover(Player const& player)
{
    return player.GetQuestStatus(KhadgarTask::OrbQuest) == QUEST_STATUS_INCOMPLETE && player.GetQuestRewardStatus(KhadgarTask::PrisonerQuest) &&
        !player.GetQuestObjectiveData(KhadgarTask::OrbQuest, KhadgarTask::DenDiscovered) && player.GetExactDist(&Entry) <= 14.0f && IsInside(player);
}

class eventobject_den_of_secrets final : public EventObjectScript
{
public:
    eventobject_den_of_secrets() : EventObjectScript("eventobject_den_of_secrets") { }

    bool IsTriggerMeets(Player* player, EventObject* event) override
    {
        return event->GetEntry() == DiscoveryEvent && event->GetDBTableGUIDLow() == DiscoverySpawn && event->GetMapId() == MapId && CanDiscover(*player);
    }
};

class spell_den_of_secrets_discovery : public SpellScript
{
    PrepareSpellScript(spell_den_of_secrets_discovery);

    bool Validate(SpellInfo const* info) override
    {
        auto const* offer = info->GetEffect(EFFECT_0, DIFFICULTY_NONE);
        auto const* arrival = info->GetEffect(EFFECT_2, DIFFICULTY_NONE);
        return offer && offer->Effect == SPELL_EFFECT_QUEST_START && offer->MiscValue == ShadowWarQuest &&
            arrival && arrival->Effect == SPELL_EFFECT_KILL_CREDIT && arrival->MiscValue == KhadgarTask::DenDiscovered;
    }

    SpellCastResult CheckLocation()
    {
        auto const* player = GetCaster()->ToPlayer();
        return player && CanDiscover(*player) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_den_of_secrets_discovery::CheckLocation); }
};

struct go_den_of_secrets_orb final : GameObjectAI
{
    explicit go_den_of_secrets_orb(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override
    {
        if (!KhadgarTask::IsDenOrb(*go))
            return false;

        return !player || player->GetQuestStatus(KhadgarTask::OrbQuest) != QUEST_STATUS_INCOMPLETE ||
            !player->GetQuestRewardStatus(KhadgarTask::PrisonerQuest) ||
            !player->GetQuestObjectiveData(KhadgarTask::OrbQuest, KhadgarTask::DenDiscovered) ||
            player->HasItemCount(OrbItem, 1, true) || !IsInside(*player) || !go->IsWithinLOSInMap(player);
    }
};

void Register()
{
    new eventobject_den_of_secrets();
    RegisterSpellScript(spell_den_of_secrets_discovery);
    RegisterGameObjectAI(go_den_of_secrets_orb);
}
}

#endif
