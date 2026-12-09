#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"
#include "GameObjectPackets.h"
#include "PhaseMgr.h"

namespace
{
constexpr uint32 Zone = 6719;
constexpr uint32 Speaker = 34789, Traitor = 34792, Friend = 34788;
constexpr uint32 Bulwark = 166650;
constexpr uint32 PlantLens = 82604, Reveal = 82834, DealWith = 82605;
constexpr uint32 Othaar = 80076, Socrethar = 82625, Lens = 233077;
constexpr uint64 OthaarSpawn = 353340, LensSpawn = 132263;

void LoadTraitor()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34788,34789,34791,34792)");
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(353270,353297,353340,353347,353349)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34792,34788)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34792,34788)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 57 AND 60");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 57 AND 60) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(80076,82625)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(34788,34792))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(80076,82625)) "
        "OR (source_type=9 AND entryorguid IN(8007600,8007601,8007602,8007603,8007604,8007605,8262500,8262501))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80076,82625)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=80076");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(166459,166672,166692)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(132263,132265)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(80076,82625)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid IN(353340,353347)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void ClickLens(LootPlayer& player, GameObject& lens)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = lens.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckTraitor()
{
    LoadTraitor();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto cliff = SpawnPoint(353297);
    LootPlayer player(KeepSession(field, "Traitor investigator"), field, 347920, cliff);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetMaxHealth(1000000);
    player.SetHealth(player.GetMaxHealth());
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    player.SetRewardedQuest(34791);
    player.SetRewardedQuest(Speaker);
    player.UpdateZone(Zone, 7120);
    Advance(player, 300);
    auto& maladaar = FindActor(player, 88972, 353297);
    Accept(player, maladaar, Traitor);
    Advance(player, 300);
    Require(player.GetQuestStatus(Traitor) == QUEST_STATUS_INCOMPLETE, "The original ritual Maladaar did not give the finale");

    auto const* placement = sObjectMgr->GetGOData(LensSpawn);
    Require(placement, "The original focusing lens placement is missing");
    Position lensPosition{placement->posX, placement->posY, placement->posZ, placement->orientation};
    Move(player, lensPosition);
    player.UpdateZone(Zone, 7121);
    Advance(player, 300);
    auto* lens = field.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, Lens, LensSpawn));
    auto* othaar = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, Othaar, OthaarSpawn));
    Require(player.HasPhaseId(2552) && lens && othaar && player.canSeeOrDetect(lens) && player.canSeeOrDetect(othaar),
        "The original lens and Othaar did not appear at the ridge");
    auto pump = [&](uint32 ms)
    {
        for (uint32 elapsed = 0; elapsed < ms; elapsed += 100)
        {
            Advance(player, 100);
            if (auto* boss = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, Othaar, OthaarSpawn)))
            {
                boss->AI()->MoveInLineOfSight_Safe(&player);
                boss->Update(100);
            }
            std::list<Creature*> demons;
            player.GetCreatureListWithEntryInGrid(demons, Socrethar, 70.0f);
            for (auto* actor : demons)
                actor->Update(100);
        }
    };
    pump(8000);
    Require(!player.GetQuestObjectiveData(Traitor, PlantLens) && !player.GetQuestObjectiveData(Traitor, Reveal),
        "The route granted a milestone before the lens");
    lens->Update(3000);
    ClickLens(player, *lens);
    pump(25000);
    std::cout << "The Traitor's True Name after lens: placed=" << player.GetQuestObjectiveData(Traitor, PlantLens)
        << " revealed=" << player.GetQuestObjectiveData(Traitor, Reveal) << " defeated="
        << player.GetQuestObjectiveData(Traitor, DealWith) << " hostile=" << othaar->IsHostileTo(&player) << '\n';
    Require(player.GetQuestObjectiveData(Traitor, PlantLens) == 1 && player.GetQuestObjectiveData(Traitor, Reveal) == 1 &&
        !player.GetQuestObjectiveData(Traitor, DealWith) && othaar->IsHostileTo(&player),
        "The original lens/reveal route failed");
    auto damage = [&](Creature& actor)
    {
        Move(player, actor.GetPosition());
        player.Attack(&actor, true);
        player.DealDamage(&actor, uint32(actor.GetMaxHealth()) * 2);
    };
#ifdef ELODOR_TRAITOR_ORIGINAL_BUILD
    damage(*othaar);
    pump(17000);
    std::list<Creature*> demons;
    player.GetCreatureListWithEntryInGrid(demons, Socrethar, 70.0f);
    Require(othaar->IsAlive() && othaar->GetHealthPct() <= 2 && othaar->HasAura(Bulwark) &&
        othaar->HasUnitState(UNIT_STATE_ROOT) && demons.empty() && !player.GetQuestObjectiveData(Traitor, DealWith),
        "The original repeatedly restarted transformation did not reproduce");
    std::cout << "EXPECTED COUNTERFACTUAL Othaar stayed rooted without ever reaching Socrethar\n";
#else
    damage(*othaar);
    Require(othaar->GetHealth() == othaar->CountPctFromMaxHealth(75),
        "A one-hit attack skipped the 75% confession");
    pump(3000);
    damage(*othaar);
    Require(othaar->GetHealth() == othaar->CountPctFromMaxHealth(60),
        "A one-hit attack skipped the 60% shield");
    pump(1000);
    Require(othaar->HasAura(Bulwark), "Othaar did not use the native brief shield at 60%");
    damage(*othaar);
    Require(othaar->GetHealth() == othaar->CountPctFromMaxHealth(60),
        "A hit went through the middle dialogue shield");
    auto const ridge = player.GetPosition();
    player.CombatStop();
    Move(player, Position{ridge.GetPositionX() - 52.0f, ridge.GetPositionY() - 55.0f, ridge.GetPositionZ()});
    othaar->AI()->EnterEvadeMode();
    pump(14000);
    Require(othaar->GetHealth() == othaar->GetMaxHealth() && !othaar->HasAura(Bulwark),
        "The mid-dialogue evade did not reset Othaar's health and shield");
    damage(*othaar);
    Require(othaar->GetHealth() == othaar->CountPctFromMaxHealth(75),
        "A retry after evading missed the first confession threshold");
    pump(3000);
    damage(*othaar);
    pump(1000);
    Require(othaar->GetHealth() == othaar->CountPctFromMaxHealth(60) && othaar->HasAura(Bulwark),
        "Othaar did not replay the middle shield on the actual retry");
    pump(6000);
    Require(!othaar->HasAura(Bulwark), "The middle dialogue left Othaar immune");
    damage(*othaar);
    Require(othaar->GetHealth() == othaar->CountPctFromMaxHealth(40),
        "A one-hit attack bypassed the transformation at 40%");
    pump(17000);
    std::list<Creature*> demons;
    player.GetCreatureListWithEntryInGrid(demons, Socrethar, 70.0f);
    Require(demons.size() == 1, "The original spell did not transform Othaar into one Socrethar");
    Require(!player.GetQuestObjectiveData(Traitor, DealWith), "Othaar's transformation granted the retreat objective");

    Creature& demon = *demons.front();
    Require(demon.GetHealth() == demon.GetMaxHealth(), "The transformation did not start at full health");
    Move(player, demon.GetPosition());
    LootPet pet(player, field);
    pet.m_ControlledByPlayer = true;
    pet.Relocate(demon.GetPosition());
    pet.SetPhaseId(player.GetPhases(), false);
    pet.Attack(&demon, true);
    pet.DealDamage(&demon, 100);
    pet.DealDamage(&demon, uint32(demon.GetMaxHealth()) * 2);
    Require(demon.GetHealth() == demon.CountPctFromMaxHealth(60),
        "The pet's heavy hit bypassed the 60% retreat");
    pump(1000);
    Require(!player.GetQuestObjectiveData(Traitor, DealWith),
        "The end objective was credited before the genuine Demonic Rift cast");
    auto const demonPosition = demon.GetPosition();
    auto const outsideCombat = Position{demonPosition.GetPositionX() - 40.0f,
        demonPosition.GetPositionY() - 30.0f, demonPosition.GetPositionZ()};
    pet.CombatStop();
    player.CombatStop();
    Move(player, outsideCombat);
    pet.Relocate(outsideCombat);
    demon.AI()->EnterEvadeMode();
    pump(8500);
    Require(!player.GetQuestObjectiveData(Traitor, DealWith) && demon.IsAlive() && !demon.HasAura(Bulwark),
        "An interrupted retreat still finished or left Socrethar shielded");
    Move(player, demon.GetPosition());
    pet.Relocate(demon.GetPosition());
    pet.Attack(&demon, true);
    pet.DealDamage(&demon, 100);
    pet.DealDamage(&demon, uint32(demon.GetMaxHealth()) * 2);
    Require(demon.GetHealth() == demon.CountPctFromMaxHealth(60), "Socrethar missed his retreat threshold on retry");
    // The retreat dialogue precedes Demonic Rift's five-second cast.
    pump(20000);
    std::list<Creature*> remaining;
    player.GetCreatureListWithEntryInGrid(remaining, Socrethar, 70.0f);
    Require(remaining.empty(), "Socrethar stayed after the genuine Demonic Rift");
    Require(player.GetQuestObjectiveData(Traitor, DealWith) == 1 && player.GetQuestStatus(Traitor) == QUEST_STATUS_COMPLETE,
        "Socrethar's actual Demonic Rift did not credit the attacking pet's owner");
    std::cout << "The Traitor's True Name reached both combat milestones and received actual retreat credit\n";

    Move(player, SpawnPoint(353347));
    player.UpdateZone(Zone, 7120);
    Advance(player, 300);
    auto* returning = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, 80073, 353347));
    Require(returning && player.canSeeOrDetect(returning), "The exact return phase Maladaar did not appear");
    Reward(player, *returning, Traitor);
    Require(player.GetQuestRewardStatus(Traitor), "The original Altar of Sha'tar turn-in failed");
    Move(player, SpawnPoint(353349));
    Advance(player, 300);
    auto* naielle = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, 80079, 353349));
    Require(naielle && player.canSeeOrDetect(naielle), "The exact finale phase Naielle did not appear");
    Accept(player, *naielle, Friend);
    Require(player.GetQuestStatus(Friend) == QUEST_STATUS_INCOMPLETE, "Naielle did not offer the original follower quest");
    std::cout << "PASS original focusing lens, combat thresholds, Socrethar retreat, turn-in and follower offer\n";
#endif
    player.GetSession()->SetPlayer(nullptr);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTraitor, false); }
