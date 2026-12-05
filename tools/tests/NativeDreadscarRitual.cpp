#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "GameObjectPackets.h"
#include "Garrison.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Rift = 1107, QuestId = 42517, RitualSpell = 223922, RitualAbility = 227892, Font = 253679;
constexpr uint32 Mile = 111740, Melinda = 108018, UpperGateway = 106619, LowerGateway = 106618;
constexpr uint32 RitualCriterion = 54238, ReturnCredit = 109874;
constexpr ObjectGuid::LowType MileSpawn = 360576, MelindaSpawn = 360588, UpperGatewaySpawn = 11075375, LowerGatewaySpawn = 338987;
constexpr std::array<uint32, 8> RitualDemons{112374,112376,112377,112378,112380,112385,112397,112399};

void LoadRitualData()
{
    auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
    Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(338987,360576,360588,11075375)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(42517,42519)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(42517,42519)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(108018,106619,112374,112376,112377,112378,112380,112385,112397,112399)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=17 AND SourceEntry IN(223922,227892)) OR (SourceTypeOrReferenceId=19 AND SourceEntry=42517) OR (SourceTypeOrReferenceId=22 AND SourceEntry=108018)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(106618,106619)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(211450,211454)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    DisableMgr::LoadDisables();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadCompletedAchievements();
    sAchievementMgr->LoadRewards();
    if (!std::getenv("DREADSCAR_RITUAL_BASELINE"))
        sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25300900);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25300900);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Rift,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Rift,{}}});
}

Creature& Actor(Map& map, uint32 entry, ObjectGuid::LowType spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "A native Dreadscar placement is absent");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Rift, entry, spawn));
    Require(actor, "A native Dreadscar actor did not load");
    return *actor;
}

void Move(Player& player, Position const& location)
{
    player.GetMap()->PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
}

void Accept(Player& player, Creature const& mile)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestID = QuestId;
    request.QuestGiverGUID = mile.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void Click(Player& player, GameObject const& font)
{
    WorldPacket wire(CMSG_GAME_OBJ_USE);
    wire << font.GetGUID();
    WorldPackets::GameObject::GameObjectUse packet(std::move(wire));
    packet.Read();
    player.GetSession()->HandleGameObjectUse(packet);
}

void Tick(Player& player)
{
    for (uint8 i = 0; i < 10; ++i)
        player.Unit::Update(100);
}

void TakeGateway(Player& player, Creature const& gateway, Position const& destination, int32 expectedReturn)
{
    Move(player, gateway.GetPosition());
    int32 const priorReturn = player.GetQuestObjectiveData(QuestId, ReturnCredit);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = gateway.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Require(player.IsBeingTeleportedNear(), "The Dreadscar gateway click did not start a native transfer");
    Require(player.GetQuestObjectiveData(QuestId, ReturnCredit) == priorReturn,
        "The ritual return was credited before the transfer acknowledgement");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && player.GetExactDist(&destination) < 0.1f,
        "The native gateway transfer did not land at its authored coordinates");
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(player.GetQuestObjectiveData(QuestId, ReturnCredit) == expectedReturn,
        "The acknowledged gateway transfer did not record the correct optional return objective");
}

void CheckRitual(uint8 race)
{
    Map map(Rift, 4251700 + race, 0, DIFFICULTY_NONE);
    Creature& mile = Actor(map, Mile, MileSpawn);
    Creature& melinda = Actor(map, Melinda, MelindaSpawn);
    Creature& gateway = Actor(map, UpperGateway, UpperGatewaySpawn);
    Creature& lower = Actor(map, LowerGateway, LowerGatewaySpawn);
    DungeonPlayer caster(map, race, 4251700 + 10 * race), first(map, race, 4251701 + 10 * race), second(map, race, 4251702 + 10 * race);
    DungeonPlayer outsider(map, race, 4251703 + 10 * race), mage(map, race, 4251704 + 10 * race);
    for (auto* player : {&caster, &first, &second, &outsider, &mage})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, player == &mage ? CLASS_MAGE : CLASS_WARLOCK);
        player->SetPhaseId({6930,6935,6945}, false);
        player->GetAchievementMgr()->m_canUpdateAchiev = 1; // The fixture omits the character login packet sequence.
        Move(*player, mile.GetPosition());
    }
    Accept(caster, mile);
    Require(caster.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Mile admitted a warlock without the ritual research");
    caster.GetGarrison()->AddTalentToStore(366,0,0);
    Require(caster.GetGarrison()->hasTallent(366), "The native class hall research receipt is unavailable");
    Accept(caster, mile);
    Require(caster.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !caster.GetQuestObjectiveData(QuestId, RitualCriterion),
        "The ritual tutorial did not start without false progress");
    Move(caster, melinda.GetPosition());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = melinda.GetGUID();
    caster.GetSession()->HandleGossipHelloOpcode(hello);
    Require(caster.GetQuestObjectiveData(QuestId, Melinda) == 1 && caster.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "Melinda's real interaction did not preserve the pending ritual task");
    Require(!caster.CanRewardQuest(sQuestDataStore->GetQuestTemplate(QuestId), false),
        "The ritual tutorial was already rewardable at the research desk");
    Require(caster.CastSpell(&caster, RitualSpell, false) != SPELL_CAST_OK, "The ritual could be started downstairs");

    Group party;
    for (auto* member : {&caster, &first, &second, &mage})
        member->SetGroup(&party, 0);
    Position const platform{3467.18f,1501.90f,436.75f,2.16997f};
    Position const belowPlatform{3163.03f,993.76f,247.23f,3.64966f};
    TakeGateway(caster, lower, platform, 0);
    TakeGateway(outsider, gateway, belowPlatform, 0);
    for (auto* player : {&caster, &first, &second, &outsider, &mage})
    {
        Move(*player, platform);
        uint32 zone, area;
        player->GetZoneAndAreaId(zone, area);
        player->UpdateZone(zone, area);
        player->SetPhaseId({6930,6935,6945}, false);
    }
    auto const cast = caster.CastSpell(&caster, RitualAbility, false);
    std::cout << "Platform cast " << unsigned(cast) << ", gateway distance " << caster.GetDistance(&gateway) <<
        ", same phase " << caster.InSamePhase(&gateway) << ", portal research " << caster.GetGarrison()->hasTallent(366) <<
        ", area " << caster.GetCurrentZoneID() << '/' << caster.GetCurrentAreaID() << '\n';
    Require(cast == SPELL_CAST_OK, "The native platform ritual ability was rejected");
    Tick(caster);
    auto* font = caster.FindNearestGameObject(Font, 30.0f);
    Require(font && font->GetOwner() == &caster && font->GetUniqueUseCount() == 1, "The original channel did not create its one-participant font");
    for (auto* player : {&caster, &first, &second, &outsider, &mage})
        Move(*player, font->GetPosition());
    Click(outsider, *font);
    Click(mage, *font);
    Click(first, *font);
    Click(first, *font);
    Require(font->GetUniqueUseCount() == 2 && !caster.GetQuestObjectiveData(QuestId, RitualCriterion),
        "The font accepted an ineligible or duplicate participant, or advanced before the third warlock");
    first.SetGroup(nullptr);
    Click(second, *font);
    Require(font->GetUniqueUseCount() == 2 && !caster.GetQuestObjectiveData(QuestId, RitualCriterion),
        "The font counted a participant who left the party");
    first.SetGroup(&party, 0);
    Click(first, *font);
    Click(first, *font);
    std::list<Creature*> demons;
    for (uint32 entry : RitualDemons)
        caster.GetCreatureListWithEntryInGrid(demons, entry, 30.0f);
    Require(demons.size() == 1 && demons.front()->IsAlive(), "The ritual did not summon exactly one living native demon");
    uint32 const casualties = uint32(!caster.IsAlive()) + uint32(!first.IsAlive()) + uint32(!second.IsAlive());
    Require(casualties == 1 && outsider.IsAlive() && mage.IsAlive(), "The native sacrifice did not select exactly one valid participant");
    Tick(caster);
    Tick(caster);
    std::cout << "Ritual criterion " << caster.GetQuestObjectiveData(QuestId, RitualCriterion) << ", quest state " << unsigned(caster.GetQuestStatus(QuestId)) << '\n';
    Require(caster.GetQuestObjectiveData(QuestId, RitualCriterion) == 1 && caster.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The witnessed summon did not complete the native ritual objective");
    for (auto* member : {&caster, &first, &second, &mage})
        member->SetGroup(nullptr);
    if (!caster.IsAlive())
        caster.ResurrectPlayer(1.0f);
    TakeGateway(caster, gateway, belowPlatform, 1);
    TakeGateway(caster, lower, platform, 1);
    TakeGateway(caster, gateway, belowPlatform, 1);
    Move(caster, mile.GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = mile.GetGUID();
    caster.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(caster.GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE && caster.GetQuestRewardStatus(QuestId),
        "Mile did not accept the legitimate ritual turn-in");
    std::cout << "PASS Dreadscar native channel, party admission, summon, one sacrifice and quest reward for race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        LoadRitualData();
        if (std::getenv("DREADSCAR_RITUAL_BASELINE"))
        {
            auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
            Require(quest && quest->StartScript == QuestId && quest->GetObjectives().front().ObjectID == 48406,
                "The erroneous old ritual acceptance or criteria tree was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: the ritual quest still uses the Hunter criterion and forced start event\n";
        }
        else
            for (uint8 race : {RACE_HUMAN, RACE_ORC})
                CheckRitual(race);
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
