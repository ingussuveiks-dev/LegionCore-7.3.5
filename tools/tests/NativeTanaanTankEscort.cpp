#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "NPCPackets.h"
#include "TanaanTankEscort.h"

void AddSC_wod_dark_portal();

namespace
{
using namespace TanaanTankEscort;
constexpr uint32 KhadgarEntry = 78563, ReceiverEntry = 80521, NativeMenu = 16518;
constexpr uint64 KhadgarSpawn = 259347, GoglukSpawn = 259440, ReceiverSpawn = 259443;

void LoadTank()
{
    LoadBarrensQuests(
#include "NativeTanaanTankEscort.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(259313,259347,259440,259443)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35747,34445)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=35747");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(78568,80886)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=86039");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16518");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16518");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=23994");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=163388");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=17 AND SourceEntry=163388) OR (SourceTypeOrReferenceId=15 AND SourceGroup=16518)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 4, "Gogluk's original loot did not load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300100);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "An original Iron Worldbreaker actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "An original Iron Worldbreaker actor did not load");
    return actor;
}

void WalkTo(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Hello(Player& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectEscort(Player& player, Creature const& actor)
{
    Hello(player, actor);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == NativeMenu && menu.GetItem(1), "Thaelin's original escort gossip option did not open");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = NativeMenu;
    select.GossipIndex = 1;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Pump(LootPlayer& player, uint32 duration)
{
    auto map = player.GetMap();
    for (uint32 tick = 0; tick < duration; tick += 100)
    {
        player.Unit::Update(100);
        sScriptMgr->OnUpdate(&player, 100);
        if (auto actor = Owned(player, Thaelin))
            actor->Update(100);
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void CheckRoute(Races race, bool baseline, uint32 guid)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto khadgar = FindActor(map, KhadgarEntry, KhadgarSpawn);
    auto contact = FindActor(map, Thaelin, ContactSpawn);
    auto gogluk = FindActor(map, Gogluk, GoglukSpawn);
    auto receiver = FindActor(map, ReceiverEntry, ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Iron Worldbreaker tank escort probe"), map, guid, khadgar->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetPhaseId({3508,3579,3680}, false);
    WalkTo(player, contact->GetPosition());
    Hello(player, *contact);
    if (!baseline)
        Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(1), "An inactive quest exposed the escort gossip");
    WalkTo(player, khadgar->GetPosition());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(34437);
    Accept(player, *khadgar, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasAura(Controller),
        "The original Khadgar did not admit the quest, or its escort spawned before gossip");
    WalkTo(player, contact->GetPosition());
    SelectEscort(player, *contact);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(QuestId, TalkCredit), "The original gossip unexpectedly registered the correct option");
        player.KilledMonsterCredit(TalkCredit); // Isolate the older zone mask from the separate gossip failure.
    }
    Require(player.GetQuestObjectiveData(QuestId, TalkCredit) == 1, "The original gossip did not register the conversation");
    player.UpdateZone(7025, Quarry);
    Pump(player, 2000);
    if (baseline)
    {
        Require(!player.HasAura(Controller), "The original data unexpectedly restored Thaelin's controller");
        std::cout << "EXPECTED COUNTERFACTUAL: the old zone mask suppresses Thaelin's controller after actual gossip\n";
        return;
    }

    auto companion = Owned(player, Thaelin);
    Require(player.HasAura(Controller) && companion && companion->ToTempSummon() &&
        IsEscort(*companion->ToTempSummon(), player) && player.GetSummonList(NativeSummon)->empty(),
        "The native summon is not privately bound and correctly indexed as Thaelin");
    auto const oldEscort = companion->GetGUID();
    player.CastSpell(&player, Summon, true);
    Pump(player, 500);
    Require(Owned(player, Thaelin) == companion, "A duplicate summon replaced the real escort");

    Position nearby(contact->GetPositionX() - 7.0f, contact->GetPositionY(), contact->GetPositionZ(), 0.0f);
    float const floor = map.GetHeight(nearby.GetPositionX(), nearby.GetPositionY(), nearby.GetPositionZ() + 3.0f);
    nearby.Relocate(nearby.GetPositionX(), nearby.GetPositionY(), floor, 0.0f);
    auto const origin = companion->GetPosition();
    WalkTo(player, nearby);
    Pump(player, 2500);
    Require(companion->GetExactDist(origin) > 2.0f, "Thaelin did not actually follow the player");

    WalkTo(player, receiver->GetPosition());
    Pump(player, 7500);
    Require(!player.GetQuestObjectiveData(QuestId, ClimbCredit), "Reaching the controls before Gogluk died awarded the climb");
    auto resumed = Owned(player, Thaelin);
    Require(resumed && resumed->GetGUID() != oldEscort && !map.GetCreature(oldEscort), "A separated companion was not retired and recovered");
    WalkTo(player, gogluk->GetPosition());
    Pump(player, 7500);
    Require(!player.GetQuestObjectiveData(QuestId, Gogluk), "Presence at the chain foot awarded Gogluk's death");
    gogluk->LowerPlayerDamageReq(uint32(gogluk->GetMaxHealth()));
    gogluk->SetLootRecipient(&player);
    if (race == RACE_ORC)
    {
        LootPet pet(player, map);
        pet.Kill(gogluk, false);
    }
    else
        player.Kill(gogluk, false);
    Pump(player, 500);
    Require(player.GetQuestObjectiveData(QuestId, Gogluk) == 1 &&
        !player.GetQuestObjectiveData(QuestId, ClimbCredit), "The real Gogluk death did not leave the climb independent");

    WalkTo(player, receiver->GetPosition());
    Pump(player, 8000);
    Require(player.GetQuestObjectiveData(QuestId, ClimbCredit) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The owner and Thaelin at the original controls did not finish the escort");
    player.SetPhaseId({3604}, false);
    Reward(player, *receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original top-deck Thaelin did not reward the quest");
    Accept(player, *receiver, 34445);
    Require(player.GetQuestStatus(34445) == QUEST_STATUS_INCOMPLETE, "The repaired escort did not open A Taste of Iron");
    std::cout << "PASS native tank escort race=" << unsigned(race) << " with dialogue, follow, real Gogluk kill, controls and next quest\n";
}

void CheckTank()
{
    LoadTank();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeTanaanTankEscort.Baseline", false);
    CheckRoute(RACE_HUMAN, baseline, 691);
    if (!baseline)
        CheckRoute(RACE_ORC, false, 692);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckTank);
}
