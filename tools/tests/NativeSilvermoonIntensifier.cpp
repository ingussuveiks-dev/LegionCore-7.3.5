#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectPackets.h"
#include "NPCPackets.h"
#include <fstream>

void AddSC_silvermoon_intensifier();

namespace
{
constexpr uint32 QuestId = 32330, Previous = 32329, Silvermoon = 530, Disc = 216484;
constexpr uint32 Mechanica = 68430, Aethas = 68086, Rommath = 68085, Sha = 68259;
Position const Chamber{9851.f, -7517.f, -9.1524f};

void LoadExperiment()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=11672",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=216484",
        "CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID BETWEEN 323300 AND 323303",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=32330",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=32330"})
        WorldDatabase.DirectExecute(statement);

    auto* updatePath = std::getenv("LEGION_SILVERMOON_INTENSIFIER_UPDATE");
    Require(updatePath, "Missing staged Silvermoon experiment update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(updatePath);
        Require(bool(update), "Unreadable staged Silvermoon experiment update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32329,32330)");
    LoadBarrensQuests(query.c_str(), 2);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_silvermoon_intensifier();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{Silvermoon, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Silvermoon, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 202612195);
    sObjectMgr->LoadCreatures();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing historical actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "Historical actor did not load");
    return *actor;
}

void Talk(LootPlayer& player, Creature& actor, bool hasOption)
{
    Move(player, actor.GetPosition());
    player.UpdateObjectVisibility(true);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    if (!hasOption)
        return;
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetItem(0), "The authored mage response was not offered");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Twist(LootPlayer& player, GameObject const& disc)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = disc.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckRoute(Map& map, bool tryAgain)
{
    auto& start = Actor(map, 16802, 11672);
    auto& mechanica = Actor(map, Mechanica, 202612191);
    auto& aethas = Actor(map, Aethas, 202612192);
    auto& rommath = Actor(map, Rommath, 202612193);
    auto& receiver = Actor(map, 68084, 202612194);
    uint64 const guid = tryAgain ? 3233003 : 3233001;
    LootPlayer traveler(KeepSession(map, "Silvermoon traveler"), map, guid, start.GetPosition());
    LootPlayer visitor(KeepSession(map, "Silvermoon bystander"), map, guid+1, Chamber);
    PrepareVisitor(traveler, RACE_BLOODELF);
    PrepareVisitor(visitor, RACE_ORC);
    traveler.SetLevel(93);
    visitor.SetLevel(93);
    traveler.SetRewardedQuest(Previous);
    float const floor = map.GetHeight({}, Chamber.GetPositionX(), Chamber.GetPositionY(), -8.0f, true, 6.f);
    Require(std::abs(floor - Chamber.GetPositionZ()) < .3f, "The disc is not on the chamber floor");

    auto accept = [&]
    {
        Move(traveler, start.GetPosition());
        Accept(traveler, start, QuestId);
        Require(traveler.IsActiveQuest(QuestId) && !traveler.GetQuestObjectiveData(QuestId, Sha),
            "The original regent did not offer the experiment, or pre-granted the victory");
    };
    auto speak = [&]
    {
        Talk(traveler, mechanica, false);
        Require(traveler.GetQuestObjectiveData(QuestId, Mechanica) == 1, "The real Arcanis Mechanica did not count");
        Talk(traveler, aethas, true);
        Require(traveler.GetQuestObjectiveData(QuestId, Aethas) == 1 && !traveler.GetGameObjectbyId(Disc),
            "Aethas did not grant his unique credit, or the disc unlocked early");
        Talk(traveler, rommath, true);
        auto* disc = traveler.GetGameObjectbyId(Disc);
        Require(traveler.GetQuestObjectiveData(QuestId, Rommath) == 1 && disc && disc->HasQuestObjectScope(),
            "Rommath did not unlock the original scoped Intensifier Disc");
        return disc;
    };

    accept();
    Require(!receiver.AI()->CanBeVisibleFor(&traveler), "The final receiver showed before the experiment");
    auto* disc = speak();
    Require(!visitor.canSeeOrDetect(disc), "The private disc leaked to a nearby player");
    Twist(visitor, *disc);
    Require(!Owned(traveler, Sha) && !Owned(visitor, Sha), "A different player could trigger the experiment");
    Move(traveler, Position{9852.f, -7519.f, -9.153f});
    Twist(traveler, *disc);
    auto* sha = Owned(traveler, Sha);
    Require(sha && sha->IsAlive() && sha->GetMaxHealth() > 100 && !traveler.GetQuestObjectiveData(QuestId, Sha),
        "The disc did not release a live, scaled Sha or awarded the objective before combat");
    Twist(traveler, *disc);
    Require(Owned(traveler, Sha) == sha && traveler.GetSummonList(Sha)->size() == 1 && !visitor.canSeeOrDetect(sha),
        "The experiment duplicated or leaked");
    Require(!visitor.DealDamage(sha, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) && sha->IsAlive(),
        "A different player could damage the private Sha");

    if (tryAgain)
    {
        Move(traveler, mechanica.GetPosition());
        sha->Update(100);
        map.RemoveAllObjectsInRemoveList();
        Require(!Owned(traveler, Sha) && !traveler.GetQuestObjectiveData(QuestId, Sha),
            "Leaving the chamber retained the old encounter or awarded victory");
        Move(traveler, Position{9852.f, -7519.f, -9.153f});
        rommath.AI()->MoveInLineOfSight_Safe(&traveler);
        map.RemoveAllObjectsInRemoveList();
        rommath.AI()->MoveInLineOfSight_Safe(&traveler);
        disc = traveler.GetGameObjectbyId(Disc);
        Require(disc && disc->getLootState() == GO_READY, "A recovered attempt retained the spent disc");
        Twist(traveler, *disc);
        sha = Owned(traveler, Sha);
        Require(sha && sha->IsAlive(), "Chamber re-entry did not permit a fresh fight");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(QuestId);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        sha->Update(100);
        map.RemoveAllObjectsInRemoveList();
        Require(!Owned(traveler, Sha) && !traveler.GetGameObjectbyId(Disc) && !traveler.IsActiveQuest(QuestId),
            "Abandonment retained a prior experiment");
        accept();
        disc = speak();
        Move(traveler, Position{9852.f, -7519.f, -9.153f});
        Twist(traveler, *disc);
        sha = Owned(traveler, Sha);
        Require(sha && sha->IsAlive(), "A lawful retry did not release a new Sha");
        LootPet pet(traveler, map);
        pet.setFaction(traveler.getFaction());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        traveler.SetMinion(&pet, true);
        pet.SetOwnerGUID(traveler.GetGUID());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler,
            "Native pet control did not resolve the actual owner");
        pet.DealDamage(sha, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        traveler.SetMinion(&pet, false);
    }
    else
        traveler.DealDamage(sha, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    traveler.Unit::Update(100);
    std::cout << "SITE encounter living=" << sha->IsAlive() << " health=" << sha->GetHealth()
        << " threshold=" << sha->IsDamageEnoughForLootingAndReward() << " quest=" << unsigned(traveler.GetQuestStatus(QuestId))
        << " objectives=" << traveler.GetQuestObjectiveData(QuestId, Mechanica) << '/' << traveler.GetQuestObjectiveData(QuestId, Aethas)
        << '/' << traveler.GetQuestObjectiveData(QuestId, Rommath) << '/' << traveler.GetQuestObjectiveData(QuestId, Sha)
        << " receiver=" << receiver.AI()->CanBeVisibleFor(&traveler) << '/' << receiver.AI()->CanBeVisibleFor(&visitor) << '\n';
    Require(!sha->IsAlive() && traveler.GetQuestObjectiveData(QuestId, Sha) == 1 &&
        receiver.AI()->CanBeVisibleFor(&traveler) && !receiver.AI()->CanBeVisibleFor(&visitor),
        "A real Sha death did not unlock exactly one scoped turn-in");

    Move(traveler, receiver.GetPosition());
    traveler.UpdateObjectVisibility(true);
    auto const money = traveler.GetMoney();
    Reward(traveler, receiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.GetMoney() > money, "Lor'themar did not award the finished experiment");
    auto const paid = traveler.GetMoney();
    Reward(traveler, receiver, QuestId);
    Require(traveler.GetMoney() == paid, "The experiment paid its reward twice");
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    map.RemoveAllObjectsInRemoveList();
}

void Test()
{
    LoadExperiment();
    Map map(Silvermoon, 32330, 0, DIFFICULTY_NONE);
    CheckRoute(map, false);
    CheckRoute(map, true);
    std::cout << "PASS Arcanis Mechanica, both native mage credits, the private disc, real Sha death and Lor'themar reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Test, false); }
