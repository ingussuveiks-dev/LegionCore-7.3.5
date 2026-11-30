#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectPackets.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "PirateAccuracy.h"
#include "QuestPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "VehiclePackets.h"

void AddSC_thousand_needles();

namespace
{
void LoadBoatInputs()
{
    auto quests = WorldDatabase.Query(
#include "NativePirateAccuracy.inc"
    );
    Require(quests && quests->GetRowCount() == 6, "The original boat quests and both handoffs are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(25544);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto previous = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", quest->Id);
        if (previous && previous->Fetch()[0].GetInt32())
            quest->prevQuests.push_back(previous->Fetch()[0].GetInt32());
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
            do
            {
                Field* row = objectives->Fetch();
                quest->LoadQuestObjective(row);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER || row[2].GetUInt8() == QUEST_OBJECTIVE_GAMEOBJECT)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
            } while (objectives->NextRow());
    } while (quests->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(140228,140314,140413,140406)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (25532,25533)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN (25542,25543)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(11427,11428)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(11427,11428)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=15914");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=40663");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=40663");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN (75859,76161)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

Creature* Spawn(Map& map, uint32 entry, uint64 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "The guide or questgiver's original spawn is missing");
    map.LoadGrid(data->posX, data->posY);
    auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, guid));
    Require(creature && creature->IsAlive(), "The guide or questgiver did not enter the real map");
    return creature;
}

Creature* BoatFor(Player& player)
{
    for (auto const& guid : *player.GetSummonList(PirateAccuracy::Boat))
        if (auto boat = player.GetMap()->GetCreature(guid); boat && !boat->IsDespawn())
            return boat;
    return nullptr;
}

void Advance(LootPlayer& player, uint32 duration)
{
    Map& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto boat = BoatFor(player))
        {
            std::list<GameObject*> fires;
            boat->GetGameObjectListWithEntryInGrid(fires, PirateAccuracy::Fire, 180.0f);
            for (auto fire : fires)
                if (fire->GetQuestObjectScope().lock() == boat->GetQuestObjectScope().lock())
                    fire->Update(100);
            for (uint32 entry : {40743,40745})
            {
                std::list<Creature*> children;
                boat->GetCreatureListWithEntryInGrid(children, entry, 15.0f);
                for (auto child : children)
                    if (child->GetQuestObjectScope().lock() == boat->GetQuestObjectScope().lock())
                        child->Update(100);
            }
            boat->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Move(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

bool Speak(Player& player, Creature& guide)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == PirateAccuracy::GetGuide(player).Menu && !menu.GetMenuItems().empty();
}

void Launch(Player& player, Creature& guide)
{
    Require(Speak(player, guide), "The rightful dock guide did not offer the original option");
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    WorldPackets::NPC::GossipSelectOption option{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    option.GossipUnit = guide.GetGUID();
    option.GossipID = menu.GetMenuId();
    option.GossipIndex = menu.GetMenuItems().begin()->first;
    player.GetSession()->HandleGossipSelectOption(option);
}

void Shot(Player& player, Unit& cannon, Position const& target)
{
    Creature* turret = cannon.ToCreature();
    Require(turret && turret->HasSpell(PirateAccuracy::FrostShot), "The native cannon action bar is missing Frost Cannon");
    turret->RemoveCreatureSpellCooldown(PirateAccuracy::FrostShot);
    turret->GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(PirateAccuracy::FrostShot));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = PirateAccuracy::FrostShot;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, PirateAccuracy::FrostShot,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, cannon.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    packet.Cast.MissileTrajectory.Speed = 25.0f;
    player.GetSession()->HandleCastSpellOpcode(packet);
}

void TryReward(Player& player, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = player.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void Accept(Player& player, Creature& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestID = quest;
    request.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void CheckBoat(uint8 race, bool cancellation)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Pirate Accuracy probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2553200 + race, PirateAccuracy::DockExit);
    player.GetMotionMaster()->Initialize();
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetLevel(40);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto const& route = PirateAccuracy::GetGuide(player);
    bool const alliance = race == RACE_HUMAN;
    auto giver = alliance ? Spawn(map, 40475, 140228) : Spawn(map, 40487, 140314);
    auto guide = Spawn(map, route.Entry, route.Spawn);
    auto otherGuide = alliance ? Spawn(map, 40727, 140406) : Spawn(map, 40726, 140413);
    Move(player, guide->GetPosition());
    Require(!Speak(player, *guide), "The guide offered a boat before quest acceptance");
    Move(player, giver->GetPosition());
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The native Down in the Deeps prerequisite was lost");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(alliance ? 25515 : 25516);
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original faction quest did not start");
    TryReward(player, route.Quest);
    Require(!player.GetQuestRewardStatus(route.Quest), "The quest log reward bypassed boarding and fires");
    Move(player, otherGuide->GetPosition());
    Require(!Speak(player, *otherGuide), "The wrong faction dock guide offered a boat");

    auto board = [&]()
    {
        Move(player, guide->GetPosition());
        Launch(player, *guide);
        Advance(player, 4000);
        auto boat = BoatFor(player);
        Unit* cannon = player.GetVehicleBase();
        Require(boat && boat->HasQuestObjectScope(), "The original summon did not publish its scoped River Boat");
        Require(PirateAccuracy::FrostCannonRider(cannon) == &player && player.GetUnitBeingMoved() == cannon,
            "Native boarding did not establish the owner on the actual Frost Cannon");
        Require(boat->GetVehicleKit()->GetPassenger(2) && boat->GetVehicleKit()->GetPassenger(2)->GetEntry() == 40745,
            "The original opposite cannon is missing");
        Require(player.GetQuestObjectiveData(route.Quest, route.Entry) == 1, "The boarding receipt did not award the right guide objective");
        return boat;
    };

    auto boat = board();
    if (cancellation)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(route.Quest);
        session->HandleQuestLogRemoveQuest(abandon);
        Advance(player, 5000);
        Require(!BoatFor(player) && !player.GetVehicle() && player.GetUnitBeingMoved() == &player &&
            player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE &&
            player.GetExactDist(&PirateAccuracy::DockExit) < 2.0f, "Abandon leaked nested passengers or left the owner off the dock");
        Move(player, giver->GetPosition());
        Accept(player, *giver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original quest could not be accepted again");
        boat = board();
    }

    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    session->HandleRequestVehicleExit(exit);
    Advance(player, 5000);
    Require(!BoatFor(player) && !player.GetVehicle() && player.GetUnitBeingMoved() == &player &&
        player.GetExactDist(&PirateAccuracy::DockExit) < 2.0f && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
        "The native exit button lost the attempt, mover, or dock landing");
    boat = board();

    sScriptMgr->OnPlayerBeforeLogout(&player);
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player &&
        player.GetExactDist(&PirateAccuracy::DockExit) < 0.1f, "The before-save logout hook did not place the player on the dock");
    Advance(player, 5000);
    Require(!BoatFor(player) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
        "A signed-out ride leaked or lost the active quest");
    boat = board();

    std::list<GameObject*> fires;
    boat->GetGameObjectListWithEntryInGrid(fires, PirateAccuracy::Fire, 180.0f);
    Require(fires.size() >= PirateAccuracy::RequiredFires, "Fewer than fifteen native deck fires were published");
    for (auto fire : fires)
        Require(fire->GetOwnerGUID() == boat->GetGUID() &&
            fire->GetQuestObjectScope().lock() == boat->GetQuestObjectScope().lock(), "A fire escaped its actual boat or driver's attempt");
    fires.front()->Use(&player);
    Require(!player.GetQuestObjectiveData(route.Quest, PirateAccuracy::Fire), "Clicking a fire awarded credit without the cannon");

    Position const origin = boat->GetPosition();
    std::set<ObjectGuid> firedAt;
    for (uint32 elapsed = 0; elapsed < 200000 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE; elapsed += 3000)
    {
        boat = BoatFor(player);
        auto cannon = player.GetVehicleBase();
        Require(boat && PirateAccuracy::FrostCannonRider(cannon) == &player, "The boat lost its actual gunner during the water route");
        std::list<GameObject*> nearby;
        cannon->GetGameObjectListWithEntryInGrid(nearby, PirateAccuracy::Fire, 60.0f);
        nearby.remove_if([&](GameObject const* fire)
        {
            return firedAt.count(fire->GetGUID()) || fire->getLootState() != GO_READY ||
                fire->GetQuestObjectScope().lock() != boat->GetQuestObjectScope().lock();
        });
        if (!nearby.empty())
        {
            nearby.sort([&](GameObject const* left, GameObject const* right) { return cannon->GetExactDist(left) < cannon->GetExactDist(right); });
            auto fire = nearby.front();
            Position const target = fire->GetPosition();
            ObjectGuid const guid = fire->GetGUID();
            uint32 const before = player.GetQuestObjectiveData(route.Quest, PirateAccuracy::Fire);
            Shot(player, *cannon, target);
            Advance(player, 3000);
            uint32 const after = player.GetQuestObjectiveData(route.Quest, PirateAccuracy::Fire);
            if (after > before)
            {
                Require(after == before + 1, "A single isolated fire was credited more than once");
                firedAt.insert(guid);
                if (after == 1)
                {
                    if (auto gun = player.GetVehicleBase())
                        Shot(player, *gun, target);
                    Advance(player, 3000);
                    Require(player.GetQuestObjectiveData(route.Quest, PirateAccuracy::Fire) == after,
                        "A repeated cannon cast credited the same fire again");
                }
            }
        }
        else
            Advance(player, 3000);
    }
    Require(BoatFor(player) && BoatFor(player)->GetExactDist(&origin) > 5.0f, "The boat never traversed the water around the Speedbarge");
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(route.Quest, PirateAccuracy::Fire) == PirateAccuracy::RequiredFires,
        "The native cannon packets did not extinguish fifteen actual fires");
    TryReward(player, route.Quest);
    Advance(player, 5000);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetQuestStatus(alliance ? 25542 : 25543) == QUEST_STATUS_INCOMPLETE,
        "The original player-owned reward popup did not start Circle the Wagons");
    std::cout << "River boat ejection distance=" << player.GetExactDist(&PirateAccuracy::DockExit)
        << " jumps=" << player.HasAura(PirateAccuracy::Eject) << " mover=" << player.GetUnitBeingMoved()->GetEntry() << '\n';
    Require(!BoatFor(player) && !player.GetVehicle() && player.GetUnitBeingMoved() == &player &&
        player.GetExactDist(&PirateAccuracy::DockExit) < 2.0f, "The quest reward did not return the owner safely to the dock");
    std::cout << "PASS Pirate Accuracy Increasing race=" << unsigned(race) << " native nested seats, actual fire casts, reward and next offer\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_thousand_needles();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Thousand Needles fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Creature>::SetSize(150000);
        HashMapHolder<GameObject>::SetSize(50000);
        GameTime::UpdateGameTimers();
        LoadBoatInputs();
        CheckBoat(RACE_HUMAN, true);
        CheckBoat(RACE_ORC, false);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
