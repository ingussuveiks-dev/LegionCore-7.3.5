#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "ScriptSystem.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_lost_isle();

namespace
{
constexpr uint32 LostIsles = 648, ToTheCliffs = 14240, GetToTheGyrochoppa = 14241, PreciousCargo = 14242;
constexpr uint32 GallywixLaborMine = 25109, Ideas = 25110, MoraleBoost = 25122, Gyrochoppa = 36143, Greely = 39199;
constexpr uint32 Keys = 49424, Cola = 52483, RescueCola = 52484;
constexpr Material Pilot{36129, 190178, Keys, 1};
constexpr Material Overseer{39193, 242563, Cola, 1};

void LoadKeysAndCola()
{
    std::string const quests = "(14237,14240,14241,14242,14243,14245,14326,24864,24958,25109,25110,25122,25123,25124,25125,25184,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(190104,190105,190178,190106,242591,242563)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(36129,39193)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14241,14242,25110,25122,25123)) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(68386,68387,73603,73604,73631)) OR "
        "(SourceTypeOrReferenceId=1 AND SourceEntry IN(49424,52483,52484))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(67852,67853,73065,73568,73607)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36112,36145,39199)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36112,36143,39199)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=14242");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint SELECT * FROM legion_world.script_waypoint WHERE entry=36143");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"conditions", "creature_template", "spell_area", "spell_script_names"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The quest probe requires isolated data before mutations");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=33 WHERE area=4720 AND quest_end=14326 AND quest_end_status=74 AND "
        "((spell=67852 AND quest_start=14237) OR (spell=67853 AND quest_start=14241))");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=73065 AND quest_start=24958 AND quest_end=25184 AND quest_end_status=66");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling: real lure owner')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73746,'spell_lost_isles_summon_mine_cart' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73746 AND ScriptName='spell_lost_isles_summon_mine_cart')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73755,'spell_lost_isles_mine_cart_exit' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73755 AND ScriptName='spell_lost_isles_mine_cart_exit')");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart_offer',AIName='' WHERE entry=39341 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart' WHERE entry=39329 AND ScriptName=''");
    if (auto const* path = std::getenv("LEGION_LOST_ISLES_KEYS_COLA_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The staged Greely phase migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 17);
    sObjectMgr->LoadNPCSpellClickSpells();
    for (uint32 id : {MoraleBoost, 25123u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(quest && quest->ExclusiveGroup == -25122, "The original mine quests must retain their prerequisite group");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadQuestStartScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptSystemMgr->LoadScriptWaypoints();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});

    // Keep the original loot eligibility and make the low-rate corpse drops reproducible.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 40.f);
}

void PrepareQuestVisitor(LootPlayer& player)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckKeys(Map& map)
{
    auto& brax = *Spawn(map, 36112, 190104);
    auto& aircraft = *Spawn(map, 36127, 190105);
    LootPlayer player(KeepSession(map, "Lost Isles Gyrochoppa"), map, 361410, brax.GetPosition());
    PrepareQuestVisitor(player);
    player.SetRewardedQuest(14237);
    VisitMulgore(player, brax);
    Accept(player, brax, GetToTheGyrochoppa);
    Require(!player.IsActiveQuest(GetToTheGyrochoppa), "Brax must require the original To the Cliffs reward");
    player.SetRewardedQuest(ToTheCliffs);
    Accept(player, brax, GetToTheGyrochoppa);
    Require(player.IsActiveQuest(GetToTheGyrochoppa), "The original Brax must offer Get to the Gyrochoppa");
    LootMaterial(player, map, Pilot, 1);
    VisitMulgore(player, aircraft);
    Reward(player, aircraft, GetToTheGyrochoppa);
    Require(player.GetQuestRewardStatus(GetToTheGyrochoppa) && !player.GetItemCount(Keys), "The aircraft must consume the pilot's key through the genuine reward");
    Accept(player, aircraft, PreciousCargo);
    Require(player.IsActiveQuest(PreciousCargo), "The same aircraft must offer Precious Cargo");
    Advance(player, 1500);
    auto* rider = player.GetVehicleCreatureBase();
    Require(rider && rider->GetEntry() == Gyrochoppa && rider->ToTempSummon() &&
        rider->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Precious Cargo acceptance must create and board the native aircraft");
    player.ExitVehicle();
    Abandon(player, PreciousCargo);
    std::cout << "PASS Quest 14241 original pilot loot, aircraft reward and native Precious Cargo boarding" << std::endl;
}

void CheckCola(Map& map)
{
    auto& assistant = *Spawn(map, 38124, 242591);
    LootPlayer owner(KeepSession(map, "Lost Isles Greely owner"), map, 361411, assistant.GetPosition());
    LootPlayer other(KeepSession(map, "Lost Isles Greely visitor"), map, 361412, assistant.GetPosition());
    for (auto* player : {&owner, &other})
    {
        PrepareQuestVisitor(*player);
        player->SetRewardedQuest(24958);
        VisitMulgore(*player, assistant);
    }
    Require(assistant.InSamePhase(&owner) && owner.HasAura(73065), "The original mine phase must expose Assistant Greely");
    Accept(owner, assistant, Ideas);
    Require(!owner.IsActiveQuest(Ideas), "The original mine prerequisite must gate Ideas");
    owner.SetRewardedQuest(GallywixLaborMine);
    Accept(owner, assistant, Ideas);
    Require(owner.IsActiveQuest(Ideas), "Assistant Greely must offer Ideas in the labor mine");
    LootMaterial(owner, map, Overseer, 1);
    VisitMulgore(owner, assistant);
    Reward(owner, assistant, Ideas);
    Require(owner.GetQuestRewardStatus(Ideas) && !owner.GetItemCount(Cola), "Greely must consume the real cola and reward Ideas");
    if (!std::getenv("LEGION_LOST_ISLES_KEYS_COLA_BASELINE"))
        Require(owner.HasAura(73607), "The actual reward must apply the native first-summon aura before the cart quest");
    Advance(owner, 1500);
    std::list<Creature*> followers;
    owner.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    if (std::getenv("LEGION_LOST_ISLES_KEYS_COLA_BASELINE"))
    {
        Require(followers.empty() && owner.GetSummonList(Greely)->empty(), "The old reward must reproduce each suppressed summon");
        std::cout << "EXPECTED COUNTERFACTUAL Quest 25110 does not create Assistant Greely after genuine reward" << std::endl;
        return;
    }
    Require(followers.size() == 1, "The native reward spell must create one Assistant Greely");
    auto& follower = *followers.front();
    Require(follower.ToTempSummon() && follower.ToTempSummon()->GetSummonerGUID() == owner.GetGUID(), "The follow-up Greely must belong to the rewarded player");
    Require(follower.IsInPersonnalVisibilityList(owner.GetGUID()) &&
        !follower.IsInPersonnalVisibilityList(other.GetGUID()), "The native summon properties must publish Greely only to her owner");
    follower.Update(200);
    Require(follower.GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "The original follow-up Greely must follow her owner");
    VisitMulgore(other, follower);
    Accept(other, follower, MoraleBoost);
    Require(!other.IsActiveQuest(MoraleBoost) && !other.GetItemCount(RescueCola), "A visitor must not gain the reward owner's next quest or cola");
    VisitMulgore(owner, follower);
    Accept(owner, follower, MoraleBoost);
    Require(owner.IsActiveQuest(MoraleBoost) && owner.GetItemCount(RescueCola) == 1, "The summoned Greely must offer Morale Boost with its separate quest item");
    Abandon(owner, MoraleBoost);
    Require(!owner.GetItemCount(RescueCola), "Abandoning Morale Boost must remove its starter cola");
    Tick(owner, 12000);
    followers.clear();
    owner.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    Require(followers.size() == 1 && followers.front() == &follower, "The original follow-up Greely must remain available without a duplicate");
    ObjectGuid const first = follower.GetGUID();
    follower.ToTempSummon()->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    VisitMulgore(owner, assistant);
    Require(owner.HasAura(73607) && owner.HasAura(73568), "The original mine entry checks must permit the first-summon and visibility auras");
    Tick(owner, 1500);
    followers.clear();
    owner.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    Require(followers.size() == 1 && followers.front()->GetGUID() != first &&
        followers.front()->ToTempSummon()->GetSummonerGUID() == owner.GetGUID(), "Mine-entry recovery must restore one missing personal assistant");
    // The full cart ride is exercised by NativeLostIslesMineCart. Drive its
    // normal quest completion dispatcher here to check the earlier actor.
    owner.AddQuest(sQuestDataStore->GetQuestTemplate(25184), nullptr);
    Require(owner.GetQuestStatus(25184) == QUEST_STATUS_INCOMPLETE, "The mine handoff must stay open while the ride is active");
    owner.CompleteQuest(25184);
    VisitMulgore(owner, assistant);
    Tick(owner, 1500);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "POINT Greely mine exit first-summon=" << owner.HasAura(73607)
        << " visibility=" << owner.HasAura(73568) << " owned-summons=" << owner.GetSummonList(Greely)->size() << std::endl;
    Require(!owner.HasAura(73607) && !owner.HasAura(73568) && owner.GetSummonList(Greely)->empty(),
        "Completing the ride must close both mine auras and remove its earlier assistant");
    std::cout << "PASS Quest 25110 original Overseer loot, native reward summon and Morale Boost source item" << std::endl;
}

void CheckKeysAndCola()
{
    LoadKeysAndCola();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    CheckKeys(map);
    CheckCola(map);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKeysAndCola, false); }
