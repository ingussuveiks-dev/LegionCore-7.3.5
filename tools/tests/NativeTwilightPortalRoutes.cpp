#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "GameObjectPackets.h"

void AddSC_twilight_shores();

namespace
{
constexpr uint32 MuddiedWaters = 26784, CementingOurVictory = 26788, Warchief = 26798;
constexpr uint32 TraitorsBait = 26830, ReturnToHighlands = 26840;
constexpr uint32 AnyPortal = 27537, TheWayIsOpen = 27545, FirebeardsPatrol = 27621;

void LoadPortalRoutes(char const* migration)
{
    std::string const quests = "(26784,26788,26798,26830,26840,27537,27545,27621,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Twilight portal checks require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(264165,152856,152933,152960,153766,154072)");
    shadow("creature_template", "1=1");
    shadow("gameobject", "guid IN(107767,108361,540900,540901)");
    shadow("gameobject_template", "entry IN(204876,205248,207686,207694)");
    shadow("spell_target_position", "id IN(82450,82621,85545,85546)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId=17 AND SourceEntry IN(82450,82621,85545,85546))");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    shadow("spell_script_names", "spell_id IN(88983,91976)");
    if (migration)
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_highbank_parting_package' WHERE entry=49384");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_gullet_spirit_shrine' WHERE entry IN(47838,47839,47840)");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 88983,'spell_gullet_purifying_light' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=88983 AND ScriptName='spell_gullet_purifying_light')");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) SELECT 91976,'spell_highbank_plant_parting_package' "
            "WHERE NOT EXISTS(SELECT 1 FROM spell_script_names WHERE spell_id=91976 AND ScriptName='spell_highbank_plant_parting_package')");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Twilight portal migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto const portals = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id IN (204876,205248)");
    Require(portals && portals->Fetch()[0].GetUInt32() == (migration ? 2 : 0), "The two outbound portal spawns must match the test variant");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 19, 50242);
    LoadMulgoreActors(false);
    HashMapHolder<GameObject>::SetSize(541100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_twilight_shores();
        sScriptMgr->SwapScriptContext(true);
    }
}

void UsePortal(LootPlayer& player, Map& map, uint32 spawn, bool canTravel, uint32 arrivalMap = 0, Position const& arrival = {})
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "A Twilight portal is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* portal = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), placement->id, spawn));
    Require(portal && portal->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER, "The original portal must be a native spellcasting game object");
    portal->Update(1000);
    VisitMulgore(player, *portal);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = portal->GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Advance(player, 200);
    std::cout << "SITE portal " << portal->GetEntry() << " player area " << player.GetAreaId()
              << " expected " << canTravel << " actual " << player.HasPendingTeleport() << std::endl;
    Require(player.HasPendingTeleport() == canTravel, canTravel ? "The native portal did not authorize travel" : "The native portal allowed premature or cross-faction travel");
    if (canTravel)
    {
        auto const& dest = player.GetTeleportDest();
        Require(dest.GetMapId() == arrivalMap && dest.GetExactDist(&arrival) < 0.1f, "The portal must use the native city or Highlands destination");
    }
}

void PrepareQuestVisitor(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckPortalRoutes()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadPortalRoutes(migration);
    Map east(0, 320, 0, DIFFICULTY_NONE);
    Map kalimdor(1, 320, 0, DIFFICULTY_NONE);
    auto& artesh = *Spawn(east, 44024, 152933);
    auto& saurfang = *Spawn(kalimdor, 14720, 264165);
    auto& zaela = *Spawn(east, 44169, 152856);
    auto& talaa = *Spawn(east, 45173, 152960);
    auto& kurdran = *Spawn(east, 45167, 153766);
    auto& thordun = *Spawn(east, 45172, 154072);
    LootPlayer horde(KeepSession(east, "Dragonmaw reporter"), east, 361452, artesh.GetPosition());
    LootPlayer cityHorde(KeepSession(kalimdor, "Orgrimmar reporter"), kalimdor, 361453, saurfang.GetPosition());
    LootPlayer alliance(KeepSession(east, "Highbank reporter"), east, 361454, talaa.GetPosition());
    LootPlayer stormwind(KeepSession(east, "Stormwind reporter"), east, 361455, talaa.GetPosition());
    PrepareQuestVisitor(horde, RACE_ORC);
    PrepareQuestVisitor(cityHorde, RACE_ORC);
    PrepareQuestVisitor(alliance, RACE_HUMAN);
    PrepareQuestVisitor(stormwind, RACE_HUMAN);
    auto const* report = sQuestDataStore->GetQuestTemplate(Warchief);
    auto const* highbank = sQuestDataStore->GetQuestTemplate(TheWayIsOpen);
    auto const* firebeard = sQuestDataStore->GetQuestTemplate(FirebeardsPatrol);
    Require(report && highbank && firebeard, "Both faction report chains must load");
    horde.SetRewardedQuest(MuddiedWaters);
    if (!migration)
    {
        Require(horde.CanTakeQuest(report, false) && alliance.CanTakeQuest(highbank, false) &&
            !saurfang.hasQuest(TraitorsBait) && !saurfang.hasQuest(ReturnToHighlands),
            "The original data must exhibit both premature offers and the missing Saurfang successors");
        UsePortal(cityHorde, kalimdor, 107767, true, 0, {-4079.f, -6404.05f, 39.65f});
        std::cout << "PASS expected counterfactual: admission and portal progression were missing from both reports" << std::endl;
        return;
    }

    Require(!horde.CanTakeQuest(report, false), "The Dragonmaw report must wait for Cementing Our Victory");
    UsePortal(horde, east, 540900, false);
    horde.SetRewardedQuest(CementingOurVictory);
    VisitMulgore(horde, artesh);
    Accept(horde, artesh, Warchief);
    Require(horde.GetQuestStatus(Warchief) == QUEST_STATUS_COMPLETE, "Artesh must offer the delivery after both work quests");
    UsePortal(horde, east, 540900, true, 1, {2047.33f, -4378.39f, 99.0858f});

    UsePortal(cityHorde, kalimdor, 107767, false);
    cityHorde.SetRewardedQuest(MuddiedWaters);
    cityHorde.SetRewardedQuest(CementingOurVictory);
    cityHorde.AddQuestAndCheckCompletion(report, nullptr);
    VisitMulgore(cityHorde, saurfang);
    Reward(cityHorde, saurfang, Warchief);
    Accept(cityHorde, saurfang, TraitorsBait);
    Require(cityHorde.IsActiveQuest(TraitorsBait), "Saurfang must offer the actual successor");
    UsePortal(cityHorde, kalimdor, 107767, false);
    cityHorde.SetRewardedQuest(TraitorsBait);
    VisitMulgore(cityHorde, saurfang);
    Accept(cityHorde, saurfang, ReturnToHighlands);
    Require(cityHorde.IsActiveQuest(ReturnToHighlands), "Saurfang must offer the return after Traitor's Bait");
    UsePortal(cityHorde, kalimdor, 107767, true, 0, {-4079.f, -6404.05f, 39.65f});

    Require(!alliance.CanTakeQuest(highbank, false) && !alliance.CanTakeQuest(firebeard, false), "Talaa and Thordun must wait for the portal chain");
    UsePortal(alliance, east, 540901, false);
    UsePortal(alliance, east, 540900, false);
    alliance.SetRewardedQuest(AnyPortal);
    VisitMulgore(alliance, talaa);
    Accept(alliance, talaa, TheWayIsOpen);
    VisitMulgore(alliance, kurdran);
    Reward(alliance, kurdran, TheWayIsOpen);
    VisitMulgore(alliance, thordun);
    Accept(alliance, thordun, FirebeardsPatrol);
    Require(alliance.IsActiveQuest(FirebeardsPatrol), "Kurdran's handoff must open Firebeard's Patrol at Thordun");
    UsePortal(alliance, east, 540901, true, 0, {-8190.56f, 416.829f, 116.856f});
    UsePortal(stormwind, east, 108361, false);
    stormwind.SetRewardedQuest(AnyPortal);
    UsePortal(stormwind, east, 108361, true, 0, {-4889.7f, -6626.8f, 10.2f});

    LootPlayer returned(KeepSession(east, "Dragonmaw return"), east, 361456, zaela.GetPosition());
    PrepareQuestVisitor(returned, RACE_ORC);
    returned.SetRewardedQuest(TraitorsBait);
    returned.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(ReturnToHighlands), nullptr);
    VisitMulgore(returned, zaela);
    Reward(returned, zaela, ReturnToHighlands);
    Require(returned.GetQuestRewardStatus(ReturnToHighlands), "Zaela must reward the actual return quest");
    std::cout << "PASS repaired faction admission, four native portal uses, Saurfang's handoff, Kurdran's reward and Zaela's reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPortalRoutes, false); }
