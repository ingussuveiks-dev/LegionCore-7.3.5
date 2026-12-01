#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Miners = 25182;
constexpr uint32 Explosives = 25183;
constexpr uint32 Deed = 25185;
constexpr uint32 Reinforcements = 26687;
constexpr uint32 Miner = 39280;
constexpr uint32 Charge = 202596;
constexpr uint32 ChargeCredit = 39315;
constexpr uint32 Plunger = 202598;
constexpr uint32 CaveIn = 202595;
constexpr uint32 SeeCaveIn = 73720;

void LoadFrazzlecrazInputs()
{
    LoadBarrensQuests(
#include "NativeFrazzlecraz.inc"
        , 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=90870 OR id IN(39280,4944) AND map=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(202595,202596,202598)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25182,25183,25185,26687)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25182,25183,25185,26687)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=25185");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=25183");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(39280,202596)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    HashMapHolder<GameObject>::SetSize(150000);
    HashMapHolder<Pet>::SetSize(1000);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=39280";
    auto loaded = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(loaded > 0 && LootTemplates_Creature.HaveLootFor(Miner), "The original miner loot is not loaded");
}

GameObject* MineObject(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    if (!spawn)
        return nullptr;
    Require(spawn->id == entry && spawn->mapid == 1, "The mining actor changed identity or map");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, guid));
    Require(object, "The original mine object was not published by the map");
    for (uint8 tick = 0; tick < 30 && object->getLootState() == GO_NOT_READY; ++tick)
        object->Update(1000);
    return object;
}

void UseCharge(Player& player, GameObject const& charge)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = charge.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void ReportCharge(Player& player, GameObject const& charge)
{
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = charge.GetGUID();
    player.GetSession()->HandleGameobjectReportUse(report);
}

void CheckMine()
{
    LoadFrazzlecrazInputs();
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto general = Spawn(map, General, 90870);
    Group group;
    LootPlayer player(KeepSession(map, "Frazzlecraz native probe"), map, 2518301, general->GetPosition());
    LootPlayer partner(KeepSession(map, "Frazzlecraz group probe"), map, 2518303, general->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(partner, RACE_HUMAN);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    Accept(player, *general, Explosives);
    bool earlyOffer = player.GetQuestStatus(Explosives) != QUEST_STATUS_NONE;
    if (earlyOffer)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(Explosives);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    }
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Twinbraid);
    Accept(player, *general, Miners);
    Accept(player, *general, Explosives);
    Require(player.GetQuestStatus(Miners) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Explosives) == QUEST_STATUS_INCOMPLETE,
        "General Twinbraid did not start both actual Frazzlecraz quests after the report");
    Accept(partner, *general, Reinforcements);
    Require(partner.GetQuestStatus(Reinforcements) == QUEST_STATUS_NONE, "Twinbraid offered the Theramore lead before the miner assignment");
    const_cast<RewardedQuestSet&>(partner.getRewardedQuests()).insert(Twinbraid);
    Accept(partner, *general, Explosives);
    Require(partner.GetQuestStatus(Explosives) == QUEST_STATUS_INCOMPLETE, "The eligible group partner did not receive the arming quest");
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Explosives, 0);
    for (auto member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);

    auto plunger = MineObject(map, Plunger, 33208);
    Require(plunger && plunger->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER, "The original Big Nasty Plunger is missing");
    Move(player, plunger->GetPosition());
    Reward(player, *plunger, Explosives);
    Require(!player.GetQuestRewardStatus(Explosives) && !player.HasAura(SeeCaveIn), "The plunger fired without armed explosives");

    auto first = MineObject(map, Charge, 431);
    Require(first, "The first original charge is missing");
    UseCharge(player, *first);
    Require(!player.GetQuestObjectiveData(Explosives, ChargeCredit), "The plunger-side player armed a charge remotely");
    Move(player, first->GetPosition());
    Move(partner, first->GetPosition());
    UseCharge(player, *first);
    Advance(player, 1000);
    auto firstCount = player.GetQuestObjectiveData(Explosives, ChargeCredit);
    Require(partner.GetQuestObjectiveData(Explosives, ChargeCredit) == 1, "A nearby eligible party member lost the arming credit");
    ReportCharge(player, *first);
    ReportCharge(player, *first);
    UseCharge(player, *first);
    Advance(player, 1000);
    auto repeatedCount = player.GetQuestObjectiveData(Explosives, ChargeCredit);
    auto duplicate = MineObject(map, Charge, 102072);
    if (duplicate)
    {
        UseCharge(player, *duplicate);
        ReportCharge(player, *duplicate);
        Advance(player, 1000);
    }
    auto duplicateCount = player.GetQuestObjectiveData(Explosives, ChargeCredit);
    std::cout << "Frazzlecraz early offer=" << earlyOffer << " first=" << firstCount << " repeated=" << repeatedCount <<
        " colocated copy=" << bool(duplicate) << " after copy=" << duplicateCount << '\n';
    Require(!earlyOffer && firstCount == 1 && repeatedCount == 1 && duplicateCount == 1,
        "The report prerequisite or distinct-charge accounting is broken");
    first->ResetDoorOrButton();
    for (uint8 tick = 0; tick < 30 && first->getLootState() != GO_READY; ++tick)
        first->Update(1000);
    Require(first->getLootState() == GO_READY, "The same physical trigger did not rearm for other players");
    ReportCharge(player, *first);
    Require(player.GetQuestObjectiveData(Explosives, ChargeCredit) == 1, "A reset trigger bypassed the same accepted attempt's receipt");
    // Keep saved progress and discard the transient accepted scope as on a new session.
    player.getQuestStatus(Explosives)->ScriptObjects.reset();
    UseCharge(player, *first);
    ReportCharge(partner, *first);
    Require(player.GetQuestObjectiveData(Explosives, ChargeCredit) == 1 && partner.GetQuestObjectiveData(Explosives, ChargeCredit) == 1,
        "A returning player or a partner armed the same credited charge twice");
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);

    Move(player, general->GetPosition());
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Explosives);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Accept(player, *general, Explosives);
    Move(player, first->GetPosition());
    UseCharge(player, *first);
    Require(player.GetQuestObjectiveData(Explosives, ChargeCredit) == 1, "A new accepted arming attempt inherited the abandoned receipt");

    uint32 count = 0;
    for (uint64 guid : {90880,90881,90883,90885,90886,90887,90888,90891,90892,90893})
    {
        auto miner = Spawn(map, Miner, guid);
        Move(player, miner->GetPosition());
        auto kill = [miner](Unit& attacker)
        {
            uint64 const effectiveHealth = miner->GetHealth(&attacker);
            float const scale = miner->GetHealthMultiplierForTarget(&attacker);
            uint32 const damage = uint32(std::ceil(double(std::max(effectiveHealth, miner->GetHealth())) * std::max(1.0f, scale))) + 1;
            auto const applied = attacker.DealDamage(miner, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            std::cout << "Miner incoming=" << damage << " effective health=" << effectiveHealth << " scale=" << scale <<
                " applied=" << applied << '\n';
        };
        if (!count)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            pet.SetLevel(player.getLevel());
            Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player,
                "The actual pet was not registered to its owner");
            kill(pet);
            player.SetMinion(&pet, false);
        }
        else
            kill(player);
        Advance(player, 1000);
        std::cout << "Miner " << guid << " health=" << miner->GetHealth() << " objective=" <<
            player.GetQuestObjectiveData(Miners, Miner) << '\n';
        Require(!miner->IsAlive() && player.GetQuestObjectiveData(Miners, Miner) == ++count,
            "An actual miner death failed to award its player or pet owner credit");
    }
    uint32 armed = 1;
    for (uint64 guid : {432,429,430,428,427})
    {
        auto charge = MineObject(map, Charge, guid);
        Require(charge, "An original distinct mine charge is missing");
        Move(player, charge->GetPosition());
        UseCharge(player, *charge);
        Advance(player, 1000);
        Require(player.GetQuestObjectiveData(Explosives, ChargeCredit) == ++armed, "A real mine charge was not armed");
    }
    Require(player.GetQuestStatus(Explosives) == QUEST_STATUS_COMPLETE && player.GetQuestStatus(Miners) == QUEST_STATUS_COMPLETE,
        "The complete mine objectives did not qualify for ordinary reward");
    Move(player, plunger->GetPosition());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    auto quest = sQuestDataStore->GetQuestTemplate(Explosives);
    std::cout << "Plunger prior interaction=" << player.CanInteractWithQuestGiver(plunger) << " canReward=" <<
        player.CanRewardQuest(quest, false) << " rewardSpell=" << quest->RewardSpell << " area=" << area << '\n';
    Reward(player, *plunger, Explosives);
    Advance(player, 1000);
    Require(player.GetQuestRewardStatus(Explosives), "The original plunger refused the completed arming quest");
    Require(player.HasAura(SeeCaveIn), "The plunger reward did not publish the cave-in spell");
    Accept(player, *plunger, Deed);
    Require(player.GetQuestStatus(Deed) == QUEST_STATUS_COMPLETE, "The actual plunger did not offer The Deed Is Done");
    Advance(player, 1000);
    Require(!MineObject(map, CaveIn, 102128), "The public cave blockage survived alongside the private one");
    auto block = player.FindNearestGameObject(CaveIn, 85.0f);
    Require(block && block->HasQuestObjectScope() && block->CanTargetQuestObject(&player), "The accepted report did not publish its actual private cave-in");
    LootPlayer visitor(KeepSession(map, "Frazzlecraz unaffected visitor"), map, 2518302, player.GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    Require(!block->CanTargetQuestObject(&visitor), "The cave-in is visible to an irrelevant visitor");
    bool ownerHit = false;
    for (float height : {0.5f, 1.5f, 2.5f})
    {
        float const x = block->GetPositionX();
        float const y = block->GetPositionY();
        float const z = block->GetPositionZ() + height;
        for (auto offset : {std::pair{8.0f,0.0f}, std::pair{0.0f,8.0f}})
        {
            DynamicTreeCallback contact;
            float rx, ry, rz;
            bool hit = map.getObjectHitPos(player.GetPhases(), true, x-offset.first, y-offset.second, z,
                x+offset.first, y+offset.second, z, rx, ry, rz, 0.0f, &contact, &player);
            if (!hit || contact.go != block)
                continue;
            ownerHit = true;
            DynamicTreeCallback otherContact;
            map.getObjectHitPos(visitor.GetPhases(), true, x-offset.first, y-offset.second, z,
                x+offset.first, y+offset.second, z, rx, ry, rz, 0.0f, &otherContact, &visitor);
            Require(otherContact.go != block, "The private cave-in obstructed another player");
        }
    }
    Require(ownerHit, "The actual cave-in mesh did not obstruct its owner");
    auto oldBlock = block->GetGUID();
    auto oldScope = block->GetQuestObjectScope().lock();
    abandon.Entry = player.FindQuestSlot(Deed);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 1000);
    Require(oldScope->Cancelled && !map.GetGameObject(oldBlock), "Abandoning the report left the cave-in and its collision in the world");
    player.RemoveAurasDueToSpell(SeeCaveIn);
    Accept(player, *plunger, Deed);
    Advance(player, 1000);
    block = player.FindNearestGameObject(CaveIn, 85.0f);
    Require(block && block->GetGUID() != oldBlock && block->CanTargetQuestObject(&player) && player.HasAura(SeeCaveIn),
        "The report could not republish its own cave-in after a fresh acceptance");
    auto finalBlock = block->GetGUID();
    Move(player, general->GetPosition());
    Reward(player, *general, Miners);
    Reward(player, *general, Deed);
    Advance(player, 1000);
    Require(player.GetQuestRewardStatus(Miners) && player.GetQuestRewardStatus(Deed) && !map.GetGameObject(finalBlock),
        "General Twinbraid did not accept both real quests or retained the private cave-in");
    Accept(player, *general, Reinforcements);
    Require(player.GetQuestStatus(Reinforcements) == QUEST_STATUS_COMPLETE, "The real Theramore lead was not offered");
    auto vimes = Spawn(map, 4944, 93071);
    Move(player, vimes->GetPosition());
    Reward(player, *vimes, Reinforcements);
    Require(player.GetQuestRewardStatus(Reinforcements), "The original Theramore captain did not receive the lead");
    std::cout << "PASS ten actual miner deaths with pet owner credit, six distinct charges, scoped cave-in, plunger and Theramore handoff\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckMine);
}
