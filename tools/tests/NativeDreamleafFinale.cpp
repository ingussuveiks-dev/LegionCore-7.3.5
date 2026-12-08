#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_valsharah();

struct DreamleafGroupGuid { using Type = ObjectGuid Group::*; friend Type Access(DreamleafGroupGuid); };
template struct FixtureAccess<DreamleafGroupGuid, &Group::m_guid>;

namespace
{
constexpr uint32 MapId = 1220, FirstRank = 40019, Twisted = 40020, Satyrs = 40021, Choked = 40022, Finale = 40023;
constexpr uint32 OsmeEntry = 98135, StoneEntry = 244818, BossEntry = 98142, Herb = 124102;
constexpr uint64 OsmeSpawn = 285082, StoneSpawn = 113953;

void LoadDreamleafFinale()
{
    LoadBarrensQuests(
#include "NativeDreamleafFinale.inc"
        , 5);
    auto requirements = WorldDatabase.Query(
        "SELECT ID,RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID BETWEEN 40019 AND 40023");
    Require(requirements && requirements->GetRowCount() == 5, "The five profession requirements are missing");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(requirements->Fetch()[0].GetUInt32()));
        quest->RequiredSkillId = requirements->Fetch()[1].GetUInt32();
        quest->RequiredSkillPoints = requirements->Fetch()[2].GetUInt32();
    } while (requirements->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=285082 OR "
        "(id IN(92788,92789) AND map=1220 AND zoneId=7558 AND PhaseId='')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 40019 AND 40023");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 40019 AND 40023");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(92788,92789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=244818");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=113953");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "SourceTypeOrReferenceId=15 AND SourceGroup=18844 OR SourceTypeOrReferenceId=22 AND SourceEntry=244818");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(98142,244818,24481800)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=18844");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=18844");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=27448");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    Require(LootTemplates_Creature.GetLootFor(92788) && LootTemplates_Creature.GetLootFor(92789),
        "The original Darkfiend loot templates are missing");
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_valsharah();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class DreamleafPlayer : public LootPlayer
{
public:
    DreamleafPlayer(Map& map, uint32 low, uint8 race, Position const& start) :
        LootPlayer(KeepSession(map, "Dreamleaf finale"), map, low, start)
    {
        PrepareVisitor(*this, race);
        SetLevel(100);
        learnSpell(2366, false, 0, false);
        SetSkill(SKILL_HERBALISM, 1, 100, 800);
    }

    ~DreamleafPlayer()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        GetSession()->SetPlayer(nullptr);
    }
};

void Choose(DreamleafPlayer& player, GameObject const& stone)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = stone.GetGUID();
    select.GossipID = 18844;
    select.GossipIndex = 1;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Kill(DreamleafPlayer& player, Creature& enemy, bool petKill)
{
    enemy.SetLootRecipient(&player);
    enemy.LowerPlayerDamageReq(uint32(enemy.GetMaxHealth()));
    if (petKill)
    {
        LootPet pet(player, *enemy.GetMap());
        pet.Kill(&enemy, false);
    }
    else
        player.Kill(&enemy, false);
    Tick(player, 100);
}

void CheckDreamleafFinale()
{
    LoadDreamleafFinale();
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, 401230 + race, 0, DIFFICULTY_NONE);
        auto const* start = sObjectMgr->GetCreatureData(OsmeSpawn);
        auto const* altar = sObjectMgr->GetGOData(StoneSpawn);
        Require(start && altar, "Original Wildcrafter Osme or Tur'xoran crystal spawn was missing");
        map.LoadGrid(start->posX, start->posY);
        map.LoadGrid(altar->posX, altar->posY);
        auto* osme = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, OsmeEntry, OsmeSpawn));
        auto* stone = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, StoneEntry, StoneSpawn));
        Require(osme && stone, "Original Dreamleaf actors failed to load into the map");
        DreamleafPlayer player(map, 401230 + race, race, osme->GetPosition());
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Twisted), false) &&
            !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Choked), false),
            "A character carrying a later starter could skip a Dreamleaf rank");
        player.SetRewardedQuest(FirstRank);
        player.AddItem(129136, 1);
        Require(player.GetQuestStatus(Twisted) == QUEST_STATUS_COMPLETE, "The actual second-rank starter item did not open Twisted to Death");
        Reward(player, *osme, Twisted);
        Accept(player, *osme, Satyrs);
        Require(player.GetQuestStatus(Satyrs) == QUEST_STATUS_INCOMPLETE, "Wildcrafter Osme did not offer the satyr hunt");
        auto sources = WorldDatabase.Query("SELECT guid,id FROM creature WHERE id IN(92788,92789) ORDER BY guid LIMIT 20");
        Require(sources && sources->GetRowCount() == 20, "Twenty original Darkfiend spawns are required");
        uint32 kills = 0;
        do
        {
            uint64 const guid = sources->Fetch()[0].GetUInt64();
            auto const* spawn = sObjectMgr->GetCreatureData(guid);
            map.LoadGrid(spawn->posX, spawn->posY);
            auto* satyr = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, sources->Fetch()[1].GetUInt32(), guid));
            Require(satyr && satyr->IsAlive(), "A real Darkfiend did not load");
            Move(player, satyr->GetPosition());
            Kill(player, *satyr, kills == 19);
            ++kills;
            Require(player.GetQuestObjectiveData(Satyrs, 98138) == int32(kills) &&
                player.GetQuestStatus(Satyrs) == (kills == 20 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
                "The native satyr kill credit did not match the objective count");
        } while (sources->NextRow());
        Move(player, osme->GetPosition());
        Reward(player, *osme, Satyrs);
        Require(player.HasSpell(193296), "Rank-two teaching did not follow twenty satyrs");
        Require(player.AddItem(129141, 1) && player.GetQuestStatus(Choked) == QUEST_STATUS_COMPLETE,
            "The third-rank starter did not open Choked by Nightmare");
        Reward(player, *osme, Choked);
        Accept(player, *osme, Finale);
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE, "The rank-three boss quest was unavailable");
        DreamleafPlayer member(map, 401240 + race, race, osme->GetPosition());
        member.SetRewardedQuest(Choked);
        Accept(member, *osme, Finale);
        Require(member.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE, "The eligible party member could not accept The Last Straw");

        Move(player, stone->GetPosition());
        Require(player.AddItem(Herb, 19), "Cannot seed the known sub-threshold offering");
        stone->Use(&player);
        Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(1), "Nineteen Dreamleaf exposed the offering");
        Choose(player, *stone);
        Require(player.GetItemCount(Herb) == 19 && !stone->FindNearestCreature(BossEntry, 70.0f),
            "A rejected offering created a boss or took items");
        Require(player.AddItem(Herb, 21), "Cannot seed a valid offering plus a repeat");
        stone->Use(&player);
        Require(player.PlayerTalkClass->GetGossipMenu().GetItem(1), "The native menu did not publish the offering");
        Move(player, osme->GetPosition());
        Choose(player, *stone);
        Require(player.GetItemCount(Herb) == 40 && !stone->FindNearestCreature(BossEntry, 70.0f),
            "A selection after leaving the altar took the offering");
        Move(player, stone->GetPosition());
        stone->Use(&player);
        Choose(player, *stone);
        auto* boss = stone->FindNearestCreature(BossEntry, 70.0f);
        Require(boss && player.GetItemCount(Herb) == 20 && player.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE,
            "A valid offering did not publish exactly one fight before payment");
        stone->Use(&player);
        Choose(player, *stone);
        Require(stone->FindNearestCreature(BossEntry, 70.0f) == boss && player.GetItemCount(Herb) == 20,
            "The same ongoing encounter took a second offering");
        Move(player, boss->GetPosition());
        Move(member, boss->GetPosition());
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.0f);
        Group party;
        party.*Access(DreamleafGroupGuid{}) = ObjectGuid::Create<HighGuid::Party>(Finale, 0);
        for (DreamleafPlayer* participant : {&player, &member})
        {
            Group::MemberSlot slot;
            slot.Guid = participant->GetGUID();
            slot.Class = participant->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
            participant->SetGroup(&party, 0);
        }
        sGroupMgr->AddGroup(&party);
        auto unlink = [&](Group* linked)
        {
            player.SetGroup(nullptr);
            member.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(linked);
        };
        auto groupLink = std::unique_ptr<Group, decltype(unlink)>(&party, unlink);
        Kill(player, *boss, race == RACE_ORC);
        Tick(member, 100);
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(Finale) == QUEST_STATUS_COMPLETE,
            "The actual boss kill did not award native quest credit to both nearby group members");
        Require(member.GetItemCount(Herb) == 0, "A group member had to pay a second offering");
        groupLink.reset();
        Move(player, osme->GetPosition());
        Reward(player, *osme, Finale);
        Require(player.HasSpell(193297) && player.GetQuestRewardStatus(Finale), "The real turn-in did not teach rank three");
    }
    std::cout << "PASS both factions earned ranks two and three through satyr kills, the crystal offering and player/pet credit.\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDreamleafFinale, false);
}
