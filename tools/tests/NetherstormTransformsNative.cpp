#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_netherstorm();
void AddSC_SmartScripts();

namespace
{
constexpr uint32 MapId = 530, BatteryQuest = 10190, Battery = 28369, ChargeSpell = 34219, Hunter = 18879, Drained = 19595;
constexpr uint32 FloraQuest = 10426, Modulator = 29818, ModulateSpell = 35772, Lasher = 20774, Mutated = 20983;

void LoadNetherstorm()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10190,10426,10427,30052)",
            table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10190,10426,10427,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND "
        "(guid IN(23686,27207) OR guid BETWEEN 21348 AND 21382 OR guid BETWEEN 26933 AND 26943)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10190,10426,10427)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(10190,10426)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(18879,20774)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(18879,20774)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId = 17 AND SourceEntry IN(34219,35772)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=20774");
    // The scenario ends when the already linked follow-up becomes available.
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=10427");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=10427");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_netherstorm();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Netherstorm creature loot must load");
    sConditionMgr->LoadConditions();
}

void WaitForItem(LootPlayer& player, uint32 spellId)
{
    auto info = sSpellMgr->GetSpellInfo(spellId);
    Require(info, "The original item use spell must be available");
    auto coolingDown = [&] { return player.GetGlobalCooldownMgr().HasGlobalCooldown(info) || player.HasSpellCooldown(spellId); };
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(70);
    while (coolingDown() && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    Require(!coolingDown(), "Wait for the original item cooldown before retrying");
}

void UseToTransform(LootPlayer& player, Creature& target, uint32 itemId, uint32 spellId)
{
    Item* item = player.GetItemByEntry(itemId);
    auto info = sSpellMgr->GetSpellInfo(spellId);
    Require(item && item->IsInWorld() && info, "The original item and use spell must be available");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    target.Update(1000);
    GameTime::UpdateGameTimers();
}

void CheckBatteries(bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 19578, 23686);
    LootPlayer player(Session(), map, 10190001, giver.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(68);
    Accept(player, giver, BatteryQuest);
    Require(player.GetQuestStatus(BatteryQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Battery) == 1,
        "Bot-Specialist Alley must supply the original battery");

    uint32 count = 0;
    for (uint32 guid = 21348; guid <= 21382 && count < 10; ++guid)
    {
        WaitForItem(player, ChargeSpell);
        auto& hunter = PlacedCreature(map, Hunter, guid);
        MovePlayer(player, hunter);
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        if (!hunter.canCreatureAttack(&pet))
        {
            std::cout << "CASE battery guid=" << guid << " pet cannot be attacked from the fixture position\n";
            continue;
        }
        hunter.AI()->AttackStart(&pet);
        Require(hunter.getVictim() == &pet && hunter.isInCombat(), "The original phase hunter must enter combat with the pet");
        hunter.SetHealth(std::max<uint64>(1, hunter.GetMaxHealth() / 5));
        hunter.Update(1000);
        UseToTransform(player, hunter, Battery, ChargeSpell);
        std::cout << "CASE battery guid=" << guid << " entry=" << hunter.GetEntry() << " aura=" << hunter.HasAura(ChargeSpell)
            << " health=" << hunter.GetHealthPct() << " combat=" << hunter.isInCombat() << std::endl;
        if (original)
        {
            Require(hunter.HasAura(ChargeSpell) && hunter.GetEntry() == Hunter,
                "The original pet pull must apply the charge aura but never advance the phase hunter");
            std::cout << "EXPECTED_BROKEN 10190 the real battery aura could not drain a pet-pulled phase hunter\n";
            return;
        }
        Require(hunter.GetEntry() == Drained && hunter.IsAlive() && hunter.isInCombat() && hunter.getVictim() == &pet &&
            player.GetQuestObjectiveData(BatteryQuest, Drained) == count,
            "The battery must drain the actual weak hunter, keep the fight active and wait for its death");
        pet.DealDamage(&hunter, std::max(hunter.GetHealth(), hunter.GetHealth(&pet)));
        Tick(player, 150);
        Require(!hunter.IsAlive() && player.GetQuestObjectiveData(BatteryQuest, Drained) == ++count && player.GetItemCount(Battery) == 1,
            "The pet's last hit must count one actual drained hunter");
        player.CombatStop(true);
    }
    Require(player.GetQuestStatus(BatteryQuest) == QUEST_STATUS_COMPLETE, "Ten drains must complete the original battery");
    Reward(player, giver, BatteryQuest);
    Require(!player.HasItemCount(Battery), "The original turn-in must take back the battery");
    std::cout << "PASS 10190 ten item casts, pet-started combat, pet kills and native turn-in\n";
}

void CheckFlora()
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 20871, 27207);
    LootPlayer player(Session(), map, 10426001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(68);
    Accept(player, giver, FloraQuest);
    Require(player.GetQuestStatus(FloraQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Modulator) == 1,
        "Aurine must issue the actual energy modulator");
    uint32 count = 0;
    for (uint32 guid = 26933; guid <= 26942; ++guid)
    {
        WaitForItem(player, ModulateSpell);
        auto& lasher = PlacedCreature(map, Lasher, guid);
        Require(dynamic_cast<SmartAI*>(lasher.AI()) != nullptr, "The original lasher SmartAI must run");
        MovePlayer(player, lasher);
        UseToTransform(player, lasher, Modulator, ModulateSpell);
        std::cout << "CASE flora guid=" << guid << " entry=" << lasher.GetEntry() << std::endl;
        Require(lasher.GetEntry() == Mutated && lasher.IsAlive() &&
            player.GetQuestObjectiveData(FloraQuest, Mutated) == count, "The native modulator must transform its exact target before death");
        player.DealDamage(&lasher, std::max(lasher.GetHealth(), lasher.GetHealth(&player)));
        Tick(player, 150);
        Require(!lasher.IsAlive() && player.GetQuestObjectiveData(FloraQuest, Mutated) == ++count && player.GetItemCount(Modulator) == 1,
            "One actual transformed lasher must count one test");
        player.CombatStop(true);
    }
    auto next = sQuestDataStore->GetQuestTemplate(10427);
    Require(player.GetQuestStatus(FloraQuest) == QUEST_STATUS_COMPLETE && !player.CanTakeQuest(next, false),
        "The ten tests and reward must gate the follow-up");
    Reward(player, giver, FloraQuest);
    Require(!player.HasItemCount(Modulator) && player.CanTakeQuest(next, false), "The reward must open Creatures of the Eco-Domes");
    std::cout << "PASS 10426 ten original modulator casts, deaths, reward and follow-up\n";
}
}

#ifndef NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool closeLogin = false, closeCharacters = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Netherstorm fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        closeLogin = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        closeCharacters = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        sWorld->setRate(RATE_CREATURE_AGGRO, sConfigMgr->GetFloatDefault("Rate.Creature.Aggro", 1.0f));
        sWorld->setFloatConfig(CONFIG_THREAT_RADIUS, sConfigMgr->GetFloatDefault("ThreatRadius", 60.0f));
        GameTime::UpdateGameTimers();
        LoadNetherstorm();
        bool const original = sConfigMgr->GetBoolDefault("NativeNetherstormTransforms.Original", false);
        CheckBatteries(original);
        if (!original)
            CheckFlora();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (closeCharacters)
        CharacterDatabase.Close();
    if (closeLogin)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
#endif
