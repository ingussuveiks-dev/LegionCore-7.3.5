#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

namespace
{
bool HasLoot(Loot& loot, LootPlayer& player, uint32 item)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    return std::any_of(response.Items.begin(), response.Items.end(),
        [item](auto const& row) { return row.Loot.ItemID == item; });
}

bool CanRollLoot(LootStore const& store, Creature& source, LootPlayer& player, uint32 supply)
{
    for (unsigned attempt = 0; attempt < 30; ++attempt)
    {
        Loot loot;
        loot.FillLoot(source.GetEntry(), store, &player, true, false, &source);
        if (HasLoot(loot, player, supply))
            return true;
    }
    return false;
}

class SupplyBobber : public GameObject
{
public:
    SupplyBobber(Map& map, Position const& position)
    {
        Require(Create(110000, 35591, &map, 1, position, G3D::Quat(0, 0, 0, 1), 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the original fishing bobber");
        SetLootState(GO_READY);
    }

    ~SupplyBobber()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

struct Catch
{
    bool Key = false;
    bool Fish = false;
};

Catch FishForKeys(SupplyBobber& bobber, LootPlayer& player)
{
    Loot loot;
    Catch result;
    for (unsigned attempt = 0; attempt < 4096; ++attempt)
    {
        bobber.getFishLoot(&loot, &player);
        result.Key |= HasLoot(loot, player, Keys);
        result.Fish |= HasLoot(loot, player, 6303);
        if (result.Key && result.Fish)
            break;
    }
    return result;
}

void CheckKeySources(Map& map)
{
    bool const baseline = std::getenv("LEGION_LOST_ISLES_KEYS_SOURCE_BASELINE");
    auto& brax = *Spawn(map, 36112, 190104);
    auto& scout = *Spawn(map, 36103, 190160);
    auto& pilot = *Spawn(map, 36129, 190178);
    auto& aircraft = *Spawn(map, 36127, 190105);
    LootPlayer player(KeepSession(map, "Lost Isles alternate keys"), map, 361410, brax.GetPosition());
    PrepareQuestVisitor(player);
    player.SetRewardedQuest(14237);
    player.SetRewardedQuest(ToTheCliffs);
    VisitMulgore(player, brax);

    // Sample the Lost Isles zone fishing loot on the coastal approach.
    SupplyBobber bobber(map, Position(850.f, 3356.f, 0.f));
    Require(bobber.GetZoneId() == 4720, "The original coastal fishing loot needs the Lost Isles zone");
    auto const inactive = FishForKeys(bobber, player);
    Require(inactive.Fish && inactive.Key == baseline, "Fishing must retain ordinary fish and enforce the expected key eligibility");
    for (auto* source : {&scout, &pilot})
        Require(!CanRollLoot(LootTemplates_Pickpocketing, *source, player, Keys), "Inactive pickpocket loot must omit the key");

    Accept(player, brax, GetToTheGyrochoppa);
    Require(player.IsActiveQuest(GetToTheGyrochoppa), "Brax must offer the actual key quest");
    auto const active = FishForKeys(bobber, player);
    Require(active.Key && active.Fish, "The active quest must retain zone fishing and its key");
    for (auto* source : {&scout, &pilot})
        Require(CanRollLoot(LootTemplates_Pickpocketing, *source, player, Keys), "Both original pocket sources must admit the key quest");

    LootMaterial(player, map, Pilot, 1);
    Require(player.GetQuestStatus(GetToTheGyrochoppa) == QUEST_STATUS_COMPLETE, "The valid key from the original pilot must complete the objective");
    if (!baseline)
    {
        auto const complete = FishForKeys(bobber, player);
        Require(complete.Fish && !complete.Key, "A complete key objective must leave the ordinary fishing catch available");
    }
    Abandon(player, GetToTheGyrochoppa);
    Require(player.GetItemCount(Keys) == unsigned(baseline), "Quest abandonment must match the verified disposition of the key");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL the key is fishable before acceptance and remains carried after abandonment" << std::endl;
        return;
    }
    VisitMulgore(player, brax);
    Accept(player, brax, GetToTheGyrochoppa);
    Require(player.GetQuestStatus(GetToTheGyrochoppa) == QUEST_STATUS_INCOMPLETE, "Reaccepting must start with an empty key objective");
    LootMaterial(player, map, {36103, 190160, Keys, 1}, 1);
    VisitMulgore(player, aircraft);
    Reward(player, aircraft, GetToTheGyrochoppa);
    Require(player.GetQuestRewardStatus(GetToTheGyrochoppa) && !player.GetItemCount(Keys), "The original aircraft must accept the key and reward the quest");
    auto const rewarded = FishForKeys(bobber, player);
    Require(rewarded.Fish && !rewarded.Key, "Fishing after the reward must retain ordinary fish without another key");
    std::cout << "PASS both key corpses, pocket pools, active and inactive fishing, abandonment and aircraft reward" << std::endl;
}

void CheckSupplySources()
{
    LoadKeysAndCola(true);
    for (uint32 item : {Keys})
    {
        auto const* data = sObjectMgr->GetItemTemplate(item);
        Require(data != nullptr, "The original supply item must load");
        std::cout << "POINT supply item=" << item << " max-count=" << data->GetMaxCount()
            << " stack=" << data->GetMaxStackSize() << " bonding=" << data->GetBonding() << std::endl;
    }
    Map coast(LostIsles, 396, 0, DIFFICULTY_NONE);
    CheckKeySources(coast);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSupplySources, false); }
