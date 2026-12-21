#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Stories = 14201;
constexpr uint32 Memories = 14215;
constexpr uint32 Sarcen = 14216;
constexpr uint32 Ring = 48835;
constexpr uint32 Stone = 48921;
constexpr uint32 Attuned = 67717;
constexpr uint32 MemoriesAura = 67704;
constexpr uint32 Kalytha = 35567;
constexpr uint32 Selwyn = 35595;
constexpr uint32 Cask = 195513;

void ApplyMennarMigration(char const* path)
{
    std::ifstream input(path);
    Require(bool(input), "The Mennar migration must be readable");
    for (auto const* table : {"spell_area", "creature_addon", "npc_text", "gossip_menu", "gossip_menu_option",
        "creature_text", "conditions", "spell_scripts", "smart_scripts"})
    {
        auto shadow = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Candidate SQL requires isolated tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,active_event,gender)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_addon ADD PRIMARY KEY (guid)");
    WorldDatabase.DirectExecute("ALTER TABLE npc_text ADD PRIMARY KEY (ID)");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu ADD PRIMARY KEY (MenuID,TextID)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        // The script table has no unique key for effect/command tuples.
        input.clear();
        input.seekg(0);
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    auto scripts = WorldDatabase.Query("SELECT COUNT(*) FROM spell_scripts WHERE id=67776 AND effIndex=0 AND command=14 AND datalong=67704");
    Require(scripts && scripts->Fetch()[0].GetUInt32() == 1, "There must be exactly one native effect-0 cleanup command");
}

void LoadMennar(char const* migration)
{
    std::string const quests = "(14201,14215,14216,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(250492,250494,251485)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon SELECT * FROM legion_world.creature_addon WHERE guid IN(250494,251485)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35567,35595)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(1,35567,35595)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(35567,35595)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=35595 OR ID IN(SELECT TextID FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35567,35595)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=34758");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195513");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195513");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(67704,67717,67776)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scripts SELECT * FROM legion_world.spell_scripts WHERE id=67776");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(67704,67717,67776)) OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(35567,35595)) "
        "OR (SourceTypeOrReferenceId=4 AND SourceGroup=195513) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14215,14216)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35567,35595))");
    if (migration)
        ApplyMennarMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 10);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellAreas();
    if (migration)
        sScriptDataStore->LoadSpellScripts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);

    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

bool Talk(LootPlayer& player, Creature& npc)
{
    VisitMulgore(player, npc);
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = npc.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const menu = npc.GetCreatureTemplate()->GossipMenuId;
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    if (gossip.GetMenuId() != menu || !gossip.GetItem(0))
        return false;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = npc.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Tick(player, 1500);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    return true;
}

bool OpenCask(LootPlayer& player, GameObject& cask)
{
    VisitMulgore(player, cask);
    cask.Update(10000);
    player.CastSpell(&cask, 3365, false);
    Tick(player, 6000);
    return player.GetLootGUID() == cask.GetGUID();
}

void CloseCask(LootPlayer& player, GameObject const& cask)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = cask.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void TakeStone(LootPlayer& player, GameObject& cask)
{
    Require(OpenCask(player, cask), "Active Mystery of the Sarcen Stone must open the original cask");
    auto* loot = cask.IsPersonal() ? player.GetPersonalLoot(cask.GetGUID()) : &cask.loot;
    Require(loot, "Native stone loot was not generated");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto found = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Stone; });
    Require(found != response.Items.end(), "The original cask must contain the Sarcen Stone");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), found->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Stone) == 1, "A real cask must provide one Sarcen Stone");
    CloseCask(player, cask);
}

void RespawnCask(GameObject& cask)
{
    cask.Update(10000);
    cask.Respawn();
    cask.Update(10000);
    Require(cask.isSpawned() && cask.getLootState() == GO_READY, "The original cask must return after its native respawn");
}

void RewardStone(LootPlayer& player, Creature const& malynea)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(Sarcen);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Sarcen;
    reward.QuestGiverGUID = malynea.GetGUID();
    if (auto package = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto item : *package)
            if (player.CanSelectQuestPackageItem(item))
            {
                reward.ItemChoiceID = item->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    Require(reward.ItemChoiceID, "The authentic Sarcen reward package must yield a selectable item");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Sarcen) && player.GetItemCount(reward.ItemChoiceID) == 1,
        "Malynea must hand over the selected native reward");
}

void CheckMennar()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_MENNAR_MIGRATION");
    LoadMennar(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& malynea = *Spawn(map, 35087, 250492);
    auto& kalytha = *Spawn(map, Kalytha, 250494);
    auto& selwyn = *Spawn(map, Selwyn, 251485);
    auto const* placement = sObjectMgr->GetGOData(34758);
    Require(placement && placement->id == Cask, "The original Lake Mennar cask placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* cask = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Cask, 34758));
    Require(cask && cask->IsInWorld() && cask->GetGOInfo()->GetLockId() == 1691, "The real underwater cask and lock must load");

    LootPlayer player(KeepSession(map, "Mennar storyteller"), map, 361431, malynea.GetPosition());
    LootPlayer visitor(KeepSession(map, "Mennar passerby"), map, 361432, malynea.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    // The preceding five-artifact quest has its own native acceptance/loot/reward test.
    player.SetRewardedQuest(Stories);
    VisitMulgore(player, malynea);
    Accept(player, malynea, Memories);
    Require(player.GetQuestStatus(Memories) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Ring) == 1,
        "Malynea must offer Memories and supply the real carried ring");

    VisitMulgore(visitor, kalytha);
    bool const strangerSeesSpirit = visitor.canSeeOrDetect(&kalytha);
    Require(!Talk(visitor, kalytha) && !visitor.HasAura(MemoriesAura), "An unrelated player must never enter the memory through Kalytha");
    VisitMulgore(player, kalytha);
    bool const receivedAttunement = player.HasAura(Attuned);
    std::cout << "POINT attunement=" << receivedAttunement << " unrelated-visible-kalytha=" << strangerSeesSpirit << std::endl;
    if (migration)
    {
        Require(receivedAttunement && !strangerSeesSpirit && player.canSeeOrDetect(&kalytha),
            "Natural quest and area entry must reveal the attuned spirit only to the eligible player");
        Require(Talk(player, kalytha) && player.HasAura(MemoriesAura), "The original spirit must open a real memory before abandonment");
        Abandon(player, Memories);
        player.GetPhaseMgr().Recalculate();
        player.GetPhaseMgr().Update();
        Require(!player.HasAura(Attuned) && !player.HasAura(MemoriesAura) && !player.GetItemCount(Ring) && !player.canSeeOrDetect(&selwyn),
            "Abandoning inside the memory must clear the ring, the auras and Selwyn's phase");
        VisitMulgore(player, malynea);
        Accept(player, malynea, Memories);
        Require(player.GetItemCount(Ring) == 1, "The original giver must recover the ring on a real new acceptance");
        Require(Talk(player, kalytha) && player.HasAura(MemoriesAura), "The player must be able to reopen the memory after a retry");
        VisitMulgore(player, malynea);
        Require(!player.HasAura(MemoriesAura) && !player.HasAura(Attuned) && player.GetQuestStatus(Memories) == QUEST_STATUS_INCOMPLETE,
            "Leaving the lake must clear both auras without granting the story credit");
    }
    Require(Talk(player, kalytha) && player.HasAura(MemoriesAura), "Kalytha's native option must play the memory aura");
    std::cout << "POINT memory phase=" << player.GetPhaseMask() << " Selwyn phase=" << selwyn.GetPhaseMask()
        << " same phase=" << player.InSamePhase(&selwyn) << " status=" << player.GetQuestStatus(Memories) << std::endl;
    Require(player.GetQuestStatus(Memories) == QUEST_STATUS_INCOMPLETE && player.canSeeOrDetect(&selwyn),
        "The real memory opens sight of Selwyn without awarding completion");
    Require(!Talk(visitor, selwyn), "Selwyn must stay unavailable to the ordinary visitor");
    Require(Talk(player, selwyn), "Selwyn's native option must lead out of the memory");
    Require(player.GetQuestStatus(Memories) == QUEST_STATUS_COMPLETE && !player.HasAura(MemoriesAura),
        "Selwyn must award the original objective and restore the present");

    Reward(player, player, Memories);
    Require(player.GetQuestRewardStatus(Memories) && player.GetPopupQuestId() == Sarcen,
        "Native self turn-in must unlock the Sarcen Stone self-offer");
    Accept(player, player, Sarcen);
    Require(player.GetQuestStatus(Sarcen) == QUEST_STATUS_INCOMPLETE, "The genuine popup must accept the follow-up quest");
    auto const* caskMode = std::getenv("LEGION_AZSHARA_MENNAR_CHECK_CASK");
    if (migration && !caskMode)
    {
        std::cout << "PASS Mennar memory native attunement, scoped phase, abandonment, retry, and remote Sarcen admission" << std::endl;
        return;
    }
    bool const visitorOpened = OpenCask(visitor, *cask);
    if (visitorOpened)
    {
        CloseCask(visitor, *cask);
        std::cout << "EXPECTED COUNTERFACTUAL inactive visitor could open the original cask" << std::endl;
        RespawnCask(*cask);
    }
    Require(!visitor.GetItemCount(Stone), "A player outside the quest must never receive a stone");
    TakeStone(player, *cask);
    Require(player.GetQuestStatus(Sarcen) == QUEST_STATUS_COMPLETE, "The native stone receipt must complete Sarcen");
    Abandon(player, Sarcen);
    std::cout << "POINT cask opened for visitor=" << visitorOpened << " stone after abandonment=" << player.GetItemCount(Stone)
        << " ring after abandonment=" << player.GetItemCount(Ring) << std::endl;
    if (!caskMode || std::string_view(caskMode) == "baseline")
    {
        Require(visitorOpened && player.GetItemCount(Stone) == 1, "The original cask and abandonment defects must be reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL Sarcen Stone retained after abandonment" << std::endl;
        return;
    }
    Require(!visitorOpened && !player.GetItemCount(Stone) && !player.GetItemCount(Ring),
        "Only active players may open the cask, and abandonment must clear both quest items");

    VisitMulgore(player, malynea);
    Accept(player, malynea, Sarcen);
    Require(player.GetQuestStatus(Sarcen) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Stone),
        "Malynea must allow a clean retry of the original follow-up");
    Require(!player.GetItemCount(Ring), "Reaccepting Sarcen does not require the consumed story ring");
    RespawnCask(*cask);
    TakeStone(player, *cask);
    Require(player.GetQuestStatus(Sarcen) == QUEST_STATUS_COMPLETE, "The same cask must work on a clean retry");
    VisitMulgore(player, malynea);
    RewardStone(player, malynea);
    Require(!player.GetItemCount(Stone) && !player.GetItemCount(Ring), "Final native reward must consume the quest items");
    RespawnCask(*cask);
    Require(!OpenCask(player, *cask), "A player who already claimed the reward cannot reuse the cask");
    std::cout << "PASS Sarcen original cask, visitor gate, abandonment, retry, and native Malynea reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMennar, false); }
