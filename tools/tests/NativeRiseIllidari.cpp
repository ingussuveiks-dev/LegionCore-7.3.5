#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

void AddSC_warden_prison();

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Ward = 7872, QuestId = 38690, Credit = 96762;
constexpr std::array<uint64, 8> CellSpawns{131064, 131067, 131069, 131081, 131089, 131101, 131105, 131122};

void LoadRise(bool baseline)
{
    LoadBarrensQuests(
#include "NativeRiseIllidari.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(366382,366526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1468 AND id=244588");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=38690");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38690");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=193119");
    if (baseline)
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id=193119");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "The original Kayn dialogue did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.0f);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Prison,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Prison,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_warden_prison();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Kayn(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement, "Missing original Kayn placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, placement->id, spawn));
    Require(actor && actor->IsAlive(), "Kayn did not appear at the original quest placement");
    return *actor;
}

GameObject& Cell(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->areaId == Ward, "Missing original prison cell placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Prison, placement->id, spawn));
    Require(object && object->isSpawned() && object->GetGOInfo()->GetLockId() == 1690 && object->GetGOInfo()->goober.spell == 193119,
        "Original Warden Cell lock and opening spell did not publish");
    object->Update(1000);
    return *object;
}

void PositionAt(LootPlayer& player, WorldObject& object)
{
    Move(player, object.GetPosition());
    player.SetPhaseId(object.GetPhases(), false);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.SetPhaseId(object.GetPhases(), false);
}

void UseCell(LootPlayer& player, GameObject& cell)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = cell.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Advance(player, 150);
}

void CheckRise()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeRiseIllidari.Baseline", false);
    LoadRise(baseline);
    for (uint8 race : {RACE_NIGHTELF, RACE_BLOODELF})
    {
        Map map(Prison, 386900 + race, 0, DIFFICULTY_NONE);
        auto& start = Kayn(map, 366382);
        auto& end = Kayn(map, 366526);
        LootPlayer player(KeepSession(map, "Rise of the Illidari"), map, 1045, start.GetPosition());
        LootPlayer ally(KeepSession(map, "Rise of the Illidari group"), map, 1046, start.GetPosition());
        LootPlayer observer(KeepSession(map, "Rise of the Illidari outsider"), map, 1047, start.GetPosition());
        for (auto visitor : {&player, &ally, &observer})
        {
            visitor->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
            PrepareVisitor(*visitor, race);
            visitor->SetLevel(98);
            visitor->SetRewardedQuest(38672);
            PositionAt(*visitor, start);
            Accept(*visitor, start, QuestId);
            Require(visitor->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Kayn did not offer the original release quest");
        }
        Group group;
        group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(QuestId, 0);
        for (auto member : {&player, &ally})
        {
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            member->SetGroup(&group, 0);
        }
        sGroupMgr->AddGroup(&group);
        auto detach = [&group, &ally](LootPlayer* member)
        {
            member->SetGroup(nullptr);
            ally.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(&group);
        };
        auto registration = std::unique_ptr<LootPlayer, decltype(detach)>(&player, detach);
        auto progress = [](Player const& member) { return member.GetQuestObjectiveData(QuestId, Credit); };
        auto& first = Cell(map, CellSpawns.front());
        if (!baseline)
        {
            UseCell(player, first);
            Require(!progress(player), "The real cell could be operated from outside interaction range");
        }
        for (auto visitor : {&player, &ally, &observer})
            PositionAt(*visitor, first);
        Require(player.CastSpell(&first, 3365, false) == SPELL_CAST_OK, "The original Warden Cell lock did not accept Opening");
        Advance(player, 5000);
        if (baseline)
        {
            Require(progress(player) == 1 && player.getQuestStatus(QuestId)->SavedScriptData == 0,
                "The prior script did not reproduce a counted cell opening without a saved placement receipt");
            continue;
        }
        Require(progress(player) == 1 && progress(ally) == 1 && !progress(observer),
            "Native Opening did not credit the actual user and eligible party member exactly once");
        UseCell(player, first);
        UseCell(ally, first);
        Require(progress(player) == 1 && progress(ally) == 1, "A second opening of the same cell increased a group member's progress");
        for (uint32 index = 1; index < CellSpawns.size(); ++index)
        {
            auto& cell = Cell(map, CellSpawns[index]);
            for (auto visitor : {&player, &ally, &observer})
                PositionAt(*visitor, cell);
            UseCell(index % 2 ? player : ally, cell);
            Require(progress(player) == int32(index + 1) && progress(ally) == int32(index + 1) && !progress(observer),
                "An original distinct cell did not add exactly one eligible group credit");
        }
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && ally.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
            player.getQuestStatus(QuestId)->SavedScriptData == 255, "The eight original cells did not finish and record every release");
        PositionAt(player, end);
        Reward(player, end, QuestId);
        Require(player.GetQuestRewardStatus(QuestId), "Kayn did not reward Rise of the Illidari at the original turn-in");

        PositionAt(observer, first);
        UseCell(observer, first);
        Require(progress(observer) == 1, "A second player could not free a prisoner from the same world cell");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = observer.FindQuestSlot(QuestId);
        observer.GetSession()->HandleQuestLogRemoveQuest(abandon);
        UseCell(observer, first);
        Require(observer.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !progress(observer), "An abandoned quest retained a cell receipt");
        PositionAt(observer, start);
        Accept(observer, start, QuestId);
        PositionAt(observer, first);
        UseCell(observer, first);
        Require(progress(observer) == 1, "Reaccepting the quest did not start a fresh set of cell receipts");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: the old opening counted without retaining its cell placement\n" :
        "PASS native Rise of the Illidari: eight actual cells, original opening spell, group once-only credit and both faction rewards\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRise, false);
}
