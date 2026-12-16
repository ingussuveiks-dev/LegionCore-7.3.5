#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 SourceOfTheCorruption = 46107, PreviousQuest = 46106;
constexpr uint32 Rooksguard = 120156, ReleaseSpell = 239447, ReleaseCredit = 120149;
constexpr uint32 Jarod = 118947, JarodSpawn = 377420;

void LoadRelease(bool original)
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(46107)");
    LoadBarrensQuests(query.c_str(), 1, SourceOfTheCorruption);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("creature", "guid IN(377420,377312,377313,377314)");
    ShadowWorldTable("creature_template", "entry IN(118947,120156)");
    ShadowWorldTable("creature_queststarter", "id=118947 AND quest=46107");
    ShadowWorldTable("creature_text", "CreatureID=120156");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry=120156 AND spell_id=239447");
    ShadowWorldTable("smart_scripts", "(source_type=0 AND entryorguid=120156) OR (source_type=9 AND entryorguid=12015600)");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=18 AND SourceGroup=120156) OR (SourceTypeOrReferenceId=22 AND SourceEntry=120156)");
    if (original)
    {
        WorldDatabase.DirectExecute("DELETE FROM smart_scripts WHERE entryorguid=120156 AND source_type=0 AND id=3 AND event_type=61 AND action_type=83 AND action_param1=16777216");
        WorldDatabase.DirectExecute("UPDATE smart_scripts SET event_flags=event_flags & ~1 WHERE entryorguid=120156 AND source_type=0 AND id=0 AND link=3 AND event_type=8 AND event_param1=239447");
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE ConditionTypeOrReference=9 AND ConditionValue1=46107 AND ((SourceTypeOrReferenceId=18 AND SourceGroup=120156 AND SourceEntry=239447) OR (SourceTypeOrReferenceId=22 AND SourceEntry=120156 AND SourceGroup=1))");
    }
    else
    {
        auto migration = sConfigMgr->GetStringDefault("CorruptedRooksguard.Migration", "");
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    if (!original)
        sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature& FindActor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "Original Rooksguard-area actor placement missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor, "Original Rooksguard-area actor did not publish");
    return *actor;
}

void ClickRelease(LootPlayer& player, Creature const& guard)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = guard.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Tick(player, sSpellMgr->GetSpellInfo(ReleaseSpell)->CalcCastTime(&player) + 200);
}

void CheckRelease()
{
    bool original = sConfigMgr->GetBoolDefault("CorruptedRooksguard.Original", false) || std::getenv("ROOKSGUARD_ORIGINAL");
    LoadRelease(original);
    Map map(MapId, 0, 0, DIFFICULTY_NONE);
    auto& jarod = FindActor(map, Jarod, JarodSpawn);
    bool horde = sConfigMgr->GetBoolDefault("CorruptedRooksguard.Horde", false) || std::getenv("ROOKSGUARD_HORDE");
    uint8 race = horde ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(map, "Rooksguard release"), map, 461070, jarod.GetPosition());
    LootPlayer visitor(KeepSession(map, "Rooksguard visitor"), map, 461071, jarod.GetPosition());
    for (LootPlayer* character : {&player, &visitor})
    {
        PrepareVisitor(*character, race);
        character->SetLevel(110);
        character->SetPhaseId({4619}, false);
    }
    player.SetRewardedQuest(PreviousQuest);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(SourceOfTheCorruption), &jarod);
    Require(player.IsActiveQuest(SourceOfTheCorruption), "The release fixture did not establish the active quest");

    uint32 releases = 0;
    for (uint64 spawn : {377312u, 377313u, 377314u})
    {
        auto& guard = FindActor(map, Rooksguard, spawn);
        ObjectGuid guid = guard.GetGUID();
        Move(player, guard.GetPosition());
        Move(visitor, guard.GetPosition());
        Require(guard.IsAIEnabled && dynamic_cast<SmartAI*>(guard.AI()), "The Rooksguard does not have a live native SmartAI");
        Require(player.InSamePhase(&guard), "The release fixture lost the Rooksguard phase after moving");
        Require(ObjectAccessor::GetCreatureOrPetOrVehicle(player, guid) == &guard, "Native spellclick GUID resolution failed");
        Require(guard.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "Release flag is missing on an unused guard");
        if (!original)
        {
            ClickRelease(visitor, guard);
            visitor.CastSpell(&guard, ReleaseSpell, true);
            Require(guard.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "An inactive visitor consumed an available guard");
        }
        ClickRelease(player, guard);
        if (!original)
        {
            Require(!guard.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "The release did not consume the click immediately");
            ClickRelease(player, guard);
            ClickRelease(visitor, guard);
        }
        for (uint32 elapsed = 0; elapsed < 5600; elapsed += 100)
            if (auto* actor = map.GetCreature(guid))
                actor->Update(100);
        Require(player.GetQuestObjectiveData(SourceOfTheCorruption, ReleaseCredit) == ++releases,
            "The released guard did not award exactly one credit to its liberator");
        Require(!map.GetCreature(guid) || !map.GetCreature(guid)->IsVisible(), "The released guard did not disappear");
        if (original)
            break;
    }
    std::cout << (original ? "EXPECTED COUNTERFACTUAL guard awards credit while its dangling LINK logs an error\n"
        : "PASS three real Rooksguard releases, no visitor credit, and one credit per guard despite repeated packets\n");
    visitor.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRelease, false); }
