#ifndef ELEMENTAL_POWER_EXTRACTION_H
#define ELEMENTAL_POWER_EXTRACTION_H

#include "Creature.h"
#include "GameObject.h"
#include "Group.h"
#include "Player.h"
#include <algorithm>
#include <map>

namespace ElementalPowerExtraction
{
constexpr uint32 MapId = 530;
constexpr uint32 ZoneId = 3523;
constexpr uint32 Quest = 10226;
constexpr uint32 Extractor = 28547;
constexpr uint32 Power = 28548;
constexpr uint32 Extract = 34520;
constexpr uint32 SummonChest = 34525;
constexpr uint32 ChestEntry = 183933;

inline bool IsElemental(Creature const& creature)
{
    return creature.GetMapId() == MapId && creature.GetZoneId() == ZoneId &&
        (creature.GetEntry() == 18865 || creature.GetEntry() == 18881);
}

inline bool IsChest(GameObject const& object)
{
    return object.GetMapId() == MapId && object.GetEntry() == ChestEntry;
}

inline bool NeedsPower(Player const& player)
{
    return player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(Power);
}

inline bool CanPublish(Creature const& corpse, Player const& marker)
{
    if (!IsElemental(corpse) || corpse.IsAlive() || !corpse.IsInKillingProcess() || corpse.GetGameObject(SummonChest) ||
        !NeedsPower(marker) || !marker.IsInMap(&corpse) || !marker.InSamePhase(&corpse) || !marker.IsAtGroupRewardDistance(&corpse))
        return false;

    return corpse.GetLootRecipient() == &marker ||
        (marker.GetGroup() && corpse.GetLootRecipientGroup() == marker.GetGroup());
}

class Chest final : public GameObject
{
public:
    Chest(Player& marker, Creature const& corpse)
    {
        Admit(marker, corpse);
        if (Group* party = marker.GetGroup(); party && party == corpse.GetLootRecipientGroup())
            for (GroupReference* member = party->GetFirstMember(); member; member = member->next())
                if (Player* player = member->getSource())
                    Admit(*player, corpse);
    }

    bool CanLoot(Player& player) const
    {
        if (!player.IsAlive() || player.IsSpectator() || !player.IsInMap(this) || !player.InSamePhase(this) ||
            !NeedsPower(player) || !IsLootAllowedFor(&player))
            return false;

        auto const found = _attempts.find(player.GetGUID());
        if (found == _attempts.end())
            return false;
        auto const attempt = found->second.lock();
        return attempt && !attempt->load(std::memory_order_acquire) && attempt == player.GetQuestCancellationReceipt(Quest);
    }

    GuidSet Looters() const
    {
        GuidSet result;
        for (auto const& [guid, receipt] : _attempts)
            if (auto attempt = receipt.lock(); attempt && !attempt->load(std::memory_order_acquire))
                result.insert(guid);
        return result;
    }

    void Update(uint32 diff) override
    {
        if (std::none_of(_attempts.begin(), _attempts.end(), [](auto const& entry)
        {
            auto attempt = entry.second.lock();
            return attempt && !attempt->load(std::memory_order_acquire);
        }))
            SetLootState(GO_JUST_DEACTIVATED);
        GameObject::Update(diff);
    }

private:
    void Admit(Player& player, Creature const& corpse)
    {
        if (NeedsPower(player) && player.IsInMap(&corpse) && player.InSamePhase(&corpse) && player.IsAtGroupRewardDistance(&corpse))
            if (auto attempt = player.GetQuestCancellationReceipt(Quest))
                _attempts.emplace(player.GetGUID(), attempt);
    }

    std::map<ObjectGuid, std::weak_ptr<QuestCancellationReceipt const>> _attempts;
};

inline Chest const* GetChest(GameObject const& object)
{
    return IsChest(object) && object.GetSpellId() == SummonChest ? dynamic_cast<Chest const*>(&object) : nullptr;
}
}

#endif
