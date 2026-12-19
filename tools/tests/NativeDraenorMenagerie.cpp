#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BattlePetData.h"
#include "BattlePetPackets.h"
#include "GameObjectModel.h"
#include "Garrison.h"
#include "GarrisonMap.h"
#include "GarrisonMgr.h"
#include "GridNotifiersImpl.h"
#include "MapInstanced.h"
#include "PetBattle.h"
#include "PetBattleSystem.h"
#include <fstream>

void AddSC_npc_PetBattleTrainer();

struct MenagerieEstate
{
    using Type = Garrison* Player::*;
    friend Type Access(MenagerieEstate);
};
template struct FixtureAccess<MenagerieEstate, &Player::_garrison>;

struct MenagerieResetClock
{
    using Type = time_t World::*;
    friend Type Access(MenagerieResetClock);
};
template struct FixtureAccess<MenagerieResetClock, &World::m_NextDailyQuestReset>;

namespace
{
using namespace DraenorMenagerie;
constexpr uint32 PetSupplies = 118697, PetCharm = 116415, MenageriePlot = 81;

class Estate final : public Garrison
{
public:
    Estate(Player& owner, uint32 mapId) : Garrison(&owner)
    {
        for (auto const* site : sGarrSiteLevelStore)
            if (site->MapID == mapId && site->GarrLevel == 3)
                _siteLevel[GARRISON_TYPE_GARRISON] = site;
        Require(_siteLevel[GARRISON_TYPE_GARRISON] != nullptr, "Missing native tier-three site");
        InitializePlots(GARRISON_TYPE_GARRISON);
    }
};

void InstallSql()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* sql : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(261263,261365)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId = 19 AND SourceEntry IN (36423,36469,36483,36662,37644,37645)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36423,36469,36483,36662,37644,37645)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(36423,36469,36483,36662,37644,37645)"})
        WorldDatabase.DirectExecute(sql);

    auto const* updatePath = std::getenv("LEGION_MENAGERIE_UPDATE");
    Require(updatePath, "Missing staged Draenor Menagerie SQL");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(updatePath);
        Require(bool(update), "Cannot read staged Draenor Menagerie SQL");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
}

void PrepareInputs()
{
    InstallSql();
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    std::string const questFilter = " WHERE ID IN(36423,36469,36483,36662,37644,37645) OR ID IN (SELECT QuestID FROM mission_quest_link)";
    auto const count = WorldDatabase.Query(("SELECT COUNT(*) FROM quest_template" + questFilter).c_str());
    Require(count && count->Fetch()[0].GetUInt32() >= 6, "Missing native Menagerie and garrison mission quests");
    query.replace(query.find(" WHERE ID IN"), std::string::npos, questFilter);
    LoadBarrensQuests(query.c_str(), count->Fetch()[0].GetUInt32(), 55000);
    for (uint32 id : {AllianceDaily, HordeDaily, AllianceMastery, HordeMastery})
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 3100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 3100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sBattlePetDataStore->LoadBattlePetNpcTeamMember();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_npc_PetBattleTrainer();
    sScriptMgr->SwapScriptContext(true);
    sConditionMgr->LoadConditions();
    sGarrisonMgr.Initialize();
    sWorld->setBoolConfig(CONFIG_PET_BATTLES, true);
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{1116, {}}, {1153, {}}, {1159, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1116, {}}, {1153, {}}, {1159, {}}});
    LoadGameObjectModelList(sWorld->GetDataPath());
}

void Abandon(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
}

Creature& FindActor(LootPlayer& player, uint32 entry, uint64 spawn = 0)
{
    std::list<Creature*> nearby;
    player.GetCreatureListWithEntryInGrid(nearby, entry, 35.f);
    auto const actor = std::find_if(nearby.begin(), nearby.end(), [spawn](Creature const* candidate)
    {
        return candidate->GetDBTableGUIDLow() == spawn && !candidate->IsDespawn();
    });
    if (actor == nearby.end())
        std::cout << "SITE missing actor=" << entry << " spawn=" << spawn << " map=" << player.GetMapId() << '\n';
    Require(actor != nearby.end(), "Expected Menagerie actor was not spawned");
    return **actor;
}

PetBattle* ClickChallenge(LootPlayer& player, Creature& actor)
{
    player.GetMotionMaster()->Clear();
    Move(player, actor.GetPosition());
    player.UpdateObjectVisibility(true);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = actor.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    return sPetBattleSystem->GetBattle(player._petBattleId);
}

void DriveCombat(PetBattle& battle, LootPlayer& player, bool win)
{
    battle.Begin();
    WorldPackets::BattlePet::PetBattleInput input{WorldPacket(CMSG_PET_BATTLE_INPUT)};
    input.Round = battle.Turn - 1;
    input.MoveType = 1;
    player.GetSession()->HandlePetBattleInput(input);
    uint32 const loser = win ? PETBATTLE_PVE_TEAM_ID : PETBATTLE_TEAM_1;
    auto& losing = *battle.Teams[loser];
    auto& winning = *battle.Teams[!loser];
    for (auto const& pet : losing.TeamPets)
        if (pet)
            battle.Kill(winning.ActivePetID, pet->ID, 0);
    battle.Update(1000);
    Require(!player._petBattleId, "The pet battle did not settle through the native result");
}

void CheckFaction(bool horde)
{
    uint32 const mapId = horde ? 1153 : 1159;
    uint32 const ownerId = horde ? 9130001 : 9130002;
    uint32 const giverEntry = horde ? 79858 : 85418;
    uint64 const giverSpawn = horde ? 261263 : 261365;
    uint32 const unlock = horde ? HordeUnlock : AllianceUnlock;
    uint32 const daily = horde ? HordeDaily : AllianceDaily;
    uint32 const mastery = horde ? HordeMastery : AllianceMastery;
    uint32 const opposite = horde ? AllianceMastery : HordeMastery;

    MapInstanced parent(mapId, 300);
    GarrisonMap map(mapId, 300, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    auto const* placement = sObjectMgr->GetCreatureData(giverSpawn);
    Require(placement && placement->id == giverEntry && placement->mapid == mapId, "Original faction questgiver absent");
    Position const origin{placement->posX, placement->posY, placement->posZ, placement->orientation};
    LootPlayer player(KeepSession(map, "Menagerie owner"), map, ownerId, origin);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(110);
    Estate estate(player, mapId);
    player.*Access(MenagerieEstate{}) = &estate;
    struct Detach
    {
        LootPlayer& Player;
        ~Detach() { Player.*Access(MenagerieEstate{}) = nullptr; Player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    auto& giver = FindActor(player, giverEntry, giverSpawn);
    auto* plot = estate.GetPlot(MenageriePlot);
    Require(plot && !plot->BuildingInfo.PacketInfo, "The unbuilt native menagerie plot is missing");
    auto* basicQuest = sQuestDataStore->GetQuestTemplate(daily);
    auto* highQuest = sQuestDataStore->GetQuestTemplate(mastery);
    Require(basicQuest->IsDaily() && highQuest->IsDaily() && highQuest->RewardItemId[0] == PetSupplies,
        "Native repeatability, daily reward or item record changed");
    Require(!player.CanTakeQuest(highQuest, false) && !player.CanTakeQuest(basicQuest, false), "A daily bypassed the unbuilt menagerie");

    player.learnSpell(119467, false);
    auto pet = std::make_shared<BattlePet>();
    pet->JournalID = ObjectGuid::Create<HighGuid::BattlePet>(ownerId);
    pet->Species = 39;
    pet->Slot = 0;
    pet->Breed = 3;
    pet->Quality = 3;
    pet->Level = 25;
    pet->Health = 1000;
    pet->UpdateAbilities();
    player._battlePets.emplace(pet->JournalID, pet);
    player.UpdateBattlePetCombatTeam();

    time_t& reset = sWorld->*Access(MenagerieResetClock{});
    reset = 20000 * DAY;
    Accept(player, giver, unlock);
    Require(player.GetQuestStatus(unlock) == QUEST_STATUS_INCOMPLETE, "The real Pets Versus Pests offer did not open");
    estate.Update(16000);
    for (auto const& pest : horde ? HordePests : AlliancePests)
    {
        auto& actor = FindActor(player, pest.Actor);
        pet->Health = 1000;
        auto* battle = ClickChallenge(player, actor);
        Require(battle && battle->Pets[MAX_PETBATTLE_SLOTS]->Species == pest.Species[0], "Wrong native pest team");
        DriveCombat(*battle, player, true);
    }
    Require(player.GetQuestStatus(unlock) == QUEST_STATUS_COMPLETE && !player.GetItemCount(Mark), "Winning against the real pests did not satisfy the unlock");
    Move(player, giver.GetPosition());
    Reward(player, giver, unlock);
    Require(player.GetQuestRewardStatus(unlock) && plot->BuildingInfo.PacketInfo && plot->BuildingInfo.PacketInfo->Active &&
        plot->BuildingInfo.PacketInfo->GarrBuildingID == 42, "The original unlock did not open level one");
    Require(player.CanTakeQuest(basicQuest, false) && !player.CanTakeQuest(highQuest, false), "Level one published the wrong daily");

    auto verifyBasicDaily = [&]
    {
        auto const tier = plot->BuildingInfo.PacketInfo->GarrBuildingID;
        Move(player, giver.GetPosition());
        Accept(player, giver, daily);
        Require(player.GetQuestStatus(daily) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Mark),
            "The original daily did not start without a Mark of Pet Mastery");
        uint32 const before = player.GetItemCount(PetCharm);
        Reward(player, giver, daily);
        Require(!player.IsQuestDailyRewarded(daily) && player.GetItemCount(PetCharm) == before,
            "The original daily rewarded a player without a victory");
        estate.Update(16000);
        map.RemoveAllObjectsInRemoveList();
        auto& challenger = FindActor(player, Rotation[(reset / DAY) % Rotation.size()].Actor);
        pet->Health = 1000;
        auto* battle = ClickChallenge(player, challenger);
        Require(battle, "The lower-tier daily could not enter its original challenger battle");
        DriveCombat(*battle, player, true);
        Require(player.GetQuestStatus(daily) == QUEST_STATUS_COMPLETE && player.GetItemCount(Mark) == 1,
            "A real lower-tier victory did not deliver exactly one Mark of Pet Mastery");
        Move(player, giver.GetPosition());
        Reward(player, giver, daily);
        Reward(player, giver, daily);
        Require(player.IsQuestDailyRewarded(daily) && !player.HasItemCount(Mark) &&
            player.GetItemCount(PetCharm) == before + 8, "The original daily did not trade the Mark for exactly eight Pet Charms");
        std::cout << "SITE lower-tier daily " << daily << " building=" << tier << " native battle, Mark and eight Pet Charms\n";
    };
    verifyBasicDaily();

    // Load the native completed upgrade in this isolated site, preserving the real daily entry points.
    plot->BuildingInfo.PacketInfo->GarrBuildingID = 168;
    Require(!player.CanTakeQuest(highQuest, false), "An upgrade evaded the daily cooldown from the lower-tier quest");
    reset += DAY;
    player.DailyReset();
    Require(player.CanTakeQuest(highQuest, false) && !player.CanTakeQuest(basicQuest, false) &&
        !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(opposite), false), "The daily did not enforce tier and faction");
    Accept(player, giver, mastery);
    Require(player.GetQuestStatus(mastery) == QUEST_STATUS_INCOMPLETE, "The real trainer did not accept Mastering the Menagerie");

    estate.Update(16000);
    auto& previousChallenger = FindActor(player, Rotation[(reset / DAY) % Rotation.size()].Actor);
    ObjectGuid const previousGuid = previousChallenger.GetGUID();
    {
        LootPlayer visitor(KeepSession(map, "Menagerie visitor"), map, ownerId + 10, origin);
        PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
        Require(!visitor.canSeeOrDetect(&previousChallenger) && !ClickChallenge(visitor, previousChallenger),
            "A guest entered the owner's private challenge");
        visitor.GetSession()->SetPlayer(nullptr);
    }
    pet->Health = 1000;
    auto* previousBattle = ClickChallenge(player, previousChallenger);
    Require(previousBattle, "The daily-reset trial could not enter the real battle");
    reset += DAY;
    DriveCombat(*previousBattle, player, true);
    Require(!player.GetItemCount(Mark), "A battle from the previous day granted the new day's item");
    estate.RemoveMenagerieActors(map);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(previousGuid), "Leaving the garrison did not remove the old private challenger");

    for (size_t day = 0; day < Rotation.size(); ++day, reset += DAY)
    {
        auto const& challenge = Rotation[(reset / DAY) % Rotation.size()];
        estate.Update(16000);
        map.RemoveAllObjectsInRemoveList();
        auto& actor = FindActor(player, challenge.Actor);
        pet->Health = 1000;
        auto* battle = ClickChallenge(player, actor);
        Require(battle && battle->PveBattleType == PVE_PETBATTLE_TRAINER && !player.GetItemCount(Mark),
            "Challenge click failed or awarded the item before victory");
        auto& opponents = *battle->Teams[PETBATTLE_PVE_TEAM_ID];
        Require(opponents.OwnerGuid == actor.GetGUID(), "The battle did not bind the day's challenger");
        size_t count = 0;
        for (uint32 species : challenge.Species)
            if (species)
            {
                auto const& member = *opponents.TeamPets[count++];
                Require(member.Species == species && member.Level == 25 && member.Breed == 3 && member.DisplayModelID &&
                    member.Abilities[0] && member.Abilities[1] && member.Abilities[2], "Rotating team lost native species, stats, model or abilities");
            }
        Require(opponents.TeamPetCount == count, "Unexpected number of pets on rotating team");
        if (day == 0)
        {
            DriveCombat(*battle, player, false);
            Require(!player.GetItemCount(Mark), "A loss awarded the mastery mark");
        }
        else if (day == 1)
        {
            battle->Begin();
            WorldPackets::BattlePet::PetBattleInput leave{WorldPacket(CMSG_PET_BATTLE_INPUT)};
            leave.Round = battle->Turn - 1;
            leave.MoveType = 0;
            leave.IgnoreAbandonPenalty = true;
            player.GetSession()->HandlePetBattleInput(leave);
            Require(!player._petBattleId && !player.GetItemCount(Mark), "Forfeit awarded the mastery mark");
        }
        else if (day == 2)
        {
            Abandon(player, mastery);
            Move(player, giver.GetPosition());
            Accept(player, giver, mastery);
            DriveCombat(*battle, player, true);
            Require(!player.GetItemCount(Mark), "A pre-abandon fight credited the new quest attempt");
        }
        else if (day + 1 == Rotation.size())
            DriveCombat(*battle, player, true);
        else
        {
            battle->Begin();
            battle->Finish(PETBATTLE_TEAM_1, true, true);
        }
    }

    Require(player.GetItemCount(Mark) == 1 && player.GetQuestStatus(mastery) == QUEST_STATUS_COMPLETE,
        "Real victory did not deliver the one original quest item");
    Move(player, giver.GetPosition());
    Reward(player, giver, mastery);
    Reward(player, giver, mastery);
    Require(!player.GetItemCount(Mark) && player.GetItemCount(PetSupplies) == 1 && player.IsQuestDailyRewarded(mastery),
        "Real turn-in did not consume the mark and award exactly one Big Bag of Pet Supplies");
    plot->BuildingInfo.PacketInfo->GarrBuildingID = 167;
    Require(!player.CanTakeQuest(basicQuest, false), "A building-tier change evaded the shared daily cooldown");
    reset += DAY;
    player.DailyReset();
    Require(player.CanTakeQuest(basicQuest, false), "The next daily reset failed to unlock the lower-tier daily");
    verifyBasicDaily();
    std::cout << "SITE mastery " << mastery << " all fifteen teams, real pests, loss, forfeiture, stale attempt and one real reward\n";
}

void CheckMenagerie()
{
    PrepareInputs();
    CheckFaction(false);
    CheckFaction(true);
    std::cout << "PASS faction-specific Menagerie admission, full rotation, and original reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMenagerie, false); }
