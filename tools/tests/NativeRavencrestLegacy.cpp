#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AchievementMgr.h"
#include "CreatureTextMgr.h"
#include "LFGMgr.h"
#include "MapInstanced.h"
#include "NPCPackets.h"
#include "ObjectAccessor.h"
#include "QuestPackets.h"
#include "DB2Stores.h"
#include "ScriptsData.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "../../src/server/scripts/Legion/ClassHalls/ravencrest_legacy.cpp"

struct RavencrestCriterionProgressTag
{
    using Type = CriteriaProgress* (AchievementMgr<Player>::*)(uint32, bool);
    friend Type Access(RavencrestCriterionProgressTag);
};
template struct FixtureAccess<RavencrestCriterionProgressTag, &AchievementMgr<Player>::GetCriteriaProgress>;

struct RavencrestDelayedTeleportTag
{
    using Type = void (Player::*)(bool);
    friend Type Access(RavencrestDelayedTeleportTag);
};
template struct FixtureAccess<RavencrestDelayedTeleportTag, &Player::SetCanDelayTeleport>;

namespace
{
using namespace RavencrestLegacy;
constexpr uint32 ScenarioMap = RavencrestLegacy::MapId;

void LoadRavencrestInputs(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(44414,44415,44416,44479)");
    ShadowWorldTable("quest_template_addon", "ID IN(44414,44415,44416,44479)");
    ShadowWorldTable("quest_objectives", "QuestID IN(44414,44415,44416,44479)");
    ShadowWorldTable("creature_queststarter", "quest IN(44414,44415,44416,44479)");
    ShadowWorldTable("creature_questender", "quest IN(44414,44415,44416,44479)");
    ShadowWorldTable("creature_template", "entry IN(113042,113046,113160,113355,113361,113436,113555,113786,113824,113825,113857,113988,114112,114137,114214)");
    ShadowWorldTable("instance_template", "map IN(33,1646)");
    ShadowWorldTable("scenario_data", "ScenarioID=1179 OR MapID=1646");
    ShadowWorldTable("lfg_entrances", "dungeonId IN(1354)");
    ShadowWorldTable("spell_script_names", "spell_id IN(224191,226790,224934,227161,227232,227236)");
    ShadowWorldTable("spell_area", "spell=226965");
    ShadowWorldTable("gossip_menu_option", "MenuID=20524");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid=113857");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry=113824");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry IN(44414,44415,44416,44479)) OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(224934,227072,227161,227236))");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadBarrensQuests(
#include "RavencrestLegacy.inc"
        , 4);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadScenarioData();
    sObjectMgr->LoadScenarioSpellData();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellTargetPositions();
    if (!migration.empty())
        sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    if (!migration.empty())
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sObjectMgr->LoadNPCSpellClickSpells();
        sConditionMgr->LoadConditions();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_ravencrest_legacy();
        sScriptMgr->SwapScriptContext(true);
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{ScenarioMap,{}},{OutsideMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{ScenarioMap,{}},{OutsideMap,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 16461);
}

Creature* Nearby(LootPlayer& player, uint32 entry, float radius = 15.f)
{
    return player.FindNearestCreature(entry, radius, true);
}

void TickStory(InstanceMap& map, Encounter& encounter, LootPlayer& player, uint32 ticks)
{
    for (uint32 step = 0; step < ticks; ++step)
    {
        Advance(player, 100);
        encounter.Update(100);
        if (auto* puppet = player.GetVehicleCreatureBase())
        {
            puppet->Update(100);
            auto const ownedAcolytes = *puppet->GetSummonList(Acolyte);
            for (auto const& guid : ownedAcolytes)
                if (auto* acolyte = map.GetCreature(guid))
                    acolyte->Update(100);
        }
        for (auto entry : {Malvingeroth, NihilamPortal, Balaadur, ColossalSiegebreaker})
            if (auto* actor = map.GetCreature(encounter.GetGuidData(entry)))
                actor->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void TalkTo(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Take(LootPlayer& player, Creature& actor, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = actor.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void Reward(LootPlayer& player, Creature& actor, uint32 quest, uint32 item = 0)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = actor.GetGUID();
    reward.QuestID = quest;
    reward.ItemChoiceID = item;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void Reach(InstanceMap& map, Encounter& encounter, LootPlayer& player, Position const& location)
{
    auto* illidan = player.GetVehicleCreatureBase();
    Require(illidan, "Native timed fixture lost Illidan's control");
    map.LoadGrid(location.GetPositionX(), location.GetPositionY());
    illidan->NearTeleportTo(location);
    TickStory(map, encounter, player, 7);
}

void CheckNativeProgress(Encounter& encounter, InstanceMap& map, Scenario& scenario, LootPlayer& player)
{
    Require(player.GetQuestStatus(Legacy) == QUEST_STATUS_INCOMPLETE, "The original campaign quest did not activate");
    encounter.OnPlayerEnter(&player);
    TickStory(map, encounter, player, 18);
    auto* illidan = player.GetVehicleCreatureBase();
    Require(illidan && illidan->GetEntry() == Illidan && illidan->ToTempSummon() &&
        illidan->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Native Illidan summon did not give the owner the original vehicle seat");
    auto* ravencrest = map.GetCreature(encounter.GetGuidData(Ravencrest));
    Require(ravencrest, "The original Ravencrest commander did not publish");
    Require(scenario.GetCurrentStep() == Report, "Opening role play did not wait for the real commander");
    illidan->NearTeleportTo(ravencrest->GetPosition());
    TickStory(map, encounter, player, 8);
    Require(scenario.GetCurrentStep() == RepairPortal, "Actual Ravencrest approach did not advance stage 1");
    auto* portal = map.GetCreature(encounter.GetGuidData(MoonGuardPortal));
    Require(portal, "Original Deactivated Moon Guard Portal did not publish");
    illidan->NearTeleportTo(portal->GetPosition());
    TickStory(map, encounter, player, 2);
    TalkTo(player, *portal);
    TickStory(map, encounter, player, 8);
    Require(scenario.GetCurrentStep() == DefeatXalian && map.GetCreature(encounter.GetGuidData(Xalian)), "Original portal interaction did not unlock Xalian");
    std::cout << "PASS Ravencrest native Illidan vehicle, commander approach and repaired opening portal\n";
}

void SiphonOne(Encounter& encounter, InstanceMap& map, LootPlayer& player, uint32 ability)
{
    auto* illidan = player.GetVehicleCreatureBase();
    Require(illidan, "Native Illidan was missing for Arcane Siphon");
    TickStory(map, encounter, player, 90);
    Creature* target = nullptr;
    for (auto const& guid : *illidan->GetSummonList(Acolyte))
        if (auto* ally = map.GetCreature(guid); ally && ally->IsAlive())
        {
            if (!target)
                target = ally;
            else
                ally->NearTeleportTo(illidan->GetPositionX() + 8.f, illidan->GetPositionY(), illidan->GetPositionZ(), 0.f);
        }
    Require(target, "Native Moon Guard summons were not tracked");
    target->NearTeleportTo(illidan->GetPosition());
    map.MoveAllCreaturesInMoveList();
    Require(illidan->GetMaxPower(POWER_MANA) > 0, "The original vehicle has no mana pool");
    illidan->SetPower(POWER_MANA, illidan->CountPctFromMaxMana(5));
    encounter.Update(500);
    std::cout << "DATA native Siphon pre-threshold mana " << illidan->GetPower(POWER_MANA) << '/' << illidan->GetMaxPower(POWER_MANA)
              << " pct " << illidan->GetPowerPct(POWER_MANA) << " low aura duration " << sSpellMgr->GetSpellInfo(LowMana)->GetDuration() << '\n';
    TickStory(map, encounter, player, 2);
    Require(illidan->HasAura(LowMana), "The authored mana threshold did not make Siphon available");
    auto const* siphon = sSpellMgr->GetSpellInfo(ArcaneSiphon);
    std::cout << "DATA native Siphon restrictions " << siphon->AuraRestrictions.CasterAuraSpell << ' '
              << siphon->AuraRestrictions.ExcludeCasterAuraSpell << ' ' << unsigned(siphon->AuraRestrictions.CasterAuraState) << ' '
              << unsigned(siphon->AuraRestrictions.ExcludeCasterAuraState) << " mana " << illidan->GetPower(POWER_MANA) << '/' << illidan->GetMaxPower(POWER_MANA) << '\n';
    std::cout << "DATA native Siphon target check " << unsigned(siphon->CheckTarget(illidan, target, true))
              << " hit " << unsigned(illidan->SpellHitResult(target, siphon, false, 3))
              << " hp " << target->GetHealth() << " scaled " << target->GetHealth(illidan)
              << " channeled " << siphon->IsChanneled() << " duration " << siphon->GetDuration() << " stun " << illidan->HasUnitState(UNIT_STATE_STUNNED) << '\n';
    auto const result = illidan->CastSpell(illidan, ArcaneSiphon, false);
    std::cout << "DATA native Siphon result " << unsigned(result) << '\n';
    Require(result == SPELL_CAST_OK, "Native Arcane Siphon did not start");
    auto const targetGuid = target->GetGUID();
    for (uint32 i = 0; i < 125 && !illidan->HasSpell(ability); ++i)
    {
        TickStory(map, encounter, player, 1);
        if (i < 3)
            if (auto* stillPresent = map.GetCreature(targetGuid))
                if (auto* aura = stillPresent->GetAura(ArcaneSiphon))
                    std::cout << "DATA native Siphon tick " << i << " duration " << aura->GetDuration() << '\n';
        Require(!player.HasAura(ArcaneSiphon, illidan->GetGUID()), "The native Siphon hit the player instead of the acolyte");
    }
    auto* victim = map.GetCreature(targetGuid);
    if (victim)
        std::cout << "DATA native Siphon endpoint health " << victim->GetHealth() << " aura " << victim->HasAura(ArcaneSiphon)
                  << " controlled ability " << illidan->HasSpell(ability) << '\n';
    Require((!victim || !victim->IsAlive()) && illidan->HasSpell(ability), "A native sacrifice did not unlock the appropriate ability");
    TickStory(map, encounter, player, 110);
    Require(!illidan->HasUnitState(UNIT_STATE_STUNNED), "Arcane Siphon did not release its own stun after the channel");
}

void CheckNativeRamparts(Encounter& encounter, InstanceMap& map, Scenario& scenario, LootPlayer& player)
{
    auto* illidan = player.GetVehicleCreatureBase();
    auto* xalian = map.GetCreature(encounter.GetGuidData(Xalian));
    Require(illidan && xalian, "The native actor for Xalian combat is missing");
    Reach(map, encounter, player, xalian->GetPosition());
    illidan->DealDamage(xalian, xalian->GetHealth(illidan), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(xalian->IsAlive() && scenario.GetCurrentStep() == DefeatXalian, "A one-hit attack bypassed the native sacrifice step");
    SiphonOne(encounter, map, player, Stormrage);
    Position const impact = xalian->GetPosition();
    Position castPoint = impact;
    castPoint.m_positionX += 19.f;
    Reach(map, encounter, player, castPoint);
    illidan->SetPower(POWER_MANA, illidan->GetMaxPower(POWER_MANA));
    auto const mana = illidan->GetPower(POWER_MANA);
    auto const health = xalian->GetHealth(illidan);
    auto const stormrageResult = illidan->CastSpell(impact, Stormrage, false);
    Require(stormrageResult == SPELL_CAST_OK, "The original ground-targeted Stormrage did not cast");
    TickStory(map, encounter, player, 50);
    Require(illidan->GetPower(POWER_MANA) < mana && xalian->GetHealth(illidan) < health,
        "Ground-targeted Stormrage did not spend mana and hit its selected target");
    Reach(map, encounter, player, xalian->GetPosition());
    xalian->SetLootRecipient(&player);
    xalian->LowerPlayerDamageReq(uint32(xalian->GetMaxHealth()));
    illidan->Kill(xalian, false);
    TickStory(map, encounter, player, 120);
    Require(scenario.GetCurrentStep() == ReachRamparts, "The actual Illidan vehicle kill did not count for his owner");
    Reach(map, encounter, player, MoonGuardPortals.front());
    Require(scenario.GetCurrentStep() == RemainingPortals, "The actual rampart destination did not publish the remaining portals");
    for (auto const& location : MoonGuardPortals)
    {
        Reach(map, encounter, player, location);
        auto* portal = Nearby(player, RemainingMoonGuardPortal, 10.f);
        Require(portal, "A placed Moon Guard Portal did not publish");
        Require(!illidan->isInCombat() && !player.isInCombat(), "The controlled actor did not leave Xalian combat before the portal");
        TalkTo(player, *portal);
        TalkTo(player, *portal);
    }
    TickStory(map, encounter, player, 8);
    Require(scenario.GetCurrentStep() == DestroyNihilamPortal, "Three distinct native portal interactions did not finish the ramparts");
    std::cout << "PASS Ravencrest native vehicle death credit, rampart arrival and three distinct portal clicks\n";
}

void CheckSideQuests(Encounter& encounter, InstanceMap& map, LootPlayer& player)
{
    auto* jarod = map.GetCreature(encounter.GetGuidData(Jarod));
    Require(jarod, "The correct Jarod did not reach his optional quest station");
    Reach(map, encounter, player, jarod->GetPosition());
    Take(player, *jarod, RedAxe);
    Require(player.GetQuestStatus(RedAxe) == QUEST_STATUS_NONE, "The Red Axe was offered before Felspawns of Lothros");
    Take(player, *jarod, Felspawns);
    TickStory(map, encounter, player, 8);
    auto* lothros = map.GetCreature(encounter.GetGuidData(Lothros));
    Require(lothros, "The genuine Lothros did not spawn for the accepted quest");
    Reach(map, encounter, player, lothros->GetPosition());
    lothros->SetLootRecipient(&player);
    lothros->LowerPlayerDamageReq(uint32(lothros->GetMaxHealth()));
    player.GetVehicleCreatureBase()->Kill(lothros, false);
    TickStory(map, encounter, player, 7);
    Require(player.GetQuestStatus(Felspawns) == QUEST_STATUS_COMPLETE, "The original Lothros death did not credit his vehicle driver's quest");
    Reach(map, encounter, player, jarod->GetPosition());
    Reward(player, *jarod, Felspawns);
    Require(player.GetQuestRewardStatus(Felspawns), "The original Jarod turn-in did not reward Felspawns");
    Take(player, *jarod, RedAxe);
    Require(player.GetQuestStatus(RedAxe) == QUEST_STATUS_INCOMPLETE, "The Red Axe did not follow its actual prerequisite");

    for (uint32 idx : {2u, 0u, 1u})
    {
        Reach(map, encounter, player, UnstablePortals[idx]);
        auto* portal = Nearby(player, UnstablePortal, 10.f);
        Require(portal, "A distinct unstable portal could not be reached");
        auto const before = player.GetQuestObjectiveData(RedAxe, UnstablePortal);
        Require(portal->HandleSpellClick(&player), "The original Closing spell-click binding did not run");
        TickStory(map, encounter, player, 18);
        Require(player.GetQuestObjectiveData(RedAxe, UnstablePortal) == before + 1 && (player.GetRavencrestClosedPortals() & (1u << idx)),
            "Native Closing did not record the actual portal slot exactly once");
    }
    Require(player.GetQuestStatus(RedAxe) == QUEST_STATUS_COMPLETE && player.GetRavencrestClosedPortals() == AllUnstablePortals,
        "The Red Axe did not finish after three original portals");
    auto* broxigar = map.GetCreature(encounter.GetGuidData(Broxigar));
    Require(broxigar, "The original Broxigar was absent at the bridge");
    Reach(map, encounter, player, broxigar->GetPosition());
    Reward(player, *broxigar, RedAxe);
    Require(player.GetQuestRewardStatus(RedAxe), "The Red Axe did not reward at the genuine Broxigar");
    Take(player, *broxigar, HunterOfNight);
    TickStory(map, encounter, player, 7);
    auto* boss = map.GetCreature(encounter.GetGuidData(Malvingeroth));
    Require(boss && boss->IsAlive(), "Original Malvingeroth did not publish after taking Hunter of Night");
    TickStory(map, encounter, player, 260);
    Require(boss->IsWithinDist3d(&PitLordArena, 3.f), "Malvingeroth did not finish his original seven waypoints");
    Reach(map, encounter, player, boss->GetPosition());
    boss->SetLootRecipient(&player);
    boss->LowerPlayerDamageReq(uint32(boss->GetMaxHealth()));
    player.GetVehicleCreatureBase()->Kill(boss, false);
    TickStory(map, encounter, player, 7);
    Require(player.GetQuestStatus(HunterOfNight) == QUEST_STATUS_COMPLETE, "The native pit lord kill did not set the original objective");
    Require(sQuestDataStore->GetQuestTemplate(HunterOfNight)->PackageID == 18434,
        "The original class-filtered Broxigar reward package changed");
    auto const* items = sDB2Manager.GetQuestPackageItems(18434);
    Require(items && !items->empty(), "Broxigar's class-filtered reward package did not load");
    for (auto const* item : *items)
        if (player.CanSelectQuestPackageItem(item))
        {
            Reach(map, encounter, player, broxigar->GetPosition());
            Reward(player, *broxigar, HunterOfNight, item->ItemID);
            Require(player.HasItemCount(item->ItemID, 1), "Broxigar's native quest-choice did not grant its item");
            break;
        }
    Require(player.GetQuestRewardStatus(HunterOfNight), "Broxigar's native turn-in did not reward Hunter of Night");
    std::cout << "PASS Felspawns of Lothros, The Red Axe's three original closures and Hunter of Night's native kill\n";
}

void CheckNativeFinale(Encounter& encounter, InstanceMap& map, Scenario& scenario, LootPlayer& player)
{
    auto* illidan = player.GetVehicleCreatureBase();
    Require(illidan, "Native Illidan was missing for the finale");
    auto* portal = map.GetCreature(encounter.GetGuidData(NihilamPortal));
    Require(portal && portal->HasAura(MagebaneShielding), "Nihilam did not start protected by Magebane Shielding");
    Reach(map, encounter, player, NihilamPoint);
    SiphonOne(encounter, map, player, Warhawk);
    SiphonOne(encounter, map, player, FuryOfTheCosmos);
    Require(!illidan->HasSpell(CollapsingStar), "Collapsing Star unlocked before Balaadur");
    Require(scenario.GetCurrentStep() == DestroyNihilamPortal, "Sacrifices bypassed the actual Nihilam and Balaadur step");
    illidan->InterruptNonMeleeSpells(false);
    illidan->SetFullPower(POWER_MANA);
    Reach(map, encounter, player, {NihilamPoint.GetPositionX() - 3.f, NihilamPoint.GetPositionY(), NihilamPoint.GetPositionZ(), 0.f});
    auto const portalHealth = portal->GetHealth();
    illidan->DealDamage(portal, portalHealth, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(portal->IsAlive() && portal->GetHealth() == portalHealth, "Ordinary damage broke the original shield");
    for (uint32 channel = 0; channel < 2 && portal->IsAlive(); ++channel)
    {
        auto const beamResult = illidan->CastSpell(illidan, FuryOfTheCosmos, false);
        std::cout << "DATA Fury cast " << unsigned(beamResult) << '\n';
        Require(beamResult == SPELL_CAST_OK, "The controlled character could not cast the original Fury channel");
        TickStory(map, encounter, player, 130);
    }
    TickStory(map, encounter, player, 7);
    auto* balaadur = map.GetCreature(encounter.GetGuidData(Balaadur));
    Require(!portal->IsAlive() && balaadur && balaadur->IsAlive(), "Fury did not destroy the protected portal and publish Balaadur");
    Reach(map, encounter, player, balaadur->GetPosition());
    balaadur->SetLootRecipient(&player);
    balaadur->LowerPlayerDamageReq(uint32(balaadur->GetMaxHealth()));
    illidan->Kill(balaadur, false);
    TickStory(map, encounter, player, 110);
    Require(scenario.GetCurrentStep() == RavensGlory, "The genuine Balaadur death did not unlock the arena");
    auto* last = map.GetCreature(encounter.GetGuidData(ColossalSiegebreaker));
    Require(last && last->IsAlive(), "The Colossal Siegebreaker did not publish");
    Reach(map, encounter, player, {SiegebreakerPoint.GetPositionX() - 3.f, SiegebreakerPoint.GetPositionY(), SiegebreakerPoint.GetPositionZ(), 0.f});
    SiphonOne(encounter, map, player, CollapsingStar);
    illidan->InterruptNonMeleeSpells(false);
    illidan->SetFullPower(POWER_MANA);
    auto const starResult = illidan->CastSpell(illidan, CollapsingStar, false);
    std::cout << "DATA Collapsing Star cast " << unsigned(starResult) << '\n';
    Require(starResult == SPELL_CAST_OK, "The final native Collapsing Star did not cast");
    (player.*Access(RavencrestDelayedTeleportTag{}))(true);
    TickStory(map, encounter, player, 220);
    auto criteria = player.GetAchievementMgr().operator->();
    auto const* nativeProgress = (criteria.operator->()->*Access(RavencrestCriterionProgressTag{}))(53654, false);
    std::cout << "DATA final endpoint health " << last->GetHealth() << " stage " << scenario.GetCurrentStep()
              << " complete " << scenario.IsCompleted(false) << " quest " << unsigned(player.GetQuestStatus(Legacy))
              << " criterion " << (nativeProgress ? nativeProgress->Counter : 0)
              << " objective " << player.GetQuestObjectiveData(Legacy, 53653)
              << " players " << map.GetPlayers().getSize() << " pending " << player.HasPendingTeleport()
              << " exit map " << player.GetTeleportDest().GetMapId() << " vehicle " << bool(player.GetVehicle()) << '\n';
    Require(!last->IsAlive() && scenario.IsCompleted(false) && player.GetQuestStatus(Legacy) == QUEST_STATUS_COMPLETE,
        "The real final spell/death did not complete the original scenario and parent criterion");
    Require(player.HasPendingTeleport() && player.GetTeleportDest().GetMapId() == OutsideMap &&
        std::abs(player.GetTeleportDest().GetPositionX() - 3288.65f) < 0.1f && !player.GetVehicle(),
        "The completed scenario did not queue the original return or remove Illidan control");
    std::cout << "PASS Ravencrest original Siphon, Fury, Balaadur and Collapsing Star completion\n";
}

void CheckEntrance()
{
    Map outside(OutsideMap, 300, 4447900, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(outside, "Call to Xe'ra fixture"), outside, 4447900, {3288.65f,7322.53f,90.52f,4.12578f});
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(100);
    Require(player.GetAreaId() == OutsideArea, "The original launch location lies outside its native area");
    auto const* quest = sQuestDataStore->GetQuestTemplate(Legacy);
    Require(!player.CanTakeQuest(quest, false), "The level-110 campaign quest opened early");
    Require(player.CastSpell(&player, 224191, false) != SPELL_CAST_OK && !player.HasPendingTeleport(),
        "Call to Xe'ra allowed a player without the active quest");
    player.SetLevel(110);
    player.AddQuestAndCheckCompletion(quest, nullptr);
    player.UpdateArea(OutsideArea);
    Advance(player, 200);
    Require(player.HasAura(226965), "The authored extra-action button did not appear at the verified launch point");
    (player.*Access(RavencrestDelayedTeleportTag{}))(true);
    Require(player.CastSpell(&player, 226964, false) == SPELL_CAST_OK, "The original Call to Xe'ra button did not cast");
    Advance(player, 500);
    Require(player.HasPendingTeleport() && player.GetTeleportDest().GetMapId() == ScenarioMap &&
        std::abs(player.GetTeleportDest().GetPositionX() - EntryPoint.GetPositionX()) < 0.1f,
        "The original Call to Xe'ra did not queue the native Black Rook Hold entrance");
    std::cout << "PASS Horde Call to Xe'ra, active admission and original scenario teleport\n";
}

void CheckRavencrest()
{
    auto const migration = sConfigMgr->GetStringDefault("RavencrestLegacy.Migration", "");
    LoadRavencrestInputs(migration);
    MapInstanced parent(ScenarioMap, 300);
    InstanceMap map(ScenarioMap, 300, 164611, DIFFICULTY_N_SCENARIO, &parent);
    map.CreateInstanceData(nullptr);
    if (migration.empty())
    {
        Require(!map.GetInstanceScript() && !sObjectMgr->GetInstanceTemplate(ScenarioMap), "Original missing instance data did not reproduce");
        auto offers = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE quest IN(44414,44415,44416)");
        Require(offers && offers->Fetch()[0].GetUInt32() == 0, "Original missing side offers did not reproduce");
        std::cout << "BASELINE matching scenario had an empty server instance and missing side offers\n";
        return;
    }
    auto* encounter = dynamic_cast<Encounter*>(map.GetInstanceScript());
    auto* scenario = sScenarioMgr->AddScenario(&map, ScenarioId);
    Require(encounter && scenario && scenario->GetCurrentStep() == Report, "Native Ravencrest scenario/instance registration did not load");
    CheckEntrance();
    {
        LootPlayer player(KeepSession(map, "Ravencrest's Legacy"), map, 4447901, EntryPoint);
        struct MapMembership
        {
            LootPlayer& player;
            MapMembership(LootPlayer& player, Map& map) : player(player) { player.GetMapRef().link(&map, &player); }
            ~MapMembership() { player.GetMapRef().unlink(); }
        } membership(player, map);
        PrepareVisitor(player, RACE_HUMAN);
        player.SetLevel(110);
        player.GetAchievementMgr()->m_canUpdateAchiev = 1;
        player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(Legacy), nullptr);
        CheckNativeProgress(*encounter, map, *scenario, player);
        CheckNativeRamparts(*encounter, map, *scenario, player);
        CheckSideQuests(*encounter, map, player);
        CheckNativeFinale(*encounter, map, *scenario, player);
        encounter->OnPlayerLeave(&player);
        TickStory(map, *encounter, player, 1);
    }
    sScenarioMgr->RemoveScenario(map.GetInstanceId());
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRavencrest, false); }
