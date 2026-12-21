#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "GoblinEscapePods.h"
#include "SmartScriptMgr.h"

void AddSC_lost_isles_intro();

namespace
{
namespace Pods = GoblinEscapePods;
constexpr uint32 Doc = 14239, Survivor = 34748, Gallywix = 35649, Opening = 3365;

void LoadEscapePods(bool baseline)
{
    std::string const quests = "(14001,14014,14237,14239,14245,14248,14474,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(243173,189984)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(34748,36600)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=34748");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN(195188,195201) AND map=648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195188,195201)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14001,14014,14239,14474))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE (spell IN(68256,68258) OR (spell=67851 AND quest_start=14014)) AND area=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts SELECT * FROM legion_world.event_scripts WHERE id=195188");
    for (auto const* name : {"gameobject_template", "event_scripts", "spell_script_names", "spell_area"})
    {
        auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration must run against isolated tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");

    if (!baseline)
    {
        char const* migration = std::getenv("LEGION_LOST_ISLES_ESCAPE_PODS_MIGRATION");
        Require(migration, "The isolated native route needs the staged migration");
        std::ifstream input(migration);
        Require(bool(input), "The staged migration must be readable");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                statements.push_back(std::move(statement));
        for (unsigned pass = 0; pass < 2; ++pass)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto rows = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM event_scripts WHERE id=195188),"
        "(SELECT COUNT(*) FROM spell_script_names WHERE spell_id=3365),"
        "(SELECT COUNT(*) FROM spell_area WHERE spell IN(68256,68258) AND quest_start=14474)");
    Require(rows && rows->Fetch()[0].GetUInt64() == (baseline ? 2 : 0) &&
        rows->Fetch()[1].GetUInt64() == (baseline ? 0 : 1) && rows->Fetch()[2].GetUInt64() == (baseline ? 0 : 2),
        "The fixture must retain the old rows or exactly one set of replacements after two imports");

    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sQuestDataStore->LoadGameObjectForQuests();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadEventScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isles_intro();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pods::MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pods::MapId, {}}});
}

void PreparePodPlayer(LootPlayer& player, Creature& gizmo, uint8 gender)
{
    player.SetGender(gender);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, gizmo);
}

void ClickWithoutOpening(LootPlayer& player, GameObject& pod)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = pod.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = pod.GetGUID();
    player.GetSession()->HandleGameobjectReportUse(report);
}

void SwimToPod(LootPlayer& player, GameObject& pod)
{
    Position point = pod.GetPosition();
    point.RelocateOffset(Position(2.f, 0.f, 0.f, float(M_PI)));
    Move(player, point);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void Open(LootPlayer& player, GameObject& pod, uint32 quest, uint32 expectedCount, uint32 expectedActor)
{
    SwimToPod(player, pod);
    pod.Update(10000);
    Require(pod.getLootState() == GO_READY && pod.isSpawned() && pod.ActivateToQuest(&player), "An actual unused pod must be active for this quest branch");
    Require(player.CastSpell(&pod, Opening, false) == SPELL_CAST_OK, "The native pod lock opening must start");
    Require(player.GetQuestObjectiveData(quest, Survivor) == expectedCount - 1, "Start of opening cannot award credit");
    Tick(player, 2000);
    Require(player.GetQuestObjectiveData(quest, Survivor) == expectedCount, "The successful rescue must give exactly one credit");
    Require(pod.getLootState() == GO_JUST_DEACTIVATED, "The successful use must consume the pod");
    bool rescued = false;
    for (auto const& guid : *player.GetSummonList(expectedActor))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsInWorld() && actor->GetExactDist(&pod) < 1.f &&
            actor->HasQuestObjectScope() && actor->IsInPersonnalVisibilityList(player.GetGUID()))
            rescued = true;
    Require(rescued, "The actual rescued actor must appear privately at the opened pod");
    pod.Update(10000);
    Require(!pod.isSpawned() && pod.GetRespawnDelay() == 120, "The spent pod must follow its original 120-second respawn");
    ClickWithoutOpening(player, pod);
    Require(player.GetQuestObjectiveData(quest, Survivor) == expectedCount, "Repeated packets must preserve the counter");
}

void CheckEscapePods()
{
    bool const baseline = std::getenv("LEGION_LOST_ISLES_ESCAPE_PODS_BASELINE") != nullptr;
    LoadEscapePods(baseline);
    Map map(Pods::MapId, 396, 0, DIFFICULTY_NONE);
    auto& gizmo = *Spawn(map, 36600, 243173);
    auto& sassy = *Spawn(map, 35650, 189984);
    LootPlayer player(KeepSession(map, "Lost Isles pods"), map, 361410, gizmo.GetPosition());
    LootPlayer other(KeepSession(map, "Lost Isles other branch"), map, 361411, gizmo.GetPosition());
    PreparePodPlayer(player, gizmo, GENDER_FEMALE);
    PreparePodPlayer(other, gizmo, GENDER_MALE);
    Accept(player, gizmo, Pods::FemaleQuest);
    Require(!player.IsActiveQuest(Pods::FemaleQuest), "Doc's predecessor must be rewarded");
    player.SetRewardedQuest(Doc);
    other.SetRewardedQuest(Doc);
    Accept(player, gizmo, Pods::MaleQuest);
    Accept(other, gizmo, Pods::FemaleQuest);
    Require(!player.IsActiveQuest(Pods::MaleQuest) && !other.IsActiveQuest(Pods::FemaleQuest), "Native offer conditions must retain distinct branches");
    Accept(player, gizmo, Pods::FemaleQuest);
    Accept(other, gizmo, Pods::MaleQuest);
    Require(player.IsActiveQuest(Pods::FemaleQuest) && other.IsActiveQuest(Pods::MaleQuest), "Both original branches must be offered by Gizmo");
    if (baseline)
    {
        Require(!player.HasAura(68256) && !player.HasAura(68258) && other.HasAura(68256) && other.HasAura(68258),
            "The old area rows must leave the female route without either flippers aura");
        auto& pod = FindLostIslesObject(map, Pods::Pod, 63337);
        Require(pod.GetGOInfo()->goober.eventID == 195188 && !pod.ActivateToQuest(&player), "The original pod must retain its unconditional event and missing quest activation");
        std::cout << "EXPECTED COUNTERFACTUAL Female Escape Pods lacks both flipper spells and the original pod lacks quest activation" << std::endl;
        return;
    }

    auto const flippers = [](Player const& visitor) { return visitor.HasAura(68256) && visitor.HasAura(68258); };
    Require(flippers(player) && flippers(other), "Both branches must grant the matching swim and visual auras");
    auto& start = FindLostIslesObject(map, Pods::Pod, 63337);
    SwimToPod(player, start);
    start.Update(10000);
    ClickWithoutOpening(player, start);
    Require(!player.GetQuestObjectiveData(Pods::FemaleQuest, Survivor) && start.getLootState() == GO_READY,
        "Neither raw use packet can bypass the lock");
    auto const opening = player.CastSpell(&start, Opening, false);
    if (opening != SPELL_CAST_OK)
    {
        auto const* lock = sLockStore.LookupEntry(start.GetGOInfo()->GetLockId());
        std::cout << "POINT opening=" << unsigned(opening) << " quest=" << player.GetQuestStatus(Pods::FemaleQuest)
            << " active=" << start.ActivateToQuest(&player) << " hidden=" << !player.canSeeOrDetect(&start)
            << " geom=" << start.IsWithinDistInMap(&player, start.GetInteractionDistance())
            << " los=" << player.IsWithinLOSInMap(&start) << " distance=" << start.GetExactDist(&player)
            << " pending=" << player.HasPendingTeleport() << " lock=" << (lock ? lock->Index[0] : 0) << std::endl;
    }
    Require(opening == SPELL_CAST_OK, "Opening must start before an abandonment");
    Abandon(player, Pods::FemaleQuest);
    Require(!player.HasAura(68256) && !player.HasAura(68258), "Abandonment must clear both flippers");
    VisitMulgore(player, gizmo);
    Accept(player, gizmo, Pods::FemaleQuest);
    SwimToPod(player, start);
    Tick(player, 2000);
    Require(start.getLootState() == GO_READY && !player.GetQuestObjectiveData(Pods::FemaleQuest, Survivor),
        "An opening from an abandoned attempt cannot consume the pod or count for the new attempt");

    Open(player, start, Pods::FemaleQuest, 1, Gallywix);
    auto* prince = Owned(player, Gallywix);
    Require(prince && !other.canSeeOrDetect(prince), "Another eligible character must not see the opener's actor");
    Require(!other.GetQuestObjectiveData(Pods::MaleQuest, Survivor), "A nearby second player receives no unearned rescue");
    std::array<uint32, 5> const femalePods = {63338, 63339, 63340, 63342, 63343};
    Require(sObjectMgr->GetGOData(63341)->gameEvent == 8, "The festive placement must keep its original event gate");
    for (uint32 i = 0; i < femalePods.size(); ++i)
        Open(player, FindLostIslesObject(map, Pods::Pod, femalePods[i]), Pods::FemaleQuest, i + 2, Survivor);
    for (uint32 count = 1; count <= 6; ++count)
        Open(other, FindLostIslesObject(map, Pods::Pod, 63343 + count), Pods::MaleQuest, count, count == 1 ? Gallywix : Survivor);

    for (auto [visitor, quest] : {std::pair{&player, Pods::FemaleQuest}, std::pair{&other, Pods::MaleQuest}})
    {
        Require(visitor->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && flippers(*visitor), "Six rescues must complete the correct quest and retain flippers until turn-in");
        auto& unopened = FindLostIslesObject(map, Pods::Pod, 63350);
        SwimToPod(*visitor, unopened);
        Require(!unopened.ActivateToQuest(visitor) && visitor->CastSpell(&unopened, Opening, false) != SPELL_CAST_OK,
            "A completed branch cannot open a seventh pod");
        VisitMulgore(*visitor, sassy);
        Reward(*visitor, sassy, quest);
        Require(visitor->GetQuestRewardStatus(quest) && !visitor->HasAura(68256) && !visitor->HasAura(68258),
            "Sassy must reward the correct quest and remove both flippers");
        Accept(*visitor, sassy, GetOurStuffBack);
        Require(visitor->IsActiveQuest(GetOurStuffBack), "Either rewarded branch must unlock Get Our Stuff Back");
    }
    std::cout << "PASS Escape Pods original lock, both offers and flippers, cancellation/retry, private first prince and survivors, twelve pods and both turn-ins" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEscapePods, false); }
