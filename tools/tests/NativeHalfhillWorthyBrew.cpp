#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "HalfhillEllaBrew.h"
#include "ScriptsData.h"

void AddSC_valley_of_the_four_winds();

namespace
{
using namespace HalfhillEllaBrew;

void Offer(LootPlayer& player, Unit& target)
{
    auto item = player.GetItemByEntry(Brew);
    Require(item, "Ella did not provide the original brew");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = 127141;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, 127141, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1500);
}

void CheckBrew()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID=31538");
    LoadBarrensQuests(sql.c_str(), 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(366233,14620015)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31538");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31538");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(127141,146349) OR ScriptName LIKE 'spell_sunsong%'");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=64946");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_valley_of_the_four_winds();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto map = std::make_unique<Map>(MapId, 320, 0, DIFFICULTY_NONE);
    auto const ellaData = sObjectMgr->GetCreatureData(366233);
    Require(ellaData, "The original Ella spawn is missing");
    map->LoadGrid(ellaData->posX, ellaData->posY);
    auto ella = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 58647, 366233));
    Require(ella, "Ella did not publish");
    LootPlayer horde(KeepSession(*map, "Halfhill brew Horde"), *map, 55, ella->GetPosition());
    LootPlayer alliance(KeepSession(*map, "Halfhill brew Alliance"), *map, 56, ella->GetPosition());
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(alliance, RACE_HUMAN);
    horde.SetLevel(90);
    alliance.SetLevel(90);

    Accept(horde, *ella, QuestId);
    Require(horde.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && horde.GetItemCount(Brew) == 1,
        "The original quest offer did not issue one brew");
    auto const chenData = sObjectMgr->GetCreatureData(ChenSpawn);
    if (baseline)
    {
        Require(!chenData, "The missing inn version of Chen was already restored");
        std::cout << "EXPECTED COUNTERFACTUAL: Ella supplies the brew while the tasting actor is absent\n";
        return;
    }

    Require(chenData && chenData->areaId == AreaId, "The original inn actor is absent");
    map->LoadGrid(chenData->posX, chenData->posY);
    auto chen = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Chen, ChenSpawn));
    Require(chen, "The inn actor could not publish");
    Require(chen->getStandState() == UNIT_STAND_STATE_SIT_CHAIR, "The inn actor was not seated");
    Move(horde, Position{-231.f,510.f,190.903f});
    Move(alliance, horde.GetPosition());
    Require(horde.canSeeOrDetect(chen) && !alliance.canSeeOrDetect(chen), "Chen was visible without the active quest");
    Require(horde.CastSpell(chen, 127141, false) != SPELL_CAST_OK, "Direct casting without the original brew was accepted");
    Move(horde, ella->GetPosition());
    Offer(horde, *ella);
    Require(horde.GetItemCount(Brew) == 1 && horde.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "An unrelated target consumed the brew or gave credit");
    Reward(horde, *ella, QuestId);
    Require(!horde.GetQuestRewardStatus(QuestId), "Ella rewarded the quest before the tasting");

    Move(horde, Position{-231.f,510.f,190.903f});
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(QuestId);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!horde.canSeeOrDetect(chen) && !horde.GetItemCount(Brew), "Abandoning left Chen visible or retained Ella's brew");

    for (auto player : {&horde, &alliance})
    {
        Move(*player, ella->GetPosition());
        Accept(*player, *ella, QuestId);
        Move(*player, Position{-231.f,510.f,190.903f});
        Offer(*player, *chen);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(QuestId, Credit) == 1
            && !player->GetItemCount(Brew), "A genuine item use did not count exactly one tasting and consume one brew");
        Move(*player, ella->GetPosition());
        Reward(*player, *ella, QuestId);
        Move(*player, Position{-231.f,510.f,190.903f});
        Require(player->GetQuestRewardStatus(QuestId) && !player->canSeeOrDetect(chen),
            "The original Ella turn-in did not finish and hide the tasting actor");
    }
    std::cout << "PASS both factions from original Ella offer through one genuine tasting and reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBrew, false); }
