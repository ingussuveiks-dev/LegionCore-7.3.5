#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "MovementPackets.h"
#include "PhaseMgr.h"
#include "ScriptsData.h"
#include "VehiclePackets.h"
#include <fstream>

void AddSC_zone_vashjir();

namespace
{
constexpr uint32 Focus = 202699, FocusSpawn = 800100, Blade = 55171;
constexpr uint32 Vision = 39584, VisionCredit = 41220;

void ApplyTerraceMigration(char const* migration)
{
    std::ifstream contents(migration);
    Require(bool(contents), "A Vashj'ir handoff migration could not be opened");
    for (std::string statement; std::getline(contents, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadTerraceBindings(char const* migration, char const* rideMigration = nullptr)
{
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_wdb SELECT * FROM legion_world.creature_template_wdb");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (char const* table : {"creature_template", "creature_template_wdb", "spell_script_names", "creature_queststarter", "creature_questender"})
    {
        auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The wavespeaker test only writes to connection-local fixture tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE creature_template ADD PRIMARY KEY(entry)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_template_wdb ADD PRIMARY KEY(Entry)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_questender ADD PRIMARY KEY(id,quest)");
    // The test snapshot contains the original visions, before the later zone repairs.
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry "
        "WHEN 39397 THEN 'npc_vashjir_damplight_attacker' WHEN 40162 THEN 'npc_vashjir_damplight_attacker' "
        "WHEN 40161 THEN 'npc_vashjir_damplight_fathom_lord' WHEN 40163 THEN 'npc_vashjir_damplight_defense' "
        "WHEN 40398 THEN 'npc_vashjir_gadra_spirit' WHEN 41520 THEN 'npc_vashjir_deepseeker_crab' "
        "WHEN 41531 THEN 'npc_vashjir_earthmender_duarn' WHEN 41731 THEN 'npc_vashjir_overseer_idrakess' "
        "WHEN 41795 THEN 'npc_vashjir_idrakess_mistress' WHEN 41788 THEN 'npc_vashjir_erunak_escape_guide' "
        "WHEN 41778 THEN 'npc_vashjir_swiftfin_escape' WHEN 41785 THEN 'npc_vashjir_swiftfin_escape' "
        "WHEN 41562 THEN 'npc_vashjir_injured_lookout' WHEN 41779 THEN 'npc_vashjir_injured_lookout' "
        "WHEN 42013 THEN 'npc_vashjir_dominated_shark' END "
        "WHERE entry IN(39397,40161,40162,40163,40398,41520,41531,41562,41731,41778,41779,41785,41788,41795,42013)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
        "(75312,'spell_vashjir_damplight_tsunami'),(78287,'spell_vashjir_orb_of_suggestion'),"
        "(78296,'spell_vashjir_eat_naga'),(78297,'spell_vashjir_shark_return'),(77682,'spell_vashjir_hurl_crab_net'),"
        "(77897,'spell_vashjir_remove_idrakess_sphere'),(77927,'spell_vashjir_swiftfin_launch'),(86358,'spell_vashjir_swiftfin_instruction')");
    if (rideMigration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=48901");
        for (char const* table : {"npc_spellclick_spells", "conditions"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The terrace ride only writes to connection-local fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE npc_spellclick_spells ADD PRIMARY KEY(npc_entry,spell_id)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        ApplyTerraceMigration(rideMigration);
    }
    else
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_vashjir_losing_ground_seahorse' WHERE entry=48908");
    if (migration)
        ApplyTerraceMigration(migration);
}

void ReloadTerraceBindings()
{
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadWDBCreatureTemplates();
    sObjectMgr->LoadCreatureTemplates();
    sScriptDataStore->LoadSpellScriptNames();
}

#ifndef VASHJIR_FIRST_VISION_SUPPORT_ONLY
void LoadFirstVision()
{
    LoadBarrensQuests(
#include "NativeVashjirFirstVision.inc"
        , 9);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(161654,161661,161905,161907,162168,162190,162195,162197,161315,162829) OR guid BETWEEN 910800 AND 910830");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=800100 OR (id=203185 AND map=0 AND zoneId=5144)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25619,25620,25637,25658,25659,25747,25760,25957,25958)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25619,25620,25637,25658,25659,25747,25760,25957,25958)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(76861,77292)");
    bool const terrace = std::getenv("LEGION_VASHJIR_TERRACE_CHECK") != nullptr;
    if (terrace)
    {
        LoadTerraceBindings(std::getenv("LEGION_VASHJIR_TERRACE_MIGRATION"));
        // This fixture only mounts the first-vision quest catalog.
        WorldDatabase.DirectExecute("DELETE FROM creature_queststarter WHERE id IN (920391,920392)");
        WorldDatabase.DirectExecute("DELETE FROM creature_questender WHERE id IN (920391,920392)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (terrace)
        ReloadTerraceBindings();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 911000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 801000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_vashjir();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}
#endif

void Visit(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void UseBlade(LootPlayer& player)
{
    Item* item = player.GetItemByEntry(Blade);
    Require(item && item->IsInWorld(), "The Wavespeaker blade was not present in carried inventory");
    SpellCastTargets targets;
    int32 misc[2] = {};
    player.CastItemUseSpell(item, targets, misc, {});
    for (uint32 elapsed = 0; elapsed < 6000; elapsed += 100)
        player.Unit::Update(100);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void AcknowledgeReturn(LootPlayer& player, GameObject const& focus)
{
    player.Unit::Update(100);
    player.Unit::Update(100);
    Require(player.IsBeingTeleportedNear(), "Leaving the vision did not initiate the original return spell");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    if (player.GetExactDist(&focus) >= 3.0f || player.IsBeingTeleportedNear())
        throw std::runtime_error("The native return was not acknowledged at its focus. Distance: " + std::to_string(player.GetExactDist(&focus)));
}

Creature* GetActor(Map& map, uint32 entry, uint64 spawn)
{
    CreatureData const* data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->id == entry, "A verified Vashj'ir creature placement is missing");
    map.LoadGrid(data->posX, data->posY);
    Creature* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, spawn));
    Require(actor && actor->IsAlive(), "A verified Vashj'ir creature did not publish");
    return actor;
}

void SwimTo(LootPlayer& player, Creature& maiden, Position const& destination)
{
    player.GetMap()->CreatureRelocation(&maiden, destination.GetPositionX(), destination.GetPositionY(),
        destination.GetPositionZ(), destination.GetOrientation());
    player.GetMap()->MoveAllCreaturesInMoveList();
    maiden.GetVehicleKit()->RelocatePassengers();
    Visit(player, destination);
}

void KillInVision(LootPlayer& player, Unit& attacker, Creature& victim)
{
    Require(attacker.IsValidAttackTarget(&victim), "The Battlemaiden or her companion cannot address the actual phased defender");
    uint32 const strike = victim.GetMaxHealth();
    for (uint32 attempt = 0; attempt < 20 && victim.IsAlive(); ++attempt)
    {
        uint32 const before = victim.GetHealth();
        attacker.DealDamage(&victim, strike, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(victim.GetHealth() < before, "The Battlemaiden's real attacks did not damage the phased defender");
    }
    Require(!victim.IsAlive(), "The real damage did not kill a vision defender");
    player.Unit::Update(100);
    player.Unit::Update(100);
}

#ifndef VASHJIR_FIRST_VISION_SUPPORT_ONLY
void ActivateWard(LootPlayer& player, Creature& maiden, GameObject& ward)
{
    SwimTo(player, maiden, ward.GetPosition());
    WorldPackets::GameObject::GameObjectUse request{WorldPacket(CMSG_GAME_OBJ_USE)};
    request.Guid = ward.GetGUID();
    player.GetSession()->HandleGameObjectUse(request);
    player.GetSession()->HandleGameObjectUse(request);
}

GameObject& GetWard(Map& map, LootPlayer& player, uint64 guid)
{
    auto data = sObjectMgr->GetGOData(guid);
    Require(data, "An original Nar'shola Ward placement was missing");
    map.LoadGrid(data->posX, data->posY);
    GameObject* ward = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, 203185, guid));
    Require(ward && ward->InSamePhase(&player), "A ward failed to publish in the real terrace phase");
    return *ward;
}

void CheckPairedWards(Map& map, LootPlayer& player, Creature& maiden, Creature& giver, Creature& priestess, GameObject& focus)
{
    LootPlayer member(KeepSession(map, "Vashj'ir Battlemaiden party member"), map, 761, giver.GetPosition());
    PrepareVisitor(member, RACE_HUMAN);
    member.SetLevel(81);
    Accept(member, giver, 25760);
    Require(member.GetQuestStatus(25760) == QUEST_STATUS_INCOMPLETE, "The party member did not receive a genuine invasion attempt");
    // Resume an existing chapter from the saved Lady Naz'jar turn-in.
    const_cast<RewardedQuestSet&>(member.getRewardedQuests()).insert(25620);
    Visit(member, focus.GetPosition());
    UseBlade(member);
    Creature* otherMaiden = Owned(member, Vision);
    Require(otherMaiden && otherMaiden != &maiden && member.GetVehicleBase() == otherMaiden,
        "The party member failed to start a separate personal vision");
    SwimTo(member, *otherMaiden, priestess.GetPosition());
    otherMaiden->Update(100);
    member.GetPhaseMgr().Recalculate();
    member.GetPhaseMgr().Update();
    Accept(member, priestess, 25658);
    Require(member.GetQuestStatus(25658) == QUEST_STATUS_INCOMPLETE && !player.canSeeOrDetect(otherMaiden) &&
        !member.canSeeOrDetect(&maiden), "Ward admission exposed one driver's private projection to the other");

    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(25760, 0);
    for (LootPlayer* rider : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = rider->GetGUID();
        slot.Class = rider->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        rider->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto unlink = [&](Group* linked)
    {
        member.SetGroup(nullptr);
        player.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linked);
    };
    auto groupLink = std::unique_ptr<Group, decltype(unlink)>(&group, unlink);

    GameObject& first = GetWard(map, player, 203170);
    SwimTo(member, *otherMaiden, first.GetPosition());
    ActivateWard(player, maiden, first);
    Require(player.GetQuestObjectiveData(25658, 41155) == 1 && member.GetQuestObjectiveData(25658, 41155) == 1,
        "A real ward use failed to credit both eligible riders exactly once");

    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    member.GetSession()->HandleRequestVehicleExit(exit);
    AcknowledgeReturn(member, focus);
    GameObject& second = GetWard(map, player, 203172);
    Visit(member, second.GetPosition());
    ActivateWard(player, maiden, second);
    Require(player.GetQuestObjectiveData(25658, 41155) == 2, "The active rider's second genuine ward did not register");
    Require(member.GetQuestObjectiveData(25658, 41155) == 1, "A nearby group member outside the vision received another ward credit");
}

void CheckFirstVision()
{
    LoadFirstVision();
    Map map(0, 330, 0, DIFFICULTY_NONE);
    bool const horde = sConfigMgr->GetBoolDefault("NativeVashjirFirstVision.Horde", false);
    uint32 const wrapper = horde ? 25957 : 25760;
    Creature* wavespeaker = horde ? GetActor(map, 40919, 161907) : GetActor(map, 39881, 161905);
    bool const terrace = std::getenv("LEGION_VASHJIR_TERRACE_CHECK") != nullptr;
    LootPlayer player(KeepSession(map, "Vashj'ir Battlemaiden native probe"), map, terrace ? 6601998 : 760, wavespeaker->GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(81);
    Accept(player, *wavespeaker, wrapper);
    Require(player.GetQuestStatus(wrapper) == QUEST_STATUS_INCOMPLETE, "The original Wavespeaker did not offer the first vision");

    GameObjectData const* placement = sObjectMgr->GetGOData(FocusSpawn);
    Require(placement && placement->id == Focus, "The original Battlemaiden focus was not loaded");
    map.LoadGrid(placement->posX, placement->posY);
    GameObject* focus = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Focus, FocusSpawn));
    Require(focus && focus->isSpawned(), "The original Battlemaiden focus did not publish");

    UseBlade(player);
    Require(player.GetSummonList(Vision)->empty(), "The blade admitted the player away from the focus");
    Visit(player, focus->GetPosition());
    UseBlade(player);
    Creature* maiden = Owned(player, Vision);
    Require(maiden, "The actual cast did not publish a Battlemaiden");
    maiden->m_Events.Update(200);
    Require(maiden->HasQuestObjectScope() && player.GetVehicleBase() == maiden && maiden->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetUnitBeingMoved() == maiden && player.HasAura(73974) && !player.GetQuestObjectiveData(wrapper, VisionCredit),
        "The initial case did not provide native control and a separate credit milestone");
    Require(maiden->m_templateSpells[0] == 75684 && maiden->m_templateSpells[1] == 75678 && !maiden->m_templateSpells[2],
        "The first chapter began with the wrong Battlemaiden actions");

    ObjectGuid const initialMaiden = maiden->GetGUID();
    auto oldReceipt = player.GetQuestCancellationReceipt(wrapper);
    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    player.GetSession()->HandleRequestVehicleExit(exit);
    Require(!player.GetVehicleBase() && !player.HasAura(73974) && !player.GetQuestObjectiveData(wrapper, VisionCredit),
        "The native early exit kept control or granted vision credit");
    AcknowledgeReturn(player, *focus);
    maiden->m_Events.Update(200);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(initialMaiden), "The first private Battlemaiden survived the real exit");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(wrapper);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(oldReceipt && oldReceipt->load(), "Abandoning left the previous accepted vision scope valid");
    Visit(player, wavespeaker->GetPosition());
    Accept(player, *wavespeaker, wrapper);
    Visit(player, focus->GetPosition());
    player.RemoveSpellCooldown(77292, false);
    UseBlade(player);
    maiden = Owned(player, Vision);
    Require(maiden && maiden->GetGUID() != initialMaiden && player.GetVehicleBase() == maiden &&
        player.GetQuestCancellationReceipt(wrapper) != oldReceipt, "A second valid blade use did not start its own accepted vision");

    Creature* azjentus = GetActor(map, 40978, 162190);
    Require(azjentus->InSamePhase(&player), "Azjentus is missing from the actual initial phase");
    SwimTo(player, *maiden, azjentus->GetPosition());
    Accept(player, *azjentus, 25619);
    Require(player.GetQuestStatus(25619) == QUEST_STATUS_INCOMPLETE, "Azjentus did not start native Reoccupation");
    for (uint64 spawn = 910801; spawn < 910811; ++spawn)
    {
        Creature* defender = GetActor(map, 39602, spawn);
        SwimTo(player, *maiden, defender->GetPosition());
        KillInVision(player, *maiden, *defender);
    }
    Require(player.GetQuestStatus(25619) == QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(wrapper, VisionCredit),
        "Reoccupation kills did not stay distinct from the main vision credit");
    SwimTo(player, *maiden, azjentus->GetPosition());
    Reward(player, *azjentus, 25619);
    Accept(player, *azjentus, 25620);
    Require(player.GetQuestStatus(25620) == QUEST_STATUS_COMPLETE, "The native delivery to Lady Naz'jar was not offered");

    Creature* nazjar = GetActor(map, 40640, 162195);
    SwimTo(player, *maiden, nazjar->GetPosition());
    Reward(player, *nazjar, 25620);
    Require(player.GetQuestRewardStatus(25620), "Lady Naz'jar did not accept the delivery in her vision phase");
    Accept(player, *nazjar, 25637);
    Require(player.GetQuestStatus(25637) == QUEST_STATUS_INCOMPLETE, "Lady Naz'jar did not offer the native terrace task");
    Require(maiden->m_templateSpells[2] == 76664, "The Lady's real reward did not unlock Vicious Charge");
    Require(!player.HasAura(77359), "The terrace phase appeared downstairs at the Temple Gardens");

    Creature* priestess = GetActor(map, 41050, 162829);
    SwimTo(player, *maiden, priestess->GetPosition());
    maiden->Update(100);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.GetAreaId() == 5090 && player.HasAura(77359) && priestess->InSamePhase(&player),
        "Entering the proper area after the Lady's reward did not apply the native terrace phase");
    Accept(player, *priestess, 25658);
    Require(player.GetQuestStatus(25658) == QUEST_STATUS_INCOMPLETE, "The optional ward quest was not offered on the terrace");
    if (!horde)
        CheckPairedWards(map, player, *maiden, *wavespeaker, *priestess, *focus);
    else
    {
        ActivateWard(player, *maiden, GetWard(map, player, 203170));
        ActivateWard(player, *maiden, GetWard(map, player, 203172));
    }
    for (uint64 guid : {203174ULL, 203175ULL, 203176ULL, 203177ULL})
        ActivateWard(player, *maiden, GetWard(map, player, guid));
    Require(player.GetQuestStatus(25658) == QUEST_STATUS_COMPLETE, "Six separate activated wards did not complete their task");
    SwimTo(player, *maiden, priestess->GetPosition());
    Reward(player, *priestess, 25658);

    for (uint64 spawn : {910813ULL, 910814ULL, 910815ULL, 910816ULL, 910819ULL, 910820ULL, 910821ULL, 910822ULL,
        910823ULL, 910824ULL, 910827ULL, 910828ULL, 910829ULL, 910830ULL, 161654ULL, 161661ULL})
    {
        Creature* defender = GetActor(map, 41108, spawn);
        SwimTo(player, *maiden, defender->GetPosition());
        Require(player.GetAreaId() == 5090, "A terrace defender was placed outside the native terrace phase boundary");
        KillInVision(player, *maiden, *defender);
    }
    Require(player.GetQuestStatus(25637) == QUEST_STATUS_COMPLETE, "The sixteen terrace defenders did not advance the Fathom-Lord's quest");
    Creature* fathomLord = GetActor(map, 41049, 910800);
    SwimTo(player, *maiden, fathomLord->GetPosition());
    Require(player.GetAreaId() == 5090 && player.InSamePhase(fathomLord), "The Fathom-Lord is outside the actual terrace vision");
    Reward(player, *fathomLord, 25637);
    Require(player.GetQuestRewardStatus(25637), "The Fathom-Lord did not reward the terrace battle");
    Accept(player, *fathomLord, 25659);
    Require(player.GetQuestStatus(25659) == QUEST_STATUS_INCOMPLETE, "The Fathom-Lord did not admit the confrontation with Varkul");
    Creature* varkul = GetActor(map, 41115, 161315);
    SwimTo(player, *maiden, varkul->GetPosition());
    Require(maiden->GetCharmerOrOwnerPlayerOrPlayerItself() == &player && player.InSamePhase(varkul),
        "Varkul did not see the active driver as an eligible combatant");
    if (horde)
    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.SetPhaseMask(player.GetPhaseMask(), false);
        pet.SetPhaseId(player.GetPhases(), false);
        // The small loot fixture supplies an owner GUID before native minion enrollment.
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        auto detach = [&player](LootPet* companion) { player.SetMinion(companion, false); };
        auto linkedPet = std::unique_ptr<LootPet, decltype(detach)>(&pet, detach);
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player,
            "The pet was not linked to the active vision driver through the native owner path");
        KillInVision(player, pet, *varkul);
    }
    else
        KillInVision(player, *maiden, *varkul);
    Require(player.GetQuestStatus(25659) == QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(wrapper, VisionCredit),
        "Varkul died without a separate, pending return to the Fathom-Lord");
    SwimTo(player, *maiden, fathomLord->GetPosition());
    Reward(player, *fathomLord, 25659);
    Require(player.GetQuestStatus(wrapper) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(wrapper, VisionCredit) == 1 &&
        !player.GetVehicleBase() && !player.HasAura(73974) && !player.HasAura(77359) && player.GetUnitBeingMoved() == &player,
        "The Fathom-Lord's real return failed to grant one credit and restore control");
    AcknowledgeReturn(player, *focus);

    Visit(player, wavespeaker->GetPosition());
    Reward(player, *wavespeaker, wrapper);
    Require(player.GetQuestRewardStatus(wrapper), "The original Wavespeaker did not reward the finished vision");
    uint32 const followUp = horde ? 25958 : 25747;
    Accept(player, *wavespeaker, followUp);
    Require(player.GetQuestStatus(followUp) != QUEST_STATUS_NONE,
        "The first vision's native reward did not open the faction follow-up");

    std::cout << "PASS native first Battlemaiden from blade and real control through four required quests, six wards, Varkul and the Wavespeaker\n";
}
#endif
}

#ifndef VASHJIR_FIRST_VISION_SUPPORT_ONLY
int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFirstVision, false);
}
#endif
