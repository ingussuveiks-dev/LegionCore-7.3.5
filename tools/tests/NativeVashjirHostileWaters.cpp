#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "GroupMgr.h"

namespace
{
constexpr uint32 Scrounger = 41566;

void CheckHostileWaters()
{
    char const* admission = std::getenv("LEGION_DESPERATE_ADMISSION_MIGRATION");
    char const* placement = std::getenv("LEGION_HOSTILE_WATERS_CAMPS_MIGRATION");
    Require(admission && *admission, "The camps probe requires the already deployed rescue admission migration");
    LoadRescueQuests(admission, placement, "(41566)");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const& route = horde ? Horde : Alliance;
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    uint32 const hostileWaters = route.Preparations[0];
    uint32 const welcome = horde ? 25973 : 25911;
    uint32 const underwaterEntry = horde ? 920394 : 920393;
    uint64 const underwaterSpawn = horde ? 240150 : 240149;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& officer = Actor(map, route.Officer, route.OfficerSpawn);
    Creature& engineer = Actor(map, route.Engineer, route.EngineerSpawn);
    Creature& surface = Actor(map, route.Scout, route.ScoutSpawn);
    LootPlayer player(KeepSession(map, "Vashj'ir hostile waters"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(82);
    player.SetRewardedQuest(route.LosingGround);
    Accept(player, officer, route.DesperatePlan);
    Move(player, engineer.GetPosition());
    Reward(player, engineer, route.DesperatePlan);
    Require(player.GetQuestRewardStatus(route.DesperatePlan), "The real engineer did not accept the faction handoff");
    Require(surface.hasInvolvedQuest(route.HonorAndPrivilege) && surface.hasQuest(welcome),
        "The surface actor lost their later rescue handoff");

    if (!placement || !*placement)
    {
        Require(surface.hasQuest(hostileWaters) && !sObjectMgr->GetCreatureData(underwaterSpawn) &&
            surface.GetExactDist(&engineer) > 200.f, "The original surface-only Hostile Waters offer did not reproduce");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the Hostile Waters offer is missing from the underwater camp and appears at the surface\n";
        return;
    }

    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    HashMapHolder<Pet>::SetSize(300);
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Scrounger), "The original Scrounger loot table did not load");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);

    Creature& scout = Actor(map, underwaterEntry, underwaterSpawn);
    auto const& position = scout.GetPosition();
    float const floor = map.GetHeight(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ() + 2.f, true, 10.f);
    Require(map.GetAreaId(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ()) == 4966 &&
        floor > INVALID_HEIGHT && position.GetPositionZ() - floor >= 0.f && position.GetPositionZ() - floor < 2.f &&
        (map.getLiquidStatus(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), MAP_ALL_LIQUIDS) & LIQUID_MAP_UNDER_WATER) &&
        scout.IsWithinDist3d(&engineer, 5.f) && scout.IsWithinLOSInMap(&engineer), "The restored questgiver is not on the underwater engineering camp floor");
    Require(!surface.hasQuest(hostileWaters), "The premature surface offer survived the camp restoration");
    Move(player, scout.GetPosition());
    Accept(player, scout, hostileWaters);
    Require(player.GetQuestStatus(hostileWaters) == QUEST_STATUS_INCOMPLETE, "The actual underwater actor did not admit Hostile Waters");

    LootPlayer companion(KeepSession(map, "Vashj'ir eligible group member"), map, 6601997, scout.GetPosition());
    PrepareVisitor(companion, race);
    companion.SetLevel(82);
    companion.SetRewardedQuest(route.DesperatePlan);
    Accept(companion, scout, hostileWaters);
    Require(companion.IsActiveQuest(hostileWaters), "The nearby group member could not accept their faction quest");
    auto removeGroup = [&player, &companion](Group* group)
    {
        player.SetGroup(nullptr);
        companion.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(hostileWaters, 0);
    for (LootPlayer* member : {&player, &companion})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        member->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    auto scroungers = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND areaId=4966 AND id=41566 ORDER BY guid");
    Require(scroungers && scroungers->GetRowCount() >= 10, "The native ship region does not provide ten distinct Scroungers");
    for (uint32 count = 1; count <= 10; ++count)
    {
        Creature& target = Actor(map, Scrounger, scroungers->Fetch()[0].GetUInt64());
        Require(target.IsAlive(), "A supposedly distinct Scrounger was already dead");
        Move(player, target.GetPosition());
        if (count <= 2)
            Move(companion, target.GetPosition());
        else if (count == 3)
            Move(companion, officer.GetPosition());
        Require(player.IsAtGroupRewardDistance(&target) && companion.IsAtGroupRewardDistance(&target) == (count <= 2) &&
            player.CanContact() && companion.CanContact(), "The controlled party did not reach the intended group eligibility");
        auto kill = [&target, &player](Unit& killer)
        {
            double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1.0;
            Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A native Scrounger has invalid health scaling");
            killer.DealDamage(&target, uint32(damage));
            player.Unit::Update(200);
            Require(!target.IsAlive(), "The native scaled killing blow did not kill a Scrounger");
        };
        if (count % 2 == 0)
        {
            CollectionPet pet(player, map);
            pet.Relocate(target.GetPosition());
            kill(pet);
        }
        else
            kill(player);
        companion.Unit::Update(200);
        std::cout << "POINT Scrounger " << count << " owner=" << player.GetQuestObjectiveData(hostileWaters, Scrounger)
            << " group=" << companion.GetQuestObjectiveData(hostileWaters, Scrounger) << '\n';
        Require(player.GetQuestObjectiveData(hostileWaters, Scrounger) == count &&
            companion.GetQuestObjectiveData(hostileWaters, Scrounger) == std::min(count, 2u),
            "Native player, pet or eligible group Scrounger credit did not match the actual kills");
        scroungers->NextRow();
    }
    Require(player.GetQuestStatus(hostileWaters) == QUEST_STATUS_COMPLETE, "Ten distinct Scroungers did not complete Hostile Waters");
    Move(player, engineer.GetPosition());
    Reward(player, engineer, hostileWaters);
    Accept(player, engineer, route.HonorAndPrivilege);
    Require(player.GetQuestRewardStatus(hostileWaters) && !player.IsActiveQuest(route.HonorAndPrivilege),
        "The original engineer did not reward Hostile Waters or opened the rescue before the other two preparations");
    group.reset();
    player.GetSession()->SetPlayer(nullptr);
    companion.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS underwater offer, retained surface quests, ten actual Scroungers with owner/pet/group credit, and engineer reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHostileWaters, false); }
