#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "MapInstanced.h"
#include "LootPackets.h"
#include "QuestPackets.h"

namespace
{
constexpr uint32 Measurement = 33024;
constexpr uint32 Brew = 103651;
constexpr uint32 Sources[] = {59518, 59519, 59520, 59521, 59522, 66413};

void LoadBrew(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33022,33024,33026)");
    ShadowWorldTable("quest_template_addon", "ID IN(33022,33024,33026)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33022,33024,33026)");
    ShadowWorldTable("creature_loot_template", "Item=103651 AND Entry IN(59479,59518,59519,59520,59521,59522,66413)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeHalfhillCartQuests.inc"
        " WHERE ID IN(33022,33024,33026) ORDER BY ID"
        , 3);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.f);
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 7, "The original six alemental and Yan-Zhu pools must load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{961,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{961,{}}});
}

uint32 TakeFromCorpse(LootPlayer& cook, Unit& killer, uint32 entry)
{
    static uint32 lowGuid = 43000;
    Actor victim(cook.GetMap(), entry, ++lowGuid, cook.GetPosition());
    Require(cook.GetMap()->AddToMap(static_cast<Creature*>(&victim)), "An original alemental template could not enter the instance");
    victim.LowerPlayerDamageReq(uint32(victim.GetMaxHealth()));
    victim.SetLootRecipient(&cook);
    killer.Kill(&victim, false);
    Require(victim.isDead(false), "Alemental loot was queried before the actual kill");

    uint32 const before = cook.GetItemCount(Brew);
    Loot* loot = &victim.loot;
    if (auto personal = cook.personalLoot.find(victim.GetGUID()); personal != cook.personalLoot.end())
        loot = &personal->second;
    for (uint32 slot = 0; slot < loot->GetMaxSlotInLootFor(&cook); ++slot)
        if (auto const* item = loot->LootItemInSlot(slot, &cook); item && item->item.ItemID == Brew)
        {
            cook.StoreLootItem(slot, loot);
            Require(cook.GetItemCount(Brew) == before + 1, "The native corpse did not supply exactly one quest beer");
            cook.StoreLootItem(slot, loot);
            Require(cook.GetItemCount(Brew) == before + 1, "Repeated receipt of the same loot slot duplicated brew");
            break;
        }
    cook.personalLoot.erase(victim.GetGUID());
    return cook.GetItemCount(Brew) - before;
}

void CheckBrew(Difficulty difficulty, uint8 race, bool fixed)
{
    MapInstanced parent(961, 300);
    InstanceMap map(961, 300, 33024 + difficulty, difficulty, &parent);
    LootPlayer cook(KeepSession(map, "Brewery cook"), map, 33024 + difficulty, {-671.63f, 1126.3f, 166.816f});
    PrepareVisitor(cook, race);
    cook.SetLevel(90);
    cook.SetSkill(SKILL_COOKING, 1, 600, 600);
    for (uint32 entry : Sources)
        Require(!TakeFromCorpse(cook, cook, entry), "An inactive character received quest-only brew");

    cook.SetRewardedQuest(33022);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Measurement);
    Require(cook.CanTakeQuest(quest, false), "The matching Halfhill introduction did not enable the brew quest");
    cook.AddQuestAndCheckCompletion(quest, nullptr);
    if (!fixed)
    {
        auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Item=103651 AND Entry<>59479 AND Chance<10");
        Require(rows && rows->Fetch()[0].GetUInt32() == 6 && !quest->ItemDrop[0], "The original chance and cleanup defects did not reproduce");
        std::cout << "BASELINE six ordinary alementals had chances under 10 percent and the quest had no abandonment cleanup\n";
        return;
    }

    LootPet pet(cook, map);
    for (uint32 kill = 0; kill < 20; ++kill)
    {
        Unit& killer = kill % 2 ? static_cast<Unit&>(pet) : static_cast<Unit&>(cook);
        Require(TakeFromCorpse(cook, killer, Sources[kill % std::size(Sources)]) == 1, "An eligible ordinary alemental corpse omitted the quest beer");
        Require(cook.GetQuestObjectiveData(Measurement, Brew) == int32(kill + 1), "Loot did not update the actual brew objective");
    }
    Require(!TakeFromCorpse(cook, cook, Sources[0]) && cook.GetQuestStatus(Measurement) == QUEST_STATUS_INCOMPLETE &&
        !cook.CanRewardQuest(quest, false), "Brew alone completed the quest or exceeded its unique item count");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = cook.FindQuestSlot(Measurement);
    cook.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(cook.GetQuestStatus(Measurement) == QUEST_STATUS_NONE && !cook.GetItemCount(Brew),
        "Native abandonment retained the original quest brew");
    Require(!TakeFromCorpse(cook, cook, Sources[0]), "A cancelled quest still received beer");
    cook.AddQuestAndCheckCompletion(quest, nullptr);
    Require(TakeFromCorpse(cook, pet, Sources[0]) == 1 && cook.GetQuestObjectiveData(Measurement, Brew) == 1,
        "Reacceptance did not restore normal pet-owner loot");
    std::cout << "PASS Brewery difficulty " << uint32(difficulty) << " actual kills, pet ownership, twenty Sloshes of Brew and cancellation\n";
}

void CheckBrewery()
{
    auto const migration = sConfigMgr->GetStringDefault("HalfhillBrew.Migration", "");
    LoadBrew(migration);
    CheckBrew(DIFFICULTY_NORMAL, RACE_HUMAN, !migration.empty());
    if (!migration.empty())
        CheckBrew(DIFFICULTY_HEROIC, RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBrewery, false); }
