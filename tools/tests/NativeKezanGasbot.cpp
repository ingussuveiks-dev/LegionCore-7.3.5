#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "KezanInsurance.h"
#include "MoveSpline.h"
#include "PathGenerator.h"

void AddSC_kezan_insurance();

namespace
{
namespace Insurance = KezanInsurance;

void LoadInsurance()
{
    std::string const quests = "(14113,14153,14116,14120,14121,14122,14123,14124,14125,14126)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon", "creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + (std::string_view(name).starts_with("quest_") ? "ID" : "quest") + " IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(189797,189840,189979)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(63312,63313,63314,63315)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(201733,201734,201735,201736,202850)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=59087 AND area=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN") + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=14125");
    if (auto const* path = std::getenv("LEGION_KEZAN_GASBOT_MIGRATION"))
    {
        for (auto const* name : {"quest_template", "creature_template", "gameobject", "gameobject_template", "quest_start_scripts"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The candidate migration needs isolated Kezan tables");
        }
        std::ifstream input(path);
        Require(bool(input), "The staged Gasbot migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 10);
    for (uint32 id : {14113u, 14153u, 14123u, 14124u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    sSpellMgr->LoadSpellAreas();
    if (WorldDatabase.Query("SELECT id FROM quest_start_scripts LIMIT 1"))
        sScriptDataStore->LoadQuestStartScripts();

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!std::getenv("LEGION_KEZAN_GASBOT_BASELINE"))
        AddSC_kezan_insurance();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Insurance::Map, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Insurance::Map, {}}});
}

void PrepareApplicant(LootPlayer& player, Creature& sassy)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 prerequisite : {14116u, 14120u, 14121u, 14122u, 14123u, 14124u})
        player.SetRewardedQuest(prerequisite);
    VisitMulgore(player, sassy);
    Require(player.InSamePhase(&sassy) && player.HasAura(59087), "The original phase-eight Sassy must be available");
}

GameObject& LoadInsuranceObject(Map& map, uint32 entry, uint64 spawn)
{
    auto const* data = sObjectMgr->GetGOData(spawn);
    Require(data && data->id == entry, "The original Kezan insurance object is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object && object->isSpawned(), "The original insurance object must enter the map");
    return *object;
}

void UseInsuranceObject(LootPlayer& player, GameObject& object)
{
    VisitMulgore(player, object);
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Advance(player, 200);
}

Creature* GasbotOf(LootPlayer& owner)
{
    return Owned(owner, Insurance::Gasbot);
}

void AdvanceGasbot(LootPlayer& owner, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration && !Insurance::HasGasbotReceipt(owner); elapsed += 100)
    {
        if (Creature* bot = GasbotOf(owner))
            bot->Update(100);
        Advance(owner, 100);
    }
}

void CheckInsurance()
{
    LoadInsurance();
    Map map(Insurance::Map, 421, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 34668, 189840);
    LootPlayer player(KeepSession(map, "Kezan insurance owner"), map, 361410, sassy.GetPosition());
    PrepareApplicant(player, sassy);
    Accept(player, sassy, Insurance::Quest);
    Require(player.GetQuestStatus(Insurance::Quest) == QUEST_STATUS_INCOMPLETE, "Sassy must start the native insurance quest");
    if (std::getenv("LEGION_KEZAN_GASBOT_BASELINE"))
    {
        Require(player.GetQuestObjectiveData(Insurance::Quest, Insurance::Gasbot) == 1 && !GasbotOf(player),
            "The original quest must show the premature Gasbot objective");
        std::cout << "EXPECTED COUNTERFACTUAL Quest 447 credits the Gasbot on acceptance without a summon\n";
        return;
    }

    Require(!player.GetQuestObjectiveData(Insurance::Quest, Insurance::Gasbot), "Accepting must not set the Gasbot counter");
    auto& panel = LoadInsuranceObject(map, Insurance::Panel, Insurance::PanelSpawn);
    LootPlayer outsider(KeepSession(map, "Kezan insurance visitor"), map, 361411, sassy.GetPosition());
    PrepareApplicant(outsider, sassy);
    UseInsuranceObject(outsider, panel);
    UseInsuranceObject(player, panel);
    Require(!GasbotOf(outsider) && !GasbotOf(player), "The physical panel requires the active quest and all three interventions");

    for (auto const& appliance : Insurance::Appliances)
    {
        auto& object = LoadInsuranceObject(map, appliance.Entry, appliance.Spawn);
        UseInsuranceObject(player, object);
        auto* effectActor = Owned(player, appliance.Actor);
        Require(player.GetQuestObjectiveData(Insurance::Quest, appliance.Entry) == 1 &&
            effectActor && effectActor->HasAura(appliance.Visual) && effectActor->HasQuestObjectScope() &&
            effectActor->IsInPersonnalVisibilityList(player.GetGUID()) &&
            !effectActor->IsInPersonnalVisibilityList(outsider.GetGUID()),
            "The native appliance use must credit its object and display the owned visual");
    }

    auto const* quest = sQuestDataStore->GetQuestTemplate(Insurance::Quest);
    for (auto const& objective : quest->GetObjectives())
        if (objective.ObjectID == Insurance::Gasbot)
            player.SetQuestObjectiveData(quest, &objective, 1);
    player.CompleteQuest(Insurance::Quest);
    Require(!player.CanRewardQuest(quest, false) && player.GetQuestStatus(Insurance::Quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(Insurance::Quest, Insurance::Gasbot) && Insurance::Prepared(player),
        "A legacy completion must recover without losing any real appliance credit");

    UseInsuranceObject(player, panel);
    auto* bot = GasbotOf(player);
    if (!bot)
    {
        PathGenerator path(&player);
        bool const generated = path.CalculatePath(-8426.67f, 1362.93f, 104.675f);
        std::cout << "POINT Panel script=" << panel.GetScriptId() << " phase=" << player.InSamePhase(&panel)
            << " distance=" << panel.GetDistance(&player) << " LOS=" << player.IsWithinLOSInMap(&panel)
            << " area=" << panel.GetAreaId() << " prepared=" << Insurance::Prepared(player) << " summons="
            << player.GetSummonList(Insurance::Gasbot)->size() << " path=" << generated << '/' << path.GetPathType()
            << " end=" << path.GetActualEndPosition().x << ',' << path.GetActualEndPosition().y << ',' << path.GetActualEndPosition().z << '\n';
    }
    Require(bot && bot->IsInPersonnalVisibilityList(player.GetGUID()) && !bot->IsInPersonnalVisibilityList(outsider.GetGUID()),
        "The original panel must start a visible Gasbot for its applicant alone");
    ObjectGuid const first = bot->GetGUID();
    UseInsuranceObject(player, panel);
    Require(GasbotOf(player) && GasbotOf(player)->GetGUID() == first && !Insurance::HasGasbotReceipt(player),
        "Double clicking must not spawn a second actor or grant scene credit");

    auto const origin = bot->GetPosition();
    AdvanceGasbot(player, 5000);
    bot = GasbotOf(player);
    if (!bot || bot->GetExactDist(&origin) <= 4.0f)
        std::cout << "POINT Gasbot movement after 5s actor=" << bool(bot) << " distance="
            << (bot ? bot->GetExactDist(&origin) : 0.0f) << " generator="
            << (bot ? bot->GetMotionMaster()->GetCurrentMovementGeneratorType() : 0)
            << " state=" << (bot ? bot->GetUnitState() : 0) << " casting=" << (bot && bot->IsMovementPreventedByCasting())
            << " spline=" << (bot ? bot->movespline->GetTimePassed() : 0) << '/' << (bot ? bot->movespline->Duration() : 0)
            << " receipt="
            << Insurance::HasGasbotReceipt(player) << '\n';
    Require(bot && bot->GetExactDist(&origin) > 4.0f && !Insurance::HasGasbotReceipt(player),
        "Gasbot must physically leave the panel before its ignition");
    Move(player, {-8364.39f, 1718.17f, 39.9443f});
    AdvanceGasbot(player, 1600);
    Require(!GasbotOf(player) && Insurance::Prepared(player) && !Insurance::HasGasbotReceipt(player),
        "Leaving headquarters must cancel only the in-flight Gasbot and preserve preparation");
    UseInsuranceObject(player, panel);
    bot = GasbotOf(player);
    Require(bot && bot->GetGUID() != first && !Insurance::HasGasbotReceipt(player),
        "A return to the original panel must start a fresh run without early credit");
    AdvanceGasbot(player, 32000);
    Require(Insurance::HasGasbotReceipt(player) && player.CanRewardQuest(quest, false) && !GasbotOf(outsider) &&
        !outsider.GetQuestObjectiveData(Insurance::Quest, Insurance::Gasbot),
        "Actual movement and fire must credit only the Gasbot's applicant");

    UseInsuranceObject(player, panel);
    Require(player.GetQuestObjectiveData(Insurance::Quest, Insurance::Gasbot) == 1,
        "A resolved attempt must not repeat the Gasbot objective");
    auto& adjuster = *Spawn(map, 37602, 189979);
    VisitMulgore(player, adjuster);
    Reward(player, adjuster, Insurance::Quest);
    Require(player.GetQuestRewardStatus(Insurance::Quest), "The original Claims Adjuster must grant the real reward");
    VisitMulgore(player, sassy);
    Accept(player, sassy, 14126);
    Require(player.IsActiveQuest(14126), "Sassy must admit Life Savings after the actual insurance reward");

    VisitMulgore(outsider, sassy);
    Accept(outsider, sassy, Insurance::Quest);
    Require(outsider.GetQuestStatus(Insurance::Quest) == QUEST_STATUS_INCOMPLETE, "The second applicant must accept their own quest");
    // Load the three counters that could already be saved when this player resumes.
    for (auto const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT)
            outsider.SetQuestObjectiveData(quest, &objective, 1, true);
    UseInsuranceObject(outsider, panel);
    auto* abandoned = GasbotOf(outsider);
    Require(abandoned && abandoned->HasQuestObjectScope(), "Saved preparation must still start an owned run");
    ObjectGuid const abandonedGuid = abandoned->GetGUID();
    Abandon(outsider, Insurance::Quest);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(abandonedGuid) && !Insurance::HasGasbotReceipt(outsider),
        "Abandonment must remove the in-flight robot without granting credit");
    Require(player.GetQuestRewardStatus(Insurance::Quest) && player.IsActiveQuest(14126), "The second applicant must not alter the completed route");
    std::cout << "PASS original appliances, private Gasbot movement and fire, leaving and restarting, legacy recovery, abandonment, and Life Savings offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckInsurance, false); }
