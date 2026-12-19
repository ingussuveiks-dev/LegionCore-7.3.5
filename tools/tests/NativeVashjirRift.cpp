#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "GroupMgr.h"

namespace
{
constexpr uint32 Hallazeal = 26143;
constexpr uint32 Warrior = 42818;
constexpr uint32 Depthseeker = 42819;
constexpr uint32 Breach = 5047;
constexpr uint64 NazgrimSpawn = 162825;

struct RiftRoute
{
    uint32 ReturnQuest;
    uint32 DefenseQuest;
    uint64 Erunak;
    uint32 Officer;
    uint64 OfficerSpawn;
};

constexpr RiftRoute AllianceRift{26181, 26193, 162595, 44490, 162345};
constexpr RiftRoute HordeRift{26182, 26194, 162857, 44540, NazgrimSpawn};

void LoadRift(char const* migration)
{
    std::string const quests = "(25592,26143,26181,26182,26193,26194)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon", "creature_queststarter", "creature_questender"})
    {
        std::string const table(name);
        std::string const id = table.starts_with("quest_template") ? "ID" : "quest";
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + id + " IN" + quests).c_str());
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(159706,162345,162595,162825,162857,159896) OR (map=0 AND zoneId=5145 AND areaId=5047 AND id IN(42818,42819,44540))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=42819 AND source_type=0");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests).c_str());
    if (migration && *migration)
    {
        for (auto const* name : {"quest_template", "quest_template_addon", "creature", "creature_template", "creature_questender", "smart_scripts"})
        {
            auto const shape = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(name)).c_str());
            Require(shape && shape->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Rift regression requires connection-local migration inputs");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
        WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY(entryorguid,source_type,id,link)");
        ApplyRescueMigration(migration);
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    if (migration && *migration)
        sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void CheckRift()
{
    char const* migration = std::getenv("LEGION_VASHJIR_RIFT_MIGRATION");
    LoadRift(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    RiftRoute const& route = horde ? HordeRift : AllianceRift;
    RiftRoute const& other = horde ? AllianceRift : HordeRift;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& lghorek = Actor(map, 42197, 159706);
    auto& erunak = Actor(map, 41600, route.Erunak);
    auto& otherErunak = Actor(map, 41600, other.Erunak);
    LootPlayer player(KeepSession(map, "Vashj'ir Abyssal Breach visitor"), map, 6601996, lghorek.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);

    Accept(player, lghorek, route.ReturnQuest);
    Move(player, erunak.GetPosition());
    Accept(player, erunak, route.DefenseQuest);
    if (!migration || !*migration)
    {
        Require(player.IsActiveQuest(route.ReturnQuest) && player.IsActiveQuest(route.DefenseQuest) &&
            !player.GetQuestRewardStatus(Hallazeal) && !player.GetQuestRewardStatus(route.ReturnQuest),
            "The original independent early admission did not reproduce");
        Move(player, otherErunak.GetPosition());
        Reward(player, otherErunak, route.ReturnQuest);
        Require(otherErunak.hasQuest(route.DefenseQuest) && player.GetQuestRewardStatus(route.ReturnQuest),
            "The original cross-cavern Erunak routes did not reproduce");
        if (horde)
            Require(!sObjectMgr->GetCreatureData(NazgrimSpawn) && !WorldDatabase.Query("SELECT guid FROM creature WHERE id=44540"),
                "The original missing Horde reward actor did not reproduce");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL early offers and cross-cavern Erunak reward" << (horde ? ", with the Horde receiver unplaced" : "") << '\n';
        return;
    }

    Require(!player.IsActiveQuest(route.ReturnQuest) && !player.IsActiveQuest(route.DefenseQuest), "An original offer opened before its predecessor reward");
    // The full Hallazeal acquisition has its own probe. Start here at its saved reward boundary.
    player.SetRewardedQuest(Hallazeal);
    Move(player, lghorek.GetPosition());
    Accept(player, lghorek, other.ReturnQuest);
    Require(!player.IsActiveQuest(other.ReturnQuest), "L'ghorek offered the opposing faction's return quest");
    Accept(player, lghorek, route.ReturnQuest);
    Require(player.GetQuestStatus(route.ReturnQuest) == QUEST_STATUS_COMPLETE, "The genuine L'ghorek did not offer the objective-free return");
    Move(player, otherErunak.GetPosition());
    Reward(player, otherErunak, route.ReturnQuest);
    Require(!player.GetQuestRewardStatus(route.ReturnQuest), "The opposing cavern accepted the completed return quest");
    Move(player, erunak.GetPosition());
    Accept(player, erunak, route.DefenseQuest);
    Require(!player.IsActiveQuest(route.DefenseQuest), "An unrewarded return opened Erunak's defense quest");
    Reward(player, erunak, route.ReturnQuest);
    Require(player.GetQuestRewardStatus(route.ReturnQuest), "The faction cavern Erunak did not accept the normal return reward");
    Move(player, otherErunak.GetPosition());
    Accept(player, otherErunak, route.DefenseQuest);
    Require(!player.IsActiveQuest(route.DefenseQuest), "The opposing cavern offered the defense after the return reward");
    Move(player, erunak.GetPosition());
    Accept(player, erunak, other.DefenseQuest);
    Require(!player.IsActiveQuest(other.DefenseQuest), "Erunak offered the opposing faction's defense quest");
    Accept(player, erunak, route.DefenseQuest);
    Require(player.GetQuestStatus(route.DefenseQuest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(route.DefenseQuest, Depthseeker),
        "Erunak did not start a fresh fifteen-kill defense after the return reward");

    auto& officer = Actor(map, route.Officer, route.OfficerSpawn);
    auto const pos = officer.GetPosition();
    float const floor = map.GetHeight(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 6.f, true, 28.f);
    std::cout << "POINT Rift receiver area=" << map.GetAreaId(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ())
        << " depth=" << pos.GetPositionZ() << " floor=" << floor << '\n';
    Require(officer.GetAreaId() == Breach && floor > INVALID_HEIGHT && std::abs(pos.GetPositionZ() - floor) < 8.f,
        "The recipient is outside the Abyssal Breach ledge or its navigable terrain");
    Move(player, officer.GetPosition());
    if (horde)
    {
        LootPlayer visitor(KeepSession(map, "Vashj'ir opposing faction visitor"), map, 6601999, officer.GetPosition());
        PrepareVisitor(visitor, RACE_HUMAN);
        visitor.SetLevel(82);
        bool const accepts = player.CanInteractWithQuestGiver(&officer);
        bool const aggro = officer.canStartAttack(&visitor, false);
        bool const vulnerable = visitor.IsValidAttackTarget(&officer);
        std::cout << "POINT Nazgrim faction=" << officer.getFaction() << " quest interaction=" << accepts
            << " opposing reaction=" << uint32(officer.GetReactionTo(&visitor)) << " aggro=" << aggro << " vulnerable=" << vulnerable << '\n';
        Require(officer.getFaction() == 1595 && accepts && !aggro && !vulnerable,
            "Restoring Nazgrim exposed either faction to combat beside the shared ledge");
        visitor.GetSession()->SetPlayer(nullptr);
    }
    Reward(player, officer, route.DefenseQuest);
    Require(!player.GetQuestRewardStatus(route.DefenseQuest), "The actual receiver rewarded an unfinished defense");

    LootPlayer member(KeepSession(map, "Vashj'ir Abyssal Breach group member"), map, 6601997, erunak.GetPosition());
    PrepareVisitor(member, player.getRace());
    member.SetLevel(82);
    member.SetRewardedQuest(route.ReturnQuest);
    Accept(member, erunak, route.DefenseQuest);
    Require(member.IsActiveQuest(route.DefenseQuest), "The nearby group member could not enter their own defense quest");
    auto removeGroup = [&player, &member](Group* group)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(route.DefenseQuest, 0);
    for (auto* recipient : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = recipient->GetGUID();
        slot.Class = recipient->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        recipient->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    auto rows = WorldDatabase.Query("SELECT guid,id FROM creature WHERE map=0 AND areaId=5047 AND id IN(42818,42819) ORDER BY id,guid LIMIT 15");
    Require(rows && rows->GetRowCount() == 15, "The breach lacks fifteen actual credited warriors and depthseekers");
    uint32 kills = 0;
    do
    {
        auto& naga = Actor(map, rows->Fetch()[1].GetUInt32(), rows->Fetch()[0].GetUInt64());
        Move(player, naga.GetPosition());
        Move(member, kills < 2 ? naga.GetPosition() : erunak.GetPosition());
        Require(member.IsAtGroupRewardDistance(&naga) == (kills < 2), "Fixture group distance did not match the kill case");
        auto strike = [&naga](Unit& killer)
        {
            double const damage = std::ceil(double(naga.GetHealth(&killer)) * naga.GetHealthMultiplierForTarget(&killer)) + 1.0;
            Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "An Abyssal Breach naga had invalid scaling");
            killer.DealDamage(&naga, uint32(damage));
        };
        if (kills % 2)
        {
            CollectionPet pet(player, map);
            pet.Relocate(naga.GetPosition());
            strike(pet);
        }
        else
            strike(player);
        player.Unit::Update(200);
        member.Unit::Update(200);
        Require(naga.getDeathState() == CORPSE && player.GetQuestObjectiveData(route.DefenseQuest, Depthseeker) == ++kills,
            "A true player or pet kill did not grant exactly one native Breach credit");
        Require(member.GetQuestObjectiveData(route.DefenseQuest, Depthseeker) == std::min(kills, 2u),
            "Native Breach group credit changed for an eligible or distant member");
    } while (rows->NextRow());
    Require(player.GetQuestStatus(route.DefenseQuest) == QUEST_STATUS_COMPLETE, "The fifteen authentic naga deaths did not complete the defense");
    Move(player, officer.GetPosition());
    Reward(player, officer, route.DefenseQuest);
    Require(player.GetQuestRewardStatus(route.DefenseQuest), "The faction receiver did not grant the original selection reward");
    Require(!officer.hasInvolvedQuest(25592) && sObjectMgr->GetCreatureData(162345), "The Breach receiver retained a Shimmering Expanse reward or affected Taylor's placement");
    group.reset();
    member.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Hallazeal reward gate, Erunak return and defense admission, fifteen native player/pet/group kills and ledge reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRift, false); }
