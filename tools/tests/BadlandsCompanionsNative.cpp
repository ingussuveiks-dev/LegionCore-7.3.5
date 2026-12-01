#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"

#include "BadlandsCompanions.h"
#include "CharmInfo.h"
#include "QuestPackets.h"
#include "SpellPackets.h"

void AddSC_badlands_companions();

namespace
{
using namespace BadlandsCompanions;

void LoadCompanionTrials(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeBadlandsCompanions.inc"
    );
    Require(quests && quests->GetRowCount() == 12, "Both faction introductions, trials and next quests must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(27899);
    sQuestDataStore->*Access(QuestMaxTag{}) = 27898;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Native companion quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
        {
            do
            {
                auto fields = objectives->Fetch();
                quest->LoadQuestObjective(fields);
                if (fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
                else
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
            } while (objectives->NextRow());
        }
    } while (quests->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(260259,260264,123983,123976,123977,250441,250440,250442,123967)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27826,27827,27828,27829,27834,27835,27889,27890,27891,27892,27893,27894)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27826,27827,27828,27829,27834,27835,27889,27890,27891,27892,27893,27894)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names "
        "WHERE ScriptName='spell_badlands_companion_action'");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(27829,27894)");
    if (original)
    {
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names");
        WorldDatabase.DirectExecute("DELETE FROM conditions");
        for (auto route : {&Alliance, &Horde})
            for (auto const& member : route->Members)
                const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(member.Actor))->ScriptID = 0;
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (!original)
    {
        sConditionMgr->LoadConditions();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_badlands_companions();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void ExamineCompanions(bool horde, bool original)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto fromSpawn = [&](uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->mapid == 0, "A genuine Badlands giver or foe is missing");
        map.LoadGrid(data->posX, data->posY);
        auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, data->id, guid));
        Require(actor && actor->GetZoneId() == ZoneId, ("Badlands spawn " + std::to_string(guid) +
            (actor ? " has zone " + std::to_string(actor->GetZoneId()) : " was not loaded") + " at terrain zone " +
            std::to_string(map.GetZoneId(data->posX, data->posY, data->posZ))).c_str());
        return actor;
    };
    auto rhea = fromSpawn(horde ? 260264 : 260259);
    Creature* trainers[] = {
        fromSpawn(horde ? 250441 : 123983), fromSpawn(horde ? 250440 : 123976), fromSpawn(horde ? 250442 : 123977)
    };
    auto enemy = fromSpawn(123967);
    auto makeSession = [] { return new WorldSession(0, "Badlands companion probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto session = makeSession();
    LootPlayer player(session, map, horde ? 2789001 : 2782701, rhea->GetPosition());
    LootPlayer stranger(makeSession(), map, horde ? 2789002 : 2782702, rhea->GetPosition());
    auto race = horde ? RACE_ORC : RACE_HUMAN;
    for (auto candidate : {&player, &stranger})
    {
        candidate->SetLevel(46);
        candidate->SetRace(race);
        candidate->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        candidate->setFactionForRace(race);
        candidate->InitDisplayIds();
        candidate->GetReputationMgr().LoadFromDB({});
        candidate->UpdateZone(candidate->GetZoneId(), candidate->GetAreaId());
        for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            candidate->SetFloatValue(field, 1.0f);
    }
    if (horde)
    {
        float actual = map.GetHeight(rhea->GetPhases(), rhea->GetPositionX(), rhea->GetPositionY(),
            rhea->GetPositionZ() + 1.0f, true, 5.0f, nullptr, rhea);
        Require(actual > INVALID_HEIGHT && std::abs(actual - rhea->GetPositionZ()) < 4.0f && rhea->GetAreaId() == 5565,
            ("The New Kargath point has camp-floor height " + std::to_string(actual) + " and area " +
                std::to_string(rhea->GetAreaId())).c_str());
    }
    auto const& route = GetRoute(player);
    auto const breadcrumb = horde ? 27889 : 27826;
    auto const wrath = horde ? 27894 : 27829;
    auto move = [&](LootPlayer& actor, Position const& position)
    {
        map.LoadGrid(position.GetPositionX(), position.GetPositionY());
        map.PlayerRelocation(&actor, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    };
    auto accept = [&](LootPlayer& actor, Creature& giver, uint32 quest)
    {
        move(actor, giver.GetNearPosition(1.0f, 0.0f));
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = giver.GetGUID();
        request.QuestID = quest;
        actor.GetSession()->HandleQuestGiverAcceptQuest(request);
    };
    auto reward = [&](Creature& giver, uint32 quest)
    {
        move(player, giver.GetNearPosition(1.0f, 0.0f));
        WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        response.QuestGiverGUID = giver.GetGUID();
        response.QuestID = quest;
        session->HandleQuestGiverChooseReward(response);
        Require(player.GetQuestRewardStatus(quest), ("The original receiver did not reward quest " + std::to_string(quest) +
            " with status " + std::to_string(player.GetQuestStatus(quest)) + " and egg count " + std::to_string(player.GetItemCount(62513)) +
            " at NPC " + std::to_string(giver.GetEntry())).c_str());
    };
    auto find = [&](LootPlayer& owner, uint8 i) -> Creature*
    {
        auto list = owner.GetSummonList(route.Members[i].Actor);
        for (auto guid : *list)
            if (auto actual = map.GetCreature(guid); actual && actual->IsAlive() && !actual->IsDespawn())
                return actual;
        return nullptr;
    };
    auto hasOriginalPet = [&](uint32 petNumber)
    {
        auto pet = player.GetPet();
        return pet && pet->GetCharmInfo() && pet->GetCharmInfo()->GetPetNumber() == petNumber;
    };
    uint32 petNumber = 0;
    if (!original)
    {
        auto nativePet = player.CreateTamedPetFrom(299);
        Require(nativePet && map.AddToMap(static_cast<Creature*>(nativePet)), "The actual persistent Hunter pet must be tamed");
        player.SetMinion(nativePet, true);
        nativePet->SavePetToDB(PET_SAVE_AS_CURRENT);
        petNumber = nativePet->GetCharmInfo()->GetPetNumber();
        Require(petNumber && hasOriginalPet(petNumber), "The native Hunter pet must belong to this player before the training");
        for (auto const& member : route.Members)
            player.CastSpell(&player, member.Summon, true);
        Require(!find(player, 0) && hasOriginalPet(petNumber), "Ungated summons cannot displace the ordinary pet");
    }
    // The test starts with the real faction travel quest already in the log.
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(breadcrumb), nullptr);
    Require(player.HasItemCount(62513), "The original travel quest must provide Rhea's real egg");
    reward(*rhea, breadcrumb);
    accept(player, *rhea, route.Intro);
    Require(player.GetQuestStatus(route.Intro) == QUEST_STATUS_COMPLETE, "The original faction introduction should be ready at its actual recipient");
    reward(*trainers[0], route.Intro);
    if (original)
    {
        Require(!find(player, 0) && !find(player, 1) && !find(player, 2), "The original intro must reproduce missing followers and pet bar");
        std::cout << "PASS expected-broken Badlands companion baseline without a controller or action bar\n";
        return;
    }
    Creature* actors[] = {find(player, 0), find(player, 1), find(player, 2)};
    for (auto actor : actors)
        Require(actor && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID() && !stranger.canSeeOrDetect(actor),
            "The three original entities must follow only the eligible owner");
    auto lead = actors[0];
    move(stranger, lead->GetNearPosition(1.0f, 0.0f));
    Require(!stranger.GetNPCIfCanInteractWith(lead->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
        "An outsider supplying a private follower's GUID must not use it as a questgiver");
    Require(player.GetFirstControlled() == lead && !player.GetPet() && player.HasAura(route.Marker), "The original six-button companion must own the temporary pet bar");
    Require(lead->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE, "The actual companion must follow the player");
    accept(stranger, *trainers[0], route.Members[0].Quest);
    Require(stranger.GetQuestStatus(route.Members[0].Quest) == QUEST_STATUS_NONE, "An unrelated untrained player must not start a class ability trial");
    for (uint8 i = 0; i < 3; ++i)
    {
        accept(player, *trainers[i], route.Members[i].Quest);
        Require(player.GetQuestStatus(route.Members[i].Quest) == QUEST_STATUS_INCOMPLETE, "Each actual trainer must offer both native trial objectives");
    }
    auto nearEnemy = enemy->GetNearPosition(11.0f, 0.0f);
    move(player, nearEnemy);
    for (auto actor : actors)
        map.CreatureRelocation(actor, nearEnemy.GetPositionX(), nearEnemy.GetPositionY(), nearEnemy.GetPositionZ(),
            std::atan2(enemy->GetPositionY() - nearEnemy.GetPositionY(), enemy->GetPositionX() - nearEnemy.GetPositionX()));
    map.MoveAllCreaturesInMoveList();
    enemy->SetMaxHealth(400000);
    enemy->SetHealth(400000);
    player.SetSelection(enemy->GetGUID());
    uint32 const buttons[][6] = {
        {87278, 87279, 87281, 87280, 87282, 87283},
        {87608, 87609, 87611, 87612, 87613, 87614}
    };
    uint32 const actualSpells[][6] = {
        {87278, 87279, 87276, 87277, 87275, 87274},
        {87608, 87609, 87596, 87593, 87607, 87606}
    };
    auto use = [&](uint8 i)
    {
        auto spell = buttons[horde][i];
        Require(lead->HasSpell(spell), "The original leading companion action slot is missing");
        WorldPackets::Spells::PetCastSpell packet{WorldPacket(CMSG_PET_CAST_SPELL)};
        packet.PetGUID = lead->GetGUID();
        packet.Cast.SpellID = spell;
        if (i == 0)
        {
            packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
            packet.Cast.Target.Unit = enemy->GetGUID();
        }
        session->HandlePetCastSpellOpcode(packet);
        for (uint32 step = 0; step < 12; ++step)
        {
            GameTime::UpdateGameTimers();
            for (auto actor : actors)
                actor->Unit::Update(250);
            Tick(player, 250);
            enemy->Unit::Update(250);
            map.MoveAllCreaturesInMoveList();
        }
    };
    player.SetSelection(ObjectGuid::Empty);
    uint8 const rangedButton = horde ? 3 : 2;
    auto invalid = lead->CastSpell(lead, buttons[horde][rangedButton], false);
    Require(invalid != SPELL_CAST_OK && !player.GetQuestObjectiveData(route.Members[1].Quest, 46862 + rangedButton),
        "A ranged relay with no valid enemy must give no quest credit");
    player.SetSelection(enemy->GetGUID());
    for (uint8 i = 0; i < 6; ++i)
    {
        uint32 const expectedCredit = 46862 + i;
        uint32 const quest = route.Members[i / 2].Quest;
        uint64 const before = enemy->GetHealth();
        use(i);
        Require(player.GetQuestObjectiveData(quest, expectedCredit) == 1,
            ("Actual native action " + std::to_string(buttons[horde][i]) + " did not count its corresponding ability").c_str());
        if (i == 0 || (!horde && i == 2) || (horde && i == 3))
            Require(enemy->GetHealth() < before, "A genuine offensive button must hit the original enemy");
        if (i == 4)
            Require(actors[2]->HasAura(actualSpells[horde][i]), "The actual follower must wear its own defensive aura");
        Require(!stranger.GetQuestObjectiveData(quest, expectedCredit), "An unrelated player must not share the training cast");
    }
    auto next = sQuestDataStore->GetQuestTemplate(wrath);
    for (uint8 i = 0; i < 3; ++i)
    {
        Require(!player.CanTakeQuest(next, false), "The next quest must wait for all three companion rewards");
        reward(*actors[i], route.Members[i].Quest);
    }
    Require(lead->hasQuest(wrath), "The original companion must own the genuine next quest");
    if (player.GetQuestStatus(wrath) == QUEST_STATUS_NONE)
    {
        Require(player.CanTakeQuest(next, false), "The next quest must be available after all three real rewards");
        accept(player, *lead, wrath);
    }
    Require(player.GetQuestStatus(wrath) == QUEST_STATUS_INCOMPLETE, "The first dragonflight quest must accept from the actual temporary companion");
    player.CombatStop(true);
    for (auto actor : actors)
        actor->CombatStop(true);
    move(player, {-4982.0f, -881.0f, 502.0f, 0.0f});
    Require(player.GetZoneId() != ZoneId, "The pet cleanup check must leave the true Badlands zone");
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    map.RemoveAllObjectsInRemoveList();
    Require(!find(player, 0) && !find(player, 1) && !find(player, 2) && !player.HasAura(route.Marker) && hasOriginalPet(petNumber),
        "Finishing the temporary companion session must return the original persistent Hunter pet");
    move(player, rhea->GetNearPosition(1.0f, 0.0f));
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    Require(find(player, 0) && find(player, 1) && find(player, 2) && !player.GetPet() && player.GetQuestStatus(wrath) == QUEST_STATUS_INCOMPLETE,
        "Re-entering the ongoing dragonflight route must rejoin the three companions without losing the quest");
    sScriptMgr->OnPlayerBeforeLogout(&player);
    map.RemoveAllObjectsInRemoveList();
    Require(!find(player, 0) && !find(player, 1) && !find(player, 2) && hasOriginalPet(petNumber),
        "Clearing the route on logout must not discard the persistent pet");
    player.RemovePet(player.GetPet(), PET_SAVE_AS_DELETED);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS original faction Rhea and trainer quests, six real action-bar effects, staged next offer and persistent pet recovery\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native pet reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeBadlandsCompanions.Baseline", false);
        LoadCompanionTrials(original);
        ExamineCompanions(false, original);
        ExamineCompanions(true, original);
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
