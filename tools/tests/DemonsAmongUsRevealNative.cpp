#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "GameObjectPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"

void AddSC_brokenIslands();

struct JaceInvokerQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(JaceInvokerQueueTag);
};
template struct FixtureAccess<JaceInvokerQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 EasternKingdoms = 0, Stormwind = 1519, Keep = 6292;
constexpr uint32 Quest = 40593, Jace = 100675, JaceSpawn = 344579, Clue = 111585;
constexpr uint32 Assassin = 100449, AssassinSpawn = 344595;
constexpr uint32 SceneSpell = 225500, Scene = 1445, Detection = 100616, Invisibility = 89302;
Position const Route{-8369.1f, 239.8f, 157.979f, 5.39821f};

void CompleteKeepQuest(NativePlayer& player, Map& map)
{
    for (uint32 spawn : {344583, 344584, 344585, 344586, 344587})
    {
        auto* target = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, 100993, spawn));
        Require(target && target->IsAlive() && player.canSeeOrDetect(target) && player.IsValidAttackTarget(target),
            "An original infiltrator could not be attacked after the scene");
        target->LowerPlayerDamageReq(uint32(target->GetMaxHealth()));
        target->SetLootRecipient(&player);
        player.Kill(target, false);
    }
    player.Unit::Update(100);
    Require(player.GetQuestObjectiveData(Quest, 100993) == 5 && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
        "The original infiltrator deaths failed or skipped the portals");

    for (auto const& [entry, spawn] : {std::pair{246706u, 128708u}, std::pair{246707u, 127440u}})
    {
        auto const* placement = sObjectMgr->GetGOData(spawn);
        Require(placement, "An original Legion portal placement is missing");
        map.LoadGrid(placement->posX, placement->posY);
        auto* portal = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, entry, spawn));
        Require(portal, "An original Legion portal did not publish");
        map.PlayerRelocation(&player, portal->GetPositionX(), portal->GetPositionY(), portal->GetPositionZ(), portal->GetOrientation());
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = portal->GetGUID();
        player.GetSession()->HandleGameObjectUse(use);
        player.GetSession()->HandleGameObjectUse(use);
        Require(player.GetQuestObjectiveData(Quest, entry) == 1, "The original portal did not credit exactly once");
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && !player.HasAura(Detection),
        "The original portals did not finish the quest and remove the detector");
    auto* receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, 100429, 344578));
    Require(receiver && receiver->IsAlive(), "The original Stormwind quest receiver is missing");
    map.PlayerRelocation(&player, receiver->GetPositionX(), receiver->GetPositionY(), receiver->GetPositionZ(), receiver->GetOrientation());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Quest;
    reward.QuestGiverGUID = receiver->GetGUID();
    auto const* quest = sQuestDataStore->GetQuestTemplate(Quest);
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
            {
                reward.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    Require(reward.ItemChoiceID, "The original reward package has no choice for the fixture");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Quest) && player.HasItemCount(reward.ItemChoiceID, 1),
        "The original Stormwind quest receiver did not grant the selected reward");
    player.DestroyItemCount(reward.ItemChoiceID, 1, true);
    auto inventory = CharacterDatabase.BeginTransaction();
    player.SaveInventoryAndGoldToDB(inventory);
    CharacterDatabase.CommitTransaction(inventory);
    std::cout << "PASS Demons Among Us original infiltrators, both portals and reward\n";
}

void CheckScene(bool baseline, bool fullQuest)
{
    Map map(EasternKingdoms, 311, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Demons Among Us scene fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, fullQuest ? 405930 : 101, Route);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_NIGHTELF);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    player.setFactionForRace(RACE_NIGHTELF);
    player.SetLevel(100);
    if (fullQuest)
        player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(zone == Stormwind && area == Keep, "The Jace position is not in Stormwind Keep");
    player.UpdateZone(zone, area);
    player.SetPhaseId({1139, 5552}, false);
    Creature* jace = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Jace, JaceSpawn));
    Creature* assassin = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Assassin, AssassinSpawn));
    Require(jace && jace->AI() && assassin && assassin->HasAura(Invisibility) && player.InSamePhase(assassin),
        "The actual Jace and invisible Keep actor could not load");
    Require(!player.HasAura(Detection) && !player.canSeeOrDetect(assassin), "The actor was already revealed before the quest");
    if (fullQuest)
    {
        player.SetRewardedQuest(40517);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestID = Quest;
        accept.QuestGiverGUID = jace->GetGUID();
        player.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Jace did not offer the original quest");
    }
    else
    {
        player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, Quest);
    }
    player.UpdateArea(Keep);
    Require(!player.HasAura(Detection) && !player.canSeeOrDetect(assassin), "Quest acceptance bypassed Jace's scene");
    jace->AI()->sGossipSelect(&player, 19134, 0);
    Require(player.GetQuestObjectiveData(Quest, Clue) == 1, "The real Jace option did not record its objective");
    (player.*Access(JaceInvokerQueueTag{})).Update(250);
    player.m_Events.Update(20);
    Require(player.HasAura(SceneSpell), "The real Jace option did not start its native scene");
    Require(!player.HasAura(Detection), "Starting the presentation bypassed its trigger");
    player.CompleteActiveSpellScene(Scene);
    Require(!player.HasAura(SceneSpell) && player.HasAura(Detection) == !baseline,
        "Native scene completion did not match the expected invisibility detector");
    player.SetPhaseId({1139, 5552}, false);
    Require(player.canSeeOrDetect(assassin) == !baseline, "The actual Stormwind Keep actor visibility was not updated");
    Require(!player.GetQuestObjectiveData(Quest, 100993) && !player.GetQuestObjectiveData(Quest, 246706) &&
        !player.GetQuestObjectiveData(Quest, 246707), "The reveal granted unearned combat or portal credit");
    if (fullQuest)
        CompleteKeepQuest(player, map);
    else
    {
        player.SetQuestStatus(Quest, QUEST_STATUS_COMPLETE);
        Require(!player.HasAura(Detection), "The finished quest kept its detection aura");
        player.RemoveActiveQuest(Quest);
    }
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL the real Jace scene cannot apply detection" :
        "PASS native Jace gossip and scene reveal the actual Stormwind Keep actor") << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        bool const baseline = std::getenv("DEMONS_REVEAL_BASELINE") != nullptr;
        bool const fullQuest = !baseline && std::getenv("DEMONS_FULL_QUEST") != nullptr;
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadTrinityStrings();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        if (fullQuest)
        {
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344578,344579,344583,344584,344585,344586,344587,344595)");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(128708,127440)");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40593");
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=40593");
        }
        else
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344579,344595)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(100675,100449)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=100675 AND source_type=0");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=1445");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_brokenIslands();
        sScriptMgr->SwapScriptContext(true);
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatureTemplateAddons();
        sObjectMgr->LoadCreatures();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sSpellMgr->LoadSpellAreas();
        sSpellMgr->LoadSpellScene();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, AssassinSpawn + 1);
        if (fullQuest)
        {
            auto identity = CharacterDatabase.Query("SELECT @@port,DATABASE()");
            Require(identity && identity->Fetch()[0].GetUInt32() != 3306 &&
                identity->Fetch()[1].GetString() == "fixture_char", "Use the isolated character fixture for the real reward");
            CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
            CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
            sObjectMgr->LoadPlayerInfo();
            ObjectAccessor::SetGuidSize(HighGuid::GameObject, 128709);
            sObjectMgr->LoadGameobjects();
            sQuestDataStore->LoadCreatureQuestRelations();
            sQuestDataStore->LoadCreatureInvolvedRelations();
            sSpellMgr->LoadSpellProcEvents();
            sSpellMgr->LoadSpellProcs();
            sSpellMgr->LoadSpellPrcoCheck();
            sAchievementMgr->LoadCriteriaList();
            sAchievementMgr->LoadCompletedAchievements();
        }
        std::unordered_map<uint32, std::vector<uint32>> maps{{EasternKingdoms, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckScene(baseline, fullQuest);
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
