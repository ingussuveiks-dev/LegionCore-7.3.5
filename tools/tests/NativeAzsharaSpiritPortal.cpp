#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_azshara_spirit_refuge();

namespace
{
constexpr uint32 XylemsAsylum = 14299;
constexpr uint32 WasntItObvious = 14389;
constexpr uint32 EasyIsBoring = 14390, TurningTheTables = 14391;
constexpr uint32 Portal = 196474;
constexpr uint32 PortalSpawn = 139715;
constexpr uint32 FallToDeath = 68744;
constexpr uint32 DeathIllusion = 69812, SpiritScreen = 94606;

void LoadSpiritPortal(char const* migration)
{
    std::string const quests = "(14299,14389,14390,14391,24467,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template_addon", "creature_queststarter", "creature_questender"})
    {
        std::string const key = std::string_view(name) == "quest_template_addon" ? "ID" : "quest";
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + key + " IN" + quests).c_str());
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(250500,250501,146771564,250502,100970)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35867,36372,36436,37040,37053)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=139715 AND map=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=196474");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=16) OR (SourceTypeOrReferenceId=15 AND SourceGroup IN(83,36436))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(83,36436) OR MenuID BETWEEN 36859 AND 36879");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(83,36436,37040) OR MenuID BETWEEN 36859 AND 36879");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextID FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=36436");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=68744");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=69812");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68744,69812,69825)");
    if (migration)
    {
        for (auto const* name : {"creature", "creature_template", "creature_template_addon", "gameobject_template", "conditions",
                 "gossip_menu_option", "smart_scripts", "spell_target_position", "spell_area", "spell_script_names"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The spirit migration must use shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
        WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY (MenuID,OptionID)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        std::ifstream input(migration);
        Require(bool(input), "The staged spirit migration must load");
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
    LoadMulgoreQuestTemplates(quests, 12);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_azshara_spirit_refuge();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146771565);
}

void UsePortal(Player& player, GameObject const& portal)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = portal.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void AcknowledgeArrival(Player& player)
{
    if (!player.IsBeingTeleportedNear())
        return;

    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
}

void CheckSpiritPortal()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_SPIRIT_BASELINE");
    LoadSpiritPortal(std::getenv("LEGION_AZSHARA_SPIRIT_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* joanna = Spawn(map, 36372, 250500);
    Require(joanna, "Joanna must publish from the tower spawn");
    auto const* placement = sObjectMgr->GetGOData(PortalSpawn);
    Require(placement && placement->id == Portal, "Ambitious Reach must retain its authored tower placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* portal = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Portal, PortalSpawn));
    Require(portal && portal->GetGOInfo()->goober.spell == 69814, "The portal must use the native force cast");

    LootPlayer player(KeepSession(map, "Joanna's portal"), map, 361447, joanna->GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    if (!baseline)
    {
        VisitMulgore(player, *portal);
        portal->Update(1000);
        UsePortal(player, *portal);
        Require(!player.HasPendingTeleport() && !player.HasAura(FallToDeath), "An unrelated visitor must stay at the tower");
    }
    player.SetRewardedQuest(XylemsAsylum);
    VisitMulgore(player, *joanna);
    Accept(player, *joanna, WasntItObvious);
    Require(player.GetQuestStatus(WasntItObvious) == QUEST_STATUS_INCOMPLETE, "Joanna must offer the incomplete exploration quest");
    VisitMulgore(player, *portal);
    portal->Update(1000);
    UsePortal(player, *portal);
    if (!baseline)
    {
        Require(player.HasPendingTeleport(), "The real portal cast must request a teleport");
        Tick(player, 200);
        Require(!player.HasAura(DeathIllusion), "Pending teleport cannot start the spirit effect");
    }
    AcknowledgeArrival(player);
    Tick(player, 200);
    if (baseline)
    {
        Require(!sSpellMgr->GetSpellTargetPosition(FallToDeath) && player.GetDistance2d(portal) < 10.0f &&
            player.IsAlive() && !player.HasAura(DeathIllusion), "The original portal must reproduce the unchanged tower position");
        std::cout << "EXPECTED COUNTERFACTUAL: native portal use leaves the player at the tower without the illusion" << std::endl;
        return;
    }
    Require(sSpellMgr->GetSpellTargetPosition(FallToDeath) && player.GetDistance2d(portal) > 100.0f,
        "The native portal must transfer the participant to the refuge");
    Require(player.IsAlive() && !player.HasAura(DeathIllusion), "The spirit effect must wait for actual ground contact");
    Position floor = player.GetPosition();
    floor.m_positionZ = player.GetHeight(floor.GetPositionX(), floor.GetPositionY(), floor.GetPositionZ(), true, 30.0f);
    Require(floor.GetPositionZ() > 145.0f && floor.GetPositionZ() < 150.0f, "Refuge floor must resolve under the landing");
    Move(player, floor);
    Tick(player, 300);
    Require(player.IsAlive() && player.HasAura(DeathIllusion) && player.HasAura(SpiritScreen) && !player.HasAura(FallToDeath),
        "Ground contact must publish the realm illusion without killing the player");
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    auto* azuregos = Spawn(map, 36436, 250501);
    auto* anara = Spawn(map, 37040, 146771564);
    auto* kalec = Spawn(map, 35867, 250502);
    Require(azuregos && anara && kalec && player.InSamePhase(azuregos) && player.InSamePhase(anara),
        "A visitor in phase 171 must see both refuge actors");
    Require(player.GetSummonList(37053)->size() == 1, "The native spell must publish one owned body");
    ObjectGuid const firstBody = player.GetSummonList(37053)->front();
    LootPlayer bystander(KeepSession(map, "Refuge bystander"), map, 361448, azuregos->GetPosition());
    PrepareVisitor(bystander, RACE_GOBLIN);
    VisitMulgore(bystander, *azuregos);
    auto* body = map.GetCreature(firstBody);
    Require(body, "Native body must be identifiable on the current map");
    Require(body->InSamePhase(&player) && body->getStandState() == UNIT_STAND_STATE_DEAD,
        "The personal body must inherit the refuge phase and dead pose");
    Require(player.canSeeOrDetect(body), "The visitor must be able to see their own body");
    Require(!bystander.canSeeOrDetect(body), "A bystander must not see the other visitor's body");
    Require(!bystander.canSeeOrDetect(azuregos) && !bystander.canSeeOrDetect(anara),
        "Only a spirit visitor may see the refuge actors");

    VisitMulgore(player, *portal);
    Tick(player, 200);
    map.RemoveAllObjectsInRemoveList();
    Require(!player.HasAura(DeathIllusion) && !player.HasAura(SpiritScreen) && player.GetSummonList(37053)->empty(),
        "Leaving the refuge without Anara must clean up the effect and the owned body");
    UsePortal(player, *portal);
    AcknowledgeArrival(player);
    Move(player, floor);
    Tick(player, 300);
    Require(player.HasAura(DeathIllusion) && player.GetSummonList(37053)->size() == 1 &&
        player.GetSummonList(37053)->front() != firstBody, "The same active story must allow entry after leaving");

    auto openMenu = [&](Creature& actor)
    {
        VisitMulgore(player, actor);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
    };
    auto selectFirst = [&](Creature& actor, uint32 menu)
    {
        auto const& shown = player.PlayerTalkClass->GetGossipMenu();
        Require(shown.GetMenuId() == menu && shown.GetItem(0), "Expected actual gossip option");
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = actor.GetGUID();
        select.GossipID = shown.GetMenuId();
        select.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(select);
    };

    openMenu(*azuregos);
    Require(player.GetQuestStatus(WasntItObvious) == QUEST_STATUS_COMPLETE, "The real spirit must acknowledge discovery");
    Reward(player, *azuregos, WasntItObvious);
    Accept(player, *azuregos, EasyIsBoring);
    Require(player.GetQuestStatus(EasyIsBoring) == QUEST_STATUS_INCOMPLETE, "Conversation requires an accepted quest");
    openMenu(*azuregos);
    selectFirst(*azuregos, 36436);
    for (uint32 menu = 36859; menu <= 36877; menu += 2)
    {
        Require(player.GetQuestStatus(EasyIsBoring) == QUEST_STATUS_INCOMPLETE, "Only the final line may complete the conversation");
        selectFirst(*azuregos, menu);
    }
    Require(player.GetQuestStatus(EasyIsBoring) == QUEST_STATUS_COMPLETE, "The final conversation line must complete the quest");
    Reward(player, *azuregos, EasyIsBoring);
    Accept(player, *azuregos, TurningTheTables);
    openMenu(*anara);
    auto const* anaraOption = player.PlayerTalkClass->GetGossipMenu().GetItem(0);
    Require(anaraOption && anaraOption->OptionNpc == GossipOptionNpc::None, "Anara must offer ordinary gossip to a spirit visitor");
    selectFirst(*anara, player.PlayerTalkClass->GetGossipMenu().GetMenuId());
    Tick(player, 100);
    Require(player.IsAlive() && !player.HasAura(DeathIllusion) && !player.HasAura(SpiritScreen),
        "Anara must dispel the illusion through her real gossip option");
    VisitMulgore(player, *kalec);
    Reward(player, *kalec, TurningTheTables);
    Require(player.GetQuestRewardStatus(TurningTheTables), "The normal Northern Rocketway quest turn-in must succeed");
    std::cout << "PASS Joanna portal, refuge phase, Azuregos conversation, Anara dispel and Kalec hand-in" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSpiritPortal, false); }
