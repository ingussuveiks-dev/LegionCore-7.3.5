#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "DreadscarRitualLoot.h"
#include "GameObjectPackets.h"
#include "Garrison.h"
#include "LootPackets.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include <thread>

struct RitualLootTableTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(RitualLootTableTag);
};
template struct FixtureAccess<RitualLootTableTag, &LootStore::LoadLootTable>;

struct RitualPetControlTag
{
    using Type = bool Unit::*;
    friend Type Access(RitualPetControlTag);
};
template struct FixtureAccess<RitualPetControlTag, &Unit::m_ControlledByPlayer>;

namespace
{
constexpr uint32 Rift = 1107, QuestId = 42517, RitualSpell = 223922, RitualAbility = 227892, Font = 253679;
constexpr uint32 Mile = 111740, Melinda = 108018, UpperGateway = 106619, LowerGateway = 106618;
constexpr uint32 RitualCriterion = 54238, ReturnCredit = 109874;
constexpr uint32 DailyQuest = DreadscarRitualLoot::DailyQuest, Jewel = 139550;
constexpr ObjectGuid::LowType MileSpawn = 360576, MelindaSpawn = 360588, UpperGatewaySpawn = 11075375, LowerGatewaySpawn = 338987;
constexpr std::array<uint32, 8> RitualDemons{112374,112376,112377,112378,112380,112385,112397,112399};

struct RitualPlayer : DungeonPlayer
{
    using DungeonPlayer::DungeonPlayer;

    ~RitualPlayer()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < GetInventoryEndSlot(); ++slot)
            if (GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                DestroyItem(INVENTORY_SLOT_BAG_0, slot, false);
    }
};

void LoadRitualData()
{
    auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
    Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("DELETE FROM character_queststatus_daily WHERE quest=42481 AND guid IN(4251710,4251711,4251712,4251720,4251721,4251722)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(338987,360576,360588,11075375)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(42517,42519)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(42517,42519)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(108018,106619,112374,112376,112377,112378,112380,112385,112397,112399)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=17 AND SourceEntry IN(223922,227892)) OR (SourceTypeOrReferenceId=19 AND SourceEntry=42517) OR (SourceTypeOrReferenceId=22 AND SourceEntry=108018)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(106618,106619)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(211450,211454)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(112374,112376,112377,112378,112380,112385,112397,112399)");
    // Keep the production chance in the source data. Force a roll only in this connection's test table.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=139550");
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
    (LootTemplates_Creature.*Access(RitualLootTableTag{}))();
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

void OpenCorpse(Player& player, Creature const& demon)
{
    WorldPackets::Loot::LootUnit loot{WorldPacket(CMSG_LOOT_UNIT)};
    loot.Unit = demon.GetGUID();
    player.GetSession()->HandleLootUnit(loot);
}

Creature& SummonAnotherDemon(DungeonPlayer& caster, DungeonPlayer& first, DungeonPlayer& second)
{
    Group party;
    for (auto* participant : {&caster, &first, &second})
    {
        participant->CombatStop(true);
        participant->SetGroup(&party, 0);
    }
    caster.RemoveSpellCooldown(RitualAbility);
    caster.RemoveSpellCooldown(RitualSpell);
    caster.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(RitualAbility));
    caster.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(RitualSpell));
    Require(caster.CastSpell(&caster, RitualAbility, false) == SPELL_CAST_OK, "The ritual could not summon another demon");
    Tick(caster);
    std::list<GameObject*> fonts;
    caster.GetGameObjectListWithEntryInGrid(fonts, Font, 30.f);
    auto font = std::find_if(fonts.begin(), fonts.end(), [&caster](GameObject const* candidate)
    {
        return candidate->GetOwner() == &caster && candidate->getLootState() != GO_JUST_DEACTIVATED && candidate->GetUniqueUseCount() == 1;
    });
    Require(font != fonts.end(), "The repeat cast did not publish another participant font");
    Move(first, (*font)->GetPosition());
    Move(second, (*font)->GetPosition());
    Click(first, **font);
    Click(second, **font);
    std::list<Creature*> demons;
    for (uint32 entry : RitualDemons)
        caster.GetCreatureListWithEntryInGrid(demons, entry, 30.f);
    demons.remove_if([](Creature const* demon) { return !demon->IsAlive(); });
    Require(demons.size() == 1 && DreadscarRitualLoot::IsEncounterDemon(*demons.front()), "The second native ritual did not summon one eligible demon");
    for (auto* participant : {&caster, &first, &second})
    {
        participant->SetGroup(nullptr);
        if (!participant->IsAlive())
            participant->ResurrectPlayer(1.f);
    }
    return *demons.front();
}

void CheckDailyLoot(Map& map, uint8 race, Creature& demon, DungeonPlayer& caster, DungeonPlayer& first,
    DungeonPlayer& second, DungeonPlayer& outsider, DungeonPlayer& mage)
{
    for (auto* player : {&caster, &first, &second})
    {
        if (!player->IsAlive())
            player->ResurrectPlayer(1.f);
        Move(*player, demon.GetPosition());
        Require(!player->IsQuestDailyRewarded(DailyQuest), "Summoning marked the demon as looted");
    }
    OpenCorpse(caster, demon);
    Require(!caster.IsQuestDailyRewarded(DailyQuest), "A living demon consumed the daily loot attempt");

    if (race == RACE_ORC)
    {
        DungeonPet pet(caster, map);
        pet.*Access(RitualPetControlTag{}) = true;
        pet.Relocate(demon.GetPosition());
        pet.DealDamage(&demon, uint32(demon.GetHealth(&pet)));
    }
    else
        caster.DealDamage(&demon, uint32(demon.GetHealth(&caster)));
    Require(!demon.IsAlive() && !caster.IsQuestDailyRewarded(DailyQuest), "The lethal blow failed or consumed the daily attempt before opening loot");

    if (std::getenv("DREADSCAR_DAILY_LOOT_BASELINE"))
    {
        Require(!DreadscarRitualLoot::IsEncounterDemon(demon), "The original summon unexpectedly recorded its ritual participants");
        std::cout << "EXPECTED COUNTERFACTUAL: the ritual corpse has no daily loot receipt for race " << unsigned(race) << '\n';
        return;
    }
    for (auto* player : {&outsider, &mage})
    {
        Move(*player, demon.GetPosition());
        OpenCorpse(*player, demon);
        Require(!player->IsQuestDailyRewarded(DailyQuest) && !player->GetPersonalLoot(demon.GetGUID()),
            "A nonparticipant received a ritual loot roll or tracking credit");
    }

    OpenCorpse(caster, demon);
    auto* loot = caster.GetPersonalLoot(demon.GetGUID());
    Require(caster.IsQuestDailyRewarded(DailyQuest) && loot && loot->GetLootOwner() == &caster &&
        !first.IsQuestDailyRewarded(DailyQuest) && !caster.IsQuestDailyRewarded(44708),
        "The ritual's first legitimate corpse opening did not record its own daily marker");
    auto const lootGuid = loot->GetGUID();
    OpenCorpse(caster, demon);
    Require(caster.GetPersonalLoot(demon.GetGUID())->GetGUID() == lootGuid, "Reopening the same corpse rerolled the day's loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &caster, OWNER_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == Jewel)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({lootGuid, item.LootListID});
            caster.GetSession()->HandleAutostoreLootItemOpcode(take);
            break;
        }
    Require(caster.HasItemCount(Jewel, 1, false), "The ordinary loot packet did not store the deterministic test drop");
    caster.DestroyItemCount(Jewel, 1, true);
    OpenCorpse(first, demon);
    Require(first.IsQuestDailyRewarded(DailyQuest) && !second.IsQuestDailyRewarded(DailyQuest),
        "One participant's open consumed the other participants' rolls");

    bool recorded = false;
    for (unsigned attempt = 0; attempt < 30 && !recorded; ++attempt)
    {
        if (auto rows = CharacterDatabase.PQuery("SELECT COUNT(*) FROM character_queststatus_daily WHERE guid=" UI64FMTD " AND quest=42481", caster.GetGUIDLow()))
            recorded = rows->Fetch()[0].GetUInt64() == 1;
        if (!recorded)
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
    Require(recorded, "The native daily status row was not persisted");

    Creature& next = SummonAnotherDemon(caster, first, second);
    Move(caster, next.GetPosition());
    caster.DealDamage(&next, uint32(next.GetHealth(&caster)));
    Require(!next.IsAlive(), "The second ritual demon did not die through the native encounter");
    OpenCorpse(caster, next);
    Require(!caster.GetPersonalLoot(next.GetGUID()), "A fresh ritual corpse allowed a second roll that day");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET LootMode=32768 WHERE Item=139550");
    (LootTemplates_Creature.*Access(RitualLootTableTag{}))();
    caster.DailyReset();
    Require(!caster.IsQuestDailyRewarded(DailyQuest), "The ordinary reset did not clear the ritual daily attempt");
    OpenCorpse(caster, next);
    auto* noDrop = caster.GetPersonalLoot(next.GetGUID());
    Require(noDrop && caster.IsQuestDailyRewarded(DailyQuest) && caster.GetLootGUID() == next.GetGUID(),
        "A legitimate roll after the daily reset did not record its attempt");
    WorldPackets::Loot::LootResponse emptyResponse;
    noDrop->BuildLootResponse(emptyResponse, &caster, OWNER_PERMISSION);
    Require(std::none_of(emptyResponse.Items.begin(), emptyResponse.Items.end(),
        [](WorldPackets::Loot::LootItem const& item) { return item.Loot.ItemID == Jewel; }),
        "The isolated empty-roll control still gave the rare item");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET LootMode=0 WHERE Item=139550");
    (LootTemplates_Creature.*Access(RitualLootTableTag{}))();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::cout << "PASS ritual corpse opens, loot packet, personal persistence, daily lock, reset and empty roll for race " << unsigned(race) << '\n';
}

void CheckRitual(uint8 race)
{
    Map map(Rift, 4251700 + race, 0, DIFFICULTY_NONE);
    Creature& mile = Actor(map, Mile, MileSpawn);
    Creature& melinda = Actor(map, Melinda, MelindaSpawn);
    Creature& gateway = Actor(map, UpperGateway, UpperGatewaySpawn);
    Creature& lower = Actor(map, LowerGateway, LowerGatewaySpawn);
    RitualPlayer caster(map, race, 4251700 + 10 * race), first(map, race, 4251701 + 10 * race), second(map, race, 4251702 + 10 * race);
    RitualPlayer outsider(map, race, 4251703 + 10 * race), mage(map, race, 4251704 + 10 * race);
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
    CheckDailyLoot(map, race, *demons.front(), caster, first, second, outsider, mage);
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
