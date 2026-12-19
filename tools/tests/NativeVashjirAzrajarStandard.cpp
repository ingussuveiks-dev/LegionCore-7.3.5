#define LEGION_VASHJIR_SIRAKESS_FIXTURE_ONLY
#include "NativeVashjirSirakessSlaying.cpp"
#undef LEGION_VASHJIR_SIRAKESS_FIXTURE_ONLY
#include "GroupMgr.h"

namespace
{
constexpr uint32 Azrajar = 41590;
constexpr uint64 AzrajarSpawn = 162889;
constexpr uint32 BannerCredit = 41782;

void UseStandard(LootPlayer& player, uint32 entry, uint32 spell)
{
    auto item = player.GetItemByEntry(entry);
    Require(item && item->IsInWorld(), "The player must use the actual standard provided by the questgiver");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 6000);
}

void CheckAzrajarStandard()
{
    LoadSirakess(std::getenv("LEGION_SIRAKESS_GERTRUDE_MIGRATION"));
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);

    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    bool const fixed = std::getenv("LEGION_AZRAJAR_BANNER_FIXED") != nullptr;
    uint32 const quest = horde ? 25980 : 25977;
    uint32 const item = horde ? 56255 : 56250;
    uint32 const spell = horde ? 77951 : 77935;
    uint32 const banner = horde ? 203411 : 203408;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& giver = horde ? Actor(map, Gertrude, GertrudeSpawn) : Actor(map, 41667, 159237);
    Creature& azrajar = Actor(map, Azrajar, AzrajarSpawn);
    LootPlayer planter(KeepSession(map, "Vashj'ir Azrajar standard planter"), map, 6601996, giver.GetPosition());
    LootPlayer helper(KeepSession(map, "Vashj'ir Azrajar independent killer"), map, 6601997, giver.GetPosition());
    LootPlayer member(KeepSession(map, "Vashj'ir Azrajar eligible party member"), map, 6601998, giver.GetPosition());
    for (LootPlayer* player : {&planter, &helper, &member})
    {
        PrepareVisitor(*player, horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(82);
    }
    planter.SetRewardedQuest(horde ? 26092 : 26080);
    Accept(planter, giver, quest);
    Require(planter.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && planter.GetItemCount(item) == 1,
        "The real faction questgiver did not start the quest and provide the original standard");

    Group party;
    auto unlink = [&planter, &member](Group* group)
    {
        planter.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
    };
    std::unique_ptr<Group, decltype(unlink)> partyLink(nullptr, unlink);
    Position planting = azrajar.GetPosition();
    planting.m_positionX += 3.f;
    if (fixed)
    {
        member.SetRewardedQuest(horde ? 26092 : 26080);
        Accept(member, giver, quest);
        Require(member.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The eligible party member did not receive the real quest");
        party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
        for (LootPlayer* player : {&planter, &member})
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
            player->SetGroup(&party, 0);
        }
        sGroupMgr->AddGroup(&party);
        partyLink.reset(&party);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        Move(member, planting);
        Move(planter, planting);
        UseStandard(planter, item, spell);
        Require(azrajar.IsAlive() && planter.GetItemCount(item) == 1 && !planter.GetQuestObjectiveData(quest, BannerCredit) &&
            !member.GetQuestObjectiveData(quest, BannerCredit), "A living Azrajar consumed the standard or credited the party");
    }

    Move(helper, azrajar.GetPosition());
    auto strike = [&azrajar](Unit& killer)
    {
        double const damage = std::ceil(double(azrajar.GetHealth(&killer)) * azrajar.GetHealthMultiplierForTarget(&killer)) + 1.0;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Azrajar had invalid scaled health");
        killer.DealDamage(&azrajar, uint32(damage));
        Require(azrajar.getDeathState() == CORPSE, "An actual final blow did not leave the original corpse");
    };
    if (horde)
    {
        CollectionPet pet(helper, map);
        pet.Relocate(azrajar.GetPosition());
        strike(pet);
    }
    else
        strike(helper);

    Move(planter, planting);
    uint32 zone, area;
    planter.GetZoneAndAreaId(zone, area);
    planter.UpdateZone(zone, area);
    Require(planter.IsWithinLOSInMap(&azrajar), "The test planter did not have a clear approach to the actual corpse");
    UseStandard(planter, item, spell);
    std::list<GameObject*> standards;
    planter.GetGameObjectListWithEntryInGrid(standards, banner, 20.f);
    std::cout << "POINT banner objective=" << planter.GetQuestObjectiveData(quest, BannerCredit)
        << " carried standards=" << planter.GetItemCount(item) << " nearby banners=" << standards.size() << '\n';
    for (GameObject const* standard : standards)
        std::cout << "POINT native object distance from Azrajar=" << standard->GetExactDist(&azrajar) << '\n';

    auto const onCorpse = std::find_if(standards.begin(), standards.end(), [&azrajar](GameObject const* object)
        { return object->GetExactDist(&azrajar) < 1.f; });
    if (!fixed)
    {
        Require(onCorpse == standards.end() && standards.size() == 1 && planter.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
            "The original misplaced banner did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL using the true standard at Azrajar's corpse did not plant a banner and complete the objective together\n";
    }
    else
    {
        Require(onCorpse != standards.end() && standards.size() == 1 && (*onCorpse)->GetSummonerGUID() == azrajar.GetGUID() &&
            planter.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
            planter.GetQuestObjectiveData(quest, BannerCredit) == 1 && member.GetQuestObjectiveData(quest, BannerCredit) == 1 &&
            !planter.HasItemCount(item) && member.GetItemCount(item) == 1 && !helper.IsActiveQuest(quest),
            "The actual banner must appear at the corpse, use the planter's standard and credit their eligible party once");
        Move(planter, giver.GetPosition());
        Reward(planter, giver, quest);
        Require(planter.GetQuestRewardStatus(quest), "The actual banner quest could not be rewarded");
        std::cout << "PASS faction standard, actual Azrajar corpse, native banner and quest reward\n";
    }
    partyLink.reset();
    planter.GetSession()->SetPlayer(nullptr);
    helper.GetSession()->SetPlayer(nullptr);
    member.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAzrajarStandard, false); }
