#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "../../src/server/scripts/Legion/field_medic.h"

namespace
{
struct Route
{
    uint32 Quest;
    uint32 Letter;
    uint32 Resources;
    ObjectGuid::LowType FirstSpawn;
    uint8 PatientCount = 1;
};

constexpr Route Routes[]{
    {41985,139529,15,25300800}, {42058,139531,30,25300801}, {42215,139530,25,25300802},
    {42245,139521,25,25300803}, {42250,139520,15,12809400}, {42255,139522,20,25300804},
    {42303,139526,15,25300805}, {42308,139527,20,25300806}, {42309,139528,20,25300807,5},
    {42323,139523,15,25300812}, {42333,139524,30,25300813}, {42334,139525,45,25300814,5}};

class MedicPlayer : public DungeonPlayer
{
public:
    using DungeonPlayer::DungeonPlayer;
    ~MedicPlayer()
    {
        for (auto item : {136654u, 133940u, 133942u, 136653u})
            DestroyItemCount(item, GetItemCount(item), true);
    }
};

void FinishCast(DungeonPlayer& player)
{
    for (unsigned index = 0; index < 65; ++index)
        player.Unit::Update(50);
}

void Heal(DungeonPlayer& player, Creature& patient, bool available, bool finish = true)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = patient.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    Require((player.PlayerTalkClass->GetGossipOptionAction(0) == FieldMedic::TreatAction) == available,
        "Unexpected treatment menu availability");
    if (!available)
        return;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = patient.GetGUID();
    player.GetSession()->HandleGossipSelectOption(select);
    if (finish)
        FinishCast(player);
}

void Run(Route const& route, uint8 race)
{
    Map map(1220, 410 + race, 0, DIFFICULTY_NONE);
    MedicPlayer player(map, race, 300 + race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    bool const requiresMaxSkill = route.Quest == 42058 || route.Quest == 42333 || route.Quest == 42334;
    uint16 const expectedSkill = requiresMaxSkill ? 800 : 780;
    player.SetSkill(SKILL_FIRST_AID, 10, requiresMaxSkill ? 800 : 775, 800);
    Require(player.AddItem(route.Letter, 1), "The original starting letter could not be stored");
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The genuine letter did not start its quest");

    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(!player.CanRewardQuest(quest, false), "An unfinished treatment quest was rewardable");
    uint32 const before = player.GetCurrency(1220);
    for (uint8 n = 0; n < route.PatientCount; ++n)
    {
        auto const spawn = route.FirstSpawn + n;
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        Require(data, "The placed patient is missing");
        map.PlayerRelocation(&player, data->posX, data->posY, data->posZ, data->orientation);
        auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1220, data->id, spawn));
        if (!creature)
        {
            auto placed = std::make_unique<Creature>();
            Require(placed->LoadCreatureFromDB(spawn, &map), "Could not load the real patient");
            creature = placed.release();
        }
        auto const* patient = FieldMedic::Find(creature->GetEntry());
        Require(patient && patient->Quest == route.Quest, "Incorrect patient or quest");
        auto const* recipe = sSpellMgr->GetSpellInfo(patient->Care.Recipe);
        Require(recipe, "Missing native recipe");
        if (!n)
            player.learnSpell(patient->Care.Recipe, false);
        Require(player.HasSpell(patient->Care.Recipe), "The learned treatment was unavailable");
        Heal(player, *creature, false);
        for (std::size_t i = 0; i < MAX_SPELL_REAGENTS; ++i)
            if (recipe->Reagents.Reagent[i] > 0)
                Require(player.AddItem(recipe->Reagents.Reagent[i], recipe->Reagents.ReagentCount[i]), "Could not supply the native material");
        if (route.Quest == 41985)
        {
            Heal(player, *creature, true, false);
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(route.Quest);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            Require(player.AddItem(route.Letter, 1) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
                "Could not reaccept the letter after abandoning treatment");
            FinishCast(player);
            creature->AI()->UpdateAI(5000);
            Require(!player.GetQuestObjectiveData(route.Quest, patient->Credit) && player.GetItemCount(136654) == 3,
                "An earlier treatment crossed attempts or consumed materials after cancellation");
        }
        Heal(player, *creature, true);
        Require(player.GetQuestObjectiveData(route.Quest, patient->Credit) == n + 1, "A real treatment spell did not credit the patient");
        Heal(player, *creature, false);
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The treatment route did not finish");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = player.GetGUID();
    reward.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    std::cout << "REWARD " << route.Quest << ' ' << player.GetQuestRewardStatus(route.Quest) << ' '
              << player.GetCurrency(1220) - before << ' ' << player.GetSkillValue(SKILL_FIRST_AID) << '\n';
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetCurrency(1220) == before + route.Resources &&
        player.GetSkillValue(SKILL_FIRST_AID) == expectedSkill, "Native reward did not give the expected resources and skill gain");
    Require(!player.GetItemCount(136654), "The original Field Pack cost was not consumed");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetCurrency(1220) == before + route.Resources && player.GetSkillValue(SKILL_FIRST_AID) == expectedSkill,
        "The restored reward paid twice");
    std::cout << "PASS item adoption, gated treatment and reward, quest " << route.Quest << ", race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto database = CharacterDatabase.Query("SELECT DATABASE()");
        Require(database && database->Fetch()[0].GetString() == "fixture_char", "Expected isolated character schema");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=12809400 OR guid BETWEEN 25300800 AND 25300818");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        FieldMedic::Register();
        sScriptMgr->SwapScriptContext(true);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 25300819);
        std::unordered_map<uint32, std::vector<uint32>> maps{{1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        for (auto const& route : Routes)
        {
            std::cout << "CHECK " << route.Quest << '\n';
            Run(route, RACE_HUMAN);
            Run(route, RACE_ORC);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
