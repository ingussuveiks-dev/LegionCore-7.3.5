#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "GameObjectPackets.h"
#include "LootMgr.h"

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

struct BonusPet : DungeonPet
{
    BonusPet(DungeonPlayer& owner, Map& map) : DungeonPet(owner, map)
    {
        m_ControlledByPlayer = true;
        setFaction(owner.getFaction());
    }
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
    Require(placement && placement->mapid == Legion, "An original bonus objective enemy was missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* victim = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, placement->id, spawn));
    Require(victim && victim->IsAlive(), "An original bonus objective enemy failed to publish");
    return *victim;
}

void Kill(DungeonPlayer& player, Map& map, Creature& victim, bool withPet)
{
    Approach(player, map, victim);
    if (withPet)
    {
        BonusPet pet(player, map);
        pet.DealDamage(&victim, victim.GetHealth());
    }
    else
        player.DealDamage(&victim, victim.GetHealth());
    Require(!victim.IsAlive(), "The real lethal hit did not kill a bonus objective enemy");
    (player.*Access(BonusKillQueueTag{})).Update(100);
}

void Prepare(DungeonPlayer& player)
{
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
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

void LoadWitchwood()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(283254,283261)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1220 AND id=243401");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(95270,95310)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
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
        std::unordered_map<uint32, std::vector<uint32>> maps{{Legion, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("LEGION_BONUS_RESOURCES_BASELINE") != nullptr;
        CheckRewards(RACE_HUMAN, baseline);
        CheckRewards(RACE_ORC, baseline);
        if (!baseline)
        {
            LoadWitchwood();
            bool const eggBaseline = std::getenv("LEGION_WITCHWOOD_EGG_BASELINE") != nullptr;
            CheckWitchwood(RACE_HUMAN, eggBaseline);
            CheckWitchwood(RACE_ORC, eggBaseline);
            if (!eggBaseline)
            {
                CheckSharedEgg(41691);
                std::cout << "PASS shared Witchwood egg credit for Sea of Feathers\n";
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
