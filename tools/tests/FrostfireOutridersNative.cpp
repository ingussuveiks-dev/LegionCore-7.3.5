#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "CreatureTextMgr.h"
#include "QuestPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Draenor = 1116, Frostfire = 6720, Hill = 6817, Parting = 33125, GuttraQuest = 33132;
constexpr uint32 Urukag = 72976, Snowpaw = 73571, Guttra = 72967;
constexpr uint32 UrukagSpawn = 25310573, SnowpawSpawn = 25310574, GuttraSpawn = 334327;
constexpr std::array<std::pair<uint32, uint32>, 3> Fallen{{{72959,334427},{73467,334409},{73466,334434}}};

struct OutriderPet : LootPet
{
    OutriderPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadOutriders(bool fixed)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33125,33132,33148,33264,33943)");
    ShadowWorldTable("quest_template_addon", "ID IN(33125,33132,33148,33264,33943)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33125,33132,33148,33264,33943)");
    ShadowWorldTable("creature_queststarter", "quest IN(33125,33132,33148,33264,33943)");
    ShadowWorldTable("creature_questender", "quest IN(33125,33132,33148,33264,33943)");
    ShadowWorldTable("creature_template", "entry IN(72976,73571,72967,72959,73467,73466,299)");
    ShadowWorldTable("creature", "guid IN(25310573,25310574,334327,334427,334409,334434)");
    ShadowWorldTable("creature_addon", "guid IN(25310573,334327,334427,334409,334434)");
    ShadowWorldTable("creature_text", "CreatureID=72976");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid IN(-25310573,-334427,-334409,-334434)");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=18 AND SourceGroup IN(72959,73467,73466)) OR "
        "(SourceTypeOrReferenceId=22 AND SourceId=0 AND SourceEntry IN(-25310573,-334427,-334409,-334434))");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry IN(72959,73467,73466)");
    if (fixed)
    {
        std::string const file = sConfigMgr->GetStringDefault("FrostfireOutriders.Migration", "");
        ApplyMigration(file);
        ApplyMigration(file);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "FrostfireOutriders.inc"
        , 5);
    auto next = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE NextQuestID<>0");
    while (next)
    {
        Field* row = next->Fetch();
        int32 const target = row[1].GetInt32();
        if (auto* definition = sQuestDataStore->GetQuestTemplate(abs(target)))
        {
            int32 const source = row[0].GetInt32();
            const_cast<Quest*>(definition)->prevQuests.push_back(target < 0 ? -source : source);
        }
        if (!next->NextRow())
            break;
    }
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, SnowpawSpawn + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (!fixed)
        return;
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadCreatureAddons();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    auto& lootName = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = lootName;
    lootName += " WHERE Entry=72967";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootName = original;
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor,{}}});
}

Creature* Actor(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    if (!placement)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, entry, spawn));
}

void Accept(LootPlayer& player, Creature& npc, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = npc.GetGUID();
    request.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
    Advance(player, 400);
}

void Reward(LootPlayer& player, Creature& npc, uint32 quest)
{
    player.UpdatePosition(npc.GetPosition(), true);
    WorldPackets::Quest::QuestGiverChooseReward request{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    request.QuestGiverGUID = npc.GetGUID();
    request.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(request);
    Advance(player, 200);
}

void Click(LootPlayer& player, Creature& npc)
{
    WorldPackets::Spells::SpellClick request{WorldPacket(CMSG_SPELL_CLICK)};
    request.SpellClickUnitGuid = npc.GetGUID();
    player.GetSession()->HandleSpellClick(request);
    Advance(player, 1600);
    npc.Update(100);
}

void CheckRoute(uint8 race, bool petKill)
{
    Map map(Draenor, 331250 + race, 0, DIFFICULTY_NONE);
    auto* giver = Actor(map, Urukag, UrukagSpawn);
    auto* wolf = Actor(map, Snowpaw, SnowpawSpawn);
    auto* enemy = Actor(map, Guttra, GuttraSpawn);
    Require(giver && wolf && enemy && giver->GetZoneId() == Frostfire && giver->GetAreaId() == Hill &&
        giver->getStandState() == UNIT_STAND_STATE_SIT && giver->GetExactDist(wolf) < 3.f, "The original Urukag and Snowpaw could not load at the marker");
    Require(giver->hasQuest(Parting) && giver->hasQuest(GuttraQuest) && !giver->hasQuest(33264) &&
        !giver->hasQuest(33943) && giver->hasInvolvedQuest(Parting) && giver->hasInvolvedQuest(GuttraQuest),
        "Urukag has the wrong released offers");
    Group group;
    LootPlayer player(KeepSession(map, "Grimfrost Hill outrider visitor"), map, 331250 + race, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(91);
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Parting), false) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(GuttraQuest), false), "The two Grimfrost Hill quests are not available in parallel");
    LootPlayer alliance(KeepSession(map, "Grimfrost Hill Alliance visitor"), map, 33125001 + race, giver->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(91);
    Require(!alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Parting), false) &&
        !alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(GuttraQuest), false), "The Horde-only offers leaked to an Alliance visitor");
    Accept(player, *giver, petKill ? GuttraQuest : Parting);
    Accept(player, *giver, petKill ? Parting : GuttraQuest);
    Require(player.IsActiveQuest(Parting) && player.IsActiveQuest(GuttraQuest), "Urukag did not accept both quests");
    LootPlayer member(KeepSession(map, "Grimfrost Hill party member"), map, 33125011 + race, giver->GetPosition());
    PrepareVisitor(member, RACE_TAUREN);
    member.SetLevel(91);
    Accept(member, *giver, Parting);
    Accept(member, *giver, GuttraQuest);
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(331250 + race, 0);
    for (auto* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto* farewell = static_cast<SmartAI*>(giver->AI())->GetScript();
    for (auto [entry, guid] : Fallen)
    {
        auto* body = Actor(map, entry, guid);
        Require(body && body->getStandState() == UNIT_STAND_STATE_DEAD, "A required Outrider did not load at the correct body pose");
        Click(player, *body);
        Require(player.GetQuestObjectiveData(Parting, entry) == 0, "A distant body was credited");
        player.UpdatePosition(body->GetPosition(), true);
        member.UpdatePosition(body->GetPosition(), true);
        Click(player, *body);
        Advance(member, 200);
        Require(player.GetQuestObjectiveData(Parting, entry) == 1 && member.GetQuestObjectiveData(Parting, entry) == 1,
            "The actual Burn Frostwolf Bodies spell did not credit its nearby eligible party");
        Click(player, *body);
        Require(player.GetQuestObjectiveData(Parting, entry) == 1 && player.GetQuestObjectiveData(GuttraQuest, Guttra) == 0,
            "The same body could credit twice or credit Guttra");
    }
    Require(player.GetQuestStatus(Parting) == QUEST_STATUS_COMPLETE, "Burning the original bodies did not complete A Proper Parting");
    player.UpdatePosition(enemy->GetPosition(), true);
    member.UpdatePosition(enemy->GetPosition(), true);
    OutriderPet pet(player, map);
    Unit& killer = petKill ? static_cast<Unit&>(pet) : player;
    killer.DealDamage(enemy, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Advance(player, 400);
    Advance(member, 400);
    player.SetGroup(nullptr);
    member.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Require(!enemy->IsAlive() && player.GetQuestStatus(GuttraQuest) == QUEST_STATUS_COMPLETE &&
        member.GetQuestStatus(GuttraQuest) == QUEST_STATUS_COMPLETE, "Guttra's real death did not credit the eligible party");
    Reward(player, *giver, petKill ? GuttraQuest : Parting);
    Require(!farewell->GetLastInvoker(), "Urukag said farewell before both quests were rewarded");
    Reward(player, *giver, petKill ? Parting : GuttraQuest);
    Require(player.GetQuestRewardStatus(Parting) && player.GetQuestRewardStatus(GuttraQuest), "Urukag did not reward both completed quests");
    Require(farewell->GetLastInvoker() == &player, "Urukag did not send the farewell to the player turning in both quests");
    std::cout << "PASS Grimfrost Hill race " << unsigned(race) << ": both offers, three native body clicks, " <<
        (petKill ? "pet" : "player") << " Guttra credit and both turn-in orders\n";
}

void CheckOutriders()
{
    bool const fixed = !sConfigMgr->GetStringDefault("FrostfireOutriders.Migration", "").empty();
    LoadOutriders(fixed);
    if (!fixed)
    {
        Require(!sObjectMgr->GetCreatureData(UrukagSpawn) && !sQuestDataStore->GetQuestTemplate(Parting)->prevQuests.empty() &&
            !sQuestDataStore->GetQuestTemplate(GuttraQuest)->prevQuests.empty(), "Original absent giver and obsolete linear requirements not reproduced");
        std::cout << "BASELINE original missing Urukag and both obsolete quest prerequisites\n";
        return;
    }
    CheckRoute(RACE_ORC, false);
    CheckRoute(RACE_TROLL, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOutriders, false); }
