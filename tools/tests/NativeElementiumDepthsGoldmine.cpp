#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "QuestItemObjectUse.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_elementium_depths_goldmine();

namespace
{
constexpr uint32 EasternKingdoms = 0, AllianceRide = 27720, HordeRide = 28885, FirstOffer = 27742, SecondOffer = 27743;
constexpr uint32 Goldmine = 46243, RidingGoldmine = 46472, EndCredit = 46459, Cart = 46485, Receiver = 46513;
constexpr uint32 SummonCart = 86625, CartRide = 86626, CartVisual = 87955, RideMenu = 12133;
Position const JumpLanding{-5439.0f, -4515.0f, 341.8f, 5.25f};

void LoadGoldmine()
{
    LoadBarrensQuests(
#include "NativeElementiumDepthsGoldmine.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(192003,192317,910936)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27720,28885,27742,27743)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27720,28885,27742,27743)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=15 AND SourceGroup=12133) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(27742,27743))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(12133,12134)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=12133");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(17042,17045)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=46472");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=46485");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=46485");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=86625");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "The native NPC system messages were not loaded");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sScriptDataStore->LoadSpellScriptNames();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_elementium_depths_goldmine();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original Elementium Depths actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor && actor->IsAlive(), "An original Elementium Depths actor did not publish");
    return *actor;
}

void Arrive(Player& player, Creature const& guide)
{
    Move(player, guide.GetPosition());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

bool Talk(Player& player, Creature const& guide)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == RideMenu && menu.GetMenuItems().count(0);
}

void Start(Player& player, Creature const& guide)
{
    Require(Talk(player, guide), "The authored Goldmine conversation did not offer to start the ride");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipID = RideMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature* Riding(Player& owner)
{
    Unit* base = owner.GetVehicleBase();
    auto cart = base ? base->ToTempSummon() : nullptr;
    if (cart && cart->GetEntry() == Cart && cart->GetSummonerGUID() == owner.GetGUID() &&
        cart->GetVehicleKit() && cart->GetVehicleKit()->GetPassenger(0) == &owner)
        return cart;
    return nullptr;
}

void Tick(LootPlayer& player, LootPlayer& second, Map& map, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        for (auto visitor : {&player, &second})
        {
            visitor->Unit::Update(100);
            auto const guids = *visitor->GetSummonList(Cart);
            for (auto const& guid : guids)
                if (auto cart = map.GetCreature(guid))
                {
                    std::list<Creature*> guides;
                    cart->GetCreatureListWithEntryInGrid(guides, RidingGoldmine, 24.0f);
                    for (auto guide : guides)
                        if (auto summon = guide->ToTempSummon(); summon && summon->GetSummonerGUID() == cart->GetGUID())
                            summon->Update(100);
                    cart->Update(100);
                }
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckGoldmine()
{
    LoadGoldmine();
    bool const horde = sConfigMgr->GetBoolDefault("NativeElementiumDepthsGoldmine.Horde", false);
    uint32 const quest = horde ? HordeRide : AllianceRide;
    Map map(EasternKingdoms, 347, 0, DIFFICULTY_NONE);
    for (float x : {-5230.0f, -5320.0f, -5410.0f, -5495.0f})
        for (float y : {-4360.0f, -4440.0f, -4520.0f})
            map.LoadGrid(x, y);
    auto& guide = Actor(map, Goldmine, 192003);
    auto& receiver = Actor(map, Receiver, 910936);
    LootPlayer player(KeepSession(map, "Elementium Depths passenger"), map, 830, guide.GetPosition());
    LootPlayer second(KeepSession(map, "Elementium Depths independent witness"), map, 831, guide.GetPosition());
    for (auto visitor : {&player, &second})
    {
        PrepareVisitor(*visitor, horde ? RACE_ORC : RACE_HUMAN);
        visitor->SetLevel(85);
        Arrive(*visitor, guide);
        Accept(*visitor, guide, quest);
        Require(visitor->GetQuestStatus(quest) == QUEST_STATUS_NONE && !Talk(*visitor, guide), "Goldmine admitted an unqualified rider");
        visitor->SetRewardedQuest(horde ? 27712 : 27711);
        Accept(*visitor, guide, quest);
        Require(visitor->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Goldmine did not offer the original faction quest");
    }
    Arrive(second, receiver);
    Accept(second, receiver, FirstOffer);
    Accept(second, receiver, SecondOffer);
    Require(second.GetQuestStatus(FirstOffer) == QUEST_STATUS_NONE && second.GetQuestStatus(SecondOffer) == QUEST_STATUS_NONE,
        "Walking to Goldmine's destination skipped the original ride prerequisites");
    Arrive(second, guide);

    player.CastSpell(&player, SummonCart, true);
    Tick(player, second, map, 200);
    Require(player.GetSummonList(Cart)->empty(), "The cart spell bypassed Goldmine's selected dialogue");

    Start(player, guide);
    Start(second, guide);
    Tick(player, second, map, 4300);
    auto ride = Riding(player);
    auto other = Riding(second);
    Require(ride && other && ride != other && !second.canSeeOrDetect(ride) && !player.canSeeOrDetect(other),
        "The native cart did not board the two independent riders");
    auto actor = ride->GetVehicleKit()->GetPassenger(1);
    Require(actor && actor->GetEntry() == RidingGoldmine && actor->GetQuestObjectScope().lock() == ride->GetQuestObjectScope().lock() &&
        ride->HasAura(CartVisual) && !ride->movespline->Finalized() && player.GetQuestObjectiveData(quest, RidingGoldmine) == 1 &&
        !player.GetQuestObjectiveData(quest, EndCredit), "The real guide and rider did not advance along the original mine route");
    second.ExitVehicle();
    Tick(player, second, map, 2600);
    Require(!Riding(second) && !second.GetQuestObjectiveData(quest, EndCredit) && !second.HasAura(CartRide), "An interrupted cart advanced or retained its control aura");

    Tick(player, second, map, 30000);
    Require(!Riding(player) && player.GetExactDist(&JumpLanding) < 5.0f && !player.HasAura(CartRide) &&
        player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, RidingGoldmine) == 1 &&
        player.GetQuestObjectiveData(quest, EndCredit) == 1, "The physical rail journey and final exit did not complete exactly once");
    PathGenerator approach(&player);
    bool const calculated = approach.CalculatePath(receiver.GetPosition());
    auto const end = approach.GetActualEndPosition();
    float const distance = receiver.GetExactDist(end.x, end.y, end.z);
    std::cout << "Cave approach type=" << approach.GetPathType() << " length=" << approach.GetTotalLength() << " remaining=" << distance << '\n';
    Require(calculated && (approach.GetPathType() & (PATHFIND_NORMAL | PATHFIND_INCOMPLETE)) && approach.GetTotalLength() > 25.0f && distance < 3.0f,
        "The lower ledge did not have a real walking path to Goldmine");
    Movement::MoveSplineInit walk(player);
    walk.MovebyPath(approach.GetPath());
    walk.SetVelocity(player.GetSpeed(MOVE_RUN));
    Require(walk.Launch() > 0, "The native walking spline did not launch");
    Tick(player, second, map, 18000);
    Require(player.IsWithinDistInMap(&receiver, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&receiver), "The lower cave path did not reach the original receiver");
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original receiver did not reward Goldmine's ride");
    for (uint32 followup : {FirstOffer, SecondOffer})
    {
        if (player.GetQuestStatus(followup) == QUEST_STATUS_NONE)
            Accept(player, receiver, followup);
        Require(player.GetQuestStatus(followup) == QUEST_STATUS_INCOMPLETE, "A genuine ride did not unlock an original follow-up");
    }

    Arrive(second, guide);
    Start(second, guide);
    Tick(player, second, map, 3500);
    Require(Riding(second) && second.GetQuestObjectiveData(quest, RidingGoldmine) == 1, "The interrupted driver could not retry with the original start receipt");
    sScriptMgr->OnPlayerBeforeLogout(&second);
    Tick(player, second, map, 2000);
    Require(!Riding(second) && !second.HasAura(CartRide) && !second.GetQuestObjectiveData(quest, EndCredit), "Logging out from a real cart created unearned end credit");
    std::cout << "PASS native Goldmine private mine carts, physical ride, lower ledge, original reward and both follow-ups: " << quest << '\n';
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGoldmine, false);
}
