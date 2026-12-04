#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "TemporarySummon.h"

void AddSC_warden_prison();

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Ward = 7872, QuestId = 38689, Fragment = 89297, Bar = 133508;
constexpr uint64 Altruis = 366528, Shocktrooper = 366360, Felstalker = 366361, GuardianEnemy = 366363, LastEnemy = 366362;

struct FelPet : LootPet
{
    FelPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetPhaseId(owner.GetPhases(), false);
        setFaction(owner.getFaction());
    }
};

void LoadFelInfusion(bool baseline)
{
    LoadBarrensQuests(
#include "NativeWardensFelInfusion.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(366360,366361,366362,366363,366528)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=38689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=133508 AND area=7814 AND quest_start=38689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=133508");
    if (baseline)
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end=38689,quest_end_status=64,classmask=0 WHERE spell=133508");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_warden_prison();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    Require(sObjectMgr->LoadTrinityStrings(), "The original Altruis offer strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN(92776,92782)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original demons did not load corpse loot");
    loot = original;
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.0f);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Prison,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Prison,{}}});
}

Creature& Actor(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->zoneId == Zone, "An original Vault of the Wardens placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, placement->id, spawn));
    Require(actor && actor->IsAlive(), "An original Fel Infusion actor did not publish");
    return *actor;
}

int32 Progress(Player const& player)
{
    return player.GetQuestObjectiveData(QuestId, Fragment);
}

void CheckFelInfusion()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeWardensFelInfusion.Baseline", false);
    LoadFelInfusion(baseline);
    for (uint8 race : {RACE_NIGHTELF, RACE_BLOODELF})
    {
        Map map(Prison, 386890 + race, 0, DIFFICULTY_NONE);
        auto& altruis = Actor(map, Altruis);
        LootPlayer player(KeepSession(map, "Fel Infusion participant"), map, 998, altruis.GetPosition());
        LootPlayer ally(KeepSession(map, "Fel Infusion group"), map, 999, altruis.GetPosition());
        LootPlayer observer(KeepSession(map, "Fel Infusion bystander"), map, 1000, altruis.GetPosition());
        for (auto visitor : {&player, &ally, &observer})
        {
            visitor->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
            PrepareVisitor(*visitor, race);
            visitor->SetLevel(98);
            visitor->SetPhaseId(altruis.GetPhases(), false);
            visitor->UpdateZone(Zone, Ward);
            Require(!visitor->HasAura(Bar), "Fel Energy was displayed before the quest");
            visitor->SetRewardedQuest(38672);
            Accept(*visitor, altruis, QuestId);
            Require(visitor->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Altruis did not offer the original Fel Infusion");
            visitor->UpdateArea(Ward);
            Require(visitor->HasAura(Bar) == !baseline, "The area loader did not reproduce the expected Fel Energy bar state");
        }
        if (baseline)
            continue;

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
        auto groupRegistration = std::unique_ptr<LootPlayer, decltype(detach)>(&player, detach);
        auto kill = [&](uint64 spawn)
        {
            auto& target = Actor(map, spawn);
            for (auto visitor : {&player, &ally, &observer})
            {
                Move(*visitor, target.GetPosition());
                visitor->SetPhaseId(target.GetPhases(), false);
            }
            Require(player.IsAtGroupRewardDistance(&target) && target.InSamePhase(&player) && target.AI(), "The real demon was outside the player's phase or kill radius");
            int32 const previous = Progress(player), partnerPrevious = Progress(ally);
            if (spawn == Felstalker)
            {
                FelPet wolf(player, map);
                wolf.DealDamage(&target, std::max(target.GetHealth(), target.GetHealth(&wolf)));
            }
            else if (spawn == GuardianEnemy)
            {
                auto guardian = map.SummonCreature(299, player.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 10000, &player);
                Require(guardian && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The native spell guardian had no player owner");
                guardian->setFaction(player.getFaction());
                guardian->DealDamage(&target, std::max(target.GetHealth(), target.GetHealth(guardian)));
                guardian->UnSummon();
            }
            else
                player.DealDamage(&target, std::max(target.GetHealth(), target.GetHealth(&player)));
            Advance(player, 150);
            Advance(ally, 150);
            Advance(observer, 150);
            std::cout << "Fel Infusion death " << spawn << " zone=" << target.GetZoneId() << " script="
                << sObjectMgr->GetScriptName(target.GetScriptId()) << " progress=" << previous << ':' << Progress(player)
                << " group=" << partnerPrevious << ':' << Progress(ally) << " outsider=" << Progress(observer) << '\n';
            Require(!target.IsAlive() && Progress(player) > previous && Progress(player) <= previous + 10 &&
                Progress(ally) > partnerPrevious && Progress(ally) <= partnerPrevious + 10 && !Progress(observer),
                "A native death lost owner/group credit or awarded it to the unengaged observer");
            auto const credited = Progress(player), partnerCredited = Progress(ally);
            player.DealDamage(&target, 1);
            Advance(player, 150);
            Require(Progress(player) == credited && Progress(ally) == partnerCredited &&
                player.GetPower(POWER_ALTERNATE) == credited && ally.GetPower(POWER_ALTERNATE) == partnerCredited,
                "The displayed Fel Energy did not match credited quest progress");
        };
        kill(Shocktrooper);
        kill(Felstalker);
        kill(GuardianEnemy);
        auto previous = Progress(player);
        player.UpdateZone(14, 14);
        Require(!player.HasAura(Bar) && player.GetPower(POWER_ALTERNATE) == 0, "Fel Energy remained after leaving the Vault area");
        player.UpdateZone(Zone, Ward);
        Require(player.HasAura(Bar) && player.GetPower(POWER_ALTERNATE) == previous && Progress(player) == previous,
            "Native aura re-entry did not restore earned Fel Energy");
        auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
        player.SetQuestObjectiveData(quest, &quest->GetObjectives().front(), 99);
        player.UpdateZone(14, 14);
        player.UpdateZone(Zone, Ward);
        kill(LastEnemy);
        Require(Progress(player) == 100 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
            "The last real kill did not finish Fel Infusion at 100");
        Move(player, altruis.GetPosition());
        player.SetPhaseId(altruis.GetPhases(), false);
        Reward(player, altruis, QuestId);
        player.UpdateArea(Ward);
        Require(player.GetQuestRewardStatus(QuestId) && !player.HasAura(Bar) && !player.GetPower(POWER_ALTERNATE),
            "Altruis did not reward the quest or the original reward failed to remove the bar");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: contradictory quest masks suppress the native Fel Energy bar\n" :
        "PASS native Fel Infusion: both Demon Hunter races, player and pet kills, eligible group, re-entry and reward\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFelInfusion, false);
}
