#define AZSHARA_GRUNWALD_LOOT_SUPPORT_ONLY
#include "NativeAzsharaGrunwaldLoot.cpp"
#undef AZSHARA_GRUNWALD_LOOT_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_azshara_grunwald_tower();

namespace
{
constexpr uint32 SlinkyEntry = 36729, ParachuteEntry = 36761, TowerMenu = 10846;
constexpr std::array<uint32, 3> PlayerSeats{36716, 36718, 36720};
constexpr std::array<uint32, 3> SlinkySeats{36753, 36754, 36755};

void LoadTower(char const* migration)
{
    std::string const quests = "(14462,14464,24497,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(97991,97992,97996,97997,97998,97999,98001,98003,98004,98005,98007,98008,98010,98011,98012,98549)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14462,14464)) OR (SourceTypeOrReferenceId=1 AND SourceGroup=36680) "
        "OR (SourceTypeOrReferenceId=15 AND SourceGroup=10846) OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(69177,69185,69213,69214,69215,69249))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36680,36687)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(15034,36643)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(10841,10846)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(10841,10846)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=36729");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(69177,69185,69213,69214,69215,69249)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=69265");

    if (migration)
    {
        for (auto const* name : {"creature_template", "npc_text", "gossip_menu", "gossip_menu_option", "conditions", "creature_text", "spell_script_names", "spell_target_position"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The tower migration requires shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE npc_text ADD PRIMARY KEY (ID)");
        WorldDatabase.DirectExecute("ALTER TABLE gossip_menu ADD PRIMARY KEY (MenuID,TextID)");
        WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY (MenuID,OptionID)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        std::ifstream input(migration);
        Require(bool(input), "The staged tower migration must be readable");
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
    LoadMulgoreQuestTemplates(quests, 10);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_azshara_grunwald_tower();
        sScriptMgr->SwapScriptContext(true);
    }
}

Creature* Personal(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = ObjectAccessor::GetCreature(player, guid); creature && !creature->IsDespawn() && !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

bool OpenTowerMenu(Player& player, Creature const& slinky)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = slinky.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == TowerMenu && menu.GetItem(0);
}

void SelectTowerMenu(Player& player, Creature const& slinky)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = slinky.GetGUID();
    select.GossipID = TowerMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void ClickParachute(Player& player, Creature const& parachute)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = parachute.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void CheckTower()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_GRUNWALD_TOWER_MIGRATION");
    LoadTower(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& chawg = *Spawn(map, 36730, 98549);
    auto& slinky = *Spawn(map, SlinkyEntry, 98011);
    auto& captain = *Spawn(map, 36680, 97991);
    auto& mariel = *Spawn(map, 36687, 97992);
    LootPlayer owner(KeepSession(map, "Tower rope owner"), map, 361447, chawg.GetPosition());
    LootPlayer visitor(KeepSession(map, "Tower rope visitor"), map, 361448, chawg.GetPosition());
    for (auto* player : {&owner, &visitor})
    {
        player->SetClass(CLASS_HUNTER);
        PrepareVisitor(*player, RACE_GOBLIN);
        player->SetLevel(22);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->GetSession()->SetServerControlledPlayer();
    }
    auto acceptAssassination = [&](LootPlayer& player)
    {
        // Chawg's actual arrival reward is covered by the Valormok arrival probe.
        player.SetRewardedQuest(24497);
        VisitMulgore(player, chawg);
        Accept(player, chawg, MeetSlinky);
        VisitMulgore(player, slinky);
        Reward(player, slinky, MeetSlinky);
        Accept(player, slinky, Assassination);
        Require(player.GetQuestStatus(Assassination) == QUEST_STATUS_INCOMPLETE, "Slinky gives the genuine assassination quest");
    };
    VisitMulgore(visitor, slinky);
    Require(!OpenTowerMenu(visitor, slinky), "The readiness option must wait for the active quest");
    SelectTowerMenu(visitor, slinky);
    Require(!Personal(visitor, SlinkyEntry), "An unqualified selection must not publish the tower scene");
    acceptAssassination(owner);
    bool const ready = OpenTowerMenu(owner, slinky);
    Require(ready == bool(migration), "The baseline has no route option and the candidate must expose it");
    if (!migration)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Slinky has no readiness choice or tower controller\n";
        return;
    }
    SelectTowerMenu(owner, slinky);
    SelectTowerMenu(owner, slinky);
    acceptAssassination(visitor);

    auto tick = [&]
    {
        for (auto* player : {&owner, &visitor})
        {
            player->Update(100);
            for (auto entry : {SlinkyEntry, ParachuteEntry, 36716u, 36718u, 36720u, 36753u, 36754u, 36755u})
                if (auto* actor = Personal(*player, entry))
                    actor->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    };
    auto until = [&](auto readyState, uint32 maxUpdates, char const* message)
    {
        for (uint32 step = 0; !readyState() && step < maxUpdates; ++step)
            tick();
        Require(readyState(), message);
    };
    auto* guide = Personal(owner, SlinkyEntry);
    Require(guide && owner.GetSummonList(SlinkyEntry)->size() == 1 && !visitor.canSeeOrDetect(guide),
        "The readiness selection must publish exactly one private Slinky");
    auto const guideGuid = guide->GetGUID();
    std::array<bool, 3> playerBoarded{}, slinkyBoarded{};
    bool cancelledVisitor = false;
    for (uint32 step = 0; step < 420; ++step)
    {
        tick();
        auto* currentGuide = Personal(owner, SlinkyEntry);
        Require(currentGuide && currentGuide->GetGUID() == guideGuid, "Automatic acceptance must not duplicate the selected scene");
        for (size_t i = 0; i < PlayerSeats.size(); ++i)
        {
            if (auto* ride = owner.GetVehicleBase(); ride && ride->GetEntry() == PlayerSeats[i])
                playerBoarded[i] = ride->GetVehicleKit()->GetPassenger(0) == &owner && ride->IsInPersonnalVisibilityList(owner.GetGUID());
            if (auto* ride = currentGuide->GetVehicleBase(); ride && ride->GetEntry() == SlinkySeats[i])
                slinkyBoarded[i] = ride->GetVehicleKit()->GetPassenger(0) == currentGuide;
        }
        if (!cancelledVisitor && visitor.GetVehicleBase())
        {
            Require(Personal(visitor, SlinkyEntry) && Personal(visitor, 36716) != Personal(owner, 36716),
                "A second accepted quest must automatically start a distinct private seat sequence");
            Abandon(visitor, Assassination);
            cancelledVisitor = true;
        }
        if (cancelledVisitor && playerBoarded.back() && !owner.GetVehicle() && owner.GetPositionZ() > 178.0f && owner.GetExactDist(&captain) < 10.0f)
            break;
    }
    Require(cancelledVisitor && std::all_of(playerBoarded.begin(), playerBoarded.end(), [](bool boarded) { return boarded; }) &&
        std::all_of(slinkyBoarded.begin(), slinkyBoarded.end(), [](bool boarded) { return boarded; }), "Both private climbers must occupy each of their three native seats");
    Require(!owner.GetVehicle() && owner.GetExactDist(&captain) < 10.0f && !owner.GetItemCount(Head),
        "The final rappel must release the owner on the original roof without awarding the head");
    if (visitor.IsBeingTeleportedNear())
    {
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = visitor.GetGUID();
        visitor.GetSession()->HandleMoveTeleportAck(ack);
    }
    Require(!visitor.GetVehicle() && visitor.GetExactDist(&slinky) < 10.0f && !Personal(visitor, SlinkyEntry), "Cancelling the second ride must return the player to the starting ledge");
    Require(!Personal(owner, ParachuteEntry), "The parachute holder must not appear before the roof fight");

    {
        GrunwaldPet pet(owner, map);
        DefeatGrunwald(captain, owner, pet);
    }
    DefeatGrunwald(mariel, owner, owner);
    Creature* parachute = nullptr;
    until([&]
    {
        parachute = Personal(owner, ParachuteEntry);
        return parachute && parachute->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }, 100, "Slinky must arm the explosives and publish her original private parachute");
    Require(parachute->GetVehicleBase() == guide && guide->GetVehicleKit()->GetPassenger(0) == parachute,
        "The original parachute actor must occupy Slinky's equipment seat");
    ClickParachute(visitor, *parachute);
    Require(!visitor.GetVehicle(), "The other player cannot take the private parachute");
    VisitMulgore(owner, *parachute);
    ClickParachute(owner, *parachute);
    tick();
    Require(!owner.GetVehicle(), "The owner must loot the head before boarding the parachute");
    VisitMulgore(owner, captain);
    Require(LootGrunwaldHead(owner, captain) && owner.GetItemCount(Head) == 1, "The genuine roof corpse must give the pet owner's head");
    VisitMulgore(owner, *parachute);
    ClickParachute(owner, *parachute);
    until([&] { return guide->GetVehicleKit()->GetPassenger(1) == &owner; }, 25, "The real click must board the player in Slinky's passenger seat");
    until([&] { return !owner.GetVehicle() && owner.GetPositionZ() < 130.0f; }, 220, "The genuine descent spline must release the owner on the ground");
    Require(owner.GetExactDist(&slinky) < 7.0f && owner.GetItemCount(Head) == 1, "Landing must preserve the looted head for Chawg");
    until([&] { return !Personal(owner, SlinkyEntry); }, 100, "The landed actors must be cleaned up on their native lifetime");
    VisitMulgore(owner, chawg);
    Reward(owner, chawg, Assassination);
    Require(owner.GetQuestRewardStatus(Assassination) && !owner.GetItemCount(Head), "The genuine Chawg reward must still consume the head");

    VisitMulgore(visitor, slinky);
    Accept(visitor, slinky, Assassination);
    Require(OpenTowerMenu(visitor, slinky), "The player must be able to accept and retry after cancelling a ride");
    SelectTowerMenu(visitor, slinky);
    until([&] { return visitor.GetVehicleBase() && visitor.GetVehicleBase()->GetEntry() == PlayerSeats[0]; }, 80,
        "A retried ride must use the original first seat again");
    sScriptMgr->OnPlayerBeforeLogout(&visitor);
    Require(!visitor.GetVehicle() && visitor.GetExactDist(&slinky) < 3.0f, "The logout hook must save a safe position after releasing the native mover");
    Abandon(visitor, Assassination);
    tick();
    Require(!Personal(visitor, SlinkyEntry), "The cancelled retry must remove its own private scene");
    std::cout << "PASS Slinky readiness, paired private rappel, abandon and retry, logout, native corpse, parachute landing and reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTower, false); }
