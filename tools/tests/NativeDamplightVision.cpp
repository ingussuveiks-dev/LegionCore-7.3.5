#define main ClutchRescueProbeMain
#include "NativeClutchRescue.cpp"
#undef main
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MovementPackets.h"
#include "NPCPackets.h"

void AddSC_zone_vashjir();

namespace
{
constexpr uint32 WardenTime = 27708;
constexpr uint32 GreatDivide = 25471;
constexpr uint32 LoomingThreat = 25334;
constexpr uint32 SpiritVision = 75492;
constexpr uint32 SpiritCredit = 40307;

void LoadDamplight(bool defense = false, bool pursuit = false)
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, pursuit ? " WHERE ID IN(25164,25221,25222,25884,27708,25471,25334)" :
        defense ? " WHERE ID IN(25164,25221,25884,27708,25471,25334)" : " WHERE ID IN(25884,27708,25471,25334)");
    LoadBarrensQuests(query.c_str(), pursuit ? 7 : defense ? 6 : 4);
    if (defense)
    {
        auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=25221");
        Require(bool(provided), "Toshe's Rundown package is missing");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(25221))->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const spawnQuery = "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "guid IN(160633,160634,160656,160657,160658,160659,160765,161107,161402,161904,161927,259907) OR guid BETWEEN 164119 AND 164126";
    WorldDatabase.DirectExecute((spawnQuery + (pursuit ? " OR (map=0 AND (id=40174 OR guid=161928))" : "")).c_str());
    std::string const templateQuery = "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE "
        "entry IN(39226,39387,39389,39397,39411,39874,39877,40161,40162,40163,40307,40375,40398,40830,40831,41341,41344,41530,41896,42013)";
    WorldDatabase.DirectExecute((templateQuery + (pursuit ? " OR entry IN(40054,40174,40382)" : "")).c_str());
    std::string const relationSet = pursuit ? " WHERE quest IN(25164,25221,25222,27708,25471,25334)" :
        " WHERE quest IN(25164,25221,27708,25471,25334)";
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter" + relationSet).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender" + relationSet).c_str());
    std::string const conditionQuery = "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(25164,25221,27708,25471,25334)) OR "
        "(SourceTypeOrReferenceId IN(14,15) AND SourceGroup=39226) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(39226,40398,4039800)) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup IN(5006,5047,5144,5145)) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(78290,78296))";
    WorldDatabase.DirectExecute((conditionQuery + (pursuit ? " OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry=75342)" : "")).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(5006,5047,5144,5145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_phase SELECT * FROM legion_world.spell_phase WHERE id IN(74391,74858,75492,81811,74848,74385,74849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(0,39226)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=39226");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(39226,39397,40162,40398,41996)) OR (source_type=9 AND entryorguid=4039800)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(75312,78287,78296,78297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(39226,40161,40398)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(74391,75492)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell SELECT * FROM legion_world.spell_linked_spell WHERE "
        "ABS(spell_trigger) IN(74391,74858,75492,81811) OR ABS(spell_effect) IN(74391,74858,75492,81811)");
    std::string const lootQuery = "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template";
    WorldDatabase.DirectExecute((lootQuery + (pursuit ? " WHERE Entry IN(39397,40161,40162,40174,40382,41530)" :
        defense ? " WHERE Entry IN(39397,40161,40162,41530)" : " WHERE Entry=41530")).c_str());
    char const* migration = std::getenv("LEGION_DAMPLIGHT_MIGRATION");
    if (migration)
    {
        for (char const* table : {"creature", "creature_template", "creature_text", "smart_scripts", "conditions", "spell_script_names"})
        {
            auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(result && result->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "Damplight must only alter connection-local fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
            "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        ApplyFixtureMigration(std::getenv("LEGION_CLUTCH_SHARK_MIGRATION"));
        ApplyFixtureMigration(migration);
        if (char const* defenseMigration = std::getenv("LEGION_DAMPLIGHT_DEFENSE_MIGRATION"))
        {
            WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
            WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID,Text(64))");
            WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY(entryorguid,source_type,id,link)");
            ApplyFixtureMigration(defenseMigration);
            if (char const* pursuitMigration = std::getenv("LEGION_VASHJIR_RUNDOWN_MIGRATION"))
            {
                ApplyFixtureMigration(pursuitMigration);
                if (char const* placements = std::getenv("LEGION_VASHJIR_RUNDOWN_PLACEMENTS"))
                {
                    WorldDatabase.DirectExecute("DELETE FROM creature WHERE map=0 AND id IN(39877,40174)");
                    ApplyFixtureMigration(placements, 1);
                }
            }
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    if (pursuit)
        sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadSpellPhaseInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (migration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_zone_vashjir();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void VisitGadra(Player& player, Creature& gadra, bool allowed)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = gadra.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(bool(gossip.GetItem(0)) == allowed, "The native trance gossip admission differs from the accepted quest");
    if (!allowed)
        return;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = gadra.GetGUID();
    select.GossipID = gossip.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void RefreshZone(Player& player)
{
    auto zone = player.GetZoneId();
    auto area = player.GetAreaId();
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().NotifyStoresReloaded();
}

void AcknowledgeNearTeleport(Player& player)
{
    Require(player.IsBeingTeleportedNear(), "The server did not publish the requested near teleport");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    RefreshZone(player);
}

void BeginVision(LootPlayer& player, Creature& gadra)
{
    Accept(player, gadra, LoomingThreat);
    Require(player.IsActiveQuest(LoomingThreat), "Gadra did not offer The Looming Threat after Across the Great Divide");
    VisitGadra(player, gadra, true);
    for (uint32 elapsed = 0; elapsed < 4000 && !player.IsBeingTeleportedNear(); elapsed += 100)
        player.Unit::Update(100);
    AcknowledgeNearTeleport(player);
}

void RewardVision(LootPlayer& player, Creature& spirit, Creature& gadra)
{
    std::cout << "VISION REWARD " << player.GetExactDist(&spirit) << ' ' << player.CanInteractWithQuestGiver(&spirit)
        << ' ' << spirit.hasInvolvedQuest(LoomingThreat) << ' ' << spirit.IsHostileTo(&player) << ' '
        << player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(LoomingThreat), false) << ' '
        << player.GetQuestStatus(LoomingThreat) << ' ' << player.GetPhaseMask() << '\n';
    Reward(player, spirit, LoomingThreat);
    Require(player.GetQuestRewardStatus(LoomingThreat), "The visible spirit did not reward the completed vision");
    for (uint32 elapsed = 0; elapsed < 5000 && !player.IsBeingTeleportedNear(); elapsed += 100)
        player.Unit::Update(100);
    AcknowledgeNearTeleport(player);
    Require(player.GetExactDist(&gadra) <= 15.f && !player.HasAura(SpiritVision), "The native return left a trance aura or missed Gadra");
}

void CheckDamplight()
{
    LoadDamplight();
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& erunak = Actor(map, 41341, 161402);
    auto& rendel = Actor(map, 41344, 161107);
    auto& warden = Actor(map, 41530, 160765);
    auto& gadra = Actor(map, 39226, 160656);
    LootPlayer player(KeepSession(map, "Vashj'ir Warden and Gadra"), map, 6601978, rendel.GetPosition());
    PrepareVisitor(player, std::getenv("LEGION_DAMPLIGHT_HORDE") ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    player.SetClientControl(&player, true);
    Accept(player, rendel, WardenTime);
    Require(!player.IsActiveQuest(WardenTime), "Rendel offered Warden before the High Water reward");
    player.SetRewardedQuest(HighWater);
    Accept(player, rendel, WardenTime);
    Require(player.IsActiveQuest(WardenTime), "The actual Warden starter did not accept the High Water reward");
    Move(player, warden.GetPosition());
    RefreshZone(player);
    ClutchPet pet(player, map);
    pet.DealDamage(&warden, uint32(std::ceil(double(warden.GetHealth(&pet)) * warden.GetHealthMultiplierForTarget(&pet))) + 1);
    player.Unit::Update(200);
    Require(!warden.IsAlive() && player.GetQuestStatus(WardenTime) == QUEST_STATUS_COMPLETE,
        "Azjakir's real death did not credit the eligible pet owner");
    Move(player, erunak.GetPosition());
    Reward(player, erunak, WardenTime);
    Require(player.GetQuestRewardStatus(WardenTime), "Erunak did not reward the actual Warden kill");
    Accept(player, erunak, GreatDivide);
    Require(player.GetQuestStatus(GreatDivide) == QUEST_STATUS_COMPLETE, "The actual Great Divide handoff did not open after the Warden reward");
    Move(player, gadra.GetPosition());
    RefreshZone(player);
    Reward(player, gadra, GreatDivide);
    Require(player.GetQuestRewardStatus(GreatDivide), "Gadra did not reward Across the Great Divide");
    std::cout << "PASS original Azjakir pet kill, Erunak reward, Great Divide and Gadra arrival\n";

    VisitGadra(player, gadra, false);
    auto& spirit = Actor(map, 40398, 259907);
    BeginVision(player, gadra);
    for (uint32 id : {74391u, 74858u, 75492u, 81811u, 74848u, 74385u, 74849u})
        if (auto info = sSpellMgr->GetSpellInfo(id))
        {
            std::cout << "VISION SPELL " << id << ' ' << info->GetDuration() << " active=" << player.HasAura(id);
            for (auto const* effect : info->Effects)
                if (effect && effect->Effect)
                    std::cout << ' ' << effect->Effect << '/' << effect->ApplyAuraName << '/' << effect->MiscValue << '/' << effect->TriggerSpell;
            std::cout << '\n';
        }
    std::cout << "VISION " << player.GetAreaId() << ' ' << player.GetPhaseMask() << ' ' << spirit.GetPhaseMask()
        << ' ' << player.HasAura(SpiritVision) << ' ' << player.GetExactDist(&spirit) << '\n';
    Require(!player.IsBeingTeleportedNear() && player.GetExactDist(&spirit) < 10.f, "The native transfer did not reach the vision actor");
    Require(player.InSamePhase(&spirit) && player.HasAura(SpiritVision), "The native aura and phase did not admit the vision actor");
    if (std::getenv("LEGION_DAMPLIGHT_HORDE") && !std::getenv("LEGION_DAMPLIGHT_MIGRATION"))
    {
        Require(spirit.IsHostileTo(&player) && !player.CanInteractWithQuestGiver(&spirit),
            "The original spirit's Horde hostility did not reproduce");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the phase-visible original spirit refused Horde interaction\n";
        return;
    }

    if (std::getenv("LEGION_DAMPLIGHT_PAIR"))
    {
        bool const fixed = std::getenv("LEGION_DAMPLIGHT_MIGRATION") != nullptr;
        LootPlayer late(KeepSession(map, "Second Gadra vision"), map, 6601979, gadra.GetPosition());
        PrepareVisitor(late, RACE_HUMAN);
        late.SetLevel(80);
        late.SetClientControl(&late, true);
        late.SetRewardedQuest(GreatDivide);
        bool lateCreditedEarly = false;
        for (uint32 elapsed = 0; elapsed < 73000; elapsed += 100)
        {
            if (elapsed == 17000)
                BeginVision(late, gadra);
            if (elapsed % 2000 == 0)
            {
                spirit.AI()->MoveInLineOfSight_Safe(&player);
                if (elapsed >= 17000)
                    spirit.AI()->MoveInLineOfSight_Safe(&late);
            }
            spirit.Update(100);
            player.Unit::Update(100);
            late.Unit::Update(100);
            if (elapsed == 40000)
            {
                Require(player.GetQuestStatus(LoomingThreat) == QUEST_STATUS_COMPLETE, "The first listener did not finish its vision");
                lateCreditedEarly = late.GetQuestStatus(LoomingThreat) == QUEST_STATUS_COMPLETE;
                std::cout << "VISION FIRST WINDOW " << player.GetQuestObjectiveData(LoomingThreat, SpiritCredit) << ' '
                    << late.GetQuestObjectiveData(LoomingThreat, SpiritCredit) << '\n';
            }
        }
        std::cout << "VISION both " << player.GetQuestObjectiveData(LoomingThreat, SpiritCredit) << ' '
            << late.GetQuestObjectiveData(LoomingThreat, SpiritCredit) << '\n';
        if (!fixed)
        {
            Require(lateCreditedEarly, "The original shared dialogue did not reproduce premature credit for the late listener");
            std::cout << "EXPECTED COUNTERFACTUAL the shared original spirit credited the late listener before that player's final dialogue\n";
        }
        else
        {
            Require(!lateCreditedEarly && late.GetQuestStatus(LoomingThreat) == QUEST_STATUS_COMPLETE,
                "The late listener did not receive exactly its own vision credit");
            RewardVision(player, spirit, gadra);
            RewardVision(late, spirit, gadra);
            std::cout << "PASS two listeners in the same phased vision each completed a full timeline and received the native return\n";

            LootPlayer cancelled(KeepSession(map, "Cancelled Gadra vision"), map, 6601980, gadra.GetPosition());
            PrepareVisitor(cancelled, RACE_HUMAN);
            cancelled.SetLevel(80);
            cancelled.SetClientControl(&cancelled, true);
            cancelled.SetRewardedQuest(GreatDivide);
            BeginVision(cancelled, gadra);
            spirit.AI()->MoveInLineOfSight_Safe(&cancelled);
            spirit.Update(12000);
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = cancelled.FindQuestSlot(LoomingThreat);
            cancelled.GetSession()->HandleQuestLogRemoveQuest(abandon);
            sScriptMgr->OnUpdate(&cancelled, 100);
            AcknowledgeNearTeleport(cancelled);
            std::cout << "VISION ABANDON distance=" << cancelled.GetExactDist(&gadra) << " aura=" << cancelled.HasAura(SpiritVision)
                << " entryAura=" << cancelled.HasAura(74391) << " active=" << cancelled.IsActiveQuest(LoomingThreat) << '\n';
            Require(cancelled.GetExactDist(&gadra) <= 15.f && !cancelled.HasAura(SpiritVision) && !cancelled.IsActiveQuest(LoomingThreat),
                "Abandoning left the player in the trance or advanced the quest");
            Move(cancelled, gadra.GetPosition());
            RefreshZone(cancelled);
            BeginVision(cancelled, gadra);
            for (uint32 elapsed = 0; elapsed < 32000; elapsed += 100)
            {
                if (elapsed % 2000 == 0)
                    spirit.AI()->MoveInLineOfSight_Safe(&cancelled);
                spirit.Update(100);
                cancelled.Unit::Update(100);
                if (elapsed == 20000)
                    Require(!cancelled.GetQuestObjectiveData(LoomingThreat, SpiritCredit), "The old cancelled dialogue advanced the new attempt");
            }
            Require(cancelled.GetQuestStatus(LoomingThreat) == QUEST_STATUS_COMPLETE, "The new attempt did not finish its own dialogue");
            RewardVision(cancelled, spirit, gadra);
            cancelled.GetSession()->SetPlayer(nullptr);
            std::cout << "PASS actual abandonment escaped the trance and reacceptance required a new full vision\n";
        }
        late.GetSession()->SetPlayer(nullptr);
        player.GetSession()->SetPlayer(nullptr);
        return;
    }
    for (uint32 elapsed = 0; elapsed < 40000; elapsed += 100)
    {
        if (elapsed % 2000 == 0)
            spirit.AI()->MoveInLineOfSight_Safe(&player);
        spirit.Update(100);
        player.Unit::Update(100);
    }
    std::cout << "VISION objective=" << player.GetQuestObjectiveData(LoomingThreat, SpiritCredit) << '\n';
    Require(player.GetQuestStatus(LoomingThreat) == QUEST_STATUS_COMPLETE, "The visible spirit did not complete the dialogue objective");
    RewardVision(player, spirit, gadra);
    std::cout << "PASS original trance, timed dialogue, spirit reward and return to Gadra\n";
    player.GetSession()->SetPlayer(nullptr);
}
}

#ifndef DAMPLIGHT_VISION_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDamplight, false); }
#endif
