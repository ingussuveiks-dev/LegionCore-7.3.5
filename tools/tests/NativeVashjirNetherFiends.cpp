#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "GroupMgr.h"

namespace
{
constexpr uint32 IckthysQuest = 26111;
constexpr uint32 NetherFiend = 41650;

void LoadFiends(char const* migration)
{
    std::string const quests = "(26111,26132,26133)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(158945,158946,158990) OR (map=0 AND zoneId=5145 AND areaId=5104 AND id=41650)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE quest_template_addon");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The Nether Fiend migration needs a connection-local quest table");
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void CheckFiends()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_FIENDS_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    uint32 const quest = horde ? 26133 : 26132;
    LoadFiends(migration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& officer = horde ? Actor(map, 41636, 158990) : Actor(map, 41598, 158946);
    LootPlayer player(KeepSession(map, "Vashj'ir Nether Fiend hunter"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    Accept(player, officer, quest);
    if (!migration || !*migration)
    {
        Require(player.IsActiveQuest(quest) && !player.GetQuestRewardStatus(IckthysQuest), "The original early Undershell offer did not reproduce");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the officer accepts the Undershell hunt before Erunak's Ick'thys quest is rewarded\n";
        return;
    }
    Require(!player.IsActiveQuest(quest), "The officer offered the Nether Fiend hunt before the Ick'thys reward");
    player.AddQuest(sQuestDataStore->GetQuestTemplate(IckthysQuest), nullptr);
    player.CompleteQuest(IckthysQuest);
    Accept(player, officer, quest);
    Require(!player.IsActiveQuest(quest), "A completed but unrewarded Ick'thys quest admitted the hunt");
    player.SetRewardedQuest(IckthysQuest);
    if (!horde)
    {
        auto& caveTaylor = Actor(map, 41598, 158945);
        Move(player, caveTaylor.GetPosition());
        Accept(player, caveTaylor, quest);
        Require(!player.IsActiveQuest(quest), "The second Taylor offered the Promontory hunt");
        Move(player, officer.GetPosition());
    }
    Accept(player, officer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The faction officer did not offer the hunt after the prerequisite reward");

    LootPlayer companion(KeepSession(map, "Vashj'ir Nether Fiend group member"), map, 6601997, officer.GetPosition());
    PrepareVisitor(companion, horde ? RACE_ORC : RACE_HUMAN);
    companion.SetLevel(82);
    companion.SetRewardedQuest(IckthysQuest);
    Accept(companion, officer, quest);
    Require(companion.IsActiveQuest(quest), "The nearby group member could not accept their faction hunt");
    auto removeGroup = [&player, &companion](Group* group)
    {
        player.SetGroup(nullptr);
        companion.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    for (auto* member : {&player, &companion})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        member->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    auto rows = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND areaId=5104 AND id=41650 ORDER BY guid LIMIT 8");
    Require(rows && rows->GetRowCount() == 8, "The Undershell lacks eight original Nether Fiends");
    uint32 kills = 0;
    do
    {
        auto& fiend = Actor(map, NetherFiend, rows->Fetch()[0].GetUInt64());
        Move(player, fiend.GetPosition());
        Move(companion, kills < 2 ? fiend.GetPosition() : officer.GetPosition());
        Require(companion.IsAtGroupRewardDistance(&fiend) == (kills < 2), "Fixture group distance did not match the kill case");
        auto strike = [&fiend](Unit& killer)
        {
            double const damage = std::ceil(double(fiend.GetHealth(&killer)) * fiend.GetHealthMultiplierForTarget(&killer)) + 1.0;
            Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A Nether Fiend had invalid scaling");
            killer.DealDamage(&fiend, uint32(damage));
        };
        if (kills % 2)
        {
            CollectionPet pet(player, map);
            pet.Relocate(fiend.GetPosition());
            strike(pet);
        }
        else
            strike(player);
        player.Unit::Update(200);
        companion.Unit::Update(200);
        Require(fiend.getDeathState() == CORPSE && player.GetQuestObjectiveData(quest, NetherFiend) == ++kills,
            "A true player or pet kill did not grant exactly one native fiend credit");
        Require(companion.GetQuestObjectiveData(quest, NetherFiend) == std::min(kills, 2u),
            "Native Nether Fiend group credit changed for an eligible or distant member");
    } while (rows->NextRow());
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The eight Undershell kills did not complete the hunt");
    Move(player, officer.GetPosition());
    Reward(player, officer, quest);
    Require(player.GetQuestRewardStatus(quest), "The original faction officer did not accept the legitimate reward");
    group.reset();
    companion.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Ick'thys reward gate, original Promontory officer, eight native player and pet kills, native group credit, normal reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFiends, false); }
