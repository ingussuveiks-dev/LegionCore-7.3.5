#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_azshara_pinnacle();

namespace
{
constexpr uint32 Pinnacle = 14413;
constexpr uint32 WatchYourStep = 14296;
constexpr uint32 Energized = 68613;
constexpr uint32 FirstConduit = 35098;
constexpr uint32 Conduit = 195365;
constexpr uint32 FirstAscentTrap = 665096;
constexpr uint32 LatentEnergy = 196407;
constexpr uint32 ForceEnergyJump = 68584;

void LoadPinnacle(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(254633,146770234)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject "
        "WHERE map=1 AND zoneId=16 AND id IN(195365,196407) AND areaId=4801");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195365,196407)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36334,36361)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36334,36361)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=68583");
    if (migration)
    {
        for (auto const* name : {"gameobject_template", "spell_script_names", "creature_template", "smart_scripts"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Pinnacle migration requires shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Pinnacle migration must load");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146770235);
    HashMapHolder<GameObject>::SetSize(665527);
    if (!std::getenv("LEGION_AZSHARA_PINNACLE_BASELINE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_azshara_pinnacle();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
}

GameObject* SpawnObject(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "Expected Arcane Pinnacle placement");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
}

void UseConduit(Player& player, GameObject const& conduit)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = conduit.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckPinnacle()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_PINNACLE_BASELINE");
    LoadPinnacle(std::getenv("LEGION_AZSHARA_PINNACLE_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* guide = Spawn(map, 36334, 254633);
    auto* summit = Spawn(map, 36361, 146770234);
    auto* conduit = SpawnObject(map, Conduit, FirstConduit);
    auto* pad = SpawnObject(map, LatentEnergy, FirstAscentTrap);
    Require(guide && summit && conduit && pad, "Both Xylem actors, the first conduit and the first ascent pad must publish");
    LootPlayer visitor(KeepSession(map, "Arcane Pinnacle"), map, 361447, guide->GetPosition());
    PrepareVisitor(visitor, RACE_GOBLIN);
    visitor.SetLevel(22);
    visitor.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    visitor.GetSession()->SetServerControlledPlayer();
    visitor.SetRewardedQuest(Pinnacle);
    VisitMulgore(visitor, *guide);
    Accept(visitor, *guide, WatchYourStep);
    Require(visitor.GetQuestStatus(WatchYourStep) == QUEST_STATUS_INCOMPLETE, "The guide must offer the real ascent quest");
    VisitMulgore(visitor, *conduit);
    conduit->Update(1000);
    UseConduit(visitor, *conduit);
    Tick(visitor, 500);
    auto* charge = visitor.GetAura(Energized);
    Require(charge && charge->GetStackAmount() == 1, "The native conduit must apply the first Energized stack");

    if (baseline)
    {
        VisitMulgore(visitor, *pad);
        pad->Update(1000);
        pad->Update(1000);
        Tick(visitor, 200);
        Require(pad->GetGOInfo()->trap.spell != ForceEnergyJump && visitor.movespline->Finalized(),
            "Expected broken baseline: the first ascent pad does not launch the participant");

        VisitMulgore(visitor, *summit);
        summit->AI()->UpdateAI(5001);
        summit->AI()->UpdateAI(5001);
        Require(visitor.GetQuestStatus(WatchYourStep) == QUEST_STATUS_COMPLETE && visitor.GetAura(Energized)->GetStackAmount() == 1,
            "Expected broken baseline: the summit timer credits the quest with one Energized stack");
        std::cout << "EXPECTED COUNTERFACTUAL: the pad does not launch and the summit grants credit below six charges" << std::endl;
        return;
    }

    auto visitSummit = [&]
    {
        VisitMulgore(visitor, *summit);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = summit->GetGUID();
        visitor.GetSession()->HandleGossipHelloOpcode(hello);
        summit->AI()->UpdateAI(5500);
    };
    visitSummit();
    Require(visitor.GetQuestStatus(WatchYourStep) == QUEST_STATUS_INCOMPLETE, "The summit must require six native charges");

    struct Jump
    {
        uint32 Pad;
        uint32 Receiver;
        uint32 ConduitSpawn;
    };
    Jump const route[] = {
        {35183, 254633, 0}, {665096, 35120, 35120}, {665101, 665102, 0},
        {665102, 35122, 35122}, {665522, 665307, 0}, {665307, 35100, 35100},
        {665308, 665310, 0}, {665310, 35099, 35099}, {665312, 665313, 0},
        {665313, 35123, 35123}, {665526, 35123, 0}, {665314, 146770234, 0},
    };
    uint8 stacks = 1;
    for (auto const& jump : route)
    {
        auto* source = SpawnObject(map, LatentEnergy, jump.Pad);
        Require(source && source->GetGOInfo()->trap.spell == ForceEnergyJump, "Each placed pad must use native 68584");
        Move(visitor, source->GetPosition());
        source->Update(6000);
        source->Update(6000);
        if (visitor.movespline->Finalized())
        {
            std::cerr << "Pad " << jump.Pad << " state=" << uint32(source->getLootState())
                << " player area=" << visitor.GetAreaId() << " pad area=" << source->GetAreaId()
                << " distance=" << visitor.GetExactDist(source)
                << " world trigger=" << (source->FindNearestCreature(WORLD_TRIGGER, 0.5f) != nullptr) << std::endl;
            Require(false, "The real trap must launch the participant from its placed pad");
        }
        auto const landing = visitor.movespline->FinalDestination();
        WorldObject const* receiver = nullptr;
        if (jump.Receiver == 254633 || jump.Receiver == 146770234)
            receiver = jump.Receiver == 254633 ? guide : summit;
        else
            receiver = SpawnObject(map, jump.ConduitSpawn || jump.Receiver == 35123 ? Conduit : LatentEnergy, jump.Receiver);
        Require(receiver && receiver->GetExactDist(landing.x, landing.y, landing.z) < 8.0f,
            "The native jump must target the next walking platform");
        Require(std::abs(visitor.GetHeight(landing.x, landing.y, landing.z + 1.0f, true, 4.0f) - landing.z) < 1.0f,
            "The jump must land on the extracted ground");
        Tick(visitor, 12000);
        Require(visitor.movespline->Finalized() && visitor.GetExactDist(landing.x, landing.y, landing.z) < 1.0f,
            "The native spline must reach the intended ground endpoint");
        if (jump.ConduitSpawn)
        {
            auto* nextConduit = SpawnObject(map, Conduit, jump.ConduitSpawn);
            VisitMulgore(visitor, *nextConduit);
            UseConduit(visitor, *nextConduit);
            Tick(visitor, 300);
            Require(visitor.GetAura(Energized) && visitor.GetAura(Energized)->GetStackAmount() == ++stacks,
                "Each real conduit must add its native charge");
        }
    }
    Require(stacks == 6, "The ascent must exercise all six conduits");
    visitSummit();
    Require(visitor.GetQuestStatus(WatchYourStep) == QUEST_STATUS_COMPLETE, "Six charges at the real summit must award completion");
    Quest const* quest = sQuestDataStore->GetQuestTemplate(WatchYourStep);
    Require(quest, "The original Pinnacle quest must load");
    uint32 choice = quest->RewardChoiceItemId[0];
    if (!choice)
        if (auto package = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto item : *package)
                if (visitor.CanSelectQuestPackageItem(item))
                {
                    choice = item->ItemID;
                    break;
                }
    if (!choice)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            choice = fallback->front()->ItemID;
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = summit->GetGUID();
    reward.QuestID = WatchYourStep;
    reward.ItemChoiceID = choice;
    visitor.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(visitor.GetQuestRewardStatus(WatchYourStep) && !visitor.HasAura(Energized),
        "The native reward must retain quest history and clear Energized");
    std::cout << "PASS Arcane Pinnacle pads, six native conduit charges and summit credit" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPinnacle, false); }
