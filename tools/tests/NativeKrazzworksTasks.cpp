#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

namespace
{
void LoadKrazzworksTasks(char const* migration)
{
    std::string const quests = "(28584,28586,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Krazzworks checks require private table shadows");
    };

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN(28584,28586)");
    shadow("creature_questender", "quest IN(28584,28586)");
    shadow("creature", "map=0 AND zoneId=4922 AND id IN(49439,49441,49451,49548)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR (SourceTypeOrReferenceId=13 AND SourceEntry=92245) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(49451,49548))");
    shadow("phase_definitions", "zoneId=4922");
    shadow("smart_scripts", "source_type=0 AND entryorguid IN(49451,49548)");
    shadow("creature_loot_template", "Entry=1554");
    shadow("gameobject", "map=0 AND zoneId=4922 AND id=205831");
    shadow("gameobject_template", "entry=205831");
    if (migration)
    {
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged valve migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=49451");
    Require(rows && rows->Fetch()[0].GetUInt64() == (migration ? 2u : 0u), "The valve checks must match the test variant");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 13, 50242);
    LoadMulgoreActors(false);
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
}

void UseJobTool(LootPlayer& player, Creature& target, uint32 itemId, uint32 spellId, bool targeted)
{
    VisitMulgore(player, target);
    if (targeted && target.GetEntry() == 49548)
    {
        // The helper's ground adjustment puts a player on the platform above the swimmer.
        Position water = target.GetPosition();
        water.RelocateOffset({1.0f, 0.0f, 0.0f, 0.0f});
        Move(player, water);
        Require(player.IsWithinDistInMap(&target, 3.0f), "The swimmer must be within the genuine item range");
    }
    auto* item = player.GetItemByEntry(itemId);
    Require(item, "The original Krazzworks quest tool must be issued");
    auto const* spell = sSpellMgr->GetSpellInfo(spellId);
    player.RemoveSpellCooldown(spellId);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    if (targeted)
    {
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = target.GetGUID();
    }
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, spell->CalcCastTime(&player) + 2500);
}

void CheckKrazzworksTool(bool valves, bool repaired)
{
    uint32 const quest = valves ? 28584 : 28586, entry = valves ? 49451 : 49548;
    uint32 const first = valves ? 261008 : 261019, item = valves ? 65146 : 65162, spell = valves ? 92245 : 92317;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = valves ? Spawn(map, 49439, 153262) : Spawn(map, 49441, 153397);
    LootPlayer player(KeepSession(map, "Krazzworks tool"), map, valves ? 361450 : 361451, giver->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    Accept(player, *giver, quest);
    Require(player.IsActiveQuest(quest), "The original Krazzworks giver must offer the quest");
    auto* firstActor = Spawn(map, entry, first);
    UseJobTool(player, *firstActor, item, spell, !valves);
    Require(player.GetQuestObjectiveData(quest, entry) == 1, "The first real Krazzworks target must credit once");
    Require(valves ? firstActor->GetPhaseMask() == 2 : firstActor->HasAura(92335), "The native target must show its sealed or rescued state");
    UseJobTool(player, *firstActor, item, spell, !valves);
    uint32 const expected = valves && !repaired ? 2 : 1;
    Require(player.GetQuestObjectiveData(quest, entry) == expected, "The same actor's replay must match the variant");
    if (valves && !repaired)
    {
        std::cout << "PASS expected counterfactual: sealing the same valve twice granted two credits" << std::endl;
        return;
    }
    UseJobTool(player, *giver, item, spell, !valves);
    Require(player.GetQuestObjectiveData(quest, entry) == 1, "Using the real tool at an unrelated target must not advance the quest");
    if (valves)
    {
        firstActor->Update(60100);
        Require(firstActor->GetPhaseMask() == 1, "The existing timer must reopen this valve");
        UseJobTool(player, *firstActor, item, spell, false);
        Require(player.GetQuestObjectiveData(quest, entry) == 2, "A reopened valve must remain legitimately usable");
    }
    for (uint32 guid = first + 1; guid < first + 11 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE; ++guid)
        UseJobTool(player, *Spawn(map, entry, guid), item, spell, !valves);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "Only genuine valves or rescues must finish the quest");
    VisitMulgore(player, *giver);
    Reward(player, *giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original Krazzworks NPC must accept genuine completion");
    std::cout << "PASS native Krazzworks target, replay and reward " << quest << std::endl;
}

void CheckKrazzworksTasks()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadKrazzworksTasks(migration);
    CheckKrazzworksTool(true, migration != nullptr);
    if (migration)
        CheckKrazzworksTool(false, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKrazzworksTasks, false); }
