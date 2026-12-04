#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameTime.h"
#include "GameObjectPackets.h"
#include "NPCPackets.h"

#include <thread>

void AddSC_elementium_depths_runes();

namespace
{
constexpr uint32 EasternKingdoms = 0, RunicQuest = 27744, EarthRune = 46671, Goldmine = 46513;
constexpr uint32 Runes[] = {206314, 206312, 206313};
constexpr uint64 Objects[] = {63556, 2310, 2318};

void LoadRunes()
{
    LoadBarrensQuests(
#include "NativeElementiumDepthsRunes.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(191998,910936)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(63555,63556,2310,2318)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27744,27745)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27744,27745)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=27744");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load native NPC strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_elementium_depths_runes();
    sScriptMgr->SwapScriptContext(true);
}

GameObject& Rune(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "An original cave rune was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto rune = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, entry, spawn));
    Require(rune && rune->isSpawned(), "An original cave rune did not publish");
    rune->Update(1000);
    return *rune;
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original NPC was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor && actor->IsAlive(), "An original NPC did not publish");
    return *actor;
}

void Examine(Player& player, Creature const& guide)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void UseRune(Player& player, GameObject const& rune)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = rune.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckRunes()
{
    LoadRunes();
    Map map(EasternKingdoms, 348, 0, DIFFICULTY_NONE);
    auto& earth = Actor(map, EarthRune, 191998);
    auto& receiver = Actor(map, Goldmine, 910936);
    auto& symbol = Rune(map, 206315, 63555);
    Require(symbol.GetExactDist(&earth) < 1.0f, "The Earth rune marker did not align with the original symbol");

    LootPlayer alliance(KeepSession(map, "Rune Ruination Alliance"), map, 834, earth.GetPosition());
    LootPlayer horde(KeepSession(map, "Rune Ruination Horde"), map, 835, earth.GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    for (auto player : {&alliance, &horde})
    {
        player->SetLevel(85);
        Accept(*player, earth, RunicQuest);
        Examine(*player, earth);
        Require(player->GetQuestStatus(RunicQuest) == QUEST_STATUS_NONE, "The Earth rune bypassed Goldmine's prerequisite ride");
    }
    alliance.SetRewardedQuest(27720);
    horde.SetRewardedQuest(28885);
    Accept(alliance, earth, RunicQuest);
    Require(alliance.GetQuestStatus(RunicQuest) == QUEST_STATUS_INCOMPLETE && alliance.GetQuestObjectiveData(RunicQuest, EarthRune) == 1,
        "Accepting from the original rune did not destroy the Earth rune");
    Require(horde.GetQuestStatus(RunicQuest) == QUEST_STATUS_NONE, "Earth credit leaked to a nearby player");
    Examine(alliance, earth);
    Require(alliance.GetQuestObjectiveData(RunicQuest, EarthRune) == 1, "Examining the Earth rune repeated its credit");

    auto quest = sQuestDataStore->GetQuestTemplate(RunicQuest);
    horde.AddQuest(quest, nullptr);
    Require(horde.GetQuestObjectiveData(RunicQuest, EarthRune) == 0, "An old accepted log unexpectedly had Earth credit");
    Examine(horde, earth);
    Require(horde.GetQuestObjectiveData(RunicQuest, EarthRune) == 1, "The Horde player could not recover the old active log at the original rune");

    for (size_t index = 0; index < std::size(Runes); ++index)
    {
        auto& rune = Rune(map, Runes[index], Objects[index]);
        Require(rune.GetGOInfo()->GetAutoCloseTime() == 1, "A rune's original one-second animation had a longer shared cooldown");
        UseRune(alliance, rune);
        Require(!alliance.GetQuestObjectiveData(RunicQuest, Runes[index]), "A use packet from another part of the cave earned credit");
        for (auto player : {&alliance, &horde})
        {
            Move(*player, rune.GetPosition());
            UseRune(*player, rune);
            std::cout << "Rune " << rune.GetEntry() << " player " << player->GetGUIDLow()
                << " credit " << player->GetQuestObjectiveData(RunicQuest, Runes[index]) << '\n';
            Require(player->GetQuestObjectiveData(RunicQuest, Runes[index]) == 1, "The original rune did not dispatch credit through the use packet");
            if (player == &alliance)
            {
                auto const deadline = std::chrono::steady_clock::now() + 6s;
                while (rune.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) && std::chrono::steady_clock::now() < deadline)
                {
                    std::this_thread::sleep_for(100ms);
                    GameTime::UpdateGameTimers();
                    rune.Update(100);
                }
                rune.Update(100);
                Require(!rune.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE), "The rune did not reset after its original cooldown");
            }
        }
        UseRune(alliance, rune);
        Require(alliance.GetQuestObjectiveData(RunicQuest, Runes[index]) == 1, "Using an extinguished rune repeated its credit");
    }

    for (auto player : {&alliance, &horde})
    {
        Require(player->GetQuestStatus(RunicQuest) == QUEST_STATUS_COMPLETE, "All four physical runes did not complete the quest");
        Move(*player, receiver.GetPosition());
        Reward(*player, receiver, RunicQuest);
        Require(player->GetQuestRewardStatus(RunicQuest), "Goldmine did not reward Rune Ruination for both factions");
    }
    std::cout << "PASS native Rune Ruination Earth acceptance, three physical runes, old-log recovery and both faction rewards\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRunes, false);
}
