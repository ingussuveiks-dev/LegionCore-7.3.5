#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "GameObjectPackets.h"
#include "Group.h"
#include "LootMgr.h"
#include <fstream>

struct BonusLootTableTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(BonusLootTableTag);
};
template struct FixtureAccess<BonusLootTableTag, &LootStore::LoadLootTable>;

struct BonusKillQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(BonusKillQueueTag);
};
template struct FixtureAccess<BonusKillQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 Legion = 1220, OrderResources = 1220;
constexpr std::array<uint32, 27> Quests{
    36811, 37495, 37779, 37963, 37965, 38343, 38372, 38374, 38442,
    38716, 38748, 38842, 38939, 39029, 39119, 39274, 39317, 39371,
    39393, 39576, 39998, 40050, 40111, 40316, 42373, 42431, 43241};

constexpr uint32 Witches = 39371, Witchwood = 7769, Egg = 243401;
constexpr uint32 Vintage = 37965, LostOrchard = 7517, StagwingCredit = 90480;
constexpr uint32 Tideskorn = 39998, GateOfValor = 7643, TideskornWorldQuest = 41930;
constexpr uint32 BannerCredit = 97947, CircleCredit = 97949;
constexpr std::array<ObjectGuid::LowType, 22> TideskornObjects{
    115036, 115038, 115048, 115051, 115052, 115056, 115058, 115065, 115067, 115072, 115073, 115075,
    115077, 115079, 115081, 115084, 115102, 115064, 115085, 115090, 115094, 115098};
constexpr uint32 Helheim = 1463, RazeHel = 38343, RazingHel = 41925, Spoils = 244565, SpoilsCredit = 91926;
constexpr std::array<ObjectGuid::LowType, 8> HelheimSpoils{127714, 127715, 127716, 127717, 127718, 127719, 127720, 127721};

struct BonusEnemy
{
    uint32 Entry, Credit, Count, Points;
};

struct BonusRoute
{
    uint32 Quest, Area;
    std::vector<BonusEnemy> Enemies;
    uint32 MapId = Legion;
};

BonusRoute const RegionalRoutes[] = {
    {37779, 7365, {{89024, 89025, 20, 4}, {89802, 89802, 2, 10}}},
    {38343, 7630, {{97443, 97443, 30, 2}, {97445, 97445, 20, 2}}, 1463},
    {38372, 7605, {{91598, 91598, 8, 3}, {91121, 91121, 8, 3}, {91122, 91122, 7, 3},
        {94207, 94207, 5, 3}, {94208, 94208, 4, 3}, {91130, 91130, 1, 4}}},
    {38374, 7608, {{100446, 92240, 30, 3}, {91417, 92239, 5, 2}}},
    {38442, 7808, {{96129, 96250, 8, 3}, {108306, 96250, 5, 3}, {96135, 96250, 2, 3},
        {96229, 96249, 8, 2}, {108289, 96249, 8, 2}, {96236, 96249, 5, 2}, {100435, 96249, 2, 2},
        {108309, 96249, 1, 2}, {90734, 96249, 1, 2}, {108283, 96248, 3, 1}, {100433, 96248, 2, 1}}},
    {38716, 7661, {{91839, 91839, 8, 5}, {92954, 92954, 9, 3}, {91860, 91860, 5, 3},
        {93061, 93061, 5, 3}, {95430, 95430, 1, 3}}},
    {38748, 7665, {{112052, 112052, 10, 5}, {113646, 93074, 10, 5}}},
    {38842, 7680, {{93444, 93444, 5, 5}, {91474, 93389, 25, 3}}},
    {38939, 7694, {{93584, 93942, 40, 2}, {94856, 93942, 5, 2}, {92751, 94211, 1, 10}}},
    {39029, 7667, {{92794, 94205, 7, 6}, {92788, 94204, 10, 6}}},
    {39119, 7694, {{93584, 94402, 40, 2}, {94856, 94402, 5, 2}, {92751, 94405, 1, 10}}},
    {39274, 7724, {{95013, 95013, 17, 4}, {96124, 96124, 2, 4}, {94687, 94687, 8, 3}}},
    {39317, 7755, {{94984, 94983, 10, 5}, {94986, 94986, 5, 10}}},
    {39393, 7617, {{95599, 98089, 56, 1}, {95318, 98088, 1, 5}, {98141, 98088, 1, 5},
        {95319, 95319, 1, 5}, {95320, 95320, 1, 5}, {95726, 98087, 8, 3}}},
    {39998, 7643, {{97816, 97946, 30, 1}, {97851, 97946, 23, 1}, {97821, 97946, 22, 1},
        {97825, 97947, 8, 2}, {113171, 97947, 2, 2}, {97822, 97948, 1, 3}, {97859, 97948, 1, 3}}},
    {40050, 7883, {{97919, 97919, 18, 5}, {98311, 98311, 1, 10}}},
    {40111, 7862, {{98503, 98495, 1, 10}, {98500, 98493, 8, 3}, {110258, 98493, 2, 3},
        {98498, 98492, 10, 2}, {98501, 98492, 16, 2}, {98502, 98492, 4, 2}}},
    {40316, 7933, {{95693, 95693, 1, 10}, {94196, 94196, 13, 5}, {94386, 94386, 5, 5}}},
    {42373, 7810, {{95290, 95290, 14, 6}, {104328, 95290, 3, 6}, {96621, 96621, 1, 0}}},
    {42431, 8095, {{99223, 99223, 15, 4}, {107258, 107258, 19, 2}, {107455, 107455, 2, 1}}},
    {43241, 7702, {{110032, 110032, 8, 5}, {95951, 95951, 10, 4}, {110423, 110423, 1, 20}}}
};

struct BonusPet : DungeonPet
{
    BonusPet(DungeonPlayer& owner, Map& map) : DungeonPet(owner, map)
    {
        m_ControlledByPlayer = true;
        setFaction(owner.getFaction());
        SetLevel(owner.getLevel());
    }
};

struct BonusParty : Group
{
    BonusParty(DungeonPlayer& leader, DungeonPlayer& nearby, DungeonPlayer& distant) : Members{&leader, &nearby, &distant}
    {
        for (auto* player : Members)
        {
            MemberSlot member;
            member.Guid = player->GetGUID();
            member.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(member);
            player->SetGroup(this, 0);
        }
    }

    ~BonusParty()
    {
        for (auto* player : Members)
            player->SetGroup(nullptr);
    }

    std::array<DungeonPlayer*, 3> Members;
};

void Approach(DungeonPlayer& player, Map& map, WorldObject const& target, float offset = 0.f)
{
    map.PlayerRelocation(&player, target.GetPositionX() + offset, target.GetPositionY(),
        target.GetPositionZ(), target.GetOrientation());
}

void Use(DungeonPlayer& player, GameObject const& object)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

GameObject& FindEgg(Map& map, ObjectGuid::LowType spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Egg && placement->areaId == Witchwood, "The original Witchwood egg was missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* egg = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, Egg, spawn));
    Require(egg && egg->GetGoType() == GAMEOBJECT_TYPE_GOOBER && egg->GetGOInfo()->GetLockId() == 2168,
        "The original Witchwood egg failed to publish with its lock");
    egg->Update(5000);
    return *egg;
}

Creature& FindEnemy(Map& map, ObjectGuid::LowType spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == map.GetId(), "An original bonus objective enemy was missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* victim = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), placement->id, spawn));
    std::string const missing = "Bonus objective spawn " + std::to_string(spawn) + " (entry " + std::to_string(placement->id) +
        ") failed to publish alive";
    Require(victim && victim->IsAlive(), missing.c_str());
    return *victim;
}

void Kill(DungeonPlayer& player, Map& map, Creature& victim, bool withPet)
{
    Approach(player, map, victim);
    auto oneHit = [&victim](Unit& attacker)
    {
        double const damage = std::ceil(double(victim.GetHealth(&attacker)) * victim.GetHealthMultiplierForTarget(&attacker)) + 1;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid scaled one-hit damage");
        attacker.DealDamage(&victim, uint32(damage));
    };
    if (withPet)
    {
        BonusPet pet(player, map);
        oneHit(pet);
    }
    else
        oneHit(player);
    std::string const survivor = "The real lethal hit did not kill bonus objective enemy " + std::to_string(victim.GetEntry());
    Require(!victim.IsAlive(), survivor.c_str());
    (player.*Access(BonusKillQueueTag{})).Update(100);
}

void Prepare(DungeonPlayer& player)
{
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

GameObject& FindTideskornObject(Map& map, ObjectGuid::LowType spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->areaId == GateOfValor, "A Gate of Valor banner or circle placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, placement->id, spawn));
    Require(object && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER && object->GetGOInfo()->GetLockId() == 1691 &&
        object->GetAreaId() == GateOfValor, "A placed Tideskorn object did not load at the Gate of Valor with its original lock");
    object->Update(5000);
    return *object;
}

void StartTideskorn(DungeonPlayer& player)
{
    player.SetRewardedQuest(40002);
    player.UpdateAreaQuestTasks(GateOfValor, 0);
    Require(player.IsActiveQuest(Tideskorn), "A Familiar Fate did not unlock the original bonus task");
}

void CheckTideskorn(uint8 race, bool baseline)
{
    Map map(Legion, 940 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2457100 + race);
    Prepare(player);
    auto& first = FindTideskornObject(map, TideskornObjects.front());
    Approach(player, map, first);
    player.UpdateAreaQuestTasks(GateOfValor, 0);
    Require(!player.IsActiveQuest(Tideskorn), "The Tideskorn task started without A Familiar Fate");
    Use(player, first);
    if (baseline)
    {
        Require(first.getLootState() == GO_ACTIVATED, "The original server did not reproduce action without a quest");
        std::cout << "EXPECTED COUNTERFACTUAL a nonparticipant consumes a placed Tideskorn banner, race " << unsigned(race) << '\n';
        return;
    }
    Require(first.getLootState() == GO_READY, "A nonparticipant consumed the original banner");
    StartTideskorn(player);
    Approach(player, map, first, 25.f);
    Use(player, first);
    Require(first.getLootState() == GO_READY && !player.GetQuestObjectiveData(Tideskorn, BannerCredit),
        "A distant banner interaction consumed the object or granted credit");

    DungeonPlayer nearby(map, race, 2457120 + race);
    DungeonPlayer distant(map, race, 2457140 + race);
    Prepare(nearby);
    Prepare(distant);
    StartTideskorn(nearby);
    StartTideskorn(distant);
    {
        BonusParty party(player, nearby, distant);
        Approach(player, map, first);
        Approach(nearby, map, first);
        Approach(distant, map, first, 250.f);
        Require(player.CastSpell(&first, 3365, false) == SPELL_CAST_OK, "The original Open spell did not start on the placed banner");
        for (uint32 step = 0; step < 60 && !player.GetQuestObjectiveData(Tideskorn, BannerCredit); ++step)
            player.Unit::Update(100);
        Require(player.GetQuestObjectiveData(Tideskorn, BannerCredit) == 1 &&
            nearby.GetQuestObjectiveData(Tideskorn, BannerCredit) == 1 &&
            !distant.GetQuestObjectiveData(Tideskorn, BannerCredit),
            "The original banner spell did not credit the activating player and eligible nearby group member only");
    }

    uint32 banners = 1, circles = 0;
    for (auto spawn : TideskornObjects)
    {
        auto& object = spawn == TideskornObjects.front() ? first : FindTideskornObject(map, spawn);
        Approach(player, map, object);
        Use(player, object);
        if (spawn != TideskornObjects.front())
        {
            if (object.GetEntry() == 244704)
                ++banners;
            else
                ++circles;
        }
        Require(object.getLootState() == GO_ACTIVATED, "An eligible player did not activate an original Tideskorn object");
        Use(player, object);
        Require(player.GetQuestObjectiveData(Tideskorn, BannerCredit) == banners &&
            player.GetQuestObjectiveData(Tideskorn, CircleCredit) == circles && !player.GetCurrency(OrderResources),
            "The native banner or circle did not count exactly once before the activity was complete");
    }
    Require(banners == 17 && circles == 5, "Expected 59 progress from the 22 placed objects");

    uint32 kills = 0;
    auto const spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1220 AND areaId=7643 AND phaseId='' "
        "AND id IN(97816,97851,97821) ORDER BY guid");
    Require(bool(spawns), "No original one-point Tideskorn enemies were loaded");
    do
    {
        auto& victim = FindEnemy(map, spawns->Fetch()[0].GetUInt64());
        if (victim.GetAreaId() != GateOfValor)
            continue;
        Kill(player, map, victim, race == RACE_ORC);
        if (++kills < 41)
            Require(player.GetQuestObjectiveData(Tideskorn, 97946) == kills && !player.GetCurrency(OrderResources),
                "A one-point native kill did not count, or the bonus paid early");
    } while (kills < 41 && spawns->NextRow());
    Require(kills == 41 && player.GetQuestRewardStatus(Tideskorn) && player.GetCurrency(OrderResources) == 200,
        "The original Tideskorn objects and combat did not grant the native reward at 100 points");
    player.UpdateAreaQuestTasks(GateOfValor, 0);
    Require(!player.IsActiveQuest(Tideskorn) && player.GetCurrency(OrderResources) == 200, "The Tideskorn reward repeated");
    std::cout << "PASS Gate of Valor: 17 original banners, five circles and 41 kills through 200 Order Resources, race "
        << unsigned(race) << '\n';
}

void CheckSharedTideskornObjects()
{
    Map map(Legion, 946, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2457160);
    Prepare(player);
    player.SetLevel(110);
    auto const* quest = sQuestDataStore->GetQuestTemplate(TideskornWorldQuest);
    Require(quest && quest->IsWorld(), "Missing the world quest that shares the Gate of Valor objectives");
    player.AddQuest(quest, nullptr);
    Require(player.IsActiveQuest(TideskornWorldQuest) && !player.IsActiveQuest(Tideskorn), "Expected only the world quest in the log");
    for (auto spawn : {115036, 115064})
    {
        auto& object = FindTideskornObject(map, spawn);
        Approach(player, map, object);
        Use(player, object);
        Use(player, object);
    }
    Require(player.GetQuestObjectiveData(TideskornWorldQuest, BannerCredit) == 1 &&
        player.GetQuestObjectiveData(TideskornWorldQuest, CircleCredit) == 1,
        "The original banner and circle did not count exactly once for the shared world quest");
    std::cout << "PASS shared Gate of Valor banner and circle objectives for world quest 41930\n";
}

GameObject& FindHelheimSpoils(Map& map, ObjectGuid::LowType spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Spoils && placement->mapid == Helheim, "Missing a placed Kvaldir Spoils object");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Helheim, Spoils, spawn));
    Require(object && object->GetAreaId() == 7588 && object->GetGOInfo()->GetLockId() == 1691 &&
        object->GetGOInfo()->goober.spell == 192433, "The original Kvaldir Spoils lock, spell or area is incorrect");
    object->Update(5000);
    return *object;
}

void CheckHelheimSpoils(uint8 race, bool baseline)
{
    Map map(Helheim, 1060 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2457310 + race);
    Prepare(player);
    auto& first = FindHelheimSpoils(map, HelheimSpoils.front());
    Approach(player, map, first);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    auto const areas = sDB2Manager.GetAreasForGroup(sQuestDataStore->GetQuestTemplate(RazeHel)->AreaGroupID);
    std::string areaEvidence = "Kvaldir Spoils map area " + std::to_string(area) + ", original Raze Hel areas";
    for (uint32 taskArea : areas)
        areaEvidence += " " + std::to_string(taskArea);
    Require(std::find(areas.begin(), areas.end(), area) != areas.end(), areaEvidence.c_str());
    player.UpdateAreaQuestTasks(area, 0);
    Require(!player.IsActiveQuest(RazeHel), "The Raze Hel task started without An Unworthy Task");
    Use(player, first);
    Require(first.getLootState() == GO_READY, "Kvaldir Spoils activated before the bonus task was active");
    auto const* task = sQuestV2CliTaskStore.LookupEntry(RazeHel);
    Require(task, "Missing native Raze Hel admission record");
    for (int32 prerequisite : task->FiltCompletedQuest)
        if (prerequisite > 0)
            player.SetRewardedQuest(prerequisite);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(39837), nullptr);
    player.UpdateAreaQuestTasks(area, 0);
    Require(player.IsActiveQuest(RazeHel), "The original Helheim prerequisites did not start Raze Hel");
    if (baseline)
    {
        Use(player, first);
        Require(first.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) && first.getLootState() == GO_READY &&
            !player.GetQuestObjectiveData(RazeHel, SpoilsCredit), "The original Kvaldir Spoils blockage did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the original Kvaldir Spoils flags block eligible use, race " << unsigned(race) << '\n';
        return;
    }

    Approach(player, map, first, 25.f);
    Use(player, first);
    Require(first.getLootState() == GO_READY && !player.GetQuestObjectiveData(RazeHel, SpoilsCredit),
        "A distant request used the original Kvaldir Spoils");
    for (std::size_t i = 0; i < HelheimSpoils.size(); ++i)
    {
        auto& spoils = i ? FindHelheimSpoils(map, HelheimSpoils[i]) : first;
        Approach(player, map, spoils);
        if (!i)
        {
            Require(player.CastSpell(&spoils, 3365, false) == SPELL_CAST_OK, "The original Open spell did not start on Kvaldir Spoils");
            for (uint32 step = 0; step < 60 && !player.GetQuestObjectiveData(RazeHel, SpoilsCredit); ++step)
                player.Unit::Update(100);
        }
        else
            Use(player, spoils);
        Use(player, spoils);
        Require(player.GetQuestObjectiveData(RazeHel, SpoilsCredit) == i + 1 && !player.GetCurrency(OrderResources),
            "The original Kvaldir Spoils did not count exactly once before the reward");
    }

    uint32 kills = 0;
    auto const spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1463 AND areaId=7630 AND phaseId='' "
        "AND id IN(97443,97445) ORDER BY guid");
    Require(bool(spawns), "No original two-point Helheim enemies were loaded");
    do
    {
        auto& victim = FindEnemy(map, spawns->Fetch()[0].GetUInt64());
        uint32 const victimArea = victim.GetAreaId();
        if (std::find(areas.begin(), areas.end(), victimArea) == areas.end())
            continue;
        if (area != victimArea)
        {
            Approach(player, map, victim);
            player.UpdateAreaQuestTasks(victimArea, area);
            area = victimArea;
        }
        Kill(player, map, victim, race == RACE_ORC);
        if (++kills < 42)
            Require(player.IsActiveQuest(RazeHel) && !player.GetCurrency(OrderResources), "Raze Hel paid before 100 points");
    } while (kills < 42 && spawns->NextRow());
    Require(kills == 42 && player.GetQuestRewardStatus(RazeHel) && player.GetCurrency(OrderResources) == 200,
        "Kvaldir Spoils and the original enemies did not grant the Raze Hel reward at 100 points");
    player.UpdateAreaQuestTasks(area, 0);
    Require(!player.IsActiveQuest(RazeHel) && player.GetCurrency(OrderResources) == 200, "The Raze Hel reward repeated");
    std::cout << "PASS Raze Hel: eight original Kvaldir Spoils and 42 kills through 200 Order Resources, race " << unsigned(race) << '\n';
}

void CheckSharedHelheimSpoils()
{
    Map map(Helheim, 1068, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2457360);
    Prepare(player);
    player.SetLevel(110);
    auto const* quest = sQuestDataStore->GetQuestTemplate(RazingHel);
    Require(quest && quest->IsWorld(), "Missing the world quest Razing Hel");
    player.AddQuest(quest, nullptr);
    Require(!player.IsActiveQuest(RazeHel) && player.IsActiveQuest(RazingHel), "Expected only Razing Hel in the log");
    auto& spoils = FindHelheimSpoils(map, HelheimSpoils.front());
    Approach(player, map, spoils);
    Use(player, spoils);
    Use(player, spoils);
    Require(player.GetQuestObjectiveData(RazingHel, SpoilsCredit) == 1, "The original Kvaldir Spoils did not credit Razing Hel exactly once");
    std::cout << "PASS shared Kvaldir Spoils credit for Razing Hel\n";
}

void CheckWitchwood(uint8 race, bool baseline)
{
    Map map(Legion, 820 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2456130 + race);
    Prepare(player);
    auto const* lock = sLockStore.LookupEntry(2168);
    Require(lock, "The 7.3.5 egg lock is missing");
    bool attackingLock = false;
    for (uint8 i = 0; i < 8; ++i)
        attackingLock |= lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == LOCKTYPE_OPEN_ATTACKING;
    Require(attackingLock, "Expected the original Opening Attacking egg lock");
    constexpr std::array<ObjectGuid::LowType, 12> eggs{113300,113301,113302,113303,113304,113306,113310,113311,113312,113313,113317,113318};
    auto& first = FindEgg(map, eggs.front());
    Approach(player, map, first);
    Require(!player.IsActiveQuest(Witches), "The nonparticipant fixture unexpectedly had an active Witchwood quest");
    Use(player, first);
    if (baseline)
    {
        Require(first.getLootState() == GO_ACTIVATED, "Expected the original egg to be consumed without the quest");
        std::cout << "EXPECTED COUNTERFACTUAL a nonparticipant can consume the Witchwood egg, race " << unsigned(race) << '\n';
        return;
    }
    Require(first.getLootState() == GO_READY, "A nonparticipant consumed the original egg");
    player.UpdateAreaQuestTasks(Witchwood, 0);
    Require(player.IsActiveQuest(Witches), "The original Witchwood area did not start its bonus task");
    Approach(player, map, first, 25.f);
    Use(player, first);
    Require(first.getLootState() == GO_READY && !player.GetQuestObjectiveData(Witches, Egg), "A distant egg use was credited");
    for (std::size_t i = 0; i < eggs.size(); ++i)
    {
        auto& egg = FindEgg(map, eggs[i]);
        Approach(player, map, egg);
        if (i == 0)
        {
            Require(player.CastSpell(&egg, 8386, false) == SPELL_CAST_OK, "The native egg destruction spell did not start");
            for (uint32 step = 0; step < 60 && !player.GetQuestObjectiveData(Witches, Egg); ++step)
                player.Unit::Update(100);
        }
        else
            Use(player, egg);
        Require(player.GetQuestObjectiveData(Witches, Egg) == i + 1, "A distinct original egg did not grant one credit");
        Use(player, egg);
        Require(player.GetQuestObjectiveData(Witches, Egg) == i + 1, "The same active egg granted credit again");
    }
    Require(!player.GetCurrency(OrderResources) && player.IsActiveQuest(Witches), "The task paid at 96 points");
    Kill(player, map, FindEnemy(map, race == RACE_ORC ? 283261 : 283254), race == RACE_ORC);
    Require(player.GetQuestRewardStatus(Witches) && player.GetCurrency(OrderResources) == 200,
        "The original Witchwood eggs and enemy did not grant the native reward");
    player.UpdateAreaQuestTasks(Witchwood, 0);
    Require(!player.IsActiveQuest(Witches) && player.GetCurrency(OrderResources) == 200, "The Witchwood reward repeated on re-entry");
    std::cout << "PASS Witchwood: twelve placed Harpy Eggs and a real enemy through 200 Order Resources, race " << unsigned(race) << '\n';
}

void CheckSharedEgg(uint32 quest)
{
    Map map(Legion, 899, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2456140 + quest);
    Prepare(player);
    player.SetLevel(110);
    auto& egg = FindEgg(map, 113300);
    Approach(player, map, egg);
    auto const* info = sQuestDataStore->GetQuestTemplate(quest);
    Require(info, "A shared Witchwood quest was missing");
    player.AddQuest(info, nullptr);
    Require(player.IsActiveQuest(quest) && !player.IsActiveQuest(Witches), "Expected only the other task to be active");
    Require(player.HasQuestForGO(Egg), "The seeded shared quest did not publish its egg objective in the log");
    Use(player, egg);
    Use(player, egg);
    auto const message = "The shared egg failed to credit quest " + std::to_string(quest) + " exactly once, object state " +
        std::to_string(egg.getLootState()) + ", progress " + std::to_string(player.GetQuestObjectiveData(quest, Egg));
    Require(player.GetQuestObjectiveData(quest, Egg) == 1, message.c_str());
}

void CheckVintage(uint8 race)
{
    Map map(Legion, 880 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2456150 + race);
    Prepare(player);

    constexpr std::array<ObjectGuid::LowType, 4> vintners{266205, 266362, 266389, 266481};
    constexpr std::array<ObjectGuid::LowType, 14> orchard{
        266182, 266181, 266178, 266351, 266354, 266357, 266361, 266370,
        266414, 266426, 266453, 266460, 266463, 266466};
    auto& first = FindEnemy(map, vintners.front());
    Approach(player, map, first);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(area == LostOrchard, "The original vintner did not place the player in the Lost Orchard");
    player.SetLevel(97);
    player.UpdateAreaQuestTasks(area, 0);
    Require(!player.IsActiveQuest(Vintage), "The Lost Orchard admitted a player below its minimum level");
    player.SetLevel(100);
    player.UpdateAreaQuestTasks(area, 0);
    Require(player.IsActiveQuest(Vintage), "The original Lost Orchard area did not start its bonus task");

    for (auto spawn : vintners)
    {
        auto& victim = FindEnemy(map, spawn);
        Kill(player, map, victim, false);
        Require(player.GetQuestObjectiveData(Vintage, victim.GetEntry()) == 1 && !player.GetCurrency(OrderResources),
            "An original vintner kill lost its credit or paid the task early");
    }
    for (std::size_t i = 0; i < orchard.size(); ++i)
    {
        auto& victim = FindEnemy(map, orchard[i]);
        Kill(player, map, victim, race == RACE_ORC);
        if (i + 1 < orchard.size())
            Require(player.GetQuestObjectiveData(Vintage, StagwingCredit) == i + 1 && !player.GetCurrency(OrderResources),
                "A Lost Laborer, Lost Tormenter or Stagwing gave incorrect credit before 100 points");
    }
    Require(player.GetQuestRewardStatus(Vintage) && player.GetCurrency(OrderResources) == 200,
        "The original vintners and Lost Orchard enemies did not grant the native reward");
    player.UpdateAreaQuestTasks(zone, area);
    player.UpdateAreaQuestTasks(area, zone);
    Require(!player.IsActiveQuest(Vintage) && player.GetCurrency(OrderResources) == 200, "The Lost Orchard reward repeated on re-entry");
    std::cout << "PASS A Tainted Vintage: four vintners and fourteen Orchard kills, including original credit aliases, race " << unsigned(race) << '\n';
}

void CheckRegionalBonus(BonusRoute const& route, uint8 race)
{
    Map map(route.MapId, route.Quest + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2456200 + route.Quest * 2 + race);
    Prepare(player);

    auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
    Require(task, "The 7.3.5 regional task admission record is missing");
    for (int32 prerequisite : task->FiltCompletedQuest)
        if (prerequisite > 0)
            player.SetRewardedQuest(prerequisite);
    if (route.Quest == 38343)
        player.AddQuest(sQuestDataStore->GetQuestTemplate(39837), nullptr);
    if (route.Quest == 39393)
        player.SetRewardedQuest(38382);

    std::string const questName = " for regional task " + std::to_string(route.Quest);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    auto const areas = sDB2Manager.GetAreasForGroup(quest->AreaGroupID);
    uint32 points = 0;
    uint32 currentArea = 0;
    for (auto const& enemies : route.Enemies)
    {
        auto spawns = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=%u AND id=%u AND areaId=%u ORDER BY guid",
            route.MapId, enemies.Entry, route.Area);
        Require(spawns && spawns->GetRowCount() >= enemies.Count, ("Missing original enemy placements" + questName).c_str());
        uint32 kills = 0;
        do
        {
            auto& victim = FindEnemy(map, spawns->Fetch()[0].GetUInt64());
            uint32 zone = 0, area = 0;
            map.GetZoneAndAreaId(zone, area, victim.GetPositionX(), victim.GetPositionY(), victim.GetPositionZ());
            if (std::find(areas.begin(), areas.end(), area) == areas.end())
                continue;
            Approach(player, map, victim);
            if (area != currentArea)
            {
                if (route.Quest == 39393)
                {
                    player.UpdateZone(zone, area);
                    player.GetPhaseMgr().Recalculate();
                    player.GetPhaseMgr().Update();
                }
                player.UpdateAreaQuestTasks(area, currentArea);
                Require(player.IsActiveQuest(route.Quest), ("The original area did not start its bonus" + questName).c_str());
                currentArea = area;
            }
            Require(player.InSamePhase(&victim), ("An original enemy was outside the player's story phase" + questName).c_str());
            if (!enemies.Points)
                Require(points >= 100 && player.IsActiveQuest(route.Quest) && !player.GetCurrency(OrderResources),
                    ("The weighted objective paid before the mandatory kill" + questName).c_str());
            uint32 const before = player.GetQuestObjectiveData(route.Quest, enemies.Credit);
            Kill(player, map, victim, race == RACE_ORC);
            ++kills;
            points += enemies.Points;
            if (points < 100)
                Require(player.GetQuestObjectiveData(route.Quest, enemies.Credit) == before + 1 && !player.GetCurrency(OrderResources),
                    ("A native kill or weighted threshold differed" + questName).c_str());
        } while (kills < enemies.Count && spawns->NextRow());
        Require(kills == enemies.Count, ("Not enough actors " + std::to_string(enemies.Entry) +
            " inside the original area group" + questName).c_str());
    }
    Require(points >= 100 && player.GetQuestRewardStatus(route.Quest) && player.GetCurrency(OrderResources) == 200,
        ("The real area enemies did not grant their original reward" + questName).c_str());
    player.UpdateAreaQuestTasks(currentArea, 0);
    Require(!player.IsActiveQuest(route.Quest) && player.GetCurrency(OrderResources) == 200,
        ("The regional bonus rewarded twice" + questName).c_str());
    std::cout << "PASS regional bonus " << route.Quest << ": original area and combat through 200 Order Resources, race " << unsigned(race) << '\n';
}

void LoadBonusPlacements()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string creatures = "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(283254,283261,"
        "266205,266362,266389,266481,266182,266181,266178,266351,266354,266357,266361,266370,266414,266426,266453,266460,266463,266466)";
    for (auto const& route : RegionalRoutes)
    {
        creatures += " OR (map=" + std::to_string(route.MapId) + " AND areaId=" + std::to_string(route.Area);
        if (route.Quest != 39393)
            creatures += " AND phaseId=''";
        creatures += " AND id IN(0";
        for (auto const& enemies : route.Enemies)
            creatures += ',' + std::to_string(enemies.Entry);
        creatures += "))";
    }
    WorldDatabase.DirectExecute(creatures.c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE "
        "(map=1220 AND id IN(243401,244703,244704,244729,244730,244731,244733)) OR (map=1463 AND id=244565)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(SELECT DISTINCT id FROM creature)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7558");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=7558");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto const largestSpawn = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largestSpawn), "Expected the original creature GUID range");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largestSpawn->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
}

void ApplyHelheimSpoilsMigration(char const* migration)
{
    std::ifstream input(migration);
    Require(bool(input), "The Kvaldir Spoils migration was not readable");
    std::string const sql{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=244565");
    WorldDatabase.DirectExecute(sql.c_str());
    WorldDatabase.DirectExecute(sql.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadGameObjectTemplate();
    Require(sObjectMgr->GetGameObjectTemplate(Spoils)->flags == 4, "Expected only the initial IN_USE flag removed from Kvaldir Spoils");
}

void CheckRewards(uint8 race, bool baseline)
{
    Map map(Legion, 361 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 410 + race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    for (auto id : Quests)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        auto const errorSuffix = " for quest " + std::to_string(id);
        Require(quest && quest->Type == QUEST_TYPE_TASK && !quest->IsWorld() && quest->AreaGroupID,
            ("Expected normal leveling bonus objective" + errorSuffix).c_str());
        uint32 const before = player.GetCurrency(OrderResources);
        player.AddQuest(quest, nullptr);
        Require(player.GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE, ("Could not prepare the quest completion state" + errorSuffix).c_str());
        // Test the shared reward endpoint after completion, independently of each area's objective route.
        player.CompleteQuest(id);
        Require(player.GetQuestRewardStatus(id) && player.FindQuestSlot(id) == MAX_QUEST_LOG_SIZE,
            ("Native completion did not automatically reward the bonus objective" + errorSuffix).c_str());
        Require(player.GetCurrency(OrderResources) == before + (baseline ? 0u : 200u),
            ("Unexpected automatic Order Resources reward" + errorSuffix).c_str());
        Require(!player.CanCompleteQuest(id), ("A completed bonus objective could be completed twice" + errorSuffix).c_str());
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL all 27 original bonuses rewarded no Order Resources, race " :
        "PASS all 27 native automatic rewards granted 200 Order Resources once, race ") << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        std::unordered_map<uint32, std::vector<uint32>> maps{{Legion, {}}, {1463, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("LEGION_BONUS_RESOURCES_BASELINE") != nullptr;
        CheckRewards(RACE_HUMAN, baseline);
        CheckRewards(RACE_ORC, baseline);
        if (!baseline)
        {
            LoadBonusPlacements();
            bool const eggBaseline = std::getenv("LEGION_WITCHWOOD_EGG_BASELINE") != nullptr;
            bool const tideskornBaseline = std::getenv("LEGION_TIDESKORN_OBJECT_BASELINE") != nullptr;
            bool const spoilsBaseline = std::getenv("LEGION_HELHEIM_SPOILS_BASELINE") != nullptr;
            if (auto const* migration = std::getenv("LEGION_HELHEIM_SPOILS_MIGRATION"))
                ApplyHelheimSpoilsMigration(migration);
            if (spoilsBaseline || !eggBaseline && !tideskornBaseline)
            {
                CheckHelheimSpoils(RACE_HUMAN, spoilsBaseline);
                CheckHelheimSpoils(RACE_ORC, spoilsBaseline);
                if (!spoilsBaseline)
                    CheckSharedHelheimSpoils();
            }
            if (!eggBaseline && !spoilsBaseline)
            {
                CheckTideskorn(RACE_HUMAN, tideskornBaseline);
                CheckTideskorn(RACE_ORC, tideskornBaseline);
            }
            if (!tideskornBaseline && !spoilsBaseline)
            {
                CheckWitchwood(RACE_HUMAN, eggBaseline);
                CheckWitchwood(RACE_ORC, eggBaseline);
            }
            if (!eggBaseline && !tideskornBaseline && !spoilsBaseline)
            {
                CheckSharedTideskornObjects();
                CheckSharedEgg(41691);
                std::cout << "PASS shared Witchwood egg credit for Sea of Feathers\n";
                CheckVintage(RACE_HUMAN);
                CheckVintage(RACE_ORC);
                bool regionalSucceeded = true;
                for (auto const& route : RegionalRoutes)
                    for (uint8 race : {RACE_HUMAN, RACE_ORC})
                        try
                        {
                            CheckRegionalBonus(route, race);
                        }
                        catch (std::exception const& error)
                        {
                            regionalSucceeded = false;
                            std::cerr << "Quest " << route.Quest << ", race " << unsigned(race) << ": " << error.what() << '\n';
                        }
                Require(regionalSucceeded, "One or more regional bonus checks failed");
            }
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
