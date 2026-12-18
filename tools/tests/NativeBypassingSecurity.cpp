#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BypassingSecurity.h"
#include <fstream>

void AddSC_bypassing_security();

namespace
{
using namespace BypassingSecurity;
constexpr uint32 Previous = 36435;
constexpr uint32 DiscoverScribe = 36457;
constexpr uint32 Follow = 36475;
constexpr uint32 IronWolf = 33010;
constexpr uint32 Card = 116063;
constexpr uint32 Disguise = 170755;
constexpr uint32 ScribeCredit = 85486;
constexpr uint32 Raleigh = 85439;
constexpr uint64 RaleighSpawn = 336482;
constexpr uint32 Gromgar = 6779;

void LoadSecurity()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=336482",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(33010,36435,36457,36475)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(36457,36475)",
        "ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)",
        "CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(170755,170839)",
        "ALTER TABLE spell_area ADD PRIMARY KEY(spell,area,quest_start,aura_spell,racemask,classmask,active_event,gender)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36457,36475)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(36457,36475)"})
        WorldDatabase.DirectExecute(statement);
    auto* path = std::getenv("LEGION_BYPASSING_SECURITY_UPDATE");
    Require(path, "Missing staged Bypassing Security update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Bypassing Security update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(33010,36435,36457,36475)");
    LoadBarrensQuests(query.c_str(), 4);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(addons && addons->GetRowCount() == 4, "Missing original inscription quest addons");
    do
    {
        auto* row = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(row);
        for (auto const& objective : quest->GetObjectives())
        {
            if (objective.Type == QUEST_OBJECTIVE_MONSTER)
                quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
            if (objective.Type == QUEST_OBJECTIVE_ITEM)
                quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        }
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_bypassing_security();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, MasterScribeSpawn + 1);
    sObjectMgr->LoadCreatures();
}

Creature& FindScribe(Map& map, uint32 entry, uint64 spawn)
{
    auto* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "The original scribe location is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(creature && creature->IsAlive(), "The real scribe did not load");
    return *creature;
}

void UseCard(LootPlayer& player, uint64 cast)
{
    auto* item = player.GetItemByEntry(Card);
    Require(item && item->IsInWorld(), "Raleigh did not issue the original quest card");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Disguise;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Disguise, cast, SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 400);
}

void MoveScribeVisitor(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void PrepareScribeVisitor(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetRewardedQuest(Previous);
}

void TestSecurity()
{
    LoadSecurity();
    Map map(MapId, DiscoverScribe, 0, DIFFICULTY_NONE);
    auto& apprentice = FindScribe(map, Raleigh, RaleighSpawn);
    auto& master = FindScribe(map, MasterScribe, MasterScribeSpawn);
    LootPlayer horde(KeepSession(map, "Horde scribe"), map, 3645701, apprentice.GetPosition());
    LootPlayer ally(KeepSession(map, "Alliance scribe"), map, 3645702, apprentice.GetPosition());
    PrepareScribeVisitor(horde, RACE_ORC);
    PrepareScribeVisitor(ally, RACE_HUMAN);
    auto* quest = sQuestDataStore->GetQuestTemplate(DiscoverScribe);
    Require(!horde.CanTakeQuest(quest, false), "A visitor without inscription could take the inscription quest");
    horde.SetSkill(SKILL_INSCRIPTION, 1, 1, 75);
    ally.SetSkill(SKILL_INSCRIPTION, 1, 1, 75);
    Require(!ally.CanTakeQuest(quest, false), "The Horde route was offered to the Alliance");
    Accept(horde, apprentice, DiscoverScribe);
    Require(horde.GetQuestStatus(DiscoverScribe) == QUEST_STATUS_INCOMPLETE &&
        horde.HasItemCount(Card, 1, false), "The apprentice did not start the quest and provide the disguise");
    UseCard(horde, 1);
    Require(!horde.HasAura(Disguise), "The quest disguise worked outside Grom'gar");
    Speak(horde, master);
    Require(!horde.GetQuestObjectiveData(DiscoverScribe, ScribeCredit), "A remote interaction found the scribe");

    Position const cageDoor = master.GetPosition().GetPositionWithOffset(Position(0.f, 2.4f, 0.f));
    MoveScribeVisitor(horde, cageDoor);
    MoveScribeVisitor(ally, cageDoor);
    Require(horde.GetAreaId() == Gromgar && ally.GetAreaId() == Gromgar &&
        !master.AI()->CanBeVisibleFor(&ally), "The cage is outside its original area or visible to an uninvolved player");
    horde.SetQuestStatus(IronWolf, QUEST_STATUS_INCOMPLETE);
    Require(!master.AI()->CanBeVisibleFor(&horde), "Nicholaus appeared in the Iron Wolf quest phase");
    Speak(horde, master);
    Require(!horde.GetQuestObjectiveData(DiscoverScribe, ScribeCredit), "The hidden scribe granted credit");
    horde.RemoveActiveQuest(IronWolf);
    Require(master.AI()->CanBeVisibleFor(&horde), "Nicholaus was missing after leaving the conflicting phase");
    UseCard(horde, 2);
    Require(horde.HasAura(Disguise), "The real Prestige Card did not apply the native disguise in Grom'gar");
    std::cout << "SITE before gossip status=" << horde.GetQuestStatus(DiscoverScribe) <<
        " credit=" << horde.GetQuestObjectiveData(DiscoverScribe, ScribeCredit) <<
        " canSee=" << horde.canSeeOrDetect(&master) << " distance=" << horde.GetExactDist(master.GetPosition()) <<
        " hostile=" << master.IsHostileTo(&horde) << " npcflags=" << master.GetUInt32Value(UNIT_FIELD_NPC_FLAGS) <<
        " interact=" << bool(horde.GetNPCIfCanInteractWith(master.GetGUID(), UNIT_NPC_FLAG_QUESTGIVER)) <<
        " area=" << horde.GetAreaId() << " script=" << master.GetScriptId() << '\n';
    Speak(horde, master);
    Speak(horde, master);
    std::cout << "SITE after gossip status=" << horde.GetQuestStatus(DiscoverScribe) <<
        " credit=" << horde.GetQuestObjectiveData(DiscoverScribe, ScribeCredit) << " aura=" << horde.HasAura(Disguise) << '\n';
    Require(horde.GetQuestStatus(DiscoverScribe) == QUEST_STATUS_COMPLETE &&
        horde.GetQuestObjectiveData(DiscoverScribe, ScribeCredit) == 1, "The actual scribe did not grant exactly one discovery");
    auto const money = horde.GetMoney();
    Reward(horde, master, DiscoverScribe);
    Require(horde.GetQuestRewardStatus(DiscoverScribe) && horde.GetMoney() > money, "Nicholaus did not grant the real Bypassing Security reward");
    auto const paid = horde.GetMoney();
    Reward(horde, master, DiscoverScribe);
    Require(horde.GetMoney() == paid, "Nicholaus paid the same reward twice");
    Accept(horde, master, Follow);
    Require(horde.IsActiveQuest(Follow) && horde.HasItemCount(Card, 1, false), "Nicholaus did not start Stealing the Declaration with its card");

    horde.GetSession()->SetPlayer(nullptr);
    ally.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original item and native disguise, scoped discovery and reward, Horde profession admission, phase suppression and continuation\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestSecurity, false); }
