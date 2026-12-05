#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "QuestPackets.h"

namespace
{
constexpr uint32 MapId = 571;
constexpr uint32 Nexus = 4120;
constexpr uint32 PriestQuest = 41629, PriestBar = 207066;
constexpr uint32 MageQuest = 42009, MageBar = 211691;
constexpr uint32 Energize = 152435;
constexpr uint32 FullEnergy = 207430;
constexpr uint32 FullEnergyCredit = 104786;

void CheckBar(uint8 race, bool priest, bool baseline)
{
    Map map(MapId, 303, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, priest ? CLASS_PRIEST : CLASS_MAGE);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    map.PlayerRelocation(&player, 3746.8f, 6944.36f, 117.375f, 0.0f);
    uint32 quest = priest ? PriestQuest : MageQuest;
    uint32 aura = priest ? PriestBar : MageBar;
    uint32 previousQuest = priest ? 41628 : 42008;
    uint32 nextQuest = priest ? 41630 : 42010;
    uint32 foreignQuest = priest ? MageQuest : PriestQuest;
    uint32 foreignAura = priest ? MageBar : PriestBar;

    player.UpdateArea(Nexus);
    Require(!player.HasAura(aura) && !player.GetMaxPower(POWER_ALTERNATE), "An unaccepted quest applied a Nexus energy bar");
    player.SetQuestStatus(foreignQuest, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, foreignQuest);
    player.UpdateArea(Nexus);
    Require(!player.HasAura(foreignAura), "An unrelated class received the other Nexus energy bar");
    player.RemoveActiveQuest(foreignQuest);
    player.SetQuestSlot(0, 0);
    player.UpdateArea(0);
    Require(!player.HasAura(aura), "Nexus energy bar applied outside the subzone");
    player.SetRewardedQuest(previousQuest);
    player.PrepareAreaQuest(Nexus);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE,
        "Nexus area offer did not start the quest after its real rewarded prerequisite");
    player.UpdateArea(Nexus);
    bool const available = !priest || !baseline;
    Require(player.HasAura(aura) == available && player.GetMaxPower(POWER_ALTERNATE) == (available ? 100 : 0),
        "Nexus alternate-power bar did not follow its active quest and class");

    Require(player.CastSpell(&player, Energize, true) == SPELL_CAST_OK, "Native Nexus energize cast failed");
    player.m_Events.Update(20);
    Require(player.GetPower(POWER_ALTERNATE) == (available ? 10 : 0), "The initial encounter receipt missed the active bar");
    player.UpdateArea(0);
    Require(!player.HasAura(aura) && !player.GetMaxPower(POWER_ALTERNATE) && !player.GetPower(POWER_ALTERNATE),
        "The Nexus area left alternate power on the player");
    player.UpdateArea(Nexus);
    Require(player.HasAura(aura) == available && !player.GetPower(POWER_ALTERNATE), "Re-entry did not start a fresh bar");

    for (int32 step = 1; step <= 10; ++step)
    {
        Require(player.CastSpell(&player, Energize, true) == SPELL_CAST_OK, "Native Nexus energize cast failed");
        player.m_Events.Update(20);
        Require(player.GetPower(POWER_ALTERNATE) == (available ? step * 10 : 0), "Native energize did not fill only the active bar");
        if (Aura* bar = player.GetAura(aura))
            bar->UpdateOwner(1000, &player);
        if (step < 10)
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.HasAura(FullEnergy) &&
                !player.GetQuestObjectiveData(quest, FullEnergyCredit), "Nexus quest completed below full power");
    }
    Require(player.GetQuestStatus(quest) == (available ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE) &&
        player.GetQuestObjectiveData(quest, FullEnergyCredit) == (available ? 1 : 0), "The existing full-bar trigger did not award exactly one quest credit");
    player.UpdateArea(Nexus);
    Require(!player.HasAura(aura) && !player.GetMaxPower(POWER_ALTERNATE), "The energy bar remained after quest completion");
    Require(player.CastSpell(&player, Energize, true) == SPELL_CAST_OK, "Native terminal energize cast failed");
    player.m_Events.Update(20);
    Require(player.GetQuestObjectiveData(quest, FullEnergyCredit) == (available ? 1 : 0) && !player.GetPower(POWER_ALTERNATE),
        "Further energy produced another credit after completion");
    if (available)
    {
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = player.GetGUID();
        reward.QuestID = quest;
        uint64 before = player.GetMoney();
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(quest) && player.GetMoney() > before &&
            player.GetQuestStatus(nextQuest) == QUEST_STATUS_INCOMPLETE, "The native self-turn-in did not reward and admit the next quest");
        uint64 rewarded = player.GetMoney();
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetMoney() == rewarded, "The same self-turn-in awarded the quest twice");
    }
    else
    {
        player.RemoveActiveQuest(quest);
        player.SetQuestSlot(0, 0);
    }
    player.UpdateArea(Nexus);
    Require(!player.HasAura(aura), "A rewarded quest or originally unavailable bar reapplied");
    std::cout << (available ? "PASS " : "EXPECTED COUNTERFACTUAL ")
              << "Nexus power-bar area and quest admission, quest " << quest << ", race " << unsigned(race) << '\n';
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
        sQuestDataStore->LoadQuestRelations();
        sSpellMgr->LoadSpellAreas();
        std::unordered_map<uint32, std::vector<uint32>> maps{{MapId, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("NEXUS_ENERGY_BASELINE") != nullptr;
        for (uint8 race : {uint8(RACE_HUMAN), uint8(RACE_UNDEAD_PLAYER)})
        {
            CheckBar(race, true, baseline);
            CheckBar(race, false, baseline);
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
