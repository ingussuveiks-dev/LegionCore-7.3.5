#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectAI.h"
#include "GameObjectPackets.h"
#include "GameTime.h"

void AddSC_go_scripts();
namespace GameTime { extern time_t GameTime; }

namespace
{
constexpr uint32 Claim = 3365;
constexpr std::array<uint32, 3> AllianceEntries{232526, 232531, 232532};
constexpr std::array<uint32, 3> HordeEntries{233201, 233202, 233203};
constexpr std::array<uint64, 3> AllianceSpawns{25191501, 25191502, 25191503};
constexpr std::array<uint64, 3> HordeSpawns{25173914, 25173912, 25173913};

void LoadFlags()
{
    LoadBarrensQuests(
#include "NativeNethergardeFlags.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(369598,11752348)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35492,35751)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(35492,35751)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(232526,232531,232532,233201,233202,233203) AND map=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(232526,232531,232532,233201,233202,233203)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_go_scripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11752349);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, AllianceSpawns.back() + 1);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

GameObject* FlagAt(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == entry && spawn->phaseMask == 2, "A Nethergarde flag placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto flag = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, entry, guid));
    Require(flag && flag->isSpawned() && flag->GetAreaId() == 1438, "The original Nethergarde flag failed to load");
    return flag;
}

void MoveInPresent(Player& player, Position const& position)
{
    Move(player, position);
    player.SetPhaseMask(2, false);
}

void UseFlag(Player& player, GameObject& flag)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = flag.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckFlags(Races race, uint64 giverGuid, uint32 giverEntry, uint32 quest, uint32 previous, uint32 guid)
{
    Map map(0, 301, 0, DIFFICULTY_NONE);
    auto offer = sObjectMgr->GetCreatureData(giverGuid);
    Require(offer && offer->id == giverEntry, "The original Nethergarde questgiver is missing");
    map.LoadGrid(offer->posX, offer->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, giverEntry, giverGuid));
    Require(giver && giver->IsAlive(), "The original Nethergarde receiver did not load");
    LootPlayer player(KeepSession(map, "Nethergarde flag native probe"), map, guid, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    MoveInPresent(player, giver->GetPosition());
    LootPlayer second(KeepSession(map, "Second Nethergarde flag claimant"), map, guid + 10, giver->GetPosition());
    PrepareVisitor(second, race);
    second.SetLevel(90);
    MoveInPresent(second, giver->GetPosition());
    const_cast<RewardedQuestSet&>(second.getRewardedQuests()).insert(previous);
    Accept(second, *giver, quest);
    Require(second.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The second player could not accept Nethergarde");
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The giver skipped its original prerequisite");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(previous);
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original Nethergarde giver did not offer the quest");

    bool const alliance = race == RACE_HUMAN;
    for (size_t i = 0; i < AllianceEntries.size(); ++i)
    {
        GameObject* flag = FlagAt(map, alliance ? AllianceEntries[i] : HordeEntries[i], alliance ? AllianceSpawns[i] : HordeSpawns[i]);
        GameObject* foreign = FlagAt(map, alliance ? HordeEntries[i] : AllianceEntries[i], alliance ? HordeSpawns[i] : AllianceSpawns[i]);
        Require(flag->GetExactDist(foreign) < 0.1f && flag->GetGOInfo()->GetLockId() == 1690 &&
            flag->GetGOInfo()->goober.questID == quest && flag->GetGOInfo()->goober.spell == 165613 &&
            flag->GetGOInfo()->GetAutoCloseTime() == 3, "The factions should share the native position, lock and animation timing");
        UseFlag(player, *flag);
        Require(!player.GetQuestObjectiveData(quest, flag->GetEntry()), "A distant flag was claimed");
        MoveInPresent(player, flag->GetPosition());
        Require(!foreign->AI()->CanBeVisibleFor(&player) && flag->AI()->CanBeVisibleFor(&player),
            "The player can see the other faction's flag or cannot see their own");
        auto const foreignState = foreign->getLootState();
        UseFlag(player, *foreign);
        Require(foreign->getLootState() == foreignState, "The other faction's flag changed state");

        if (i == 0)
        {
            player.AddAura(176111, &player);
            Require(player.HasAura(176111), "The original Zidormi aura did not apply");
            UseFlag(player, *flag);
            Require(!player.GetQuestObjectiveData(quest, flag->GetEntry()), "The past timeline allowed the claim");
            player.RemoveAurasDueToSpell(176111);
            player.SetPhaseMask(2, false);
            player.CastSpell(flag, Claim, false);
            Tick(player, 4000);
        }
        else
            UseFlag(player, *flag);
        Require(player.GetQuestObjectiveData(quest, flag->GetEntry()) == 1, "The native flag use did not record its objective");
        UseFlag(player, *flag);
        Require(player.GetQuestObjectiveData(quest, flag->GetEntry()) == 1, "A repeated click modified an already claimed flag");
        if (i == 0)
        {
            Require(!second.GetQuestObjectiveData(quest, flag->GetEntry()), "One player claimed the flag for a different participant");
            auto const oldTime = GameTime::GetGameTime();
            GameTime::GameTime = oldTime + 4;
            flag->Update(5000);
            flag->Update(5000);
            GameTime::GameTime = oldTime;
            Require(flag->getLootState() == GO_READY && flag->isSpawned(), "Claiming the flag started the full respawn wait");
            MoveInPresent(second, flag->GetPosition());
            UseFlag(second, *flag);
            Require(second.GetQuestObjectiveData(quest, flag->GetEntry()) == 1, "The next player could not claim the same flag after its native reset");
        }
    }

    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The three distinct flags did not complete Nethergarde");
    MoveInPresent(player, giver->GetPosition());
    Reward(player, *giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original actor did not reward the completed quest");
}

void RunFlags()
{
    LoadFlags();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeNethergardeFlags.Baseline", false);
    if (baseline)
    {
        for (size_t i = 0; i < AllianceSpawns.size(); ++i)
            Require(!sObjectMgr->GetGOData(AllianceSpawns[i]) && sObjectMgr->GetGOData(HordeSpawns[i]),
                "The original flag placement asymmetry could not be reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: all three native Horde placements exist without their Alliance counterparts\n";
        return;
    }
    CheckFlags(RACE_HUMAN, 11752348, 84929, 35492, 35486, 751);
    CheckFlags(RACE_ORC, 369598, 84928, 35751, 35750, 752);
    std::cout << "PASS both Nethergarde flag routes, native claim and use, faction and timeline guards, and original rewards\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, RunFlags);
}
