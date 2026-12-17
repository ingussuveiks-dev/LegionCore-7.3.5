#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "MovementPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"
#include "CreatureTextMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Travel = 29236, LandingCredit = 52762, BwembaAura = 96591, Bwemba = 52234;
Position const Landing{-13287.1f, 721.324f, 3.69226f, 5.91598f};

bool OpenThysta(LootPlayer& player, Creature& thysta)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = thysta.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == 6944 && menu.GetItem(2);
}

void Fly(LootPlayer& player, Creature& thysta)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = thysta.GetGUID();
    select.GossipID = 6944;
    select.GossipIndex = 2;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Arrive(LootPlayer& player)
{
    player.SetMovedUnit(&player);
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Tick(player, 1800);
}

void CheckHardwrench()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26702,29219,29221,29235,29236,29237,29238)");
    LoadBarrensQuests(sql.c_str(), 7);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=145416");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29236,29237,29238)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(29236,29237,29238)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(1387,52234)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=6944");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=7778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=6944");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=96591 AND quest_start IN(29221,29236)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=15 AND SourceGroup=6944 OR SourceTypeOrReferenceId=22 AND SourceEntry=1387");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 180000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellAreas();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto data = sObjectMgr->GetCreatureData(145416);
    Require(data, "The original Thysta placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto thysta = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 1387, 145416));
    Require(thysta && dynamic_cast<SmartAI*>(thysta->AI()), "The original Thysta SmartAI is missing");
    uint32 zone, area;
    map.GetZoneAndAreaId(zone, area, Landing.GetPositionX(), Landing.GetPositionY(), Landing.GetPositionZ());
    Require(zone == 5287 && area == 1739, "The recorded travel does not land at Hardwrench Hideaway");
    LootPlayer horde(KeepSession(map, "Hardwrench traveler"), map, 20, thysta->GetPosition());
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(85);
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    if (!baseline)
    {
        Require(!OpenThysta(horde, *thysta), "Thysta offered story travel without a quest");
        Fly(horde, *thysta);
        Require(!horde.HasPendingTeleport(), "A forged selection enabled story travel without the quest");
    }
    Accept(horde, *thysta, Travel);
    Require(horde.GetQuestStatus(Travel) == QUEST_STATUS_NONE, "Thysta bypassed the delivery prerequisite");
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(29235);
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(29221);
    Accept(horde, *thysta, Travel);
    Require(horde.GetQuestStatus(Travel) == QUEST_STATUS_INCOMPLETE, "Thysta did not offer travel after Defend Grom'gol");
    OpenThysta(horde, *thysta); // The first interaction can register the ordinary flight node.
    Require(OpenThysta(horde, *thysta), "Thysta did not show the original flight option");
    Fly(horde, *thysta);
    Require(horde.IsBeingTeleportedNear() && horde.GetTeleportDest().GetExactDist(&Landing) < 0.1f,
        "The original story transport did not queue the real Hideaway destination");
    Arrive(horde);
    Require(horde.GetExactDist(&Landing) < 0.1f && horde.GetQuestObjectiveData(Travel, LandingCredit) == 1,
        "The actual travel and destination did not deliver the arrival requirement");
    auto* spirit = Owned(horde, Bwemba);
    if (baseline)
    {
        Require(!spirit && !horde.HasAura(BwembaAura), "Baseline already recovers Bwemba from the original travel state");
        std::cout << "EXPECTED COUNTERFACTUAL original flight receives credit with no Bwemba at the destination\n";
        return;
    }
    Require(spirit && horde.HasAura(BwembaAura) && spirit->ToTempSummon()->GetSummonerGUID() == horde.GetGUID() &&
        spirit->IsInPersonnalVisibilityList(horde.GetGUID()),
        "The actual landing did not recover the owner's original Bwemba");
    LootPlayer stranger(KeepSession(map, "Unrelated visitor"), map, 21, Landing);
    PrepareVisitor(stranger, RACE_ORC);
    Require(!Owned(stranger, Bwemba) && !stranger.GetNPCIfCanInteractWith(spirit->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
        "The recovering spirit exposed the story to a foreign player");
    Reward(horde, *spirit, Travel);
    Require(horde.GetQuestRewardStatus(Travel), "The recovered Bwemba did not offer the original reward");
    Accept(horde, *spirit, 29237);
    Require(horde.IsActiveQuest(29237), "Bwemba did not offer Voodoo Zombies after the real travel reward");
    std::cout << "PASS 29236 original Thysta offer and transport, own Bwemba, reward and Voodoo Zombies\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHardwrench, false); }