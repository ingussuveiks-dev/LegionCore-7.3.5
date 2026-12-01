#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 Sailor = 40092;
constexpr uint32 ParrotHandler = 40432;

void LoadPayback()
{
    LoadBarrensQuests(
#include "NativeLittlePayback.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 AND "
        "(id IN(40591,40595) OR guid IN(140863,140864,140865,140866,140867,140868,140977,140978,140979,140980,140984,140985,140986,140987,140989))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25588,25589)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25588,25589)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN (40092,40432)";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    HashMapHolder<Creature>::SetSize(25190073);
    HashMapHolder<Pet>::SetSize(1000);
}

void PlacePaybackPlayer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
}

void KillPirate(LootPlayer& player, Creature& pirate, bool withPet)
{
    auto lethal = [&pirate](Unit& attacker)
    {
        uint64 const health = std::max(pirate.GetHealth(), pirate.GetHealth(&attacker));
        float const scale = std::max(1.0f, pirate.GetHealthMultiplierForTarget(&attacker));
        attacker.DealDamage(&pirate, uint32(std::ceil(double(health) * scale)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (withPet)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.SetOwnerGUID(player.GetGUID());
        pet.Relocate(pirate.GetPosition());
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing true sailor pet owner");
        lethal(pet);
        player.SetMinion(&pet, false);
    }
    else
        lethal(player);
    Advance(player, 1000);
    Require(!pirate.IsAlive(), "Genuine Southsea pirate did not die");
}

void CheckPaybackFaction(uint8 race)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    bool const alliance = race == RACE_HUMAN;
    uint32 const quest = alliance ? 25588 : 25589;
    uint32 const oppositeQuest = alliance ? 25589 : 25588;
    uint32 const npc = alliance ? 40591 : 40595;
    auto point = sObjectMgr->GetCreatureData(alliance ? 25190072 : 250622);
    std::cout << "Payback race=" << unsigned(race) << " original quest NPC=" << npc << " placement=" << bool(point) << '\n';
    Require(point && point->id == npc && point->mapid == 1 && point->zoneId == 400 && point->areaId == 5041,
        "The original faction questgiver is absent from Fizzle and Pozzik's Speedbarge");
    Position const expected{point->posX, point->posY, point->posZ, point->orientation};
    Group group;
    LootPlayer player(KeepSession(map, "Payback hunter"), map, 2558800 + race, expected);
    PlacePaybackPlayer(player, race);
    map.LoadGrid(point->posX, point->posY);
    auto giver = player.FindNearestCreature(npc, 5.0f);
    std::cout << "Payback giver point=" << point->guid << " nearby=" << bool(giver)
        << " table-guid=" << (giver ? giver->GetDBTableGUIDLow() : 0) << '\n';
    Require(giver && giver->GetDBTableGUIDLow() == point->guid, "The original faction giver did not publish on the barge deck");
    auto const floor = map.GetHeight({}, giver->GetPositionX(), giver->GetPositionY(), giver->GetPositionZ()+1.0f, true, 6.0f);
    std::cout << "Payback deck height=" << floor << " spawn height=" << giver->GetPositionZ()
        << " questgiver=" << giver->isQuestGiver() << '\n';
    Require(std::abs(floor - giver->GetPositionZ()) < 0.3f && giver->isQuestGiver(), "The faction questgiver is not on the original supported barge deck");
    LootPlayer sameFaction(KeepSession(map, "Payback group member"), map, 2558850 + race, giver->GetPosition());
    PlacePaybackPlayer(sameFaction, race);
    LootPlayer otherFaction(KeepSession(map, "Payback opposite faction"), map, 2558900 + race, giver->GetPosition());
    PlacePaybackPlayer(otherFaction, alliance ? RACE_ORC : RACE_HUMAN);
    Accept(otherFaction, *giver, quest);
    Require(otherFaction.GetQuestStatus(quest) == QUEST_STATUS_NONE, "A faction questgiver admitted the opposite faction");
    Accept(player, *giver, quest);
    Accept(sameFaction, *giver, quest);
    Reward(player, *giver, quest);
    std::cout << "Payback admission player=" << unsigned(player.GetQuestStatus(quest))
        << " partner=" << unsigned(sameFaction.GetQuestStatus(quest)) << " opposite=" << unsigned(player.GetQuestStatus(oppositeQuest))
        << " relation=" << giver->hasQuest(quest) << " can-take=" << player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(quest), false)
        << " interact=" << player.CanInteractWithQuestGiver(giver) << " hostile=" << giver->IsHostileTo(&player) << '\n';
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && sameFaction.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestStatus(oppositeQuest) == QUEST_STATUS_NONE, "The native faction admission or early reward is incorrect");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    for (auto member : {&player, &sameFaction})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    uint32 count = 0;
    for (uint64 guid : {140863,140864,140865,140866,140867,140868,140977,140978,140979,140980,140984,140985,140986,140987,140989})
    {
        auto pirate = Spawn(map, guid == 140989 ? ParrotHandler : Sailor, guid);
        Move(player, pirate->GetPosition());
        Move(sameFaction, pirate->GetPosition());
        KillPirate(player, *pirate, !count || guid == 140989);
        Advance(sameFaction, 1000);
        ++count;
        Require(player.GetQuestObjectiveData(quest, Sailor) == count && sameFaction.GetQuestObjectiveData(quest, Sailor) == count,
            "Actual Southsea Sailor or Parrot Handler death did not grant one eligible group credit");
    }
    player.SetGroup(nullptr);
    sameFaction.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && sameFaction.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Fifteen legitimate pirates did not finish the quest");
    Reward(player, *giver, quest);
    Require(!player.GetQuestRewardStatus(quest), "The barge quest rewarded remotely from the Holdfast");
    Move(player, giver->GetPosition());
    Reward(player, *giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original questgiver did not deliver the faction's native reward package");
    std::cout << "PASS Payback race=" << unsigned(race) << " original giver, fifteen real kills and native reward\n";
}

void CheckPayback()
{
    LoadPayback();
    CheckPaybackFaction(RACE_HUMAN);
    CheckPaybackFaction(RACE_ORC);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckPayback);
}
