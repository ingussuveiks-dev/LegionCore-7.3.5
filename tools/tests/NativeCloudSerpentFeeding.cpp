#define CLOUD_SERPENT_EGG_NATIVE_SUPPORT_ONLY
#include "NativeCloudSerpentEgg.cpp"
#include "ScriptsData.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Feeding = 30156, Credit = 58351, FieldAura = 110457, Feed = 110455;
constexpr uint32 Meat = 79027, Scraps = 79028, PrepareMeat = 110456;
constexpr std::array<uint32, 3> Companion{58348, 58349, 58350};

void LoadFeeding(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(58218,58219) AND Item IN(79027,79028)");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=110457");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(110455,110457)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!baseline)
        sScriptDataStore->LoadSpellScriptNames();
    LoadEggs(false, false);
    if (!baseline)
    {
        sSpellMgr->LoadSpellAreas();
        sScriptDataStore->ValidateSpellScripts();
    }
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    HashMapHolder<Pet>::SetSize(10000);
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 2, "The original Saltback loot rows did not load");
}

void Travel(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void UseFood(LootPlayer& player, uint32 itemId, uint32 spell, WorldObject const& target)
{
    auto info = sSpellMgr->GetSpellInfo(spell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    player.RemoveSpellCooldown(spell);
    if (auto effect = sObjectMgr->GetItemTemplate(itemId)->Effects.front(); effect->SpellCategoryID)
        player.RemoveSpellCategoryCooldown(effect->SpellCategoryID);
    auto item = player.GetItemByEntry(itemId);
    Require(item && item->IsInWorld(), "Required native Saltback item not carried");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

void AdoptSave(LootPlayer& player, uint8 color)
{
    PrepareVisitor(player, color == 1 ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(90);
    auto& completed = const_cast<RewardedQuestSet&>(player.getRewardedQuests());
    completed.insert(Hatching);
    completed.insert(Journey[color]);
}

void CheckFeeding(Map& map, uint8 color, bool baseline)
{
    auto giver = FindPenSerpent(map, PenHatchling[color]);
    auto anli = FindActor(map, 58564, 226427);
    auto yearling = FindActor(map, 58219, 226798);
    auto turtle = FindActor(map, 58218, 226795);
    LootPlayer player(KeepSession(map, "Feeding Time native probe"), map, 810 + color, giver->GetPosition());
    AdoptSave(player, color);
    Accept(player, *giver, Feeding);
    Require(player.GetQuestStatus(Feeding) == QUEST_STATUS_INCOMPLETE && !player.HasAura(FieldAura) && !Owned(player, Companion[color]),
        "Accepting an Arboretum daily skipped field entry");
    Travel(player, yearling->GetPosition());
    Tick(player, 1500);
    if (baseline)
    {
        Require(!player.HasAura(FieldAura) && !Owned(player, Companion[color]) && !player.HasQuestForItem(Scraps),
            "Pre-fix data did not reproduce both the missing hatchling and the hidden scraps");
        return;
    }

    auto companion = Owned(player, Companion[color]);
    Require(player.HasAura(FieldAura) && companion && companion->HasQuestObjectScope() &&
        companion->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "Entering Windward Isle did not publish the matching native field follower");
    Require(!player.GetQuestObjectiveData(Feeding, Credit), "The follower awarded credit without food");

    CollectFieldLoot(player, map, Scraps, 58219, 5);
    uint32 const scraps = player.GetItemCount(Scraps);
    UseFood(player, Scraps, PrepareMeat, player);
    Tick(player, 2000);
    Require(player.GetItemCount(Scraps) == scraps - 5 && player.GetItemCount(Meat) == 1,
        "The original conversion did not use five scraps to make a meat");
    Travel(player, turtle->GetPosition());
    Tick(player, 1500);
    CollectFieldLoot(player, map, Meat, 58218, 3);
    companion = Owned(player, Companion[color]);
    Require(companion, "The companion did not follow or recover on the island");
    Move(player, companion->GetNearPosition(3.f, 0.f));

    LootPlayer other(KeepSession(map, "Unrelated field companion owner"), map, 815 + color, player.GetPosition());
    uint8 const otherColor = (color + 1) % Companion.size();
    AdoptSave(other, otherColor);
    other.AddQuest(sQuestDataStore->GetQuestTemplate(Feeding), nullptr);
    Travel(other, player.GetPosition());
    Tick(other, 1200);
    auto unrelated = Owned(other, Companion[otherColor]);
    Require(unrelated && !player.canSeeOrDetect(unrelated) && !other.canSeeOrDetect(companion),
        "The field follower was visible to another owner");
    UseFood(player, Meat, Feed, *unrelated);
    Tick(player, 1200);
    Require(player.GetItemCount(Meat) == 3 && !player.GetQuestObjectiveData(Feeding, Credit),
        "Another player's companion consumed Saltback Meat or granted credit");

    Require(player.CastSpell(companion, Feed, true) != SPELL_CAST_OK && player.GetItemCount(Meat) == 3,
        "A direct cast without the real item could feed the companion");
    UseFood(player, Meat, Feed, *turtle);
    Tick(player, 1200);
    Require(player.GetItemCount(Meat) == 3 && !player.GetQuestObjectiveData(Feeding, Credit),
        "A wrong actor consumed Saltback Meat or granted credit");

    UseFood(player, Meat, Feed, *companion);
    Tick(player, 10);
    Require(player.GetItemCount(Meat) == 3 && !player.GetQuestObjectiveData(Feeding, Credit),
        "The projectile consumed food at launch");
    ObjectGuid const abandonedCompanion = companion->GetGUID();
    Travel(player, giver->GetPosition());
    Tick(player, 1500);
    map.RemoveAllObjectsInRemoveList();
    Require(player.GetItemCount(Meat) == 3 && !player.GetQuestObjectiveData(Feeding, Credit) &&
        !map.GetCreature(abandonedCompanion), "Leaving before impact took food, awarded credit or kept an old companion");

    Travel(player, turtle->GetPosition());
    Tick(player, 1500);
    companion = Owned(player, Companion[color]);
    Require(companion && companion->GetGUID() != abandonedCompanion, "Returning to the island did not recover the companion");
    for (uint32 count = 1; count <= 3; ++count)
    {
        Move(player, companion->GetNearPosition(3.f, 0.f));
        UseFood(player, Meat, Feed, *companion);
        Tick(player, 1800);
        Require(player.GetQuestObjectiveData(Feeding, Credit) == count && player.GetItemCount(Meat) == 3 - count,
            "An actual feeding impact failed to consume one meat and increment once");
    }
    Require(player.GetQuestStatus(Feeding) == QUEST_STATUS_COMPLETE && !other.GetQuestObjectiveData(Feeding, Credit),
        "Three actual feedings did not complete Feeding Time only for the owner");
    Travel(player, anli->GetPosition());
    Reward(player, *anli, Feeding);
    Require(player.GetQuestStatus(Feeding) == QUEST_STATUS_REWARDED && !player.HasAura(FieldAura) &&
        !Owned(player, Companion[color]), "Elder Anli did not accept the daily or clean up its field companion");
    Travel(other, giver->GetPosition());
    map.RemoveAllObjectsInRemoveList();
}

void RunFeeding()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.FeedingBaseline", false);
    LoadFeeding(baseline);
    Map map(870, 403, 0, DIFFICULTY_NONE);
    for (uint8 color = 0; color < (baseline ? 1 : Companion.size()); ++color)
        CheckFeeding(map, color, baseline);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Windward Isle provided neither a quest companion nor lootable quest scraps\n" :
        "PASS all three Windward Isle companions, native scrap conversion, guarded projectile hits and Elder Anli turn-in\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, RunFeeding);
}
