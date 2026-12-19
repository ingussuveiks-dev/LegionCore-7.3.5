#define DAMPLIGHT_VISION_NATIVE_SUPPORT_ONLY
#include "NativeDamplightVision.cpp"
#include "NespirahContact.h"

namespace
{
using namespace NespirahContact;
constexpr uint32 Nespirah = 25890;
constexpr uint32 PearlOfWisdom = 25442;
constexpr uint32 SlaveLabor = 25907;
constexpr uint32 StickItToThem = 25908;
constexpr uint32 GossipMenu = 11525;

void LoadContact(char const* migration, bool includeQuarry = false, char const* quarryMigration = nullptr,
    char const* captureMigration = nullptr, char const* ritualMigration = nullptr, bool includeEscape = false,
    char const* escapeMigration = nullptr)
{
    std::string questList = includeQuarry ? "(25442,25890,25900,25907,25908,25909,25916,25917,25919,25989,25990,25991,25993)" :
        "(25442,25890,25900,25907,25908)";
    if (includeEscape)
        questList.replace(questList.size() - 1, 1, ",25536,25592,25921,25922,25995,25996)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const spawns = "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(160678,160680)";
    WorldDatabase.DirectExecute((spawns + (includeQuarry ? " OR (map=0 AND areaId=4962 AND id IN(41466,41467,41494,41495,41520,41540,41810))" : "") +
        (includeEscape ? " OR guid IN(160842,161693,161779)" : "")).c_str());
    std::string const templates = "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE "
        "entry IN(39397,39875,40161,40162,40163,40398,41531,41562,41731,41778,41779,41785,41788,41795,42013,48908)";
    WorldDatabase.DirectExecute((templates + (includeQuarry ? " OR entry IN(39179,41466,41467,41494,41495,41520,41540,41555,41633,41810)" :
        captureMigration ? " OR entry=41520" : "") + (includeEscape ? " OR entry IN(40642,40917,41776,41801)" : "")).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + questList).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + questList).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN" + questList).c_str());
    std::string const conditions = "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + questList + ") OR "
        "(SourceTypeOrReferenceId IN(14,15) AND SourceGroup=11525) OR (SourceTypeOrReferenceId=17 AND SourceEntry=75342)";
    WorldDatabase.DirectExecute((conditions + (includeQuarry ? " OR (SourceTypeOrReferenceId IN(13,17,18) AND SourceEntry IN(77664,77682,77684))"
        " OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(41494,41495,41520))" : "") +
        (includeEscape ? " OR (SourceTypeOrReferenceId=18 AND SourceEntry=86358)" : "")).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(0,11525)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(0,11525)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(41531,40398,41633,41788,41801)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");

    for (char const* table : {"creature_template", "quest_objectives", "conditions", "gossip_menu_option", "creature_text", "spell_script_names"})
    {
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(result && result->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The Making Contact probe only writes connection-local tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE quest_objectives ADD PRIMARY KEY(ID)");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY(MenuID,OptionID)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
        "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID,Text(64))");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");

    // Keep the other deployed zone bindings available when the real zone registration runs.
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry "
        "WHEN 39397 THEN 'npc_vashjir_damplight_attacker' WHEN 40162 THEN 'npc_vashjir_damplight_attacker' "
        "WHEN 40161 THEN 'npc_vashjir_damplight_fathom_lord' WHEN 40163 THEN 'npc_vashjir_damplight_defense' "
        "WHEN 40398 THEN 'npc_vashjir_gadra_spirit' WHEN 42013 THEN 'npc_vashjir_dominated_shark' "
        "WHEN 41731 THEN 'npc_vashjir_overseer_idrakess' WHEN 41795 THEN 'npc_vashjir_idrakess_mistress' END "
        "WHERE entry IN(39397,40161,40162,40163,40398,41731,41795,42013)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_vashjir_injured_lookout' WHERE entry IN(41562,41779)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_vashjir_losing_ground_seahorse' WHERE entry=48908");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
        "(75312,'spell_vashjir_damplight_tsunami'),(78287,'spell_vashjir_orb_of_suggestion'),"
        "(78296,'spell_vashjir_eat_naga'),(78297,'spell_vashjir_shark_return'),"
        "(77897,'spell_vashjir_remove_idrakess_sphere')");
    if (!escapeMigration)
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry "
            "WHEN 41788 THEN 'npc_vashjir_erunak_escape_guide' ELSE 'npc_vashjir_swiftfin_escape' END "
            "WHERE entry IN(41778,41785,41788)");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
            "(77927,'spell_vashjir_swiftfin_launch'),(86358,'spell_vashjir_swiftfin_instruction')");
    }
    if (migration)
        ApplyFixtureMigration(migration);
    if (includeQuarry || captureMigration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
            "source_type=0 AND entryorguid IN(41466,41467,41494,41495,41520)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(41520,39179,41776)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41466,41467,41495,41520)");
        for (char const* table : {"creature", "smart_scripts", "npc_spellclick_spells"})
        {
            auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(result && result->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The Nespirah quarry probe only writes connection-local tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
        WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY(entryorguid,source_type,id,link)");
        if (includeEscape)
            WorldDatabase.DirectExecute("ALTER TABLE npc_spellclick_spells ADD PRIMARY KEY(npc_entry,spell_id)");
        if (quarryMigration)
            ApplyFixtureMigration(quarryMigration, 1);
        if (captureMigration)
            ApplyFixtureMigration(captureMigration);
    }
    if (ritualMigration || escapeMigration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(77621,77936,77959)");
        auto result = WorldDatabase.Query("SHOW CREATE TABLE spell_target_position");
        Require(result && result->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The ritual test only writes connection-local destinations");
        WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(ID)");
        if (ritualMigration)
            ApplyFixtureMigration(ritualMigration);
        if (escapeMigration)
        {
            Require(includeEscape && includeQuarry, "The escape probe only writes connection-local creatures and spellclick bindings");
            ApplyFixtureMigration(escapeMigration);
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + questList);
    LoadBarrensQuests(query.c_str(), (includeQuarry ? 13 : 5) + (includeEscape ? 6 : 0));
    if (migration)
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_SPEAKTO);
    if (ritualMigration)
        for (uint32 id : {AllianceRitual, HordeRitual})
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_SPEAKTO);
    if (includeQuarry)
        for (uint32 id : {SlaveLabor, 25909u, 25989u})
        {
            auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
            auto addon = WorldDatabase.PQuery("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=%u", id);
            Require(addon && addon->Fetch()[0].GetUInt32() == 1, "A quarry quest lacks its native provided item count");
            quest->SourceItemIdCount = 1;
            if (auto previous = WorldDatabase.PQuery("SELECT ID FROM quest_template_addon WHERE NextQuestID=%u", id))
                do
                {
                    int32 const questId = previous->Fetch()[0].GetInt32();
                    if (std::find(quest->prevQuests.begin(), quest->prevQuests.end(), questId) == quest->prevQuests.end())
                        quest->prevQuests.push_back(questId);
                } while (previous->NextRow());
        }

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCText();
    if (includeQuarry)
    {
        sObjectMgr->LoadNPCSpellClickSpells();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sSpellMgr->LoadSpellLinked();
    }
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (ritualMigration || escapeMigration)
        sSpellMgr->LoadSpellTargetPositions();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    if (includeQuarry)
    {
        sSmartScriptMgr->LoadSmartAIFromDB();
        LootIdSet loaded;
        LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    }
    if (captureMigration)
    {
        // The probe registers the Vashj'ir module and validates the affected spell binding.
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute(escapeMigration ? "DELETE FROM spell_script_names WHERE spell_id NOT IN(77682,77927,86358)" :
            "DELETE FROM spell_script_names WHERE spell_id<>77682");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptDataStore->LoadSpellScriptNames();
    }
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_vashjir();
    sScriptMgr->SwapScriptContext(true);
    if (captureMigration)
        sScriptDataStore->ValidateSpellScripts();

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void BeginContact(LootPlayer& player, Creature& duarn, bool expected, uint32 option = 0)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = duarn.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    bool const available = gossip.GetMenuId() == GossipMenu && gossip.GetItem(option);
    Require(available == expected, "Duarn's original option does not match the quest attempt");
    if (!available)
        return;

    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = duarn.GetGUID();
    select.GossipID = gossip.GetMenuId();
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckContact()
{
    char const* migration = std::getenv("LEGION_NESPIRAH_CONTACT_MIGRATION");
    bool const fixed = migration && *migration;
    LoadContact(fixed ? migration : nullptr, false, nullptr, std::getenv("LEGION_NESPIRAH_CAPTURE_MIGRATION"));
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& guide = Actor(map, 39875, 160678);
    auto& duarn = Actor(map, Duarn, 160680);
    auto const race = std::getenv("LEGION_NESPIRAH_HORDE") ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(map, "Nespirah contact"), map, 6601992, guide.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(PearlOfWisdom);
    Accept(player, guide, Nespirah);
    Require(player.IsActiveQuest(Nespirah), "The outside questgiver did not start Nespirah");
    Move(player, duarn.GetPosition());
    RefreshZone(player);
    Reward(player, duarn, Nespirah);
    Require(player.GetQuestRewardStatus(Nespirah), "The existing Nespirah handoff to the chamber failed");

    Accept(player, duarn, QuestId);
    if (!fixed)
    {
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The old quest should reproduce completion before dialogue");
        BeginContact(player, duarn, false);
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(SlaveLabor), false) &&
            player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(StickItToThem), false),
            "Both follow-up offers should reproduce admission before the Making Contact reward");
        std::cout << "EXPECTED COUNTERFACTUAL the native handoff works but Making Contact completes on acceptance and both follow-up quests open early\n";
        player.GetSession()->SetPlayer(nullptr);
        return;
    }

    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Duarn),
        "Making Contact completed before the player spoke to Duarn");
    for (uint32 followup : {SlaveLabor, StickItToThem})
    {
        Accept(player, duarn, followup);
        Require(!player.IsActiveQuest(followup), "The native follow-up packet was accepted without the Making Contact reward");
    }

    player.CompleteQuest(QuestId);
    Reward(player, duarn, QuestId);
    Require(!player.GetQuestRewardStatus(QuestId) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "The native reward packet accepted the historical COMPLETE state without the dialogue");
    Require(!player.TalkedToCreature(Duarn, duarn.GetGUID()) && !player.GetQuestObjectiveData(QuestId, Duarn),
        "A generic talk receipt bypassed the personal dialogue");

    LootPlayer late(KeepSession(map, "Nespirah contact late listener"), map, 6601993, duarn.GetPosition());
    LootPlayer retried(KeepSession(map, "Nespirah contact retried listener"), map, 6601994, duarn.GetPosition());
    LootPlayer bystander(KeepSession(map, "Nespirah contact bystander"), map, 6601995, duarn.GetPosition());
    for (LootPlayer* companion : {&late, &retried, &bystander})
    {
        PrepareVisitor(*companion, race);
        companion->SetLevel(82);
        companion->SetRewardedQuest(Nespirah);
    }
    Accept(late, duarn, QuestId);
    Accept(retried, duarn, QuestId);
    BeginContact(bystander, duarn, false);

    auto advance = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        {
            duarn.Update(100);
            for (LootPlayer* listener : {&player, &late, &retried, &bystander})
                listener->Unit::Update(100);
        }
    };

    BeginContact(player, duarn, true);
    BeginContact(retried, duarn, true);
    advance(4000);
    BeginContact(player, duarn, true);
    BeginContact(late, duarn, true);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = retried.FindQuestSlot(QuestId);
    retried.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Accept(retried, duarn, QuestId);
    advance(4900);
    Require(!player.GetQuestObjectiveData(QuestId, Duarn), "The first listener received credit before the final reply");
    advance(1900);
    std::cout << "POINT first contact " << uint32(player.GetQuestStatus(QuestId)) << ':' << player.GetQuestObjectiveData(QuestId, Duarn)
        << ' ' << uint32(late.GetQuestStatus(QuestId)) << ':' << late.GetQuestObjectiveData(QuestId, Duarn)
        << ' ' << uint32(retried.GetQuestStatus(QuestId)) << ':' << retried.GetQuestObjectiveData(QuestId, Duarn)
        << ' ' << uint32(bystander.GetQuestStatus(QuestId)) << ':' << bystander.GetQuestObjectiveData(QuestId, Duarn)
        << " script=" << duarn.GetCreatureTemplate()->ScriptID << '/' << duarn.LastUsedScriptID
        << " in-range=" << duarn.IsWithinDistInMap(&player, 18.0f) << " line-of-sight=" << duarn.IsWithinLOSInMap(&player) << '\n';
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !late.GetQuestObjectiveData(QuestId, Duarn) &&
        !retried.GetQuestObjectiveData(QuestId, Duarn) && !bystander.GetQuestObjectiveData(QuestId, Duarn),
        "The first dialogue incorrectly set progress for a late, previously abandoned or ineligible player");
    advance(4200);
    Require(late.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The late listener did not finish their own dialogue");

    BeginContact(retried, duarn, true);
    advance(4000);
    Move(retried, guide.GetPosition());
    RefreshZone(retried);
    advance(1200);
    Move(retried, duarn.GetPosition());
    RefreshZone(retried);
    advance(6000);
    Require(!retried.GetQuestObjectiveData(QuestId, Duarn), "An interrupted dialogue credited a returning player");
    BeginContact(retried, duarn, true);
    advance(11000);
    Require(retried.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The retried dialogue did not finish from Duarn's actual menu");

    Reward(player, duarn, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Duarn did not reward the genuine contact attempt");
    for (uint32 followup : {SlaveLabor, StickItToThem})
    {
        Accept(player, duarn, followup);
        Require(player.IsActiveQuest(followup), "A real Making Contact reward did not unlock the original follow-up offer");
    }

    for (LootPlayer* listener : {&player, &late, &retried, &bystander})
        listener->GetSession()->SetPlayer(nullptr);
    std::cout << "PASS the original Nespirah handoff, personal timed Duarn dialogue, rejected legacy reward, cancellation and reentry, and both follow-up offers\n";
}
}

#ifndef NESPIRAH_CONTACT_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckContact, false); }
#endif
