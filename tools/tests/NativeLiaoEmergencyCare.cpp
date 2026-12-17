#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "PhaseMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_kun_lai_summit();

namespace
{
constexpr uint32 MapId = 870, Care = 30794, Justice = 30805, Draught = 81177, Drink = 117472, LiaoCredit = 60720;

void ThrowDraught(LootPlayer& player, Unit& target)
{
    auto item = player.GetItemByEntry(Draught);
    Require(item, "The original draught is required");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Drink;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Drink, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

void CheckLiao()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30794,30805,30816)");
    LoadBarrensQuests(sql.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(146704447,14620014,240015)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=89770");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=211510");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(60694,60785)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30794,30805,30816)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30794,30805,30816)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=60694");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=5841 AND entry=15");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "SourceTypeOrReferenceId=4 AND SourceGroup=211510 OR "
        "SourceTypeOrReferenceId=22 AND SourceEntry=60694 OR SourceTypeOrReferenceId=23 AND SourceGroup=5841 AND SourceEntry=15");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146704500);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 90000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_kun_lai_summit();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    auto map = std::make_unique<Map>(MapId, 320, 0, DIFFICULTY_NONE);
    auto const spawn = sObjectMgr->GetCreatureData(146704447);
    Require(spawn && spawn->id == 60694, "The original wounded Sage Liao is missing");
    map->LoadGrid(spawn->posX, spawn->posY);
    auto injured = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 60694, 146704447));
    auto recovered = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 60785, 14620014));
    Require(injured, "The wounded original could not publish");
    auto const guideSpawn = sObjectMgr->GetCreatureData(240015);
    Require(guideSpawn, "Li Hai's original quest spawn is missing");
    map->LoadGrid(guideSpawn->posX, guideSpawn->posY);
    auto guide = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 60436, 240015));
    Require(guide, "Li Hai did not publish");
    LootPlayer healer(KeepSession(*map, "Emergency Care healer"), *map, 55, guide->GetPosition());
    LootPlayer visitor(KeepSession(*map, "Emergency Care visitor"), *map, 56, guide->GetPosition());
    LootPlayer retry(KeepSession(*map, "Emergency Care retry"), *map, 57, guide->GetPosition());
    PrepareVisitor(healer, RACE_HUMAN);
    PrepareVisitor(visitor, RACE_ORC);
    PrepareVisitor(retry, RACE_ORC);
    for (auto player : {&healer, &visitor, &retry})
    {
        player->SetLevel(90);
        Accept(*player, *guide, 30816);
        Require(player->GetQuestStatus(30816) == QUEST_STATUS_COMPLETE, "Li Hai did not offer Checking In");
        Move(*player, injured->GetPosition());
        player->UpdateZone(5841, 6168);
        player->GetPhaseMgr().Recalculate();
        player->GetPhaseMgr().Update();
        Reward(*player, *injured, 30816);
        Require(player->GetQuestRewardStatus(30816), "The original Liao phase did not allow Checking In to be rewarded");
    }
    Accept(healer, *injured, Care);
    Require(healer.GetQuestStatus(Care) == QUEST_STATUS_INCOMPLETE, "Liao did not offer the original quest");
    if (baseline)
    {
        Require(!recovered, "The originally missing receiver was found");
        std::cout << "EXPECTED COUNTERFACTUAL: no recovered Liao for turn-in\n";
        return;
    }

    Require(recovered && !healer.canSeeOrDetect(recovered) && !healer.GetNPCIfCanInteractWith(recovered->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
        "Recovering Liao was accessible before a heal");
    Require(healer.CastSpell(injured, 2061, false) == SPELL_CAST_OK, "A real Flash Heal was rejected");
    Tick(healer, 1650);
    Require(healer.GetQuestStatus(Care) == QUEST_STATUS_COMPLETE && healer.GetQuestObjectiveData(Care, LiaoCredit) == 1,
        "Healing magic did not credit the original objective");
    Require(healer.canSeeOrDetect(recovered) && !healer.canSeeOrDetect(injured) && visitor.canSeeOrDetect(injured) &&
        !visitor.canSeeOrDetect(recovered), "Liao did not stand up exclusively for the healer");
    Move(healer, recovered->GetPosition());
    Reward(healer, *recovered, Care);
    Accept(healer, *recovered, Justice);
    Require(healer.GetQuestRewardStatus(Care) && healer.IsActiveQuest(Justice), "Actual turn-in and Justice did not follow a heal");

    auto const chestData = sObjectMgr->GetGOData(89770);
    Require(chestData && chestData->id == 211510, "Sage Liao's original belongings are missing");
    map->LoadGrid(chestData->posX, chestData->posY);
    auto chest = map->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, 211510, 89770));
    Require(chest, "Liao's original belongings could not publish");
    Move(visitor, chest->GetPosition());
    chest->Update(10000);
    visitor.SendLoot(chest->GetGUID(), LOOT_CORPSE);
    auto outsiderLoot = visitor.personalLoot.find(chest->GetGUID());
    Require(chest->loot.items.empty() && (outsiderLoot == visitor.personalLoot.end() || outsiderLoot->second.items.empty()),
        "An outsider rolled Liao's quest draught");
    visitor.GetSession()->DoLootRelease(chest->GetGUID());

    auto claimDraught = [&](LootPlayer& player)
    {
        Move(player, injured->GetPosition());
        Accept(player, *injured, Care);
        Move(player, chest->GetPosition());
        player.SendLoot(chest->GetGUID(), LOOT_CORPSE);
        auto personal = player.personalLoot.find(chest->GetGUID());
        Require(personal != player.personalLoot.end(), "Liao's original belongings did not generate personal loot");
        personal->second.AutoStoreItems();
        player.GetSession()->DoLootRelease(chest->GetGUID());
        Require(player.GetItemCount(Draught) == 1, "The genuine original chest did not supply one draught");
        Move(player, injured->GetPosition());
    };

    claimDraught(visitor);
    ThrowDraught(visitor, visitor);
    Tick(visitor, 500);
    Require(visitor.GetItemCount(Draught) == 1 && visitor.GetQuestStatus(Care) == QUEST_STATUS_INCOMPLETE,
        "A wrong-target use consumed the draught or granted credit");
    Require(visitor.canSeeOrDetect(injured), "Draught user could not see wounded Liao after coming back from the chest");
    Require(injured->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "The original wounded actor lost its protective state");
    ThrowDraught(visitor, *injured);
    Tick(visitor, 3500);
    Require(visitor.GetQuestStatus(Care) == QUEST_STATUS_COMPLETE, "The original draught use did not credit the heal");
    Require(!visitor.GetItemCount(Draught), "The original draught was not consumed by a valid use");
    Move(visitor, recovered->GetPosition());
    Reward(visitor, *recovered, Care);
    Accept(visitor, *recovered, Justice);
    Require(visitor.GetQuestRewardStatus(Care) && visitor.IsActiveQuest(Justice), "Potion branch did not reach actual reward and Justice");

    claimDraught(retry);
    ThrowDraught(retry, *injured);
    Tick(retry, 100);
    Require(!retry.GetItemCount(Draught) && retry.GetQuestStatus(Care) == QUEST_STATUS_INCOMPLETE,
        "The original draught did not launch as a delayed missile");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = retry.FindQuestSlot(Care);
    retry.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Accept(retry, *injured, Care);
    Tick(retry, 3500);
    Require(retry.GetQuestStatus(Care) == QUEST_STATUS_INCOMPLETE && !retry.GetQuestObjectiveData(Care, LiaoCredit),
        "An abandoned draught credited another quest attempt");
    LootPet pet(retry, *map);
    Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &retry && retry.canSeeOrDetect(injured),
        "The owned creature did not have an eligible player");
    pet.DealHeal(injured, 1, sSpellMgr->GetSpellInfo(2061));
    Require(retry.GetQuestStatus(Care) == QUEST_STATUS_COMPLETE && retry.GetQuestObjectiveData(Care, LiaoCredit) == 1,
        "The owned creature heal did not credit its player");
    std::cout << "PASS original offer, direct and owned creature healing, personal draught and delayed retry guard, both rewards\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLiao, false); }
