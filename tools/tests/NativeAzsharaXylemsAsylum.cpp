#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_azshara_pinnacle();

namespace
{
constexpr uint32 Asylum = 14299, FindAzuregos = 14389;
constexpr uint32 Retreat = 201606, SeeTower = 69952, TowerPortal = 69953;
constexpr uint32 SharedPortal = 195364, SharedPortalSpawn = 665941;

void LoadAsylum(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14389,14390,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(146770234,250500,378778)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=665941");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195364,201606)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=36361");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=36361");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=69953");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=69952");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=69952");
    if (migration)
    {
        for (auto const* name : {"gameobject_template", "spell_target_position", "spell_script_names", "spell_area"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Asylum migration requires shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Asylum migration must load");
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
    LoadMulgoreQuestTemplates(quests, 16);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_azshara_pinnacle();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146770235);
    HashMapHolder<GameObject>::SetSize(SharedPortalSpawn + 128);
    sObjectMgr->GetGenerator<HighGuid::GameObject>()->Set(SharedPortalSpawn + 1);
}

void CheckAsylum()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_ASYLUM_BASELINE");
    LoadAsylum(std::getenv("LEGION_AZSHARA_ASYLUM_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* summit = Spawn(map, 36361, 146770234);
    auto* joanna = Spawn(map, 36372, 250500);
    auto const* placement = sObjectMgr->GetGOData(SharedPortalSpawn);
    Require(summit && joanna && placement && placement->id == SharedPortal,
        "The original summit giver, tower receiver and shared portal must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* shared = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, SharedPortal, SharedPortalSpawn));
    Require(shared, "The existing summit portal must publish");
    LootPlayer visitor(KeepSession(map, "Xylem's Asylum"), map, 361447, summit->GetPosition());
    PrepareVisitor(visitor, RACE_GOBLIN);
    visitor.SetClass(CLASS_HUNTER);
    visitor.SetLevel(22);
    visitor.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    visitor.GetSession()->SetServerControlledPlayer();
    auto talkTo = [&](LootPlayer& player, Creature& actor)
    {
        VisitMulgore(player, actor);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
    };
    auto findRetreat = [&]
    {
        std::list<GameObject*> portals;
        summit->GetGameObjectListWithEntryInGrid(portals, Retreat, 30.0f);
        portals.remove_if([&](GameObject const* portal)
        {
            return portal->IsQuestObjectExpired() || !portal->CanTargetQuestObject(&visitor);
        });
        Require(portals.size() <= 1, "The same accepted quest may publish only one retreat");
        return portals.empty() ? nullptr : portals.front();
    };
    talkTo(visitor, *summit);
    Require(!findRetreat() && !visitor.HasAura(SeeTower), "Talking before quest acceptance must leave the trial portal unchanged");
    for (uint32 prerequisite : {14296,14300,24478,24479})
        visitor.SetRewardedQuest(prerequisite);
    Accept(visitor, *summit, Asylum);
    Require(visitor.IsActiveQuest(Asylum), "Xylem must issue the accepted Asylum quest");
    if (baseline)
    {
        Require(!findRetreat() && !visitor.HasAura(SeeTower) && !sSpellMgr->GetSpellTargetPosition(TowerPortal),
            "Expected broken baseline: accepting Asylum opens no tower portal and has no destination");
        std::cout << "EXPECTED COUNTERFACTUAL: Xylem accepts Asylum without opening a native tower portal" << std::endl;
        return;
    }

    auto const* position = sSpellMgr->GetSpellTargetPosition(TowerPortal);
    Require(position && position->target_mapId == 1, "The native tower spell must have the verified Kalimdor destination");
    Position const arrival(position->target_X, position->target_Y, position->target_Z, position->target_Orientation);
    auto* portal = findRetreat();
    Require(portal && portal->GetGOInfo()->spellCaster.spell == TowerPortal &&
        visitor.HasAura(SeeTower, summit->GetGUID()) && !visitor.HasPendingTeleport(),
        "Acceptance must reveal the native retreat and wait for the click");
    ObjectGuid const first = portal->GetGUID();
    LootPlayer bystander(KeepSession(map, "Trial bystander"), map, 361448, summit->GetPosition());
    PrepareVisitor(bystander, RACE_GOBLIN);
    bystander.SetLevel(22);
    bystander.GetSession()->SetServerControlledPlayer();
    VisitMulgore(bystander, *shared);
    VisitMulgore(visitor, *portal);
    Require(!bystander.canSeeOrDetect(portal) && bystander.canSeeOrDetect(shared) &&
        !visitor.canSeeOrDetect(shared) && visitor.canSeeOrDetect(portal),
        "Only the accepted player must see the retreat in place of the shared gateway");
    talkTo(bystander, *summit);
    Accept(bystander, *summit, Asylum);
    std::list<GameObject*> allRetreats;
    summit->GetGameObjectListWithEntryInGrid(allRetreats, Retreat, 30.0f);
    auto other = std::ranges::find_if(allRetreats, [&](GameObject const* opened)
    {
        return opened->CanTargetQuestObject(&bystander);
    });
    Require(allRetreats.size() == 2 && other != allRetreats.end() && (*other)->GetGUID() != first &&
        !visitor.canSeeOrDetect(*other) && !bystander.canSeeOrDetect(portal) && bystander.canSeeOrDetect(*other),
        "Two accepted players must see only their own retreats");
    ObjectGuid const otherGuid = (*other)->GetGUID();
    talkTo(visitor, *summit);
    Require(findRetreat() && findRetreat()->GetGUID() == first, "A second conversation must retain the existing retreat");

    auto const oldAttempt = visitor.GetQuestCancellationReceipt(Asylum);
    Abandon(visitor, Asylum);
    auto* old = map.GetGameObject(first);
    Require(oldAttempt->load() && (!old || old->IsQuestObjectExpired()), "Abandoning must expire the original portal");
    auto* stillOpen = map.GetGameObject(otherGuid);
    Require(stillOpen && bystander.canSeeOrDetect(stillOpen), "An unrelated accepted player must retain their portal");
    visitor.UpdateZone(16, 4801);
    Require(visitor.canSeeOrDetect(shared), "The trial gateway must return after abandonment");
    Accept(visitor, *summit, Asylum);
    portal = findRetreat();
    Require(portal && portal->GetGUID() != first, "Reacceptance must open a new scoped retreat");
    ObjectGuid const expired = portal->GetGUID();
    portal->Delete();
    map.RemoveAllObjectsInRemoveList();
    talkTo(visitor, *summit);
    portal = findRetreat();
    Require(portal && portal->GetGUID() != expired && !visitor.HasPendingTeleport(), "Missing portal recovery must wait for the owner's click");

    VisitMulgore(visitor, *portal);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = portal->GetGUID();
    visitor.GetSession()->HandleGameObjectUse(use);
    Require(visitor.IsBeingTeleportedNear() && visitor.GetTeleportDest().GetExactDist(&arrival) < 0.1f &&
        visitor.GetExactDist(joanna) > 100.0f, "Only the native portal click must request the tower transfer");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = visitor.GetGUID();
    visitor.GetSession()->HandleMoveTeleportAck(ack);
    float const floor = visitor.GetHeight(arrival.GetPositionX(), arrival.GetPositionY(), arrival.GetPositionZ() + 1.0f, true, 4.0f);
    Require(std::abs(floor - arrival.GetPositionZ()) < 0.7f && visitor.GetExactDist(joanna) < 5.0f &&
        visitor.IsWithinLOSInMap(joanna) && !visitor.HasAura(SeeTower),
        "Acknowledgement must place the player on Joanna's accessible floor and remove her summit reveal");

    Quest const* quest = sQuestDataStore->GetQuestTemplate(Asylum);
    Require(quest, "The original Asylum quest must load");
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
    reward.QuestGiverGUID = joanna->GetGUID();
    reward.QuestID = Asylum;
    reward.ItemChoiceID = choice;
    visitor.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(visitor.GetQuestRewardStatus(Asylum), "Tower Joanna must accept the completed transport quest");
    Accept(visitor, *joanna, FindAzuregos);
    Require(visitor.IsActiveQuest(FindAzuregos), "The normal hand-in must unlock the spirit refuge quest");
    std::cout << "PASS Xylem retreat publication, personal portal, native teleport and Joanna handoff" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAsylum, false); }
