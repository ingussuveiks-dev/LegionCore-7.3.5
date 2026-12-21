#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "MotionMaster.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();
void AddSC_azshara_lakeshore_survey();

namespace
{
constexpr uint32 Survey = 14202;
constexpr uint32 Gunk = 14209;
constexpr uint32 Beacon = 48665;
constexpr uint32 CallSurveyor = 67569;
constexpr uint32 Surveyor = 35485;
constexpr uint32 Equipment = 35484;
constexpr uint32 Shade = 35503;

struct Station
{
    uint32 EquipmentSpawn;
    uint32 Marker;
};

constexpr Station Stations[] = {{98228, 35488}, {98625, 35487}, {98370, 35489}};

class SurveyPet : public LootPet
{
public:
    SurveyPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void LoadSurvey()
{
    std::string const quests = "(14202,14209,14423,24453,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(250497,98228,98625,98370,258082,258081,258083)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35484,35485)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=67588");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35484,35485)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(67569,67570,67588,67589)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14202,14209,14423)) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35484,35485))");
    if (auto const* path = std::getenv("LEGION_AZSHARA_SURVEY_MIGRATION"))
    {
        for (auto const* table : {"smart_scripts", "conditions", "creature_template", "spell_script_names"})
        {
            auto shadow = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Candidate SQL requires isolated fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        std::ifstream input(path);
        Require(bool(input), "The survey migration file must be readable");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (std::getenv("LEGION_AZSHARA_SURVEY_MIGRATION"))
        AddSC_azshara_lakeshore_survey();
    sScriptMgr->SwapScriptContext(true);
}

Creature* FindSurveyor(LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(Surveyor))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

Creature& SummonSurveyor(LootPlayer& player)
{
    auto const* beacon = player.GetItemByEntry(Beacon);
    Require(beacon, "The genuine Surveyor's Beacon is required");
    auto const* spell = sSpellMgr->GetSpellInfo(CallSurveyor);
    Require(spell, "The native Surveyor Beacon summon spell must be available");
    auto ready = [&] { return !player.HasSpellCooldown(CallSurveyor) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(spell); };
    // The beacon has a 60-second ItemEffect cooldown, including across abandonment.
    for (uint32 step = 0; step < 2600 && !ready(); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(ready(), "The native Beacon must return from its cooldown before retry");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = beacon->GetGUID();
    use.bagIndex = beacon->GetBagSlot();
    use.slot = beacon->GetSlot();
    use.Cast.SpellID = CallSurveyor;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, CallSurveyor,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 step = 0; step < 20 && !FindSurveyor(player); ++step)
        Tick(player, 250);
    auto* surveyor = FindSurveyor(player);
    Require(surveyor && surveyor->ToTempSummon() && surveyor->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "67569 must summon the original owned Surveyor through the native item path");
    return *surveyor;
}

uint32 AdvanceSurvey(LootPlayer& player, LootPlayer& visitor, Creature& surveyor, Creature& equipment, uint32 duration, Unit* finisher)
{
    uint32 defeated = 0;
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 250)
    {
        Tick(player, 250);
        surveyor.Update(250);
        equipment.Update(250);
        player.GetMap()->MoveAllCreaturesInMoveList();
        if (!finisher)
            continue;
        std::list<Creature*> shades;
        equipment.GetCreatureListWithEntryInGrid(shades, Shade, 20.0f);
        for (Creature* shade : shades)
            if (shade->IsAlive())
            {
                Require(shade->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 67581 && shade->HasQuestObjectScope() &&
                    shade->GetQuestObjectScope().lock() == surveyor.GetQuestObjectScope().lock() && shade->getVictim() == &surveyor,
                    "Each pulse ambush must publish the original owner-scoped Shade of Hate attacking the surveyor");
                Require(!visitor.canSeeOrDetect(shade), "An unrelated player must not see the owner's private ambush");
                if (!finisher->IsValidAttackTarget(shade))
                    std::cout << "Shade attack diagnostics: actor=" << finisher->GetEntry() << " phase=" << finisher->InSamePhase(shade)
                        << " visible=" << finisher->canSeeOrDetect(shade) << " player=" << player.IsValidAttackTarget(shade)
                        << " reaction=" << uint32(finisher->GetReactionTo(shade)) << " reverse=" << uint32(shade->GetReactionTo(finisher)) << std::endl;
                Require(finisher->IsValidAttackTarget(shade), "The eligible owner or controlled actor must be able to target the private shade");
                uint32 const damage = uint32(std::ceil(double(shade->GetHealth(finisher)) * std::max(1.0f, shade->GetHealthMultiplierForTarget(finisher)))) + 1;
                finisher->DealDamage(shade, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
                Require(!shade->IsAlive(), "The eligible owner must be able to defend the surveyor by killing the shade");
                ++defeated;
            }
    }
    return defeated;
}

void CheckSurvey()
{
    LoadSurvey();
    Map map(1, 397, 0, DIFFICULTY_NONE);
    auto& custer = *Spawn(map, 35088, 250497);
    LootPlayer player(KeepSession(map, "Mennar survey owner"), map, 361425, custer.GetPosition());
    LootPlayer visitor(KeepSession(map, "Mennar survey visitor"), map, 361426, custer.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
        actor->SetRewardedQuest(24453);
    }
    VisitMulgore(player, custer);
    Reward(player, custer, Gunk);
    Require(!player.GetQuestRewardStatus(Gunk), "Gunk must not be rewardable before the native survey or its own objective");
    Accept(player, custer, Gunk);
    Require(player.GetQuestStatus(Gunk) == QUEST_STATUS_NONE, "Custer must require the rewarded survey before offering Gunk");
    Accept(player, custer, Survey);
    Require(player.GetQuestStatus(Survey) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Beacon) == 1,
        "Custer must offer the original survey and provide precisely one beacon");

    auto& first = *Spawn(map, Equipment, Stations[0].EquipmentSpawn);
    VisitMulgore(player, first);
    VisitMulgore(visitor, first);
    if (std::getenv("LEGION_AZSHARA_SURVEY_BASELINE"))
    {
        auto& surveyor = SummonSurveyor(player);
        uint32 const firstAmbush = AdvanceSurvey(player, visitor, surveyor, first, 45000, &player);
        uint32 const west = player.GetQuestObjectiveData(Survey, Stations[0].Marker);
        Require(!west && !firstAmbush, "The old marker conditions reject text completion without an action invoker and omit the shade ambush");
        std::cout << "EXPECTED COUNTERFACTUAL the original west survey has no shade ambush or marker credit" << std::endl;
        return;
    }

    auto& aborted = SummonSurveyor(player);
    Require(aborted.GetDistance(&first) <= 10.0f, "The first survey station must be within real native range");
    AdvanceSurvey(player, visitor, aborted, first, 6750, nullptr);
    auto const abortedGuid = aborted.GetGUID();
    auto const oldScope = aborted.GetQuestObjectScope().lock();
    Require(oldScope && !player.GetQuestObjectiveData(Survey, Stations[0].Marker), "An in-progress survey must not grant an early marker");
    Abandon(player, Survey);
    map.RemoveAllObjectsInRemoveList();
    Require(oldScope->Cancelled && !map.GetCreature(abortedGuid) && !player.GetItemCount(Beacon),
        "Abandoning during a channel must remove the old actor and its beacon");
    VisitMulgore(player, custer);
    Accept(player, custer, Survey);
    Require(player.GetQuestStatus(Survey) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Survey, Stations[0].Marker),
        "A new accepted survey must not inherit abandoned measurement progress");
    VisitMulgore(visitor, custer);
    Accept(visitor, custer, Survey);
    VisitMulgore(visitor, first);
    auto& otherSurveyor = SummonSurveyor(visitor);
    VisitMulgore(player, first);
    auto& surveyor = SummonSurveyor(player);
    Require(otherSurveyor.GetQuestObjectScope().lock() != surveyor.GetQuestObjectScope().lock() && !visitor.canSeeOrDetect(&surveyor),
        "Two concurrently active participants must have different private surveyors");
    uint32 const firstAmbush = AdvanceSurvey(player, visitor, surveyor, first, 45000, &player);
    uint32 const west = player.GetQuestObjectiveData(Survey, Stations[0].Marker);
    Require(west == 1 && firstAmbush == 3, "The west station must credit once and publish three original shades without repeating the encounter");
    Require(!visitor.GetQuestObjectiveData(Survey, Stations[0].Marker), "Another active participant must not inherit the owner's west reading");
    Abandon(visitor, Survey);
    map.RemoveAllObjectsInRemoveList();

    SurveyPet pet(player, map);
    auto* guardian = map.SummonCreature(299, player.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 60000, &player);
    Require(guardian && guardian->IsControlledByPlayer() && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player,
        "The native guardian must resolve the survey owner");
    for (auto const& station : std::span(Stations).subspan(1))
    {
        auto& equipment = *Spawn(map, Equipment, station.EquipmentSpawn);
        VisitMulgore(player, equipment);
        VisitMulgore(visitor, equipment);
        surveyor.StopMoving();
        surveyor.GetMotionMaster()->Clear(false);
        surveyor.NearTeleportTo(player.GetPosition());
        Unit* finisher = station.Marker == 35487 ? static_cast<Unit*>(&pet) : static_cast<Unit*>(guardian);
        finisher->SetPhaseId(player.GetPhases(), false);
        finisher->NearTeleportTo(player.GetPosition());
        map.MoveAllCreaturesInMoveList();
        Require(surveyor.GetDistance(&equipment) <= 10.0f && surveyor.FindNearestCreature(Equipment, 10.0f) == &equipment,
            "The queued map relocation must put the surveyor near the actual next equipment");
        uint32 const ambush = AdvanceSurvey(player, visitor, surveyor, equipment, 45000, finisher);
        if (!player.GetQuestObjectiveData(Survey, station.Marker))
            std::cout << "Survey station=" << station.EquipmentSpawn << " distance=" << surveyor.GetDistance(&equipment)
                << " alive=" << surveyor.IsAlive() << " casting=" << surveyor.HasUnitState(UNIT_STATE_CASTING)
                << " combat=" << surveyor.isInCombat() << " visible=" << surveyor.IsWithinLOSInMap(&equipment) << std::endl;
        Require(player.GetQuestObjectiveData(Survey, station.Marker) == 1 && ambush == 3,
            "The same surveyor must grant each station's distinct record and three shades without repeating a finished station");
    }
    guardian->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    Require(player.GetQuestStatus(Survey) == QUEST_STATUS_COMPLETE && !visitor.GetQuestObjectiveData(Survey, Stations[0].Marker),
        "Only the eligible owner of the actual survey may complete the measurement route");
    VisitMulgore(player, custer);
    Reward(player, custer, Survey);
    Require(player.GetQuestRewardStatus(Survey) && !player.GetItemCount(Beacon), "Custer must accept the completed survey and take the beacon");
    Accept(player, custer, Gunk);
    Require(player.GetQuestStatus(Gunk) == QUEST_STATUS_INCOMPLETE, "Custer must offer Gunk after the actual survey reward");
    std::cout << "PASS Survey the Lakeshore original beacon, three distinct measurements, reward, and Gunk admission" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSurvey, false); }
