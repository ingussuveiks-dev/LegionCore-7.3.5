#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "DisableMgr.h"
#include "GroupMgr.h"
#include "PhaseMgr.h"
#include "ScriptsData.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_stranglethorn_vale();
struct MautiGroupGuid { using Type = ObjectGuid Group::*; friend Type Access(MautiGroupGuid); };
template struct FixtureAccess<MautiGroupGuid, &Group::m_guid>;

namespace
{
constexpr uint32 MapId = 0, Grent = 52346, Decoy = 52349, ChaseCat = 52313, Bwemba = 52234;
constexpr uint64 GrentSpawn = 250456, DecoySpawn = 5234900;
constexpr uint32 LairCat = 52372, Apparition = 52390, LairCredit = 52911, InspectionCredit = 52384;
constexpr uint64 LairSpawn = 5237200;

bool TestLair()
{
    return sConfigMgr->GetBoolDefault("NativeMautiRevenge.Lair", false);
}

struct Branch
{
    uint8 Race;
    uint32 Tracker, Revenge, Follow, AlternateFollow, Mauti;
};

constexpr Branch Alliance{ RACE_HUMAN, 29114, 29115, 29116, 29118, 29120 };
constexpr Branch Horde{ RACE_ORC, 29226, 29227, 29228, 29229, 29230 };

void LoadMauti()
{
    LoadBarrensQuests(
#include "NativeMautiRevenge.inc"
        , 12);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(29114,29115,29116,29118,29120,29213,29226,29227,29228,29229,29230,29231)");
    Require(addons && addons->GetRowCount() == 12, "The original Stranglethorn quest add-ons are incomplete");
    do
    {
        auto fields = addons->Fetch();
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (!quest->GetObjectives().empty())
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->GetQuestId());
        if (quest->NextQuestID)
            if (auto next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
                next->prevQuests.push_back(int32(quest->GetQuestId()));
    }
    while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(250456,5234900,5237200)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(29114,29115,29116,29118,29120,29213,29226,29227,29228,29229,29230,29231)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(29114,29115,29116,29118,29120,29213,29226,29227,29228,29229,29230,29231)");
    auto smartScripts = std::string("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE entryorguid IN(52234,52313,52315,52346,52349,5231300,5231500)");
    if (TestLair())
        smartScripts += " OR entryorguid IN(52372,52390,5239000)";
    WorldDatabase.DirectExecute(smartScripts.c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=52313");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables AS SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry=29116");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=33 AND SourceEntry=2");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=33 AND entry=2");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=52349");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=96862");
    if (TestLair())
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(52234,52390)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(52234,52372,52390)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    DisableMgr::LoadDisables();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_stranglethorn_vale();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (TestLair())
    {
        sCreatureTextMgr->LoadCreatureTexts();
        sObjectMgr->LoadCreatureTemplateAddons();
    }
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, LairSpawn + 1);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == map.GetId(), "An original Stranglethorn placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original Stranglethorn actor failed to load");
    return *actor;
}

void Walk(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

Creature* PersonalApparition(Player& player)
{
    std::list<Creature*> local;
    player.GetCreatureListWithEntryInGrid(local, Apparition, 20.0f);
    for (auto actor : local)
        if (actor->IsInWorld())
            if (auto summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID())
                return actor;
    return nullptr;
}

void CheckLair(LootPlayer& player, LootPlayer& partner, LootPlayer& observer, Map& map, Branch const& branch, bool horde)
{
    auto& cat = Actor(map, LairCat, LairSpawn);
    auto const site = cat.GetNearPosition(3.0f, 0.0f);
    Walk(player, site);
    Walk(partner, site);
    Walk(observer, site);
    if (sConfigMgr->GetBoolDefault("NativeMautiRevenge.LairBaseline", false))
    {
        observer.DealDamage(&cat, uint32(cat.GetHealth()) * 8);
        Require(!cat.IsAlive(), "The original lair allowed no unrelated kill");
        std::cout << "EXPECTED COUNTERFACTUAL: an unrelated player can kill the shared lair actor before the quest\n";
        return;
    }

    uint32 const health = uint32(cat.GetHealth());
    observer.DealDamage(&cat, health * 8);
    Require(cat.IsAlive() && cat.GetHealth() == health, "An unrelated visitor defeated Mauti before the quest");
    for (uint8 tick = 0; tick < 30 && (!Owned(player, Bwemba) || !Owned(partner, Bwemba)); ++tick)
    {
        cat.Update(100);
        Tick(player, 100);
        Tick(partner, 100);
        Tick(observer, 100);
    }
    auto spirit = Owned(player, Bwemba);
    auto otherSpirit = Owned(partner, Bwemba);
    Require(spirit && otherSpirit && spirit != otherSpirit && !Owned(observer, Bwemba),
        "The lair did not recover separate owner-bound Bwemba followers");
    for (uint8 tick = 0; tick < 20 && player.GetQuestStatus(branch.Follow) == QUEST_STATUS_INCOMPLETE; ++tick)
    {
        cat.Update(100);
        Tick(player, 100);
        Tick(partner, 100);
    }
    Require(player.GetQuestStatus(branch.Follow) == QUEST_STATUS_COMPLETE &&
        partner.GetQuestStatus(branch.Follow) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(branch.Follow, LairCredit) == 1,
        "Arriving with Bwemba did not discover Mauti's lair");
    Reward(player, *spirit, branch.Follow);
    Reward(partner, *otherSpirit, branch.Follow);
    Accept(player, *spirit, branch.Mauti);
    Accept(partner, *otherSpirit, branch.Mauti);
    Require(player.GetQuestStatus(branch.Mauti) == QUEST_STATUS_INCOMPLETE &&
        partner.GetQuestStatus(branch.Mauti) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(branch.Mauti, InspectionCredit), "Bwemba skipped the actual corpse inspection");

    cat.LowerPlayerDamageReq(health);
    cat.SetLootRecipient(&player);
    if (horde)
    {
        LootPet pet(player, map);
        pet.DealDamage(&cat, health * 8);
    }
    else
        player.DealDamage(&cat, health * 8);
    Require(cat.getDeathState() == CORPSE && !player.GetQuestObjectiveData(branch.Mauti, InspectionCredit),
        "The actual death was missing or awarded early inspection credit");
    cat.Update(1100);
    auto illusion = PersonalApparition(player);
    auto otherIllusion = PersonalApparition(partner);
    Require(illusion && otherIllusion && illusion != otherIllusion && !PersonalApparition(observer) &&
        illusion->CanTargetQuestObject(&player) && !illusion->CanTargetQuestObject(&partner) && !player.GetQuestObjectiveData(branch.Mauti, InspectionCredit),
        "Mauti did not publish two private inspection actors");
    if (horde)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = partner.FindQuestSlot(branch.Mauti);
        partner.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Accept(partner, *otherSpirit, branch.Mauti);
    }
    else
    {
        ObjectGuid const earlierIllusion = illusion->GetGUID();
        Walk(player, cat.GetNearPosition(30.0f, float(M_PI)));
        illusion->Update(500);
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(earlierIllusion) && !player.GetQuestObjectiveData(branch.Mauti, InspectionCredit),
            "Leaving the corpse did not remove the pending inspection");
        Walk(player, site);
        cat.Update(1100);
        auto restarted = PersonalApparition(player);
        Require(restarted && restarted->GetGUID() != earlierIllusion &&
            !player.GetQuestObjectiveData(branch.Mauti, InspectionCredit), "Returning to the genuine corpse did not restart its inspection");
    }
    for (uint8 tick = 0; tick < 68; ++tick)
    {
        cat.Update(500);
        for (auto visitor : {&player, &partner})
        {
            Tick(*visitor, 500);
            if (auto actor = PersonalApparition(*visitor))
                actor->Update(500);
        }
        map.RemoveAllObjectsInRemoveList();
    }
    Require(player.GetQuestStatus(branch.Mauti) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(branch.Mauti, InspectionCredit) == 1,
        "Bwemba's original timed inspection did not award one credit");
    if (partner.GetQuestObjectiveData(branch.Mauti, InspectionCredit) != (horde ? 0 : 1) ||
        PersonalApparition(player) || PersonalApparition(partner))
        std::cout << "Inspection cleanup: partner credit=" << partner.GetQuestObjectiveData(branch.Mauti, InspectionCredit)
            << ", owner actor=" << bool(PersonalApparition(player)) << ", partner actor=" << bool(PersonalApparition(partner)) << '\n';
    Require(partner.GetQuestObjectiveData(branch.Mauti, InspectionCredit) == (horde ? 0 : 1) &&
        !PersonalApparition(player) && !PersonalApparition(partner), "The inspection did not honor cancellation and finite cleanup");
    Reward(player, *spirit, branch.Mauti);
    uint32 const next = horde ? 29231 : 29213;
    Require(player.GetQuestRewardStatus(branch.Mauti) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false),
        "Bwemba did not accept Mauti and open the next quest");
    std::cout << "PASS original lair discovery, owner-bound Bwemba, real Mauti death, private inspection and native follow-up\n";
}

void CheckMauti()
{
    LoadMauti();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeMautiRevenge.Baseline", false);
    bool const horde = sConfigMgr->GetBoolDefault("NativeMautiRevenge.Horde", false);
    auto const& branch = horde ? Horde : Alliance;
    auto const& other = horde ? Alliance : Horde;
    Map map(MapId, 512, 0, DIFFICULTY_NONE);
    auto& grent = Actor(map, Grent, GrentSpawn);
    auto& decoy = Actor(map, Decoy, DecoySpawn);

    LootPlayer player(KeepSession(map, "Mauti revenge claimant"), map, 8461, grent.GetPosition());
    LootPlayer partner(KeepSession(map, "Mauti eligible party member"), map, 8462, grent.GetPosition());
    LootPlayer distant(KeepSession(map, "Mauti distant party member"), map, 8463, grent.GetPosition());
    LootPlayer observer(KeepSession(map, "Mauti unrelated visitor"), map, 8464, grent.GetPosition());
    for (auto visitor : {&player, &partner, &distant, &observer})
    {
        PrepareVisitor(*visitor, branch.Race);
        visitor->SetLevel(85);
        visitor->SetMaxHealth(1000000);
        visitor->SetFullHealth();
    }
    Accept(player, grent, branch.Revenge);
    Require(player.GetQuestStatus(branch.Revenge) == QUEST_STATUS_NONE, "Grent skipped Track the Tracker");
    for (auto visitor : {&player, &partner, &distant})
    {
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(branch.Tracker);
        Accept(*visitor, grent, branch.Revenge);
    }

    if (baseline)
    {
        Require(branch.Race == RACE_HUMAN && player.GetQuestStatus(Alliance.Revenge) == QUEST_STATUS_NONE &&
            DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, Alliance.Follow, &player) &&
            !sQuestDataStore->GetQuestTemplate(Alliance.Revenge)->RewardSpell,
            "The original Alliance admission and follow-up failures were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Grent lacks the Alliance revenge offer and its native follow-up remains disabled\n";
        return;
    }
    for (auto visitor : {&player, &partner, &distant})
        Require(visitor->GetQuestStatus(branch.Revenge) == QUEST_STATUS_INCOMPLETE &&
            !visitor->CanTakeQuest(sQuestDataStore->GetQuestTemplate(branch.Follow), false),
            "The original offer or follow-up prerequisite did not apply");
    player.CastSpell(&player, 96862, true);
    Require(player.GetQuestStatus(branch.Follow) == QUEST_STATUS_NONE, "An unrewarded self-cast launched the trail");
    Walk(player, decoy.GetPosition());
    Walk(partner, decoy.GetPosition());
    Walk(observer, decoy.GetPosition());
    if (!player.InSamePhase(&decoy) || !partner.InSamePhase(&decoy) || observer.InSamePhase(&decoy))
        std::cout << "Decoy phase 7865: actor=" << decoy.GetPhases().count(7865) << ", owner=" << player.GetPhases().count(7865)
            << ", member=" << partner.GetPhases().count(7865) << ", observer=" << observer.GetPhases().count(7865)
            << ", native zone=" << player.GetZoneId() << '\n';
    Require(player.InSamePhase(&decoy) && partner.InSamePhase(&decoy) && !observer.InSamePhase(&decoy),
        "The original decoy phase did not follow quest admission");

    Group group;
    group.*Access(MautiGroupGuid{}) = ObjectGuid::Create<HighGuid::Party>(branch.Revenge, 0);
    for (auto visitor : {&player, &partner, &distant})
    {
        Group::MemberSlot slot;
        slot.Guid = visitor->GetGUID();
        slot.Class = visitor->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        visitor->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto unlinkGroup = [&](Group* linked)
    {
        for (auto visitor : {&player, &partner, &distant})
            visitor->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linked);
    };
    auto groupLink = std::unique_ptr<Group, decltype(unlinkGroup)>(&group, unlinkGroup);

    uint32 const health = uint32(decoy.GetHealth());
    observer.DealDamage(&decoy, health * 8);
    Require(decoy.IsAlive() && decoy.GetHealth() == health, "An unrelated visitor damaged the phased decoy");
    decoy.LowerPlayerDamageReq(health);
    decoy.SetLootRecipient(&player);
    if (horde)
    {
        LootPet pet(player, map);
        pet.DealDamage(&decoy, health * 8);
    }
    else
        player.DealDamage(&decoy, health * 8);
    for (auto visitor : {&player, &partner, &distant, &observer})
        Tick(*visitor, 250);
    Require(!decoy.IsAlive() && player.GetQuestStatus(branch.Revenge) == QUEST_STATUS_COMPLETE &&
        partner.GetQuestStatus(branch.Revenge) == QUEST_STATUS_COMPLETE &&
        distant.GetQuestStatus(branch.Revenge) == QUEST_STATUS_INCOMPLETE &&
        observer.GetQuestStatus(branch.Revenge) == QUEST_STATUS_NONE, "Decoy death did not respect native party eligibility");
    Require(Owned(player, ChaseCat) && Owned(partner, ChaseCat) && !Owned(distant, ChaseCat) && !Owned(observer, ChaseCat),
        "The original chase cat did not belong to each eligible recipient");
    Require(player.GetQuestStatus(branch.Follow) == QUEST_STATUS_NONE, "Decoy death skipped the actual reward step");

    Reward(player, player, branch.Revenge);
    Tick(player, 500);
    Require(player.GetQuestRewardStatus(branch.Revenge) && player.GetQuestStatus(branch.Follow) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestStatus(other.Follow) == QUEST_STATUS_NONE, "The native reward spell did not launch the correct faction's quest");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(branch.AlternateFollow), false),
        "The lookalike trail can be accepted alongside the primary quest");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(branch.Mauti), false),
        "The next quest can be accepted before actually finding the lair");
    const_cast<RewardedQuestSet&>(distant.getRewardedQuests()).insert(branch.AlternateFollow);
    Require(distant.CanTakeQuest(sQuestDataStore->GetQuestTemplate(branch.Mauti), false),
        "A legacy rewarded trail no longer satisfies the Mauti prerequisite");
    std::cout << "PASS original Grent offer and phase, native decoy death, group and private chase, actual reward and faction-specific trail offer\n";
    if (TestLair())
    {
        Reward(partner, partner, branch.Revenge);
        Tick(partner, 500);
        Require(partner.GetQuestStatus(branch.Follow) == QUEST_STATUS_INCOMPLETE, "The second eligible player did not receive the original trail");
        CheckLair(player, partner, observer, map, branch, horde);
    }
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckMauti);
}
