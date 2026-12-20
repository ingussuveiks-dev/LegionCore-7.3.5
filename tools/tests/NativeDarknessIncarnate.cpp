#define HFC_CHAOS_TOME_SUPPORT_ONLY
#include "NativeHellfireChaosTomes.cpp"
#undef HFC_CHAOS_TOME_SUPPORT_ONLY

struct DarknessKillQueueTag { using Type = FunctionProcessor Unit::*; friend Type Access(DarknessKillQueueTag); };
template struct FixtureAccess<DarknessKillQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 Darkness = 39004;
constexpr uint32 LightBeWithYou = 37839;
constexpr uint32 DraenorsBlessing = 37840;
constexpr CorpseSource Archimonde{91331, 504707, 1799};

void AcceptDarkness(LootPlayer& player, Creature const& khadgar)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = khadgar.GetGUID();
    request.QuestID = Darkness;
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void RewardDarkness(LootPlayer& player, Creature const& khadgar)
{
    WorldPackets::Quest::QuestGiverChooseReward request{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    request.QuestGiverGUID = khadgar.GetGUID();
    request.QuestID = Darkness;
    player.GetSession()->HandleQuestGiverChooseReward(request);
}

void CheckDarkness(size_t modeIndex, bool fixed)
{
    using namespace DraenorShipwright;
    bool const horde = modeIndex % 2;
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const spawn = horde ? FrostwallKhadgarSpawn : LunarfallKhadgarSpawn;
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    RequireChaos(placement && placement->mapid == site.DockMap, "The original faction dock Khadgar must be placed");
    Map dock(site.DockMap, 348, 0, DIFFICULTY_NONE);
    Position const dockApproach{placement->posX - 2.f, placement->posY, placement->posZ};
    dock.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(site.DockMap, DockKhadgar, spawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(Darkness);
    RequireChaos(khadgar && khadgar->hasInvolvedQuest(Darkness) && quest && quest->GetObjectives().size() == 1 &&
        quest->GetObjectives().front().ObjectID == Archimonde.Entry, "The original receiver and Archimonde objective must remain");

    uint32 const character = 361010 + modeIndex * 4;
    LootPlayer leader(KeepSession(dock, "Darkness Incarnate leader"), dock, character, dockApproach);
    LootPlayer member(KeepSession(dock, "Darkness Incarnate raid member"), dock, character + 1, dockApproach);
    LootPlayer outsider(KeepSession(dock, "Darkness Incarnate outsider"), dock, character + 2, dockApproach);
    LootPlayer* players[]{&leader, &member, &outsider};
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(character, 0);
    sGroupMgr->AddGroup(&party);
    auto detach = Trinity::make_unique_ptr_with_deleter(&party, [&players](Group* group) {
        for (auto* player : players)
        {
            player->SetGroup(nullptr, 0);
            if (player->GetMapRef().isValid())
                player->GetMapRef().unlink();
            player->GetSession()->SetPlayer(nullptr);
        }
        sGroupMgr->RemoveGroup(group);
    });
    for (auto* player : players)
    {
        PrepareHighmaul(*player, horde ? RACE_ORC : RACE_HUMAN);
        player->GetSession()->SetServerControlledPlayer();
        Move(*player, dockApproach);
        player->SetRewardedQuest(horde ? LightBeWithYou : DraenorsBlessing);
        AcceptDarkness(*player, *khadgar);
        RequireChaos(!player->IsActiveQuest(Darkness), "The opposite faction's ceremony cannot admit the quest");
        player->SetRewardedQuest(horde ? DraenorsBlessing : LightBeWithYou);
        AcceptDarkness(*player, *khadgar);
        RequireChaos(player->IsActiveQuest(Darkness) == fixed && khadgar->hasQuest(Darkness) == fixed,
            "The offer must be present only with the restored starter relation");
    }
    if (!fixed)
    {
        std::cout << "EXPECTED COUNTERFACTUAL missing Darkness Incarnate starter on dock " << site.DockMap << std::endl;
        return;
    }

    RewardDarkness(leader, *khadgar);
    RequireChaos(!leader.GetQuestRewardStatus(Darkness), "The dock receiver awarded the raid quest before the encounter");
    party.ConvertToRaid(false);
    for (auto* player : {&leader, &member})
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    auto const mode = Difficulties[modeIndex];
    MapInstanced host(CitadelMap, 320);
    InstanceMap raid(CitadelMap, 320, character * 10 + mode, mode, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
    RequireChaos(save, "Missing private Citadel raid save");
    raid.CreateInstanceData(save);
    RaidVisit visit{raid, dock, dockApproach, players};
    for (auto const& source : {ReaverSource, Archimonde})
    {
        auto const* bossPlacement = sObjectMgr->GetCreatureData(source.Spawn);
        RequireChaos(bossPlacement && bossPlacement->mapid == CitadelMap, "The native raid boss placement is required");
        raid.LoadGrid(bossPlacement->posX, bossPlacement->posY);
        for (auto* player : players)
            Visit(*player, raid, Location(*bossPlacement));
        if (source.Entry == Archimonde.Entry && horde)
        {
            auto* boss = leader.FindNearestCreature(Archimonde.Entry, 15.f);
            RequireChaos(boss && boss->IsAlive() && boss->GetDBTableGUIDLow() == Archimonde.Spawn, "The actual Archimonde must be alive before the pet strike");
            boss->SetLootRecipient(&leader);
            boss->LowerPlayerDamageReq(boss->GetHealth());
            LootPet pet(leader, raid);
            pet.*Access(CoinPetOwner{}) = true;
            RequireChaos(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &leader, "The final blow must resolve to the true owner");
            pet.Kill(boss, false);
            auto const* encounter = sDungeonEncounterStore.LookupEntry(Archimonde.Encounter);
            RequireChaos(!boss->IsAlive() && encounter && (raid.GetInstanceScript()->GetCompletedEncounterMask() & (1u << encounter->Bit)),
                "The actual death must reach native Archimonde encounter completion");
        }
        else
            DefeatBoss(leader, raid, source);
        for (auto* player : players)
            (player->*Access(DarknessKillQueueTag{})).Update(100);
        uint32 const expectedCredit = source.Entry == Archimonde.Entry ? 1 : 0;
        for (auto* player : {&leader, &member})
            RequireChaos(player->GetQuestObjectiveData(Darkness, Archimonde.Entry) == expectedCredit,
                "Only Archimonde's real death may advance the eligible raid members");
        RequireChaos(!outsider.GetQuestObjectiveData(Darkness, Archimonde.Entry), "An untapped outsider received raid credit");
    }
    visit.Leave();
    RewardDarkness(leader, *khadgar);
    RewardDarkness(leader, *khadgar);
    RewardDarkness(member, *khadgar);
    RewardDarkness(outsider, *khadgar);
    RequireChaos(leader.GetQuestRewardStatus(Darkness) && member.GetQuestRewardStatus(Darkness) && !outsider.GetQuestRewardStatus(Darkness),
        "The dock Khadgar must reward exactly the eligible raid players");
    std::cout << "PASS Darkness Incarnate, real Archimonde raid credit, outsider rejection and dock reward in mode " << unsigned(mode) << std::endl;
}

void CheckDarknessIncarnate()
{
    bool const fixed = std::getenv("LEGION_DARKNESS_INCARNATE_UPDATE");
    LoadChaosTomes(false, false, false, true);
    for (size_t mode = 0; mode < (fixed ? Difficulties.size() : 2); ++mode)
        CheckDarkness(mode, fixed);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDarknessIncarnate, false); }
