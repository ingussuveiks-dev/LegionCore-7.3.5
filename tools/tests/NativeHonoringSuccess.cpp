#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "HonoringSuccess.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 MapId = 1220, ZoneId = 7502, Chamber = 8012, QuestId = 40950;
constexpr uint32 Jorach = 101513, JorachSpawn = 273074, Vanessa = 102534, Ready = 210531, Toast = 210519;
constexpr uint32 Raised = 106265, Celebrated = 106257;

struct ChallengePet : LootPet
{
    ChallengePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadChamber(bool baseline)
{
    LoadBarrensQuests(
#include "NativeHonoringSuccess.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=273074");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40950 AND id=101513");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=40950 AND id=101513");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND (entryorguid=102534 OR (entryorguid=101513 AND id=5))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(101513,102534)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry=210531) OR (SourceTypeOrReferenceId=23 AND SourceGroup=7502 AND SourceEntry=82)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7502 AND entry=82");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=50640");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=210531 AND area=8012");
    if (baseline)
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end=40950 WHERE spell=210531 AND area=8012 AND quest_start=40950");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadEventScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void WaitForChallenge(LootPlayer& player, Creature& challenger)
{
    for (unsigned tick = 0; tick < 450 && !challenger.isInCombat(); ++tick)
    {
        challenger.Update(100);
        Advance(player, 100);
    }
    Require(challenger.isInCombat() && player.GetQuestObjectiveData(QuestId, Celebrated) == 1,
        "Vanessa did not engage or the celebration credit did not arrive");
}

void CheckChamber()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeHonoringSuccess.Baseline", false);
    LoadChamber(baseline);
    for (uint8 race : {RACE_HUMAN, RACE_UNDEAD_PLAYER})
    {
        Map map(MapId, 409500 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(-957.12f, 4548.75f);
        auto lord = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Jorach, JorachSpawn));
        Require(lord && lord->hasQuest(QuestId) && lord->hasInvolvedQuest(QuestId), "The original Chamber questgiver did not load");
        LootPlayer player(KeepSession(map, "Chamber of Shadows rogue"), map, race, lord->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
        PrepareVisitor(player, race);
        player.SetLevel(100);
        LootPlayer outsider(KeepSession(map, "Uninvited rogue"), map, race + 10, lord->GetPosition());
        outsider.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
        PrepareVisitor(outsider, race);
        outsider.SetLevel(100);
        outsider.UpdateZone(ZoneId, Chamber);
        player.SetRewardedQuest(42627);
        player.UpdateZone(ZoneId, Chamber);
        player.GetPhaseMgr().NotifyStoresReloaded();
        Advance(player, 400);
        Require(!player.HasAura(Ready) && !HonoringSuccess::FindEncounter(player) &&
            outsider.CastSpell(&outsider, Toast, false) != SPELL_CAST_OK, "Chamber admitted an unqualified toast or actor");
        Accept(player, *lord, QuestId);
        player.UpdateAreaDependentAuras(Chamber);
        Advance(player, 600);
        Require(player.IsActiveQuest(QuestId) && player.HasAura(Ready) != baseline && player.HasActiveSpell(Toast) != baseline,
            "The original override aura and spell did not match the quest area and status");
        if (baseline)
            continue;

        WorldPackets::Spells::CastSpell toast{WorldPacket(CMSG_CAST_SPELL)};
        toast.Cast.SpellID = Toast;
        toast.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Toast, race, SPELL_CAST_TYPE_NORMAL);
        toast.Cast.Target.Flags = TARGET_FLAG_UNIT;
        toast.Cast.Target.Unit = player.GetGUID();
        player.GetSession()->HandleCastSpellOpcode(toast);
        Advance(player, 3000);
        Require(player.GetQuestObjectiveData(QuestId, Raised) == 1 && !player.HasActiveSpell(Toast),
            "The client toast did not credit once and consume its temporary override");
        auto actor = HonoringSuccess::FindEncounter(player);
        Require(actor && actor->HasQuestObjectScope() && actor->IsInPersonnalVisibilityList(player.GetGUID()) &&
            !actor->IsInPersonnalVisibilityList(outsider.GetGUID()) && !HonoringSuccess::FindEncounter(outsider),
            "The native toast did not publish its real Vanessa for the original rogue only");
        player.UpdateAreaDependentAuras(Chamber);
        Advance(player, 100);
        Require(!player.HasActiveSpell(Toast) && player.CastSpell(&player, Toast, false) != SPELL_CAST_OK &&
            HonoringSuccess::FindEncounter(player) == actor, "An area refresh reopened a second toast during the owned encounter");
        Position const beforeDistanceCheck = player.GetPosition();
        player.Relocate(actor->GetPositionX() + 80.0f, actor->GetPositionY(), actor->GetPositionZ());
        Require(HonoringSuccess::FindEncounter(player) == actor, "Moving away lost the active encounter receipt");
        player.Relocate(beforeDistanceCheck);
        WaitForChallenge(player, *actor);
        if (race == RACE_UNDEAD_PLAYER)
        {
            ObjectGuid const previous = actor->GetGUID();
            player.CancelQuestObjects(QuestId);
            Require(!HonoringSuccess::FindEncounter(player), "A canceled encounter blocked legitimate return");
            player.UpdateAreaDependentAuras(Chamber);
            actor = HonoringSuccess::FindEncounter(player);
            Require(actor && actor->GetGUID() != previous && player.GetQuestObjectiveData(QuestId, Raised) == 1 &&
                player.GetQuestObjectiveData(QuestId, Celebrated) == 1 && !player.GetQuestObjectiveData(QuestId, Vanessa),
                "Re-entering the Chamber did not restore the pending personal fight without quest credit");
            WaitForChallenge(player, *actor);
        }
        uint32 const scaledHealth = uint32(actor->GetMaxHealth(&player));
        Require(scaledHealth > 0 && scaledHealth < 1000000000, "Invalid Vanessa combat fixture health");
        if (race == RACE_UNDEAD_PLAYER)
        {
            ChallengePet pet(player, map);
            pet.DealDamage(actor, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        else
            player.DealDamage(actor, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        for (unsigned tick = 0; tick < 100 && player.GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE; ++tick)
        {
            actor->Update(100);
            Advance(player, 100);
        }
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Vanessa) == 1,
            "The native Vanessa encounter did not award her submission quest credit");
        Reward(player, *lord, QuestId);
        Require(player.GetQuestRewardStatus(QuestId) && !player.HasAura(Ready), "Jorach did not reward and close the toast quest");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Honoring Success has an impossible toast aura condition\n" :
        "PASS Honoring Success from native toast and Vanessa encounter to Jorach's reward for both factions\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckChamber, false); }
