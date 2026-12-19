#define LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "NativeVashjirRescueSupplies.cpp"
#undef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "ConditionMgr.h"
#include "GameObjectPackets.h"

namespace
{
constexpr uint32 LureQuest = 26111;
constexpr uint32 UnplugQuest = 26130;
constexpr uint32 CommuningQuest = 26140;
constexpr uint32 RunestonesQuest = 26141;
constexpr uint32 ConduitsQuest = 26142;
constexpr uint32 ExterminationQuest = 26154;
constexpr uint32 Brain = 56822;
constexpr uint32 Runestone = 57096;
constexpr uint32 Conduit = 203699;

void LoadLghorek(char const* migration)
{
    std::string const quests = "(26111,26130,26140,26141,26142,26154)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(162857,159706,159176,159177,159178) OR (map=0 AND zoneId=5145 AND areaId=4971 AND id=41657)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=203699 AND map=0");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41654,41655,41656,41657)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(26141,26142,26154)");
    if (migration)
    {
        for (auto const* table : {"quest_template_addon", "conditions"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "A L'ghorek migration must use connection-local tables");
        }
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    auto* communing = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(CommuningQuest));
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=26140");
    Require(provided && communing->SourceItemId == Brain, "Erunak's native quest source item is absent");
    communing->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    auto* extermination = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(ExterminationQuest));
    auto attuned = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=26154");
    Require(attuned && extermination->SourceItemId == 57172, "The original attuned runestone is absent");
    extermination->SourceItemIdCount = attuned->Fetch()[0].GetUInt32();

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto const conditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions")->Fetch()[0].GetUInt64();
    Require(!migration || conditions >= 2, "The shadow database lacks both preparation gates");
    if (conditions)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(41657), "The original runestone loot table is absent");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

GameObject& ConduitAt(Map& map, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Conduit, "The original Ancient Conduit placement is absent");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), Conduit, spawn));
    Require(object && object->isSpawned() && object->GetGOInfo()->goober.spell == 78769 && object->GetAreaId() == 4971,
        "The original Ancient Conduit did not load at the Sira'kess ritual site");
    if (object->getLootState() == GO_NOT_READY)
        object->Update(1000);
    return *object;
}

void UseConduit(LootPlayer& player, GameObject& object)
{
    Move(player, object.GetPosition());
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Advance(player, 4000);
}

void CheckLghorek()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_LGHOREK_MIGRATION");
    LoadLghorek(migration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& erunak = Actor(map, 41600, 162857);
    auto& lghorek = Actor(map, 42197, 159706);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(map, "Vashj'ir L'ghorek visitor"), map, 6601996, erunak.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(82);
    Accept(player, erunak, UnplugQuest);
    Require(!player.IsActiveQuest(UnplugQuest), "Unplug L'ghorek skipped Ick'thys's reward");
    player.SetRewardedQuest(LureQuest);
    Accept(player, erunak, UnplugQuest);
    Accept(player, erunak, CommuningQuest);
    Require(player.IsActiveQuest(UnplugQuest) && !player.IsActiveQuest(CommuningQuest), "The native Erunak admission order is wrong");
    for (uint32 i = 0; i != 3; ++i)
    {
        auto& ogre = Actor(map, 41654 + i, 159176 + i);
        Move(player, ogre.GetPosition());
        CollectionPet pet(player, map);
        pet.Relocate(ogre.GetPosition());
        Unit& killer = i == 1 ? static_cast<Unit&>(pet) : static_cast<Unit&>(player);
        double const damage = std::ceil(double(ogre.GetHealth(&killer)) * ogre.GetHealthMultiplierForTarget(&killer)) + 1.0;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "An Undershell ogre had invalid native scaling");
        killer.DealDamage(&ogre, uint32(damage));
        player.Unit::Update(200);
        Require(ogre.getDeathState() == CORPSE && player.GetQuestObjectiveData(UnplugQuest, 41654 + i) == 1,
            "An original Undershell ogre failed native death credit");
    }
    Move(player, erunak.GetPosition());
    Require(player.GetQuestStatus(UnplugQuest) == QUEST_STATUS_COMPLETE, "The three Undershell kills did not complete Unplug L'ghorek");
    Reward(player, erunak, UnplugQuest);
    Require(player.GetQuestRewardStatus(UnplugQuest), "The original Erunak did not accept the true Undershell reward");
    if (!player.IsActiveQuest(CommuningQuest))
        Accept(player, erunak, CommuningQuest);
    Require(player.GetQuestStatus(CommuningQuest) == QUEST_STATUS_COMPLETE && player.GetItemCount(Brain) == 1,
        "The genuine Communing offer did not supply the brain from Erunak");
    std::cout << "PASS Unplug admission, three native kills including a pet, and true Erunak reward with Communing source item\n";

    LootPlayer outsider(KeepSession(map, "Vashj'ir early Cerebrillum visitor"), map, 6601997, lghorek.GetPosition());
    PrepareVisitor(outsider, race);
    outsider.SetLevel(82);
    Accept(outsider, lghorek, RunestonesQuest);
    Accept(outsider, lghorek, ConduitsQuest);
    Require(outsider.IsActiveQuest(RunestonesQuest) == !migration && outsider.IsActiveQuest(ConduitsQuest) == !migration,
        "The early L'ghorek offer did not have the expected admission outcome");
    if (!migration)
        std::cout << "EXPECTED COUNTERFACTUAL L'ghorek offers both preparations without Communing\n";

    Move(player, lghorek.GetPosition());
    Accept(player, lghorek, RunestonesQuest);
    Accept(player, lghorek, ConduitsQuest);
    Require(player.IsActiveQuest(RunestonesQuest) == !migration && player.IsActiveQuest(ConduitsQuest) == !migration,
        "A complete but unrewarded Communing delivery was treated as a finished handoff");
    Reward(player, lghorek, CommuningQuest);
    Require(player.GetQuestRewardStatus(CommuningQuest) && !player.HasItemCount(Brain), "The real L'ghorek did not accept Communing with the Ancient");
    Accept(player, lghorek, RunestonesQuest);
    Accept(player, lghorek, ConduitsQuest);
    Require(player.IsActiveQuest(RunestonesQuest) && player.IsActiveQuest(ConduitsQuest), "L'ghorek did not offer his two real side quests after Communing");
    auto candidates = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND areaId=4971 AND id=41657 ORDER BY guid");
    Require(candidates && candidates->GetRowCount() >= 20, "The original Twilight Candidate population is missing");
    do
    {
        auto& candidate = Actor(map, 41657, candidates->Fetch()[0].GetUInt64());
        KillAndTake(player, player, candidate, Runestone);
    } while (candidates->NextRow() && player.GetItemCount(Runestone) < 7);
    Require(player.GetItemCount(Runestone) == 7 && player.GetQuestStatus(RunestonesQuest) == QUEST_STATUS_COMPLETE,
        "The native candidates did not yield seven runestones");

    for (uint64 guid = 106355; guid <= 106359; ++guid)
    {
        auto& conduit = ConduitAt(map, guid);
        UseConduit(player, conduit);
        auto const amount = guid - 106354;
        Require(player.GetQuestObjectiveData(ConduitsQuest, Conduit) == amount, "An original Conduit use did not yield one native credit");
        UseConduit(player, conduit);
        Require(player.GetQuestObjectiveData(ConduitsQuest, Conduit) == amount, "The active Conduit yielded duplicate credit");
    }
    Move(player, lghorek.GetPosition());
    Accept(player, lghorek, ExterminationQuest);
    Require(!player.IsActiveQuest(ExterminationQuest), "Twilight Extermination bypassed the preparation turn-ins entirely");
    uint32 const first = horde && migration ? ConduitsQuest : RunestonesQuest;
    uint32 const second = first == RunestonesQuest ? ConduitsQuest : RunestonesQuest;
    Reward(player, lghorek, first);
    Require(player.GetQuestRewardStatus(first), "L'ghorek did not accept the first genuine preparation");
    if (!player.IsActiveQuest(ExterminationQuest))
        Accept(player, lghorek, ExterminationQuest);
    Require(player.IsActiveQuest(ExterminationQuest) == !migration, "One rewarded preparation had the wrong Extermination admission outcome");
    if (!migration)
        std::cout << "EXPECTED COUNTERFACTUAL one reward admits Extermination while the other preparation is unrewarded\n";
    Reward(player, lghorek, second);
    Require(player.GetQuestRewardStatus(second) && !player.HasItemCount(Runestone), "L'ghorek did not accept the second genuine preparation");
    if (!player.IsActiveQuest(ExterminationQuest))
        Accept(player, lghorek, ExterminationQuest);
    Require(player.GetQuestStatus(ExterminationQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(57172),
        "The real L'ghorek did not supply the attuned runestone after the preparations");
    std::cout << "PASS native Communing delivery, seven real runestones, five distinct conduit uses, preparation rewards and attuned runestone\n";
    outsider.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLghorek, false); }
