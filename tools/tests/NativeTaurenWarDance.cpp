#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Memory.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include <fstream>

void AddSC_mulgore();
struct WarDanceGroupGuid { using Type = ObjectGuid Group::*; friend Type Access(WarDanceGroupGuid); };
template struct FixtureAccess<WarDanceGroupGuid, &Group::m_guid>;

namespace
{
constexpr uint32 WarDance = 24540, Journey = 24550, EarthMother = 26397;
constexpr uint32 Baine = 36648, BattleBaine = 37058, Orno = 36931, Ambusher = 37062;
constexpr uint32 BaineSpawn = 94350, OrnoSpawn = 11298994, Saddlebag = 57793;

void LoadWarDance(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(24540,24550,26397,48066,48067,48079,49756,46089)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(24540,24550,26397)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(94350,11298994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24540,26397)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(24540,26397)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(36931,37058,37062,-11298994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(36931,37058,37062,-11298994))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(36931,37058,37062)");
    if (migration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=202112");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=42222");
        for (auto const* name : {"creature_template", "gameobject_template", "spell_script_names"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The fixture needs isolated Mulgore bindings");
        }
        // The private snapshot predates these three bindings already installed on the canonical realm.
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_mulgore_captured_brave' WHERE entry=38345");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_mulgore_quilboar_cage' WHERE entry=202112");
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id=42222 AND ScriptName='spell_kyle_lunch'");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (42222,'spell_kyle_lunch')");
        std::ifstream input(migration);
        Require(bool(input), "The staged War Dance migration is missing");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24540,24550,26397,48066,48067,48079,49756,46089)");
    LoadBarrensQuests(sql.c_str(), 8, 50000);
    auto info = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(24540,24550,26397)");
    Require(info && info->GetRowCount() == 3, "The original War Dance prerequisites are required");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(info->Fetch()[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(info->Fetch());
        quest->SetSpecialFlag(quest->GetQuestId() == EarthMother ? QUEST_SPECIAL_FLAGS_DELIVER : QUEST_SPECIAL_FLAGS_KILL);
    } while (info->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSmartScriptMgr->LoadSmartAIFromDB();
    LootIdSet used;
    LootTemplates_Creature.LoadAndCollectLootIds(used);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    AIRegistry::Initialize();
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_mulgore();
        sScriptMgr->SwapScriptContext(true);
    }

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361399);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11301000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(11300000);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361220000);
    HashMapHolder<Pet>::SetSize(400);
    sObjectMgr->LoadCreatures();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{1, {}}});
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1, {}}});
}

void VisitActor(LootPlayer& player, Creature& actor)
{
    Move(player, actor.GetNearPosition(2.f, 0.f));
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void HitOrno(Creature& orno, Unit& attacker, float fraction)
{
    uint32 const damage = uint32(std::ceil(double(orno.GetHealth(&attacker)) *
        std::max(1.0f, orno.GetHealthMultiplierForTarget(&attacker)) * fraction)) + 1;
    Require(attacker.DealDamage(&orno, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) > 0,
        "Orno must take real combat damage");
}

void PrepareWarDancer(LootPlayer& player)
{
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(10));
    player.SetMaxHealth(10000);
    player.SetHealth(10000);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckWarDancePath(bool fixed, bool petOpens)
{
    Map kalimdor(1, 320, 0, DIFFICULTY_NONE);
    auto* baine = Spawn(kalimdor, Baine, BaineSpawn);
    auto* orno = Spawn(kalimdor, Orno, OrnoSpawn);
    Require(baine && orno && orno->IsAlive(), "The original War Dance actors must publish");
    uint32 const character = 361310 + petOpens;
    LootPlayer player(KeepSession(kalimdor, "Mulgore War Dance"), kalimdor, character, baine->GetPosition());
    LootPlayer member(KeepSession(kalimdor, "Mulgore War Dance group"), kalimdor, character + 2, baine->GetPosition());
    PrepareWarDancer(player);
    PrepareWarDancer(member);
    VisitActor(player, *baine);
    Accept(player, *baine, WarDance);
    Require(!player.IsActiveQuest(WarDance), "Baine must wait for the real Journey into Thunder Bluff prerequisite");
    player.SetRewardedQuest(Journey);
    Accept(player, *baine, WarDance);
    Require(player.IsActiveQuest(WarDance), "The original Baine must offer War Dance after Journey into Thunder Bluff");

    Group party;
    auto detach = Trinity::make_unique_ptr_with_deleter(&party, [&player, &member](Group* group)
    {
        player.SetGroup(nullptr, 0);
        member.SetGroup(nullptr, 0);
        if (group->GetGUID())
            sGroupMgr->RemoveGroup(group);
    });
    if (petOpens)
    {
        party.*Access(WarDanceGroupGuid{}) = ObjectGuid::Create<HighGuid::Party>(361311, 0);
        sGroupMgr->AddGroup(&party);
        for (auto* partyMember : {&player, &member})
        {
            partyMember->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = partyMember->GetGUID();
            slot.Class = partyMember->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
        VisitActor(member, *baine);
        member.SetRewardedQuest(Journey);
        Accept(member, *baine, WarDance);
        Require(member.IsActiveQuest(WarDance), "An eligible group member must accept the same original quest");
    }

    VisitActor(member, *orno);
    VisitActor(player, *orno);
    orno->AI()->AttackStart(&player);
    if (petOpens)
    {
        LootPet pet(player, kalimdor);
        pet.*Access(CoinPetOwner{}) = true;
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        HitOrno(*orno, pet, 2.f);
        Require(orno->IsAlive(), "A first potentially lethal pet hit must leave the genuine encounter available");
    }
    else
        HitOrno(*orno, player, 0.4f);
    std::set<ObjectGuid> ambush;
    ObjectGuid baineActor;
    for (uint32 tick = 0; tick < 200; ++tick)
    {
        orno->Update(100);
        if (auto* battleBaine = player.FindNearestCreature(BattleBaine, 70.f))
        {
            Require(baineActor.IsEmpty() || baineActor == battleBaine->GetGUID(), "A battle must retain only its original Baine actor");
            baineActor = battleBaine->GetGUID();
            battleBaine->Update(100);
        }
        std::list<Creature*> adds;
        orno->GetCreatureListWithEntryInGrid(adds, Ambusher, 60.f);
        for (auto* enemy : adds)
            if (auto* summon = enemy->ToTempSummon(); summon && summon->GetSummonerGUID() == orno->GetGUID())
            {
                ambush.insert(summon->GetGUID());
                if (summon->IsAlive())
                    summon->Update(100);
            }
        kalimdor.MoveAllCreaturesInMoveList();
        player.Unit::Update(100);
        if (petOpens)
            member.Unit::Update(100);
    }
    if (!fixed)
    {
        Require(orno->IsAlive() && !player.FindNearestCreature(BattleBaine, 70.f) &&
            !player.FindNearestCreature(Ambusher, 70.f) && player.GetQuestStatus(WarDance) == QUEST_STATUS_INCOMPLETE,
            "The existing battle did not reproduce the missing assistance and ambush");
        std::cout << "EXPECTED COUNTERFACTUAL the real, injured Orno fought without Baine or his ambushers" << std::endl;
        LootPet pet(player, kalimdor);
        pet.*Access(CoinPetOwner{}) = true;
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        HitOrno(*orno, pet, 2.0f);
    }
    else
    {
        Require(baineActor && ambush.size() == 2, "The real War Dance battle must publish Baine and both original ambushers");
        Require(!orno->IsAlive(), "The restored confrontation must end through Baine's real final blow");
    }
    Advance(player, 200);
    if (orno->IsAlive() || player.GetQuestStatus(WarDance) != QUEST_STATUS_COMPLETE)
        std::cout << "POINT Orno alive=" << orno->IsAlive() << " player alive=" << player.IsAlive()
                  << " tap=" << orno->isTappedBy(&player) << " objective=" << player.GetQuestObjectiveData(WarDance, Orno)
                  << " quest status=" << player.GetQuestStatus(WarDance) << std::endl;
    Require(!orno->IsAlive() && player.GetQuestStatus(WarDance) == QUEST_STATUS_COMPLETE,
        "Orno's native death must complete the original quest objective");
    if (petOpens)
        Require(member.GetQuestStatus(WarDance) == QUEST_STATUS_COMPLETE && member.GetQuestObjectiveData(WarDance, Orno) == 1,
            "An eligible group member must receive one native Orno death credit");
    else
        Require(!member.IsActiveQuest(WarDance), "A nearby outsider must not receive the quest");

    VisitActor(player, *baine);
    auto const* quest = sQuestDataStore->GetQuestTemplate(WarDance);
    auto const* rewards = sDB2Manager.GetQuestPackageItems(quest->PackageID);
    Require(rewards && !rewards->empty(), "The original War Dance choices must be available");
    uint32 choice = 0;
    for (auto const* reward : *rewards)
        if (player.CanSelectQuestPackageItem(reward))
        {
            choice = reward->ItemID;
            break;
        }
    Require(choice, "A Tauren must have an eligible original War Dance choice");
    Reward(player, *baine, WarDance);
    Require(player.GetQuestRewardStatus(WarDance) && player.GetItemCount(Saddlebag) == 1 && player.GetItemCount(choice) == 1,
        "The original Baine must grant the chosen item and Kodo Saddlebag once");
    Accept(player, *baine, EarthMother);
    Require(player.IsActiveQuest(EarthMother), "War Dance reward must unlock the restored Earth Mother route");
    std::cout << (fixed ? "PASS Baine's real finish after both ambushers" : "PASS original ordinary pet finisher")
              << (petOpens ? " with a pet's opening blow and group credit" : "")
              << ", native chosen reward and Earth Mother follow-up" << std::endl;
}

void CheckWarDanceAbandonment()
{
    Map kalimdor(1, 320, 0, DIFFICULTY_NONE);
    auto* baine = Spawn(kalimdor, Baine, BaineSpawn);
    auto* orno = Spawn(kalimdor, Orno, OrnoSpawn);
    Require(baine && orno, "The abandonment case needs the two original actors");
    LootPlayer player(KeepSession(kalimdor, "Abandoned War Dance"), kalimdor, 361314, baine->GetPosition());
    PrepareWarDancer(player);
    player.SetRewardedQuest(Journey);
    VisitActor(player, *baine);
    Accept(player, *baine, WarDance);
    VisitActor(player, *orno);
    orno->AI()->AttackStart(&player);
    HitOrno(*orno, player, 0.4f);
    for (uint32 tick = 0; tick < 30; ++tick)
    {
        orno->Update(100);
        player.Unit::Update(100);
    }
    Require(player.FindNearestCreature(BattleBaine, 70.f) && player.FindNearestCreature(Ambusher, 70.f),
        "The first accepted attempt must have actual battle summons before abandonment");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(WarDance);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(WarDance), "The player must abandon the first attempt through the original handler");
    VisitActor(player, *baine);
    Accept(player, *baine, WarDance);
    VisitActor(player, *orno);
    for (uint32 tick = 0; tick < 200; ++tick)
    {
        orno->Update(100);
        kalimdor.RemoveAllObjectsInRemoveList();
        player.Unit::Update(100);
    }
    Require(orno->IsAlive() && !player.FindNearestCreature(BattleBaine, 70.f) && !player.FindNearestCreature(Ambusher, 70.f) &&
        player.GetQuestStatus(WarDance) == QUEST_STATUS_INCOMPLETE,
        "Reacceptance must not let an abandoned attempt kill Orno or keep its summons");

    HitOrno(*orno, player, 2.0f);
    Advance(player, 200);
    Require(!orno->IsAlive() && player.GetQuestObjectiveData(WarDance, Orno) == 1,
        "Ordinary native kill credit must still work when the earlier encounter is canceled");
    std::cout << "PASS abandon and reaccept remove the old encounter and retain normal Orno kill credit" << std::endl;
}

void CheckWarDance()
{
    char const* migration = std::getenv("LEGION_WAR_DANCE_UPDATE");
    LoadWarDance(migration);
    CheckWarDancePath(bool(migration), false);
    if (migration)
    {
        CheckWarDancePath(true, true);
        CheckWarDanceAbandonment();
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWarDance, false); }
