#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "ConditionMgr.h"
#include "DesolaceVortexFlight.h"
#include "MoveSpline.h"
#include "SpellPackets.h"

void AddSC_desolace();

namespace
{
namespace Flight = DesolaceVortexFlight;

Quest const* LoadVortexRoute(bool original)
{
    auto rows = WorldDatabase.Query(
#include "NativeDesolaceVortex.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Native Firestarter and Rider on the Storm quests must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Flight::Quest + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    Quest* quest = indexed[Flight::Quest];
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=14198");
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14198 ORDER BY ID");
    Require(addon && objectives && objectives->GetRowCount() == 2, "The original vortex prerequisites and two objectives are required");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    if (quest->PrevQuestID)
        quest->prevQuests.push_back(quest->PrevQuestID);
    do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 "
        "AND (guid=173424 OR (zoneId=405 AND areaId=608 AND id IN(35393,35464,35506,35510,35561)))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(53977,53978)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=14198");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=14198");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(67501,67523,67605)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=67504");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(67501,67605)");
    if (original)
    {
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names");
        WorldDatabase.DirectExecute("DELETE FROM conditions");
        WorldDatabase.DirectExecute("DELETE FROM spell_target_position");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!original)
    {
        sConditionMgr->LoadConditions();
        sSpellMgr->LoadSpellTargetPositions();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_desolace();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
    return quest;
}

Creature* FindRide(LootPlayer& player)
{
    auto flights = player.GetSummonList(Flight::Vortex);
    Require(flights->size() <= 1, "The gem published duplicate vortexes");
    return flights->empty() ? nullptr : player.GetMap()->GetCreature(flights->front());
}

void UseRagingGem(LootPlayer& player)
{
    Item* gem = player.GetItemByEntry(Flight::Gem);
    Require(gem && gem->IsInWorld(), "Native item use requires the carried Raging Vortex Gem");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = gem->GetGUID();
    use.bagIndex = gem->GetBagSlot();
    use.slot = gem->GetSlot();
    use.Cast.SpellID = 67501;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1600);
}

void CheckVortex(Quest const* quest, bool original)
{
    ::Map map(1, 300, 0, DIFFICULTY_NONE);
    auto createSession = [] { return new WorldSession(0, "Rider probe", {}, SEC_PLAYER, 6, 0, "Win",
        LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto const stone = sObjectMgr->GetGOData(53977);
    Require(stone, "The original Sargeron runestone placement is required");
    Position start(stone->posX, stone->posY, stone->posZ, stone->orientation);
    LootPlayer rider(createSession(), map, 1419801, start), outsider(createSession(), map, 1419802, start);
    for (LootPlayer* player : {&rider, &outsider})
    {
        player->SetRace(RACE_BLOODELF);
        player->setFactionForRace(RACE_BLOODELF);
        player->SetLevel(30);
        player->InitDisplayIds();
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
        player->UpdateZone(405, 603);
    }

    auto runestone = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 195445, 53977));
    Require(runestone && runestone->hasQuest(Flight::Quest), "The original vortex questgiver must offer Rider on the Storm");
    const_cast<RewardedQuestSet&>(rider.getRewardedQuests()).insert(14196);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = Flight::Quest;
    accept.QuestGiverGUID = runestone->GetGUID();
    rider.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(rider.GetQuestStatus(Flight::Quest) == QUEST_STATUS_INCOMPLETE && rider.HasItemCount(Flight::Gem, 1),
        "The real offer must provide the gem");

    auto move = [&](LootPlayer& player, Position const& location)
    {
        player.StopMoving();
        map.LoadGrid(location.GetPositionX(), location.GetPositionY());
        map.PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
        player.UpdateZone(405, player.GetAreaId());
    };
    if (!original)
    {
        UseRagingGem(rider);
        Require(!FindRide(rider), "The gem published a vortex outside its ruin");
    }
    move(rider, Flight::Ruin);
    move(outsider, Flight::Ruin);
    auto starter = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Flight::Starter, Flight::StarterSpawn));
    Require(starter && starter->IsAlive(), "The real ruin starter bunny must load");
    auto focus = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 195450, 53978));
    Require(focus && focus->GetGoType() == GAMEOBJECT_TYPE_SPELL_FOCUS, "The original Ruin spell focus must be loaded");
    UseRagingGem(rider);
    Creature* vortex = FindRide(rider);
    if (original)
    {
        Require(rider.HasAura(67501) && !vortex && !rider.GetVehicle(), "The original gem must cast and phase the player without creating a vehicle");
        std::cout << "EXPECTED_BROKEN the native item and Ruin starter lead to no vortex or passenger seat\n";
        return;
    }
    std::cout << "CASE gem source loaded " << bool(starter) << " caster phase " << rider.GetPhaseMask() << " source phase "
        << starter->GetPhaseMask() << " usable " << Flight::CanStart(&rider) << " aura " << rider.HasAura(67501)
        << " boss " << bool(vortex) << " same phase " << rider.InSamePhase(starter) << " los " << rider.IsWithinLOSInMap(starter) << std::endl;
    Require(vortex && vortex->HasQuestObjectScope() && vortex->HasSpell(Flight::Flashfire) &&
        rider.canSeeOrDetect(vortex) && !outsider.canSeeOrDetect(vortex), "Gem did not create an armed private vortex");
    move(outsider, start);
    const_cast<RewardedQuestSet&>(outsider.getRewardedQuests()).insert(14196);
    outsider.GetSession()->HandleQuestGiverAcceptQuest(accept);
    move(outsider, Flight::Ruin);
    UseRagingGem(outsider);
    Creature* retry = FindRide(outsider);
    Require(retry && retry->HasQuestObjectScope(), "Another eligible player could not start a new flight");
    ObjectGuid const abandoned = retry->GetGUID();
    for (unsigned i = 0; i < 80 && (!outsider.GetVehicle() || retry->movespline->Finalized()); ++i)
    {
        retry->Update(100);
        map.MoveAllCreaturesInMoveList();
        Tick(outsider, 100);
    }
    Require(Flight::GetRider(retry) == &outsider, "Cancellation requires a real occupied seat");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = outsider.FindQuestSlot(Flight::Quest);
    outsider.GetSession()->HandleQuestLogRemoveQuest(abandon);
    for (unsigned i = 0; i < 20 && map.GetCreature(abandoned); ++i)
    {
        retry->Update(100);
        map.MoveAllCreaturesInMoveList();
        Tick(outsider, 100);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(!map.GetCreature(abandoned) && !outsider.GetVehicle() && outsider.GetUnitBeingMoved() == &outsider &&
        !outsider.HasItemCount(Flight::Gem, 1), "Abandonment retained the flight, control or quest item");
    move(outsider, start);
    outsider.GetSession()->HandleQuestGiverAcceptQuest(accept);
    move(outsider, Flight::Ruin);
    for (unsigned attempt = 0; outsider.HasSpellCooldown(67501) && attempt < 160; ++attempt)
    {
        Sleep(25);
        GameTime::UpdateGameTimers();
    }
    Require(!outsider.HasSpellCooldown(67501), "The reaccepted quest must respect the gem's native three-second cooldown");
    UseRagingGem(outsider);
    std::cout << "CASE retry status " << outsider.GetQuestStatus(Flight::Quest) << " phase " << outsider.GetPhaseMask()
        << " aura " << outsider.HasAura(67501) << " usable " << Flight::CanStart(&outsider)
        << " self mover " << (outsider.GetUnitBeingMoved() == &outsider)
        << " item cooldown " << outsider.HasSpellCooldown(67501) << std::endl;
    Require(FindRide(outsider) && FindRide(outsider)->GetGUID() != abandoned, "Reaccepted quest did not publish a fresh flight");
    outsider.GetSession()->HandleQuestLogRemoveQuest(abandon);
    map.RemoveAllObjectsInRemoveList();
    auto tickFlight = [&](uint32 diff)
    {
        vortex->Update(diff);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, diff);
    };
    for (unsigned i = 0; i < 80 && (!rider.GetVehicle() || vortex->movespline->Finalized()); ++i)
        tickFlight(100);
    Require(Flight::GetRider(vortex) == &rider && rider.GetUnitBeingMoved() == vortex && !vortex->movespline->Finalized(),
        "Native 67510 should board the owner into seat zero and begin the server spline");

    std::set<Creature*> scorched;
    unsigned merchantDeaths = 0;
    float leastClearance = 100.0f;
    for (unsigned step = 0; step < 1900 && rider.GetVehicleBase() == vortex; ++step)
    {
        if (rider.GetQuestStatus(Flight::Quest) == QUEST_STATUS_INCOMPLETE)
        {
            std::list<Creature*> targets;
            vortex->GetCreatureListWithEntryInGrid(targets, Flight::Merchant, 40.0f);
            for (Creature* target : targets)
            {
                if (!target->IsAlive() || !vortex->IsWithinLOSInMap(target))
                    continue;
                WorldPackets::Spells::CastSpell flashfire{WorldPacket(CMSG_CAST_SPELL)};
                flashfire.Cast.SpellID = Flight::Flashfire;
                flashfire.Cast.Target.Flags = TARGET_FLAG_UNIT;
                flashfire.Cast.Target.Unit = target->GetGUID();
                rider.GetSession()->HandleCastSpellOpcode(flashfire);
                if (!target->IsAlive())
                {
                    Require(target->GetRespawnTime() - GameTime::GetGameTime() == 36,
                        "A merchant should be a real corpse for six seconds and return after the deployed thirty-second spawn timer");
                    scorched.insert(target);
                    ++merchantDeaths;
                }
                break;
            }
        }
        if (!scorched.empty() && merchantDeaths < 15)
            Sleep(100);
        GameTime::UpdateGameTimers();
        for (Creature* target : scorched)
            target->Update(100);
        tickFlight(100);
        if (step > 15 && step % 5 == 0 && rider.GetVehicleBase() == vortex)
        {
            float const z = vortex->GetPositionZ();
            float const floor = map.GetHeight(vortex->GetPositionX(), vortex->GetPositionY(), z + 15.0f, true, 250.0f);
            if (floor > INVALID_HEIGHT)
                leastClearance = std::min(leastClearance, z - floor);
        }
        if (step % 300 == 0)
            std::cout << "CASE ride t=" << step / 10 << " seconds at " << vortex->GetPositionX() << ' ' << vortex->GetPositionY() << ' '
                << vortex->GetPositionZ() << " objectives " << rider.GetQuestObjectiveData(Flight::Quest, Flight::Defender) << '/'
                << rider.GetQuestObjectiveData(Flight::Quest, Flight::Merchant) << std::endl;
    }
    Tick(rider, 1000);
    std::cout << "CASE landing " << rider.GetPositionX() << ' ' << rider.GetPositionY() << ' ' << rider.GetPositionZ()
        << " merchant spell deaths " << merchantDeaths << " across " << scorched.size()
        << " original spawns, objective " << rider.GetQuestObjectiveData(Flight::Quest, Flight::Defender)
        << '/' << rider.GetQuestObjectiveData(Flight::Quest, Flight::Merchant) << " minimum floor clearance " << leastClearance << std::endl;
    Require(leastClearance > 0.0f && !rider.GetVehicle() && rider.GetUnitBeingMoved() == &rider &&
        rider.GetQuestStatus(Flight::Quest) == QUEST_STATUS_COMPLETE, "Native combat and the safe landing must complete the vortex quest");

    auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 35295, 173424));
    Require(receiver && rider.CanInteractWithQuestGiver(receiver), "The flight must reach the original Cerelia without relocation");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Flight::Quest;
    reward.QuestGiverGUID = receiver->GetGUID();
    if (auto items = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto item : *items)
            if (rider.CanSelectQuestPackageItem(item))
            {
                reward.ItemChoiceID = item->ItemID;
                break;
            }
    Require(reward.ItemChoiceID != 0, "Native Cerelia turn-in must offer its reward selection");
    rider.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(rider.GetQuestRewardStatus(Flight::Quest) && rider.HasItemCount(reward.ItemChoiceID, 1) && !rider.HasItemCount(Flight::Gem, 1),
        "Cerelia did not grant the selected native reward or consume the gem");
    map.RemoveAllObjectsInRemoveList();

    std::cout << "PASS Rider on the Storm item, real passenger, complete flight, native combat, Cerelia turn-in and abandonment/retry\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        auto original = sConfigMgr->GetBoolDefault("NativeDesolaceVortex.Baseline", false);
        CheckVortex(LoadVortexRoute(original), original);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
