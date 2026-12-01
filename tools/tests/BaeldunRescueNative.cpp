#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "BaeldunRescue.h"
#include "GameObjectPackets.h"
#include "SpellPackets.h"

namespace
{
namespace Rescue = BaeldunRescue;
constexpr uint32 WhoDidThis = 25163;
constexpr uint32 Twinbraid = 25174;

void LoadBaeldunInputs()
{
    auto quests = WorldDatabase.Query(
#include "NativeBaeldunRescue.inc"
    );
    Require(quests && quests->GetRowCount() == 5, "The original Bael'dun quest progression is required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto previous = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", quest->Id);
        if (previous && previous->Fetch()[0].GetInt32())
            quest->prevQuests.push_back(previous->Fetch()[0].GetInt32());
        auto objectives = WorldDatabase.PQuery(
            "SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
            do
            {
                Field* row = objectives->Fetch();
                quest->LoadQuestObjective(row);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
            } while (objectives->NextRow());
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid BETWEEN 25190045 AND 25190071 OR guid IN(90870,91157)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid BETWEEN 25190045 AND 25190071");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(202561,202562)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25153,25163,25174,25182)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25153,25163,25174,25182)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=39238");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=39238");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=39238");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    auto largestGameObject = WorldDatabase.Query("SELECT MAX(guid) FROM gameobject");
    auto largestCreature = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(largestGameObject && largestCreature, "The original world GUID range was not loaded");
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, largestGameObject->Fetch()[0].GetUInt64() + 1);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largestCreature->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
}

WorldSession* KeepSession(Map& map, char const* name)
{
    auto session = new WorldSession(0, name, {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    return session;
}

void PrepareVisitor(LootPlayer& player, uint8 race)
{
    player.GetMotionMaster()->Initialize();
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetLevel(34);
    player.InitDisplayIds();
    player.SetMaxHealth(10000);
    player.SetHealth(10000);
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void ClickDebris(LootPlayer& player, Creature const& debris)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = debris.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 4000);
}

Unit* LoadSurvivor(Creature& debris)
{
    auto vehicle = debris.GetVehicleKit();
    Require(vehicle, "Burning Debris does not have the original accessory seat");
    for (uint8 tick = 0; tick < 30 && !vehicle->GetPassenger(0); ++tick)
    {
        std::list<Creature*> survivors;
        debris.GetCreatureListWithEntryInGrid(survivors, Rescue::Survivor, 7.0f);
        for (Creature* actor : survivors)
            if (auto summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == debris.GetGUID())
                summon->Update(100);
        debris.Update(100);
    }
    return vehicle->GetPassenger(0);
}

void FireTicks(Creature& flames, LootPlayer& player)
{
    for (uint8 tick = 0; tick < 40; ++tick)
    {
        flames.Unit::Update(100);
        Advance(player, 100);
    }
}

void CheckBaeldun()
{
    LoadBaeldunInputs();
    Map map(1, 300, 0, DIFFICULTY_NONE);
    Group group;
    LootPlayer player(KeepSession(map, "Baeldun rescue"), map, 2515301, Marley::Landing);
    LootPlayer partner(KeepSession(map, "Baeldun rescue partner"), map, 2515302, Marley::Landing);
    LootPlayer horde(KeepSession(map, "Baeldun intact keep visitor"), map, 2515303, Marley::Landing);
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(partner, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);

    auto giver = Spawn(map, Rescue::Survivor, 25190045);
    Move(player, giver->GetPosition());
    Accept(player, *giver, Rescue::Quest);
    Require(player.GetQuestStatus(Rescue::Quest) == QUEST_STATUS_NONE, "The intact keep offered the burning rescue");
    for (auto visitor : {&player, &partner, &horde})
    {
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(Marley::Quest);
        Advance(*visitor, 1000);
    }
    Require(Rescue::InBurningKeep(player) && Rescue::InBurningKeep(partner) && !Rescue::InBurningKeep(horde),
        "The original keep phase is not confined to eligible Alliance players");
    Require(giver->InSamePhase(&player) && !giver->InSamePhase(&horde) && giver->getStandState() == UNIT_STAND_STATE_SIT,
        "The exterior survivor has the wrong phase or wounded pose");
    for (auto visitor : {&player, &partner})
    {
        Move(*visitor, giver->GetPosition());
        Accept(*visitor, *giver, Rescue::Quest);
        Require(visitor->GetQuestStatus(Rescue::Quest) == QUEST_STATUS_INCOMPLETE, "The actual survivor did not offer the rescue");
    }
    auto officer = Spawn(map, 39220, 25190046);
    Move(player, officer->GetPosition());
    Accept(player, *officer, WhoDidThis);
    Require(player.GetQuestStatus(WhoDidThis) == QUEST_STATUS_COMPLETE, "The original wounded officer did not offer the investigation");

    auto flames = Spawn(map, Rescue::FireMedium, 25190061);
    Require(flames->HasAura(Rescue::Burnination), "The keep's native periodic inferno aura is absent");
    Move(horde, flames->GetPosition());
    auto hordeHealth = horde.GetHealth();
    FireTicks(*flames, horde);
    Require(horde.GetHealth() == hordeHealth, "The inferno damaged a visitor in the intact phase");
    Move(player, flames->GetPosition());
    uint64 beforeFire = player.GetHealth();
    FireTicks(*flames, player);
    Require(player.GetHealth() < beforeFire, "The unprotected player was not harmed by the native inferno");

    auto valveData = sObjectMgr->GetGOData(25190045);
    Require(valveData && valveData->id == Rescue::Valve, "The first original Emergency Fire Valve is missing");
    map.LoadGrid(valveData->posX, valveData->posY);
    auto valve = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Rescue::Valve, 25190045));
    Require(valve, "The first emergency valve did not load");
    for (uint8 tick = 0; tick < 30 && valve->getLootState() == GO_NOT_READY; ++tick)
        valve->Update(1000);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = valve->GetGUID();
    Move(horde, valve->GetPosition());
    horde.GetSession()->HandleGameObjectUse(use);
    Advance(horde, 6000);
    Require(!horde.HasAura(Rescue::FireWard) && valve->getLootState() == GO_READY, "The intact-phase visitor used a burning phase valve");
    Move(player, valve->GetPosition());
    player.GetSession()->HandleGameObjectUse(use);
    Require(!player.HasAura(Rescue::FireWard), "An uncompleted valve opening immediately granted protection");
    Advance(player, 6000);
    Require(player.HasAura(Rescue::FireWard) && valve->getLootState() == GO_ACTIVATED, "The opened valve did not deliver the real fire ward");
    Move(player, flames->GetPosition());
    auto protectedHealth = player.GetHealth();
    FireTicks(*flames, player);
    Require(player.GetHealth() == protectedHealth, "The native Fire Ward failed to absorb the inferno");

    auto emptyDebris = Spawn(map, Rescue::Debris, 25190060);
    Move(player, emptyDebris->GetPosition());
    auto missingPassenger = LoadSurvivor(*emptyDebris);
    Require(missingPassenger, "The missing-passenger check did not start with the actual survivor");
    missingPassenger->ExitVehicle();
    ClickDebris(player, *emptyDebris);
    Require(!player.GetVehicle() && !player.GetQuestObjectiveData(Rescue::Quest, Rescue::Credit),
        "A click with no trapped survivor awarded credit or put a player in the rescue seat");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = partner.FindQuestSlot(Rescue::Quest);
    partner.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(partner.GetQuestStatus(Rescue::Quest) == QUEST_STATUS_NONE, "The rescue could not be abandoned");
    Move(partner, giver->GetPosition());
    Accept(partner, *giver, Rescue::Quest);
    Require(partner.GetQuestStatus(Rescue::Quest) == QUEST_STATUS_INCOMPLETE, "The rescue could not be accepted again");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(25153, 0);
    for (auto member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    uint32 count = 0;
    for (uint64 guid = 25190048; guid <= 25190057; ++guid)
    {
        auto debris = Spawn(map, Rescue::Debris, guid);
        Move(player, officer->GetPosition());
        PathGenerator path(&player);
        Require(path.CalculatePath(debris->GetPositionX(), debris->GetPositionY(), debris->GetPositionZ(), false) &&
            (path.GetPathType() & PATHFIND_NORMAL), "The burning debris has no native approach from the entrance");
        Move(player, debris->GetPosition());
        auto survivor = LoadSurvivor(*debris);
        Require(survivor && survivor->GetEntry() == Rescue::Survivor && survivor->GetVehicleBase() == debris,
            "The real trapped survivor did not board its debris");
        if (!count)
        {
            Move(player, officer->GetPosition());
            ClickDebris(player, *debris);
            Require(survivor->GetVehicleBase() == debris && !player.GetQuestObjectiveData(Rescue::Quest, Rescue::Credit),
                "A distant click released a survivor before the player reached the debris");
            Move(player, debris->GetPosition());
            Move(partner, debris->GetPosition());
            Move(horde, debris->GetPosition());
            ClickDebris(horde, *debris);
            Require(survivor->GetVehicleBase() == debris && !horde.GetVehicle(), "The intact-phase click affected an occupied rescue");
        }
        ClickDebris(player, *debris);
        Require(!survivor->GetVehicleBase() && !player.GetVehicle() && player.GetQuestObjectiveData(Rescue::Quest, Rescue::Credit) == ++count,
            "Digging did not release the actual survivor exactly once");
        if (count == 1)
        {
            Require(partner.GetQuestObjectiveData(Rescue::Quest, Rescue::Credit) == 1, "A nearby eligible group member missed the rescue credit");
            ClickDebris(player, *debris);
            Require(player.GetQuestObjectiveData(Rescue::Quest, Rescue::Credit) == 1, "The same cleared debris granted another rescue");
            Move(partner, Marley::Start);
            Advance(partner, 1000);
        }
    }
    Require(partner.GetQuestObjectiveData(Rescue::Quest, Rescue::Credit) == 1, "The separated group member received out-of-phase credit");
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Require(player.GetQuestStatus(Rescue::Quest) == QUEST_STATUS_COMPLETE, "Ten distinct native releases failed to complete Bael'dun Rescue");
    Move(player, giver->GetPosition());
    Reward(player, *giver, Rescue::Quest);
    Require(player.GetQuestRewardStatus(Rescue::Quest), "The original survivor did not receive the completed rescue");

    auto corpse = Spawn(map, 38152, 25190047);
    auto livingWeezil = Spawn(map, 38140, 91157);
    Require(corpse->getStandState() == UNIT_STAND_STATE_DEAD && corpse->InSamePhase(&player) &&
        !livingWeezil->InSamePhase(&player) && livingWeezil->InSamePhase(&horde), "The investigation replaced the Horde's living Weezil");
    Move(player, corpse->GetPosition());
    Reward(player, *corpse, WhoDidThis);
    Require(player.GetQuestRewardStatus(WhoDidThis), "The actual corpse did not accept Who Did This?");
    Accept(player, *corpse, Twinbraid);
    auto general = Spawn(map, General, 90870);
    Move(player, general->GetPosition());
    Advance(player, 1000);
    Reward(player, *general, Twinbraid);
    Require(player.GetQuestRewardStatus(Twinbraid) && !player.HasAura(Rescue::FireWard),
        "The unphased general did not receive the report or the fire ward survived departure");
    Accept(player, *general, 25182);
    Require(player.GetQuestStatus(25182) == QUEST_STATUS_INCOMPLETE, "Twinbraid did not offer the original Frazzlecraz follow-up");
    std::cout << "PASS Bael'dun Rescue, native fire and ward, ten actual survivor exits, group eligibility, original Weezil and Twinbraid handoff\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckBaeldun);
}
