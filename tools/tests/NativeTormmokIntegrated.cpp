#define main InnTestMain
#include "NativeDraenorInnGuests.cpp"
#undef main
#include "DraenorTormmok.h"
#include "GossipDef.h"
#include "ItemEnchantmentMgr.h"
#include "MapManager.h"
#include "NPCPackets.h"
#include "SpellPackets.h"
#include "ItemPackets.h"
#include "PlayerDefines.h"
#include "SpellAuraEffects.h"
#include "QueryCallback.h"
#include <fstream>
#include <thread>

void AddSC_wod_nagrand();

struct SwordDialogueReceiptTag
{
    using Type = CreatureTextRepeatMap CreatureTextMgr::*;
    friend Type Access(SwordDialogueReceiptTag);
};
template struct FixtureAccess<SwordDialogueReceiptTag, &CreatureTextMgr::mTextRepeatMap>;

namespace
{
constexpr uint32 BarracksPlot = 23;

void Commit(CharacterDatabaseTransaction const& transaction)
{
    auto receipt = CharacterDatabase.AsyncCommitTransaction(transaction);
    Require(receipt.m_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready && receipt.m_future.get(),
        "The private character database did not commit the assignment");
}

PreparedQueryResult ReadGarrison(InnPlayer& owner, CharacterDatabaseStatements id)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(id);
    statement->setUInt64(0, owner.GetGUIDLow());
    PreparedQueryResult result;
    auto read = CharacterDatabase.AsyncQuery(statement);
    read.WithPreparedCallback([&result](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!read.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reading the real garrison assignment");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return result;
}

void CheckPersistedAssignment(InnPlayer& owner, uint64 followerId, uint32 buildingId)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    owner.Estate.SaveToDB(transaction);
    Commit(transaction);
    Garrison restored(&owner);
    Require(restored.LoadFromDB(ReadGarrison(owner, CHAR_SEL_CHARACTER_GARRISON), {},
        ReadGarrison(owner, CHAR_SEL_CHARACTER_GARRISON_BUILDINGS), ReadGarrison(owner, CHAR_SEL_CHARACTER_GARRISON_FOLLOWERS),
        ReadGarrison(owner, CHAR_SEL_CHARACTER_GARRISON_FOLLOWER_ABILITIES), {}, {}, {}), "Saved garrison could not load");
    auto const* follower = restored.GetFollower(followerId);
    Require(follower && follower->PacketInfo.GarrFollowerID == DraenorTormmok::FollowerId &&
        follower->PacketInfo.CurrentBuildingID == buildingId &&
        std::find(follower->PacketInfo.AbilityID.begin(), follower->PacketInfo.AbilityID.end(), DraenorTormmok::BodyguardTrait) != follower->PacketInfo.AbilityID.end(),
        "Native reload lost the assignment's follower, building or trait");
}

Creature* CallFromBarracks(InnPlayer& owner, Creature& stationed)
{
    owner.MoveTo(*stationed.GetMap(), stationed.GetPosition());
    uint32 zone = 0, area = 0;
    owner.GetZoneAndAreaId(zone, area);
    owner.UpdateZone(zone, area);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = stationed.GetGUID();
    owner.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = owner.PlayerTalkClass->GetGossipMenu();
    auto option = std::find_if(gossip.GetMenuItems().begin(), gossip.GetMenuItems().end(), [&gossip](auto const& item)
    {
        return gossip.GetMenuItemAction(item.first) == DraenorTormmok::Maintain;
    });
    Require(option != gossip.GetMenuItems().end() && !owner.HasAura(DraenorTormmok::Maintain),
        "The genuine greeting must offer service before any summoning");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = hello.Unit;
    select.GossipIndex = option->first;
    select.GossipID = gossip.GetMenuId();
    owner.GetSession()->HandleGossipSelectOption(select);
    return DraenorTormmok::FindFieldActor(owner);
}

void VisitAndUpdate(InnPlayer& owner, Map& destination, Position const& location)
{
    owner.MoveTo(destination, location);
    uint32 zone = 0, area = 0;
    owner.GetZoneAndAreaId(zone, area);
    owner.UpdateZone(zone, area);
    sScriptMgr->OnPlayerEnterMap(&destination, &owner);
}

void ReclaimSword(InnPlayer& owner, Creature& sword)
{
    owner.MoveTo(*sword.GetMap(), sword.GetNearPosition(1.f, 0.f));
    owner.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(175024));
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = sword.GetGUID();
    owner.GetSession()->HandleSpellClick(click);
    owner.Unit::Update(4000);
}

void TakeReward(InnPlayer& owner, Creature& actor, uint32 quest)
{
    owner.MoveTo(*actor.GetMap(), actor.GetNearPosition(1.f, 0.f));
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = actor.GetGUID();
    reward.QuestID = quest;
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
}

void CheckFieldService(InnPlayer& owner, Map& home, Plot& plot)
{
    owner.GetReputationMgr().LoadFromDB({});
    owner.SetMaxHealth(1000000);
    owner.SetHealth(1000000);
    owner.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    Map draenor(MAP_DRAENOR, 0, 0, DIFFICULTY_NONE);
    Map easternKingdoms(0, 0, 0, DIFFICULTY_NONE);
    struct ReturnFixtureToGarrison
    {
        InnPlayer& Owner;
        Map& Home;
        Position Location;
        ~ReturnFixtureToGarrison()
        {
            if (Owner.GetMap() != &Home)
                Owner.MoveTo(Home, Location);
        }
    } returnFixture{owner, home, plot.PacketInfo.PlotPos};
    auto const* placement = sObjectMgr->GetCreatureData(322392);
    Require(placement && placement->id == 87538 && placement->mapid == MAP_DRAENOR, "Missing genuine Vizier placement");
    Position const fieldPosition(placement->posX - 1.f, placement->posY, placement->posZ, placement->orientation);
    auto* beforeTransfer = DraenorTormmok::FindFieldActor(owner);
    Require(beforeTransfer && owner.GetQuestRewardStatus(DraenorTormmok::TrackingQuest), "The native tracking receipt must follow the actual service");
    ObjectGuid const homeSummon = beforeTransfer->GetGUID();
    VisitAndUpdate(owner, easternKingdoms, {-9458.f, 64.f, 56.f, 0.f});
    Require(!owner.HasAura(DraenorTormmok::Maintain) && owner.GetQuestRewardStatus(DraenorTormmok::TrackingQuest),
        "Service must suspend outside Draenor and retain the earned tracking receipt");
    if (auto* previous = home.GetCreature(homeSummon))
        previous->Update(100);
    home.RemoveAllObjectsInRemoveList();
    Require(!home.GetCreature(homeSummon), "The old map retained a field summon");

    VisitAndUpdate(owner, draenor, fieldPosition);
    auto* actor = DraenorTormmok::FindFieldActor(owner);
    Require(actor && actor->GetGUID() != homeSummon && owner.GetSummonList(DraenorTormmok::FieldActor)->size() == 1,
        "Entering Draenor did not restore the genuine service once");
    auto* vizier = draenor.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MAP_DRAENOR, placement->id, 322392));
    Require(vizier && vizier->IsAlive(), "The real Vizier did not load");
    Require(actor->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "The native summon did not follow its owner");

    auto* sword = draenor.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MAP_DRAENOR, 87541, 322394));
    Require(sword && sword->IsAlive(), "The real sword did not load");
    constexpr uint8 textGroup = DraenorTormmok::SwordQuest::RecoverSwordText;
    auto& dialogueReceipts = sCreatureTextMgr->*Access(SwordDialogueReceiptTag{});
    uint8 loadedGroup = 0;
    Require(sCreatureTextMgr->HasBroadCastText(actor->GetEntry(), 89670, loadedGroup) && loadedGroup == textGroup,
        "The original Tormmok recovery line did not load");
    auto const& text = sCreatureTextMgr->GetTextMap().at(actor->GetEntry()).at(textGroup);
    Require(text.size() == 1 && text.front().type == CHAT_MSG_MONSTER_SAY,
        "The recovery cue must be a single line of dialogue");
    dialogueReceipts.erase(actor->GetGUIDLow());
    auto const* faction = sFactionStore.LookupEntry(DraenorTormmok::ReputationFaction);
    Require(faction, "The original Tormmok reputation is missing");
    auto const* strength = sQuestDataStore->GetQuestTemplate(36947);
    uint32 const swordQuest = owner.GetTeam() == ALLIANCE ? 37126 : 37180;
    auto const* reclaim = sQuestDataStore->GetQuestTemplate(swordQuest);
    owner.GetReputationMgr().SetReputation(faction, 9999);
    Require(!owner.CanTakeQuest(strength, false), "New Strength was available before Trusted Bodyguard");
    owner.GetReputationMgr().SetReputation(faction, 10000);
    Accept(owner, *actor, 36947);
    Require(owner.GetQuestStatus(36947) == QUEST_STATUS_COMPLETE, "Native New Strength acceptance did not open the rank-two reward");
    TakeReward(owner, *actor, 36947);
    Require(owner.GetQuestRewardStatus(36947), "The rank-two turn-in did not grant New Strength");

    owner.GetReputationMgr().SetReputation(faction, 19999);
    Require(!owner.CanTakeQuest(reclaim, false), "Sword quest was offered before Personal Wingman");
    owner.GetReputationMgr().SetReputation(faction, 20000);
    Accept(owner, *actor, swordQuest);
    Require(owner.GetQuestStatus(swordQuest) == QUEST_STATUS_INCOMPLETE &&
        !actor->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_REPAIR), "The native rank-three offer or early repair gate is wrong");
    Require(actor->GetVirtualItemId(0) != 112011, "Tormmok adopted the recovered sword before it was returned");
    ReclaimSword(owner, *sword);
    Require(!owner.HasItemCount(118545), "The sword was granted before Dar'gud's death");
    Require(!dialogueReceipts.contains(actor->GetGUIDLow()), "Tormmok spoke the recovery line without death credit");
    owner.MoveTo(draenor, vizier->GetNearPosition(1.f, 0.f));

    Require(owner.Attack(vizier, true), "The owner could not engage the real Vizier");
    actor->AI()->UpdateAI(100);
    Require(actor->getVictim() == vizier, "Tormmok did not engage the owner's actual target");
    auto const melee = vizier->GetNearPosition(1.f, 0.f);
    draenor.CreatureRelocation(actor, melee.GetPositionX(), melee.GetPositionY(), melee.GetPositionZ(), melee.GetOrientation());
    draenor.MoveAllCreaturesInMoveList();
    actor->AI()->UpdateAI(100);
    for (uint32 step = 0; step < 20 && !actor->HasAura(174197); ++step)
    {
        actor->Unit::Update(100);
        actor->AI()->UpdateAI(100);
    }
    Require(actor->HasAura(174197), "The genuine rank-two reward did not unlock the original Avatar cast");
    actor->Unit::Update(2000);
    actor->AI()->UpdateAI(100);
    Require(actor->HasAura(177884) && actor->HasCreatureSpellCooldown(177884),
        "Tormmok did not engage the owner's actual target with his original Recklessness");
    actor->Unit::Update(2000);
    actor->AI()->UpdateAI(100);
    Require(vizier->HasAura(177883) && actor->HasCreatureSpellCooldown(177883), "The original Mortal Strike did not apply");
    Require(!owner.HasAura(175890) && !actor->HasCreatureSpellCooldown(175890), "Get Down was used while its owner was healthy");
    owner.SetHealth(owner.GetMaxHealth() / 4);
    for (uint32 step = 0; step < 20 && !owner.HasAura(175890); ++step)
    {
        actor->Unit::Update(100);
        actor->AI()->UpdateAI(100);
        owner.Unit::Update(100);
    }
    Require(owner.HasAura(175890) && actor->HasCreatureSpellCooldown(175890), "Get Down did not protect the injured owner");
    owner.SetHealth(owner.GetMaxHealth());
    vizier->LowerPlayerDamageReq(uint32(vizier->GetMaxHealth()));
    owner.GetReputationMgr().SetReputation(faction, 19995);
    if (owner.GetTeam() == ALLIANCE)
    {
        vizier->SetLootRecipient(&owner);
        actor->Kill(vizier, false);
        owner.Unit::Update(200);
    }
    else
    {
        WorldSession alliedSession(0, "Eligible pet owner", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        NativePlayer ally(&alliedSession, draenor, 361464, vizier->GetNearPosition(2.f, 0.f));
        ally.SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        ally.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        ally.setFactionForRace(RACE_ORC);
        ally.SetLevel(100);
        ally.GetReputationMgr().LoadFromDB({});
        Require(ally.IsWithinLOSInMap(actor) && ally.IsWithinDistInMap(actor, INTERACTION_DISTANCE) &&
            (actor->GetUInt32Value(UNIT_FIELD_NPC_FLAGS) & UNIT_NPC_FLAG_QUESTGIVER), "Invalid foreign interaction fixture");
        Require(ally.GetNPCIfCanInteractWith(actor->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == nullptr,
            "A nearby party member could access another player's bodyguard");
        Group party;
        party.*Access(InnGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(361464, 0);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        for (auto* member : std::initializer_list<Player*>{&owner, &ally})
        {
            member->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
        struct DetachGroup
        {
            Player& Owner;
            Player& Ally;
            ~DetachGroup()
            {
                Owner.SetGroup(nullptr);
                Ally.SetGroup(nullptr);
                Ally.GetSession()->SetPlayer(nullptr);
            }
        } detachGroup{owner, ally};
        DungeonPet pet(ally, draenor);
        pet.*Access(InnPetControlTag{}) = true;
        vizier->SetLootRecipient(&ally);
        pet.Kill(vizier, false);
        owner.Unit::Update(200);
        ally.Unit::Update(200);
        Require(ally.GetReputationMgr().GetReputation(DraenorTormmok::ReputationFaction) == 0,
            "An ally without a bodyguard received Tormmok reputation");
    }
    Require(vizier->isDead(false) && owner.GetQuestObjectiveData(swordQuest, 87538) == 1 &&
        owner.GetReputationMgr().GetReputation(DraenorTormmok::ReputationFaction) == 20000 && !owner.HasItemCount(118545),
        "The genuine death did not grant capped reputation and only the original death objective");
    auto currentDialogue = dialogueReceipts.find(actor->GetGUIDLow());
    Require(currentDialogue != dialogueReceipts.end() && currentDialogue->second.contains(textGroup),
        "The owner's Tormmok omitted the personal line after native Dar'gud death credit");
    owner.MoveTo(draenor, sword->GetNearPosition(1.f, 0.f));
    uint32 filled = 0;
    for (; filled < 100 && owner.AddItem(25, 1); ++filled) { }
    Require(filled > 0 && filled < 100, "The native sword fixture must fill the backpack");
    ReclaimSword(owner, *sword);
    Require(!owner.HasItemCount(118545) && owner.GetQuestStatus(swordQuest) == QUEST_STATUS_INCOMPLETE,
        "A failed storage attempt credited the sword");
    owner.DestroyItemCount(25, owner.GetItemCount(25), true);
    ReclaimSword(owner, *sword);
    ReclaimSword(owner, *sword);
    Require(owner.GetItemCount(118545) == 1 && owner.GetQuestStatus(swordQuest) == QUEST_STATUS_COMPLETE,
        "An eligible owner did not receive exactly one sword through the original click");
    Require(actor->GetVirtualItemId(0) != 112011, "The pickup changed Tormmok's weapon before the turn-in");
    TakeReward(owner, *actor, swordQuest);
    Require(owner.GetQuestRewardStatus(swordQuest) && !owner.HasItemCount(118545) && actor->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_REPAIR),
        "The native sword turn-in must consume the quest item and unlock repairs");
    Require(actor->GetVirtualItemId(0) == 112011 && actor->GetVirtualItemAppearanceMod(0) == 0,
        "The native choice reward did not equip the recovered sword model");
    Require(owner.AddItem(25, 1), "Could not store the native durability specimen");
    auto* weapon = owner.GetItemByEntry(25);
    Require(weapon && weapon->GetUInt32Value(ITEM_FIELD_MAX_DURABILITY) > 1, "The native fixture weapon lacks durability");
    weapon->SetUInt32Value(ITEM_FIELD_DURABILITY, 1);
    owner.SetMoney(10000000);
    WorldPackets::Item::RepairItem repair{WorldPacket(CMSG_REPAIR_ITEM)};
    repair.NpcGUID = actor->GetGUID();
    repair.ItemGUID = weapon->GetGUID();
    owner.GetSession()->HandleRepairItem(repair);
    Require(weapon->GetUInt32Value(ITEM_FIELD_DURABILITY) == weapon->GetUInt32Value(ITEM_FIELD_MAX_DURABILITY),
        "The actual repair packet did not repair the player's item");
    owner.DestroyItemCount(25, 1, true);
    owner.CombatStop(true);
    for (uint32 step = 0; step < 30 && actor->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE; ++step)
    {
        actor->Unit::Update(100);
        draenor.MoveAllCreaturesInMoveList();
        actor->AI()->UpdateAI(100);
    }
    Require(actor->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE, "The bodyguard did not return to following after combat");

    ObjectGuid const deceased = actor->GetGUID();
    owner.Kill(actor, false);
    Require(!draenor.GetCreature(deceased) || actor->isDead(false), "The native death dispatch did not kill the bodyguard");
    owner.Unit::Update(20); // Native EffectRemoveAura removes its target aura after 10 ms.
    draenor.RemoveAllObjectsInRemoveList();
    auto* defeated = owner.GetAura(DraenorTormmok::Defeated);
    Require(defeated && defeated->GetDuration() <= HOUR * IN_MILLISECONDS && defeated->GetDuration() >= HOUR * IN_MILLISECONDS - 100 && defeated->CanBeSaved() &&
        !owner.HasAura(DraenorTormmok::Maintain) && !owner.GetQuestRewardStatus(DraenorTormmok::TrackingQuest),
        "Actual bodyguard death did not apply the persistent one-hour aura and clear service");
    VisitAndUpdate(owner, home, plot.PacketInfo.PlotPos);
    Refresh(owner);
    Require(!FindGuest(plot, home, DraenorTormmok::BarracksActor), "The defeated bodyguard returned early");
    defeated->SetDuration(1);
    owner.Unit::Update(20); // Mark the aura expired, then let the next update remove it.
    owner.Unit::Update(100);
    Refresh(owner);
    auto* stationed = FindGuest(plot, home, DraenorTormmok::BarracksActor);
    Require(stationed && !owner.HasAura(DraenorTormmok::Maintain), "Expiry must restore the stationed actor without calling the bodyguard");
    Require(CallFromBarracks(owner, *stationed), "Bodyguard service could not be requested after the real aura expired");
    auto* recalled = DraenorTormmok::FindFieldActor(owner);
    Require(recalled && recalled->GetGUID() != deceased && recalled->GetVirtualItemId(0) == 112011,
        "A newly called bodyguard did not retain the recovered sword model after death");
    home.RemoveAllObjectsInRemoveList();
    std::cout << "PASS native Tormmok combat, rank rewards, ownership, capped reputation, sword retry, repairs and revival\n";
}

void CheckBarracks(uint8 race, uint32 mapId, bool baseline)
{
    uint32 const playerId = race == RACE_ORC ? 361453 : 361452;
    MapInstanced parent(mapId, 300);
    InstanceMap map(mapId, 300, playerId, DIFFICULTY_NORMAL, &parent);
    auto const* anchor = sGarrisonMgr.GetPlotGameObject(mapId, BarracksPlot);
    Require(anchor, "The original Barracks model anchor is missing");
    WorldSession session(0, "Barracks bodyguard fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    InnPlayer owner(session, map, playerId, {anchor->Position.X, anchor->Position.Y, anchor->Position.Z, 0.f}, race);
    Require(!ReadGarrison(owner, CHAR_SEL_CHARACTER_GARRISON), "Existing private fixture row must be preserved");
    auto* plot = owner.Estate.GetPlot(BarracksPlot);
    Require(plot, "The native Garrison plot did not load");
    owner.Estate.AddFollower(DraenorTormmok::FollowerId);
    auto* follower = owner.Estate.GetFollowerByID(DraenorTormmok::FollowerId);
    Require(follower && std::find(follower->PacketInfo.AbilityID.begin(), follower->PacketInfo.AbilityID.end(),
        DraenorTormmok::BodyguardTrait) != follower->PacketInfo.AbilityID.end() && !owner.HasAura(DraenorTormmok::Maintain),
        "Native recruitment did not give the trait, or granted field service prematurely");
    auto const followerId = follower->PacketInfo.DbID;

    WorldPackets::Garrison::GarrisonBuildingInfo info{};
    info.GarrBuildingID = 27;
    info.GarrPlotInstanceID = BarracksPlot;
    info.Active = true;
    plot->BuildingInfo.PacketInfo = info;
    owner.MoveTo(map, plot->PacketInfo.PlotPos);
    auto* building = plot->CreateGameObject(&map, owner.Estate.GetFaction(), &owner.Estate);
    Require(building && map.AddToMap(building), "The original level-two Barracks failed publication");
    auto const architectSpawn = race == RACE_ORC ? 261234u : 261339u;
    auto const* placement = sObjectMgr->GetCreatureData(architectSpawn);
    Require(placement, "The native architect table is missing");
    owner.MoveTo(map, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* architect = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(mapId, placement->id, architectSpawn));
    if (!architect)
    {
        auto table = std::make_unique<Creature>();
        Require(table->LoadCreatureFromDB(architectSpawn, &map), "Could not load the native architect table");
        architect = table.release();
    }

    WorldPackets::Garrison::GarrisonAssignFollowerToBuilding assign{WorldPacket(CMSG_GARRISON_ASSIGN_FOLLOWER_TO_BUILDING)};
    assign.NpcGUID = architect->GetGUID();
    assign.FollowerDBID = followerId;
    assign.PlotInstanceID = BarracksPlot;
    Require(owner.GetNPCIfCanInteractWith(assign.NpcGUID, UNIT_NPC_FLAG_NONE, UNIT_NPC_FLAG2_GARRISON_ARCHITECT) == architect,
        "The real architect was not interactable");
    plot->BuildingInfo.PacketInfo->GarrBuildingID = 26;
    owner.GetSession()->HandleGarrisonAssignFollowerToBuilding(assign);
    Require(!follower->PacketInfo.CurrentBuildingID, "Level one accepted a bodyguard");
    plot->BuildingInfo.PacketInfo->GarrBuildingID = 27;
    plot->BuildingInfo.PacketInfo->Active = false;
    owner.GetSession()->HandleGarrisonAssignFollowerToBuilding(assign);
    Require(!follower->PacketInfo.CurrentBuildingID, "A construction site accepted a bodyguard");
    plot->BuildingInfo.PacketInfo->Active = true;
    follower->PacketInfo.CurrentMissionID = 1;
    owner.GetSession()->HandleGarrisonAssignFollowerToBuilding(assign);
    Require(!follower->PacketInfo.CurrentBuildingID, "Assignment displaced an ongoing mission");
    follower->PacketInfo.CurrentMissionID = 0;
    owner.GetSession()->HandleGarrisonAssignFollowerToBuilding(assign);
    if (baseline)
    {
        Require(!follower->PacketInfo.CurrentBuildingID && !FindGuest(*plot, map, DraenorTormmok::BarracksActor),
            "The original state unexpectedly stationed Tormmok");
        std::cout << "EXPECTED COUNTERFACTUAL: no Barracks assignment on map " << mapId << '\n';
        return;
    }
    auto* bodyguard = FindGuest(*plot, map, DraenorTormmok::BarracksActor);
    Require(bodyguard && follower->PacketInfo.CurrentBuildingID == 27 && bodyguard->IsInPersonnalVisibilityList(owner.GetGUID()),
        "The legitimate assignment did not publish the private stationed actor");
    owner.GetSession()->HandleGarrisonAssignFollowerToBuilding(assign);
    Require(!owner.HasAura(DraenorTormmok::Maintain) && FindGuest(*plot, map, DraenorTormmok::BarracksActor) == bodyguard,
        "Assignment immediately summoned the follower or admitted a duplicate");

    Require(CallFromBarracks(owner, *bodyguard) && owner.GetSummonList(DraenorTormmok::FieldActor)->size() == 1,
        "The real gossip selection did not publish one native field summon");
    map.RemoveAllObjectsInRemoveList();
    Require(!FindGuest(*plot, map, DraenorTormmok::BarracksActor), "The stationed actor stayed after the field summon");
    CheckFieldService(owner, map, *plot);

    plot->DeleteGameObject(&map);
    map.RemoveAllObjectsInRemoveList();
    plot->BuildingInfo.PacketInfo->GarrBuildingID = 28;
    plot->BuildingInfo.PacketInfo->Active = false;
    Refresh(owner);
    Require(follower->PacketInfo.CurrentBuildingID == 27, "The temporary upgrade site lost the assignment");
    plot->BuildingInfo.PacketInfo->Active = true;
    auto* upgraded = plot->CreateGameObject(&map, owner.Estate.GetFaction(), &owner.Estate);
    Require(upgraded && map.AddToMap(upgraded), "The original level-three Barracks failed publication");
    Refresh(owner);
    Require(follower->PacketInfo.CurrentBuildingID == 28, "Completion did not update the assigned building");
    plot->db_state_building = DB_STATE_CHANGED;
    CheckPersistedAssignment(owner, followerId, 28);

    owner.MoveTo(map, architect->GetPosition());
    WorldPackets::Garrison::GarrisonRemoveFollowerFromBuilding remove{WorldPacket(CMSG_GARRISON_REMOVE_FOLLOWER_FROM_BUILDING)};
    remove.NpcGUID = architect->GetGUID();
    remove.FollowerDBID = followerId;
    owner.GetSession()->HandleGarrisonRemoveFollowerFromBuilding(remove);
    map.RemoveAllObjectsInRemoveList();
    Require(!follower->PacketInfo.CurrentBuildingID && !owner.HasAura(DraenorTormmok::Maintain) &&
        !FindGuest(*plot, map, DraenorTormmok::BarracksActor) && owner.GetSummonList(DraenorTormmok::FieldActor)->empty(),
        "Unassignment retained the stationed or field bodyguard");
    CheckPersistedAssignment(owner, followerId, 0);

    auto cleanup = CharacterDatabase.BeginTransaction();
    Garrison::DeleteFromDB(playerId, cleanup);
    Commit(cleanup);
    Require(!ReadGarrison(owner, CHAR_SEL_CHARACTER_GARRISON), "Private fixture cleanup failed");
    std::cout << "PASS Barracks assignment, native gossip, field summon, upgrade, saved state and unassignment on map " << mapId << '\n';
}
}

int main(int argc, char** argv)
{
    AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* error) -> LONG
    {
        if (error->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
            return EXCEPTION_CONTINUE_SEARCH;
        CONTEXT context = *error->ContextRecord;
        auto const module = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        std::cerr << "Fault address " << std::hex << error->ExceptionRecord->ExceptionInformation[1] << std::dec << std::endl;
        for (uint32 frame = 0; context.Rip && frame < 20; ++frame)
        {
            std::cerr << "Barracks exception frame " << std::hex << (context.Rip - module) << std::dec << std::endl;
            DWORD64 image = 0;
            auto* function = RtlLookupFunctionEntry(context.Rip, &image, nullptr);
            if (!function)
                break;
            void* data = nullptr;
            DWORD64 establisher = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, context.Rip, function, &context, &data, &establisher, nullptr);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    });
    int status = EXIT_SUCCESS;
    try
    {
        bool const baseline = std::getenv("LEGION_TORMMOK_BARRACKS_BASELINE") != nullptr;
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Expected isolated character schema");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(261234,261339,322392,322394)");
        if (!baseline)
        {
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=87541");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_loot_template SELECT * FROM legion_world.spell_loot_template WHERE Entry=175024");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=87541");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE id=86682");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE id=86682");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=86682");
            auto const* path = std::getenv("LEGION_TORMMOK_BARRACKS_MIGRATION");
            Require(path, "Missing local Barracks migration");
            for (auto pass : {1, 2})
            {
                std::ifstream input(path);
                Require(bool(input), "Cannot open the native Barracks migration");
                for (std::string statement; std::getline(input, statement, ';');)
                    if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                        WorldDatabase.DirectExecute(statement.c_str());
            }

            sObjectMgr->LoadScriptNames();
            sObjectMgr->LoadCreatureTemplates();
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_wod_nagrand();
            sScriptMgr->SwapScriptContext(true);
            Require(sObjectMgr->GetCreatureTemplate(DraenorTormmok::BarracksActor)->ScriptID != 0,
                "The candidate script did not bind the stationed actor");
        }
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=87538");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        DisableMgr::LoadDisables();
        LoadRandomEnchantmentsTable();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        sObjectMgr->LoadNPCSpellClickSpells();
        LootIdSet spellLoot;
        LootTemplates_Spell.LoadAndCollectLootIds(spellLoot);
        sConditionMgr->LoadConditions();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
        sCreatureTextMgr->LoadCreatureTexts();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();

        LootIdSet corpseLoot;
        LootTemplates_Creature.LoadAndCollectLootIds(corpseLoot);
        sObjectMgr->LoadCreatures();
        sGarrisonMgr.Initialize();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0,{}},{1116,{}},{1153,{}},{1159,{}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckBarracks(RACE_HUMAN, 1159, baseline);
        CheckBarracks(RACE_ORC, 1153, baseline);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
