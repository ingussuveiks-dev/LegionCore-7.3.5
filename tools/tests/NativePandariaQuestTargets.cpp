#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 MapId = 870, Hunt = 31067, Azzix = 62843, Search = 31340, Sheepie = 64391;
constexpr uint64 AzzixGuid = 14620012, SheepieGuid = 14620013;

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    if (!spawn)
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
}

void Inspect(LootPlayer& player, Creature& sheep)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = sheep.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckPandaria()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(31067,31069,31340,31341,31730)");
    LoadBarrensQuests(sql.c_str(), 5);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(31067,31069,31340,31341,31730)");
    Require(addons && addons->GetRowCount() == 5, "Selected Pandaria quest addons are missing");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (quest->NextQuestID)
            if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
                next->prevQuests.push_back(int32(quest->GetQuestId()));
        if (!quest->GetObjectives().empty())
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    }
    while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(237362,243203,14620012,14620013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid=14620013");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=62843");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=64391");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=64391");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31067,31069,31340,31341)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(31067,31069,31340,31341)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14620100);
    HashMapHolder<Pet>::SetSize(10000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    auto map = std::make_unique<Map>(MapId, 320, 0, DIFFICULTY_NONE);

    auto azzix = FindActor(*map, Azzix, AzzixGuid);
    auto sheep = FindActor(*map, Sheepie, SheepieGuid);
    if (baseline)
    {
        Require(!azzix && !sheep, "A baseline target was unexpectedly published");
        std::cout << "EXPECTED COUNTERFACTUAL: the Amber Vault and Skyrange objective actors are missing\n";
        return;
    }
    Require(azzix && sheep && azzix->IsAlive(), "The original combat target and corpse must coexist");
    Require(sheep->getStandState() == UNIT_STAND_STATE_DEAD && sheep->HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP),
        "Sheepie must look dead and admit interaction");
    auto const vu = FindActor(*map, 62666, 237362);
    auto const chee = FindActor(*map, 58709, 243203);
    Require(vu && chee, "Original quest givers are missing");

    for (auto const& test : {std::make_pair(RACE_HUMAN, 1u), std::make_pair(RACE_ORC, 2u)})
    {
        LootPlayer hunter(KeepSession(*map, "Pandaria hunter"), *map, 30 + test.second, vu->GetPosition());
        PrepareVisitor(hunter, test.first);
        hunter.SetLevel(90);
        Accept(hunter, *vu, Hunt);
        Require(hunter.GetQuestStatus(Hunt) == QUEST_STATUS_NONE, "Azzix quest bypassed its prerequisite");
        const_cast<RewardedQuestSet&>(hunter.getRewardedQuests()).insert(31730);
        Accept(hunter, *vu, Hunt);
        Require(hunter.GetQuestStatus(Hunt) == QUEST_STATUS_INCOMPLETE, "Vu did not offer the original hunt");
        Move(hunter, azzix->GetPosition());
        uint64 const health = azzix->GetHealth();
        if (test.first == RACE_ORC)
        {
            hunter.DealDamage(azzix, health * 3 / 5);
            Require(azzix->IsAlive(), "The pet must land the finishing blow");
            LootPet pet(hunter, *map);
            pet.DealDamage(azzix, std::max(health, azzix->GetHealth(&pet)));
        }
        else
            hunter.DealDamage(azzix, std::max(health, azzix->GetHealth(&hunter)));
        Tick(hunter, 150);
        std::cout << "SITE Azzix health " << azzix->GetHealth() << " quest " << hunter.GetQuestStatus(Hunt)
            << " objective " << hunter.GetQuestObjectiveData(Hunt, Azzix) << '\n';
        Require(!azzix->IsAlive() && hunter.GetQuestStatus(Hunt) == QUEST_STATUS_COMPLETE,
            "Native lethal player or pet damage did not count Azzix");
        Move(hunter, vu->GetPosition());
        Reward(hunter, *vu, Hunt);
        Require(hunter.GetQuestRewardStatus(Hunt), "Sapmaster Vu did not reward the hunt");
        azzix->Respawn(true, 0);
        azzix->Respawn(false, 0);
        Require(azzix->IsAlive(), "Azzix was not available for another player");

        Move(hunter, chee->GetPosition());
        Accept(hunter, *chee, Search);
        Require(hunter.GetQuestStatus(Search) == QUEST_STATUS_INCOMPLETE, "Chee Chee did not offer the search");
        Inspect(hunter, *sheep);
        Require(hunter.GetQuestStatus(Search) == QUEST_STATUS_INCOMPLETE, "A distant interaction completed the search");
        Move(hunter, sheep->GetPosition());
        Tick(hunter, 2000);
        Require(hunter.GetQuestStatus(Search) == QUEST_STATUS_INCOMPLETE, "Proximity completed the search");
        Inspect(hunter, *sheep);
        Inspect(hunter, *sheep);
        Require(hunter.GetQuestStatus(Search) == QUEST_STATUS_COMPLETE && hunter.GetQuestObjectiveData(Search, Sheepie) == 1,
            "One or repeated inspection packets did not count once");
        Move(hunter, chee->GetPosition());
        Reward(hunter, *chee, Search);
        Require(hunter.GetQuestRewardStatus(Search), "Chee Chee did not reward the search");
        Accept(hunter, *chee, 31341);
        Require(hunter.IsActiveQuest(31341), "Chee Chee did not offer the original follow-up");
        std::cout << "PASS Azzix kill and Sheepie interaction through reward, race " << uint32(test.first) << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPandaria, false); }
