#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Group.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_krasarang_wilds();

struct BugOffKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(BugOffKillQueue);
};
template struct FixtureAccess<BugOffKillQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 Pandaria = 870, Dig = 6371;
constexpr uint32 QuestId = 32236, Giver = 67554, GiverSpawn = 372228;
constexpr uint32 ItemId = 93026, Spray = 135224, SummonShard = 135226;
constexpr uint32 Spider = 67759, SprayCredit = 67641, Shard = 68653;
constexpr std::array<uint32, 5> SpiderSpawns{204145, 204149, 204151, 204168, 204672};

class ShardTestPet : public LootPet
{
public:
    ShardTestPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

class DigParty : public Group
{
public:
    DigParty(LootPlayer& player, LootPlayer& partner) : Members{&player, &partner}
    {
        for (auto* member : Members)
        {
            MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            member->SetGroup(this, 0);
        }
    }

    ~DigParty()
    {
        for (auto* member : Members)
            member->SetGroup(nullptr);
    }

private:
    std::array<LootPlayer*, 2> Members;
};

void LoadBugOff(bool baseline)
{
    LoadBarrensQuests(
#include "NativeBugOffQuest.inc"
        , 1);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=32236");
    Require(addon && quest && quest->IsDaily() && quest->GetObjectives().size() == 2, "Missing native daily quest data");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE id IN (67554,67759,67741)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=32236");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=32236");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=135224");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=135224");
    if (baseline)
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE ScriptName='spell_krasarang_bug_off_sprayer'");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_krasarang_wilds();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 502);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, GiverSpawn);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature& Load(Map& map, uint32 entry, uint32 guid)
{
    auto const* spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == Pandaria && spawn->areaId == Dig, "Missing original dig placement");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, entry, guid));
    Require(actor && actor->IsAlive(), "The original dig actor did not publish");
    return *actor;
}

void Ready(LootPlayer& player, uint8 race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.SetLevel(90);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetReputationMgr().LoadFromDB({});
    player.GetMotionMaster()->Initialize();
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    Require(area == Dig, "The player must begin at Oregrind's Dig");
    player.UpdateZone(zone, area);
}

void UseSprayer(LootPlayer& player, Creature const& target)
{
    auto* item = player.GetItemByEntry(ItemId);
    Require(item, "Quest acceptance must supply the actual sprayer");
    auto const* spell = sSpellMgr->GetSpellInfo(Spray);
    player.RemoveSpellCooldown(Spray);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Spray;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 elapsed = 0; elapsed < 6000; elapsed += 100)
        player.Unit::Update(100);
}

void FaceSpider(LootPlayer& player, Creature const& target)
{
    Move(player, Position(target.GetPositionX() - 1.0f, target.GetPositionY(), target.GetPositionZ(), 0.0f));
}

void CheckBugOff()
{
    bool const baseline = std::getenv("BUG_OFF_BASELINE") != nullptr;
    LoadBugOff(baseline);
    Map map(Pandaria, 322, 0, DIFFICULTY_NONE);
    auto& bixy = Load(map, Giver, GiverSpawn);
    LootPlayer horde(KeepSession(map, "Bug Off Horde"), map, 500, bixy.GetPosition());
    LootPlayer alliance(KeepSession(map, "Bug Off Alliance"), map, 501, bixy.GetPosition());
    LootPlayer partner(KeepSession(map, "Bug Off partner"), map, 502, bixy.GetPosition());
    Ready(horde, RACE_ORC);
    Ready(alliance, RACE_HUMAN);
    Ready(partner, RACE_ORC);
    Accept(alliance, bixy, QuestId);
    Require(!alliance.IsActiveQuest(QuestId) && !alliance.GetItemByEntry(ItemId), "Alliance accepted the Horde daily");
    Accept(horde, bixy, QuestId);
    Require(horde.IsActiveQuest(QuestId) && horde.GetItemByEntry(ItemId), "Bixy did not give the daily and sprayer");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(QuestId);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!horde.IsActiveQuest(QuestId) && !horde.GetItemByEntry(ItemId), "Abandoning left the daily or its item behind");
    Accept(horde, bixy, QuestId);
    Accept(partner, bixy, QuestId);
    Require(horde.IsActiveQuest(QuestId) && partner.IsActiveQuest(QuestId), "Both Horde players must be eligible");
    DigParty party(horde, partner);

    auto& first = Load(map, Spider, SpiderSpawns.front());
    UseSprayer(horde, first);
    Require(first.IsAlive() && !horde.GetQuestObjectiveData(QuestId, SprayCredit), "Distant use changed the quest");
    FaceSpider(horde, first);
    auto cast = horde.CastSpell(&first, Spray, false);
    if (!baseline)
        Require(cast == SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW && first.IsAlive(), "A cast without the actual item applied the spray");
    else
        horde.CastStop();
    UseSprayer(horde, first);
    if (baseline)
    {
        Require(first.IsAlive() && !horde.GetQuestObjectiveData(QuestId, SprayCredit) && first.GetSummonList(Shard)->empty(),
            "The expected broken baseline did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native item dummy alone gave neither progress nor spawned shards\n";
        return;
    }

    uint32 sprayed = 0;
    uint32 kills = 0;
    for (uint32 guid : SpiderSpawns)
    {
        auto* spider = &first;
        if (guid != SpiderSpawns.front())
        {
            spider = &Load(map, Spider, guid);
            FaceSpider(horde, *spider);
            UseSprayer(horde, *spider);
        }
        ++sprayed;
        Require(spider->IsDespawn() && horde.GetQuestObjectiveData(QuestId, SprayCredit) == sprayed,
            "A native spray did not consume the actual spider and grant one credit");
        GuidList const shards = *spider->GetSummonList(Shard);
        Require(shards.size() == 3, "One spray did not publish three native Shale Shards");
        if (sprayed == 1)
        {
            UseSprayer(horde, *spider);
            Require(horde.GetQuestObjectiveData(QuestId, SprayCredit) == 1 && spider->GetSummonList(Shard)->size() == 3,
                "A second cast on the consumed spider duplicated the rewards");
        }
        for (auto const& guid : shards)
        {
            auto* target = map.GetCreature(guid);
            Require(target && horde.IsValidAttackTarget(target) && target->GetAreaId() == Dig && target->GetMaxHealth() > 1,
                "A summoned Shale Shard is not a real attackable dig creature");
            if (kills == 12)
                continue;
            Move(horde, target->GetPosition());
            if (!kills)
            {
                Move(partner, target->GetPosition());
                ShardTestPet pet(horde, map);
                Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &horde, "Missing test pet owner");
                pet.DealDamage(target, 1000000000);
            }
            else
                horde.DealDamage(target, 1000000000);
            (horde.*Access(BugOffKillQueue{})).Update(300);
            (partner.*Access(BugOffKillQueue{})).Update(300);
            Require(!target->IsAlive() && horde.GetQuestObjectiveData(QuestId, Shard) == ++kills,
                "A real Shale Shard death did not give one credit to the player or pet owner");
            if (kills == 1)
            {
                Require(partner.GetQuestObjectiveData(QuestId, Shard) == 1 && !partner.GetQuestObjectiveData(QuestId, SprayCredit),
                    "Nearby group members must share the death credit but not the spray interaction");
                Move(partner, bixy.GetPosition());
            }
        }
    }
    Require(horde.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && kills == 12 && sprayed == 5,
        "Both original counters must complete before turn-in");
    Move(horde, bixy.GetPosition());
    Reward(horde, bixy, QuestId);
    Require(horde.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE && horde.GetQuestStatus(QuestId) == QUEST_STATUS_REWARDED &&
        !horde.GetItemByEntry(ItemId), "The daily did not reward at Bixy and consume its provided item");
    Accept(horde, bixy, QuestId);
    Require(!horde.IsActiveQuest(QuestId), "Bixy offered an already rewarded daily again before reset");
    std::cout << "PASS Bixy offers the sprayer, five native item casts spawn three shards each, twelve deaths and one turn-in\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBugOff, false); }
