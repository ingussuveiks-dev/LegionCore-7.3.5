#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "LeaderHozen.h"
#include "LootMgr.h"
#include "SmartScriptMgr.h"
#include <fstream>

void AddSC_the_leader_hozen();

namespace
{
using namespace LeaderHozen;

constexpr uint32 Previous = 30611;
constexpr uint32 Controller = 60216;
constexpr uint32 Tassle = 60212;
constexpr uint32 Yakshoe = 60213;
constexpr uint32 StoryYeti = 60217;
constexpr uint32 Spectator = 60598;
constexpr uint32 SpectatorSpawn = 212487;
constexpr uint32 OtherRabbitsfoot = 243212;
Position const ArenaEntrance{2975.0f,1957.0f,643.25f,0.5f};
std::string UpdateFile;

void LoadDookerDome()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(30611,30612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(212482,212487,243210,243211,243212)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30611,30612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30611,30612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureId IN(60188,60213)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=60188");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Dooker Dome migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete Dooker Dome migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30611,30612)");
    LoadBarrensQuests(sql.c_str(), 2);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(30611,30612)");
    Require(addons && addons->GetRowCount() == 2, "The original Dooker Dome quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_leader_hozen();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LoadLootTemplates_Creature();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, OtherRabbitsfoot + 1);
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && creature->IsAlive() &&
            !creature->IsDespawn() && !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

void TickArena(LootPlayer& player, Creature& anchor, uint32 duration)
{
    Map* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        anchor.Update(100);
        for (auto entry : {Controller, Tassle, Yakshoe, StoryYeti, Boss})
        {
            auto const owned = *player.GetSummonList(entry);
            for (auto const& guid : owned)
                if (auto* actor = map->GetCreature(guid); actor && actor->IsInWorld() && !actor->IsPreDelete())
                    actor->Update(100);
        }
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void EnterArena(LootPlayer& player, Creature& anchor)
{
    Move(player, ArenaEntrance);
    anchor.AI()->MoveInLineOfSight_Safe(&player);
}

void VerifyLure(LootPlayer& player, Creature& anchor)
{
    EnterArena(player, anchor);
    Require(PersonalActor(player, Tassle) && PersonalActor(player, Yakshoe) && PersonalActor(player, StoryYeti) &&
        anchor.ShouldHideFor(player.GetGUID()) && !player.GetQuestObjectiveData(QuestId, Chomp) && !PersonalActor(player, Boss),
        "The arena did not begin with its real lure actors before credit and boss publication");

    for (uint32 elapsed = 0; elapsed < 18000 && !PersonalActor(player, Boss); elapsed += 100)
        TickArena(player, anchor, 100);
    Require(player.GetQuestObjectiveData(QuestId, Chomp) == 1 && !player.GetQuestObjectiveData(QuestId, Boss) &&
        PersonalActor(player, Boss), "The actual lure movement did not lead to Chomp credit and the Ook of Dook");
}

void CheckFaction(LootPlayer& player, LootPlayer& visitor, Creature& anchor, Creature& offer, Creature& receiver,
    Creature& otherRabbitsfoot, Creature& spectator, bool petKiller)
{
    EnterArena(player, anchor);
    Require(!PersonalActor(player, StoryYeti) && !anchor.ShouldHideFor(player.GetGUID()),
        "The arena started for a player without The Leader Hozen");
    Move(player, offer.GetPosition());
    player.RewardQuest(sQuestDataStore->GetQuestTemplate(Previous), 0, &offer, false);
    Move(player, otherRabbitsfoot.GetPosition());
    Accept(player, otherRabbitsfoot, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "An unrelated Rabbitsfoot offered the quest");
    Move(player, offer.GetPosition());
    Accept(player, offer, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The arena's Rabbitsfoot did not start the quest");

    if (!petKiller)
    {
        EnterArena(player, anchor);
        Require(PersonalActor(player, StoryYeti), "The abandonment case did not start with the actual lure");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(QuestId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TickArena(player, anchor, 200);
        Require(!anchor.ShouldHideFor(player.GetGUID()) && !PersonalActor(player, StoryYeti) && !PersonalActor(player, Boss),
            "Abandoning left personal actors or the hidden arena anchor");
        Move(player, offer.GetPosition());
        Accept(player, offer, QuestId);
    }

    VerifyLure(player, anchor);
    auto* boss = PersonalActor(player, Boss);
    Require(boss && player.IsValidAttackTarget(boss) && spectator.ShouldHideFor(player.GetGUID()),
        "The original boss could not be attacked or its spectator duplicate remained visible");
    EnterArena(visitor, anchor);
    Require(!visitor.IsValidAttackTarget(boss) && !anchor.ShouldHideFor(visitor.GetGUID()) &&
        !spectator.ShouldHideFor(visitor.GetGUID()), "The arena changed the view or combat eligibility of a bystander");

    if (petKiller)
    {
        Move(player, receiver.GetPosition());
        TickArena(player, anchor, 200);
        Require(!PersonalActor(player, Boss) && !anchor.ShouldHideFor(player.GetGUID()), "Leaving the arena retained a private boss");
        EnterArena(player, anchor);
        boss = PersonalActor(player, Boss);
        Require(boss && !PersonalActor(player, StoryYeti) && player.GetQuestObjectiveData(QuestId, Chomp) == 1,
            "Re-entry repeated Chomp or lost the existing first objective");

        LootPet pet(player, *player.GetMap());
        pet.SetLevel(player.getLevel());
        pet.SetEffectiveLevel(player.GetEffectiveLevel());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.DealDamage(boss, 10000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(boss, 10000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    TickArena(player, anchor, 600);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Boss) == 1 &&
        !anchor.ShouldHideFor(player.GetGUID()) && !spectator.ShouldHideFor(player.GetGUID()),
        "The real boss death did not complete the quest and release its scene");
    Move(player, offer.GetPosition());
    Reward(player, offer, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The arena giver wrongly served the return reward");
    Move(player, receiver.GetPosition());
    Reward(player, receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original map marker receiver did not award the quest");
    std::cout << "PASS faction " << unsigned(player.getRace()) << " real lure, eligible boss death and original turn-in\n";
}

void Validate()
{
    LoadDookerDome();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* anchor = Spawn(map, Chomp, ChompSpawn);
    auto* offer = Spawn(map, Rabbitsfoot, OfferSpawn);
    auto* receiver = Spawn(map, Rabbitsfoot, RewardSpawn);
    auto* other = Spawn(map, Rabbitsfoot, OtherRabbitsfoot);
    auto* spectator = Spawn(map, Spectator, SpectatorSpawn);
    for (auto race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer visitor(KeepSession(map, "Dooker Dome bystander"), map, 3061202 + race, receiver->GetPosition());
        LootPlayer player(KeepSession(map, "The Leader Hozen"), map, 3061200 + race, offer->GetPosition());
        PrepareVisitor(visitor, race);
        PrepareVisitor(player, race);
        player.SetLevel(90);
        CheckFaction(player, visitor, *anchor, *offer, *receiver, *other, *spectator, race == RACE_ORC);
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, Validate, false);
}
