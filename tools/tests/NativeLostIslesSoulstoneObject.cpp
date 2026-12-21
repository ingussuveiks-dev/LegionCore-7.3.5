#define LOST_ISLES_SOULSTONE_SUPPORT_ONLY
#include "NativeLostIslesSoulstone.cpp"
#undef LOST_ISLES_SOULSTONE_SUPPORT_ONLY

namespace
{
constexpr uint32 SummonSoulstoneChest = 73703;

std::list<GameObject*> FindMineChests(Creature& boss)
{
    std::list<GameObject*> objects;
    boss.GetGameObjectListWithEntryInGrid(objects, SoulstoneChest, 22.f);
    objects.remove_if([](GameObject const* object) { return !object->IsInWorld(); });
    return objects;
}

GameObject* FindPersonalChest(std::list<GameObject*> const& chests, LootPlayer& player)
{
    auto const found = std::ranges::find_if(chests, [&player](GameObject const* chest)
    {
        return chest->HasQuestObjectScope() && chest->CanTargetQuestObject(&player);
    });
    return found == chests.end() ? nullptr : *found;
}

void CheckSoulstoneObject()
{
    LoadKeysAndCola(LostIslesFixture::Soulstone);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& assistant = *Spawn(map, 38124, 242591);
    LootPlayer player(KeepSession(map, "Lost Isles corpse soulstone"), map, 361410, assistant.GetPosition());
    PrepareQuestVisitor(player);
    auto& greely = FindGreely(player, map);
    VisitMulgore(player, greely);
    Accept(player, greely, SoulstoneQuest);
    Require(player.IsActiveQuest(SoulstoneQuest), "The owner's personal Greely must offer the soulstone quest");

    bool const baseline = std::getenv("LEGION_LOST_ISLES_SOULSTONE_OBJECT_BASELINE");
    bool const abandon = std::getenv("LEGION_LOST_ISLES_SOULSTONE_OBJECT_ABANDON");
    bool const grouped = abandon || std::getenv("LEGION_LOST_ISLES_SOULSTONE_OBJECT_GROUP");
    LootPlayer member(KeepSession(map, "Lost Isles corpse soulstone party"), map, 361411, assistant.GetPosition());
    LootPlayer stranger(KeepSession(map, "Lost Isles corpse soulstone visitor"), map, 361412, assistant.GetPosition());
    auto prepareVisitor = [&map](LootPlayer& visitor)
    {
        PrepareQuestVisitor(visitor);
        auto& questgiver = FindGreely(visitor, map);
        VisitMulgore(visitor, questgiver);
        Accept(visitor, questgiver, SoulstoneQuest);
        Require(visitor.IsActiveQuest(SoulstoneQuest), "The comparison player must have the same active quest");
    };
    if (!baseline)
        prepareVisitor(stranger);

    Group group;
    auto unlink = [&](Group* assigned)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(assigned);
    };
    std::unique_ptr<Group, decltype(unlink)> party(nullptr, unlink);
    if (grouped)
    {
        prepareVisitor(member);
        group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(SoulstoneQuest, 0);
        sGroupMgr->AddGroup(&group);
        party.reset(&group);
        for (auto* actor : {&player, &member})
        {
            Group::MemberSlot slot;
            slot.Guid = actor->GetGUID();
            slot.Class = actor->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            actor->SetGroup(&group, 0);
        }
    }

    auto& boss = *Spawn(map, Blastshadow, 242607);
    if (grouped)
        VisitMulgore(member, boss);
    if (!baseline)
        VisitMulgore(stranger, boss);
    VisitMulgore(player, boss);
    auto const before = FindMineChests(boss);
    Require(std::ranges::any_of(before, [](GameObject const* object) { return object->GetDBTableGUIDLow() == 101762; }),
        "The original mine must contain its historical static chest before the encounter");
    SoulstonePet pet(player, map);
    KillBlastshadow(player, boss, pet);
    auto after = FindMineChests(boss);
    size_t const total = after.size();
    after.remove_if([](GameObject const* object) { return object->GetSpellId() != SummonSoulstoneChest; });
    std::cout << "POINT Soulstone chests before=" << before.size() << " after=" << total
        << " summoned=" << after.size() << std::endl;
    if (baseline)
    {
        Require(after.empty() && total == before.size(), "The old native death must leave only the fixed mine chests");
        Require(boss.CastSpell(&boss, SummonSoulstoneChest, true, nullptr, nullptr, player.GetGUID()) == SPELL_CAST_OK,
            "The original native summon must be callable from the corpse");
        Advance(player, 250);
        auto native = FindMineChests(boss);
        native.remove_if([](GameObject const* object) { return object->GetSpellId() != SummonSoulstoneChest; });
        Require(native.size() == 1 && !native.front()->isSpawnedByDefault(),
            "The native spell must create the original temporary chest at this encounter");
        std::cout << "POINT Native summon lifetime=" << native.front()->GetRespawnDelay()
            << " distance-to-corpse=" << native.front()->GetExactDist(&boss) << std::endl;
        std::cout << "EXPECTED COUNTERFACTUAL the corpse has a native chest spell but death does not invoke it" << std::endl;
        return;
    }

    Require(after.size() == (grouped ? 2 : 1), "The actual corpse must publish one chest per eligible player");
    auto* playerChest = FindPersonalChest(after, player);
    Require(playerChest && playerChest->GetSummonerGUID() == boss.GetGUID() && !playerChest->isSpawnedByDefault() &&
        playerChest->GetRespawnDelay() == 30 && playerChest->GetExactDist(&boss) < 10.f,
        "The current attempt must have the native half-minute chest near the original corpse");
    auto& chest = *playerChest;
    Require(!player.GetItemCount(SoulstoneItem) && !player.GetQuestObjectiveData(SoulstoneQuest, SoulstoneCredit),
        "Publishing the chest must leave actual item storage and the destruction objective pending");
    Require(!FindPersonalChest(after, stranger) && !chest.CanCollideWith(&stranger),
        "An unrelated quest player must have neither loot rights nor a solid obstacle from the owner's chest");
    VisitMulgore(stranger, chest);
    stranger.CastSpell(&chest, 3365, false);
    Advance(stranger, 5000);
    Require(stranger.GetLootGUID() != chest.GetGUID() && !stranger.GetItemCount(SoulstoneItem),
        "The normal lock and loot path must reject a foreign player");

    boss.CastSpell(&boss, SummonSoulstoneChest, true, nullptr, nullptr, stranger.GetGUID());
    boss.CastSpell(&boss, SummonSoulstoneChest, true, nullptr, nullptr, player.GetGUID());
    auto copies = FindMineChests(boss);
    copies.remove_if([](GameObject const* object) { return object->GetSpellId() != SummonSoulstoneChest; });
    Require(copies.size() == after.size(), "A foreign or repeated summon call must not publish another chest");

    if (grouped)
    {
        auto* memberChest = FindPersonalChest(after, member);
        Require(memberChest && memberChest != &chest && !memberChest->CanTargetQuestObject(&player) &&
            !chest.CanTargetQuestObject(&member), "Eligible party members must receive separate quest-bound copies");
        if (abandon)
        {
            auto const old = memberChest->GetGUID();
            Abandon(member, SoulstoneQuest);
            if (auto* remaining = map.GetGameObject(old))
            {
                Require(remaining->IsQuestObjectExpired() && !remaining->CanTargetQuestObject(&member),
                    "Abandonment must cancel the member's loot immediately");
                remaining->Update(100);
            }
            map.RemoveAllObjectsInRemoveList();
            Require(!map.GetGameObject(old) && chest.IsInWorld(), "Only the canceled attempt's chest may be removed");
            std::cout << "PASS abandonment removes the member's personal chest" << std::endl;
        }
        else
        {
            TakeSoulstoneFromChest(member, *memberChest);
            Require(!player.GetItemCount(SoulstoneItem), "A party member must loot their own chest independently");
            std::cout << "PASS separate party chest, lock and actual item receipt" << std::endl;
        }
    }

    if (std::getenv("LEGION_LOST_ISLES_SOULSTONE_OBJECT_EXPIRE"))
    {
        ObjectGuid const expired = chest.GetGUID();
        time_t const expiry = chest.GetRespawnTime();
        while (GameTime::GetGameTime() < expiry)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            GameTime::UpdateGameTimers();
        }
        chest.Update(10000);
        Require(chest.getLootState() == GO_JUST_DEACTIVATED, "The native timer must deactivate the chest");
        chest.Update(10000);
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetGameObject(expired) && player.IsActiveQuest(SoulstoneQuest),
            "The original thirty-second timer must remove the temporary chest while the quest remains active");
        TakeSoulstone(player, map, 101762);
        std::cout << "PASS native chest expiry and original static pickup recovery" << std::endl;
    }
    else
        TakeSoulstoneFromChest(player, chest);
    VisitMulgore(player, boss);
    UseSoulstone(player, boss);
    Require(player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_COMPLETE && !player.GetItemCount(SoulstoneItem),
        "The actual quest must still require spending the received item on the real corpse");
    VisitMulgore(player, greely);
    Reward(player, greely, SoulstoneQuest);
    Require(player.GetQuestRewardStatus(SoulstoneQuest), "The real stone must lead to the original Greely turn-in");
    std::cout << "PASS corpse chest publication, original lock, native loot and real soulstone turn-in" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSoulstoneObject, false); }
