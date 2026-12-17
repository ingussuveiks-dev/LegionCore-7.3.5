#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Config.h"
#include "GossipData.h"
#include "QuestObjectScope.h"
#include "ScriptsData.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_krasarang_wilds();

namespace
{
constexpr uint32 MapId = 870, AllianceQuest = 30359, HordeQuest = 30174, Boss = 58380, Credit = 58224, Guardian = 58645;

struct KorjaPet : LootPet
{
    KorjaPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

Creature* Actor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    if (!spawn || spawn->id != entry || spawn->mapid != MapId)
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
}

Creature* OwnSummon(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            return actor;
    return nullptr;
}

void Open(LootPlayer& player, Creature& captive)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = captive.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(LootPlayer& player, Creature& captive)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = captive.GetGUID();
    select.GossipID = captive.GetEntry();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Start(LootPlayer& player, Creature& captive)
{
    Move(player, captive.GetPosition());
    player.UpdateZone(6134, 6015);
    Open(player, captive);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == captive.GetEntry() && menu.GetItem(0), "The original captive did not offer to be released");
    Select(player, captive);
}

void Advance(Creature& boss, uint32 elapsed)
{
    for (uint32 i = 0; i < elapsed; i += 100)
        boss.Update(100);
}

void CheckKorja()
{
    sWorld->setFloatConfig(CONFIG_THREAT_RADIUS, sConfigMgr->GetFloatDefault("ThreatRadius", 60.0f));
    sWorld->setRate(RATE_CREATURE_AGGRO, sConfigMgr->GetFloatDefault("Rate.Creature.Aggro", 1.0f));
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30354,30164,30359,30174,30445,30241)");
    LoadBarrensQuests(sql.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
        "(14620016,14620017,251971,260331,204446,204468,204450,204457)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (30359,30174,30445,30241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN (30359,30174,30445,30241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(14620016,19122)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(58833,58205)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(58833,58205)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=111242 OR ScriptName LIKE 'spell_krasarang%'");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "SourceTypeOrReferenceId=13 AND SourceEntry=111242 OR SourceTypeOrReferenceId=15 AND SourceGroup IN(58833,58205) "
        "OR SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(30359,30174,30445,30241)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sObjectMgr->LoadNPCText();
    if (!baseline)
        AddSC_krasarang_wilds();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SwapScriptContext(true);
    if (!baseline)
        sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146900000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
    {
        sGossipDataStore->LoadGossipMenu();
        sGossipDataStore->LoadGossipMenuItems();
    }
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto map = std::make_unique<Map>(MapId, 320, 0, DIFFICULTY_NONE);
    auto vaeldrin = Actor(*map, 58745, 260331);
    auto dezco = Actor(*map, 58607, 251971);
    Require(vaeldrin && dezco, "The original base camp questgivers were absent");
    LootPlayer alliance(KeepSession(*map, "Korja Alliance"), *map, 81, vaeldrin->GetPosition());
    LootPlayer horde(KeepSession(*map, "Korja Horde"), *map, 82, dezco->GetPosition());
    LootPlayer visitor(KeepSession(*map, "Korja bystander"), *map, 83, vaeldrin->GetPosition());
    LootPlayer distant(KeepSession(*map, "Korja distant"), *map, 84, vaeldrin->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(visitor, RACE_HUMAN);
    PrepareVisitor(distant, RACE_HUMAN);
    for (auto player : {&alliance,&horde,&visitor,&distant})
        player->SetLevel(90);
    Accept(alliance, *vaeldrin, AllianceQuest);
    Accept(horde, *dezco, HordeQuest);
    Require(alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_NONE && horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_NONE,
        "A faction offer skipped its original prerequisite");
    const_cast<RewardedQuestSet&>(alliance.getRewardedQuests()).insert(30354);
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(30164);
    Accept(alliance, *vaeldrin, AllianceQuest);
    Accept(horde, *dezco, HordeQuest);
    Require(alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_INCOMPLETE && horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_INCOMPLETE,
        "An original faction offer could not be accepted");

    auto lyalia = Actor(*map, 58833, 14620016);
    auto kor = Actor(*map, 58205, 14620017);
    if (baseline)
    {
        Require(!lyalia && !kor && !OwnSummon(alliance, Boss), "The missing captive encounter was already present");
        std::cout << "EXPECTED COUNTERFACTUAL: both quests accepted, captives and Brojai encounter absent\n";
        return;
    }

    Require(lyalia && kor, "Both original captive roles need to publish");
    Move(visitor, lyalia->GetPosition());
    visitor.UpdateZone(6134, 6015);
    Open(visitor, *lyalia);
    Select(visitor, *lyalia);
    Require(!visitor.canSeeOrDetect(lyalia) && !OwnSummon(visitor, Boss), "An ineligible visitor started the ambush");
    Move(alliance, kor->GetPosition());
    alliance.UpdateZone(6134, 6015);
    Open(alliance, *kor);
    Select(alliance, *kor);
    Require(!OwnSummon(alliance, Boss), "The wrong faction captive started the ambush");
    Start(alliance, *lyalia);
    auto first = OwnSummon(alliance, Boss);
    Require(first && first->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 110553 && !visitor.canSeeOrDetect(first),
        "The genuine Brojai actor was missing or visible to an outsider");
    Select(alliance, *lyalia);
    Require(OwnSummon(alliance, Boss) == first && alliance.GetSummonList(Boss)->size() == 1, "The gossip selection duplicated Brojai");

    Start(horde, *kor);
    auto stale = OwnSummon(horde, Boss);
    Require(stale && stale != first && !horde.canSeeOrDetect(first), "One participant blocked or saw another attempt");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(HordeQuest);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!OwnSummon(horde, Boss), "Abandoning left an active encounter");
    Move(horde, dezco->GetPosition());
    Accept(horde, *dezco, HordeQuest);
    Start(horde, *kor);
    auto second = OwnSummon(horde, Boss);
    Require(second && second != stale, "The new Horde attempt inherited an old actor");

    uint64 firstHealth = first->GetHealth();
    alliance.DealDamage(first, uint32(firstHealth));
    Require(first->GetHealth() == firstHealth && !alliance.GetQuestObjectiveData(AllianceQuest, Credit),
        "Brojai could be killed during the scripted capture");
    Advance(*first, 11000);
    auto guardian = OwnSummon(alliance, Guardian);
    Require(guardian && !guardian->HasAura(111241) && !guardian->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "Brojai did not awaken his own guardian");
    auto stone = Actor(*map, 58645, 204446);
    Require(stone && stone->HasAura(111241), "The encounter awakened the shared statue");
    Advance(*second, 2800);
    Require(!first->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && !second->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "The encounter did not reach actual combat for both factions");
    for (auto member : {&visitor, &distant})
    {
        Move(*member, vaeldrin->GetPosition());
        const_cast<RewardedQuestSet&>(member->getRewardedQuests()).insert(30354);
        Accept(*member, *vaeldrin, AllianceQuest);
        Require(member->IsActiveQuest(AllianceQuest), "A party fixture did not accept the original quest");
    }
    Move(visitor, alliance.GetPosition());
    visitor.UpdateZone(6134, 6015);
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(30359, 0);
    for (auto member : {&alliance, &visitor, &distant})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        member->SetGroup(&party, 0);
    }
    sGroupMgr->AddGroup(&party);
    alliance.DealDamage(first, uint32(std::max(first->GetHealth(), first->GetHealth(&alliance))));
    KorjaPet pet(horde, *map);
    pet.DealDamage(second, uint32(std::max(second->GetHealth(), second->GetHealth(&pet))));
    for (auto player : {&alliance, &horde, &visitor, &distant})
        Tick(*player, 500);
    for (auto member : {&alliance, &visitor, &distant})
        member->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&party);
    Require(!first->IsAlive() && !second->IsAlive(), "The player and pet did not land lethal blows");
    Require(alliance.GetQuestObjectiveData(AllianceQuest, Credit) == 1 && horde.GetQuestObjectiveData(HordeQuest, Credit) == 1,
        "A real Brojai death did not credit the player or pet owner");
    Require(visitor.GetQuestObjectiveData(AllianceQuest, Credit) == 1 && !distant.GetQuestObjectiveData(AllianceQuest, Credit),
        "Native group credit did not distinguish nearby and distant members");
    Move(alliance, vaeldrin->GetPosition());
    Reward(alliance, *vaeldrin, AllianceQuest);
    Accept(alliance, *vaeldrin, 30445);
    Move(horde, dezco->GetPosition());
    Reward(horde, *dezco, HordeQuest);
    Accept(horde, *dezco, 30241);
    Require(alliance.GetQuestRewardStatus(AllianceQuest) && horde.GetQuestRewardStatus(HordeQuest) &&
        alliance.IsActiveQuest(30445) && horde.IsActiveQuest(30241), "The original turn-ins or follow-up offers failed");
    std::cout << "PASS both captive routes, private ambush and guardian, player, pet and group credit, rewards and next offers\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKorja, false); }
