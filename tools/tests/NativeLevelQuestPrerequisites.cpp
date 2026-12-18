#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <cmath>

namespace
{
constexpr uint32 Defense = 13612;
constexpr uint32 MoreThanExpected = 24755;
constexpr uint32 MonkHandoff = 31143;
constexpr char AddonColumns[] = "ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
    "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
    "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle";

void LoadRoutes()
{
    std::string const ids = "(6541,13612,24752,24754,24755,28493,28876,28759,28769,28770,28771,28773,28774,"
        "26913,26914,26916,26917,26918,26919,28780,28784,28785,28786,28788,28789,31140,31142,31143)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + ids);
    LoadBarrensQuests(query.c_str(), 28);
    auto addons = WorldDatabase.Query((std::string("SELECT ") + AddonColumns + " FROM quest_template_addon WHERE ID IN" + ids).c_str());
    Require(bool(addons), "The fixture omitted the quest prerequisites");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        uint32 const objectiveFlags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(objectiveFlags);
        // The shared fixture loader already reads the direct PrevQuestID.
        // Add the inverse NextQuestID link used by the normal world loader.
        if (quest->NextQuestID)
            if (auto* successor = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
                successor->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->Id) : int32(quest->Id));
    } while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(201125,80910,80874,102916,240035,102860,102918,102922,102921,102910,102917,86380,86382,86383,86384,86386,86388,86390,86393,86396,86399)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(33193,33195)");
    auto starter = std::string("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN") + ids;
    auto ender = std::string("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN") + ids;
    WorldDatabase.DirectExecute(starter.c_str());
    WorldDatabase.DirectExecute(ender.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(33193) && loaded.count(33195), "Fixture did not load the original skirmisher and bowman loot");
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 250000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    auto allowedMaps = std::unordered_map<uint32, std::vector<uint32>>{{0, {}}, {1, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(allowedMaps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(allowedMaps);
}

struct Contact
{
    uint32 Quest;
    uint32 Prior;
    uint32 Entry;
    uint32 Spawn;
    uint8 Class;
};

struct DefensePet : LootPet
{
    DefensePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        // The socketless pet helper skips the normal SetMinion setup.
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

Creature* ContactOnMap(Map& map, uint32 entry, uint32 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original contact placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(creature && creature->IsAlive(), "Original quest contact was not published");
    return creature;
}

void CheckHandoff(Map& map, Contact route, uint32 receiverEntry, uint32 receiverSpawn, uint8 race, uint64 guid)
{
    auto* giver = ContactOnMap(map, route.Entry, route.Spawn);
    auto* receiver = ContactOnMap(map, receiverEntry, receiverSpawn);
    LootPlayer player(KeepSession(map, "Quest prerequisite probe"), map, guid, giver->GetPosition());
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.Class);
    PrepareVisitor(player, race);
    player.SetLevel(4);
    Accept(player, *giver, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "The route was offered before its prerequisite");
    player.SetRewardedQuest(route.Prior);
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The reverse predecessor did not admit its follow-up");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The original receiver did not reward the travel quest");
    Reward(player, *receiver, route.Quest);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << route.Quest << " after " << route.Prior << ", acceptance and reward at " << receiverEntry << '\n';
}

void CheckDefense(Map& map, uint32 prior, uint64 guid, bool usePet)
{
    auto* kadrak = ContactOnMap(map, 8582, 201125);
    LootPlayer player(KeepSession(map, "Mor'shan Defense probe"), map, guid, kadrak->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(23);
    Accept(player, *kadrak, Defense);
    Require(!player.IsActiveQuest(Defense), "Kadrak ignored the retained breadcrumb rules");
    player.SetRewardedQuest(prior);
    Accept(player, *kadrak, Defense);
    Require(player.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE, "Kadrak rejected the valid breadcrumb reward");
    auto defeat = [&](uint32 entry, std::array<uint32, 5> const& spawns)
    {
        for (auto id : spawns)
        {
            auto* opponent = ContactOnMap(map, entry, id);
            Move(player, opponent->GetPosition());
            auto finish = [opponent](Unit& attacker)
            {
                double const damage = std::ceil(double(opponent->GetHealth(&attacker)) *
                    opponent->GetHealthMultiplierForTarget(&attacker)) + 1;
                Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid scaled defense damage");
                attacker.DealDamage(opponent, uint32(damage));
            };
            if (usePet)
            {
                DefensePet pet(player, map);
                finish(pet);
            }
            else
                finish(player);
            Tick(player, 200);
            Require(!opponent->IsAlive(), "The real defense objective survived the final blow");
        }
        Require(player.GetQuestObjectiveData(Defense, entry) == 5, "Five distinct kills did not fill the original objective");
    };
    defeat(33193, {86382, 86383, 86384, 86386, 86393});
    Require(player.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE, "The defense completed without the bowmen");
    defeat(33195, {86380, 86388, 86390, 86396, 86399});
    Move(player, kadrak->GetPosition());
    Reward(player, *kadrak, Defense);
    Require(player.GetQuestRewardStatus(Defense), "Kadrak did not reward the two original kill objectives");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS 13612 after " << prior << ", ten real deaths and Kadrak reward\n";
}

void CheckRoutes()
{
    LoadRoutes();
    Map kalimdor(1, 0, 0, DIFFICULTY_NONE);
    Map easternKingdoms(0, 0, 0, DIFFICULTY_NONE);
    auto const path = std::getenv("LEGION_LEVEL_QUEST_RAMPART_ROUTE");
    if (path)
    {
        bool const pet = std::string_view(path) == "pet";
        CheckDefense(kalimdor, pet ? 28876 : 28493, pet ? 26 : 25, pet);
        return;
    }
    CheckHandoff(kalimdor, {MoreThanExpected, 24754, 38246, 80910, CLASS_MAGE}, 38966, 80874, RACE_TROLL, 12);
    uint64 guid = 13;
    for (Contact route : {Contact{28780, 28759, 43278, 102860, CLASS_HUNTER}, {28784, 28769, 198, 102918, CLASS_MAGE},
                          {28785, 28770, 925, 102922, CLASS_PALADIN}, {28786, 28771, 375, 102921, CLASS_PRIEST},
                          {28788, 28773, 459, 102910, CLASS_WARLOCK}, {28789, 28774, 911, 102917, CLASS_WARRIOR},
                          {MonkHandoff, 31140, 63258, 240035, CLASS_MONK}})
        CheckHandoff(easternKingdoms, route, 823, 102916, RACE_HUMAN, guid++);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRoutes, false); }
