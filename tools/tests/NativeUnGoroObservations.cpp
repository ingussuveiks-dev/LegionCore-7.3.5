#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "GameTime.h"
#include "MovementPackets.h"
#include "SmartScriptMgr.h"
#include "UnGoroObservations.h"
#include <fstream>

void AddSC_go_scripts();
void AddSC_ungoro_crater();

namespace
{
using namespace UnGoroObservations;

void LoadObservations(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(24694,24695)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature "
        "WHERE guid IN(108573,176503,177174,177176,177206,177265,177266,177301,177439)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template "
        "WHERE entry IN(38263,38502,6509,6511,6513,6514,6516,6517,9270,9271,9997)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=24695");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=24695");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(6509,6511)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template "
        "WHERE entry IN(194549,202187,202195,202196,202197,206109,232526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(13691,13692,13693,13694)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=68");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position "
        "WHERE id IN(72165,72175,72182,72191,72241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area "
        "WHERE spell IN(72156,72165,72174,72177,72181,72188,72189)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(71349,71969,71978,15118,15119,72165,72186,72188,72192,72193)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
        "WHERE (entryorguid IN(202187,202195,202196,202197) AND source_type=1) OR (entryorguid IN(6513,6516) AND source_type=0)");
    for (char const* table : {"creature_template", "gameobject_template", "spell_target_position", "spell_area", "spell_script_names", "smart_scripts"})
    {
        auto definition = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(definition && definition->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The observation inputs must be isolated before applying fixture changes");
    }
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName=CASE entry "
        "WHEN 194549 THEN 'go_single_quest_supply_chest' WHEN 206109 THEN 'go_allied_race_city_board' "
        "WHEN 232526 THEN 'go_nethergarde_claim_flag' END WHERE entry IN(194549,206109,232526)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry WHEN 38263 THEN 'npc_ithis_pylon_guide' "
        "WHEN 6517 THEN 'npc_ungoro_tar_source' WHEN 38502 THEN 'npc_ungoro_terrace_guide' END WHERE entry IN(38263,6517,38502)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names VALUES (71349,'spell_garls_net'),(71969,'spell_taras_tar_scraper'),"
        "(71978,'spell_taras_tar_scraper'),(15118,'spell_ungoro_larkorwi_bait'),(15119,'spell_ungoro_larkorwi_bait')");

    if (!baseline)
    {
        char const* migration = std::getenv("LEGION_UNGORO_OBSERVATION_MIGRATION");
        Require(migration, "The observation migration is missing");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "The observation migration could not be opened");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24694,24695)");
    LoadBarrensQuests(query.c_str(), 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 240000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 240000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_go_scripts();
    AddSC_ungoro_crater();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

GameObject& Lever(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "The original observation lever placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* lever = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(lever, "The original observation lever did not publish");
    lever->Update(10000);
    return *lever;
}

void Click(LootPlayer& player, GameObject& lever)
{
    Move(player, lever.GetPosition());
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = lever.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void UpdateObservation(LootPlayer& player)
{
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.Unit::Update(100);
    sScriptMgr->OnUpdate(&player, 100);
}

void LethalHit(Unit& killer, Creature& creature)
{
    double const damage = std::ceil(double(creature.GetHealth(&killer)) * creature.GetHealthMultiplierForTarget(&killer)) + 1;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid Bloodpetal native health scaling");
    killer.DealDamage(&creature, uint32(damage));
    Require(!creature.IsAlive(), "The real Bloodpetal did not die from the hit");
}

struct ObservationPet : LootPet
{
    ObservationPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void Arrive(LootPlayer& player, uint32 area)
{
    std::cout << "TRANSFER " << player.GetAreaId() << " -> " << area << ", pending " << player.IsBeingTeleportedNear() << '\n';
    Require(player.IsBeingTeleportedNear(), "The requested observation transfer was not published");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    UpdateObservation(player);
    Require(!player.IsBeingTeleported() && player.GetAreaId() == area, "The verified transfer did not land in its observation area");
}

void CastFromBar(LootPlayer& player, uint32 spell, Unit* target)
{
    Require(player.HasActiveSpell(spell), "The 26972 override action bar failed to publish a native spell");
    auto const cooldown = player.GetSpellCooldownDelay(spell);
    if (cooldown > 0)
    {
        Require(cooldown < 16.0, "Unexpected observation action cooldown");
        std::this_thread::sleep_for(std::chrono::milliseconds(uint32(1000 * cooldown) + 10));
        GameTime::UpdateGameTimers();
    }
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    if (target)
    {
        packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
        packet.Cast.Target.Unit = target->GetGUID();
    }
    player.GetSession()->HandleCastSpellOpcode(packet);
    for (uint32 elapsed = 0; elapsed < 500; elapsed += 100)
        player.Unit::Update(100);
}

void Return(LootPlayer& player, uint32 form)
{
    CastFromBar(player, 72165, &player);
    Arrive(player, Terrace);
    Require(!player.HasAura(form) && !player.HasActiveSpell(72165), "Returning retained the override form or action bar");
}

void Listen(LootPlayer& player, Creature& gorilla, uint32 knowledge)
{
    Move(player, gorilla.GetPosition());
    UpdateObservation(player);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = gorilla.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(bool(gossip.GetItem(0)), "The transformed player cannot speak to an original Fungal Rock gorilla");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = gorilla.GetGUID();
    select.GossipID = gossip.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Require(player.HasAura(knowledge), "The actual conversation did not deliver the gorilla knowledge aura");
}

void CheckObservations()
{
    bool const baseline = std::getenv("LEGION_UNGORO_OBSERVATION_BASELINE") != nullptr;
    LoadObservations(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* nablya = Spawn(map, 38502, 108573);
    auto& flight = Lever(map, 202195, 13692);
    LootPlayer player(KeepSession(map, "Un'Goro observations"), map, 6601940, nablya->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(54);
    player.SetClientControl(&player, true);
    if (!baseline)
    {
        Click(player, flight);
        Require(!player.IsBeingTeleported() && !player.HasAura(72174), "An unaccepted observation armed an excursion");
    }
    Move(player, nablya->GetPosition());
    player.SetRewardedQuest(24694);
    Accept(player, *nablya, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Nablya did not offer Ever Watching From Above");

    if (baseline)
    {
        Click(player, flight);
        Require(player.GetQuestObjectiveData(QuestId, 38521) == 1 && !player.IsBeingTeleported() && !player.HasAura(72174),
            "The previous Pterrordax lever did not immediately give the wrong observation");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL Pterrordax lever gave Diemetradon credit with no travel or observation\n";
        return;
    }

    for (auto const& [spell, area] : {std::pair{72241u, 4885u}, {72175u, 4884u}, {72182u, 542u}, {72191u, 4882u}, {72165u, Terrace}})
    {
        auto const* dest = sSpellMgr->GetSpellTargetPosition(spell);
        Require(dest && dest->target_mapId == 1, "A 26972 excursion spell lacks its map destination");
        map.LoadGrid(dest->target_X, dest->target_Y);
        float const ground = map.GetHeight(dest->target_X, dest->target_Y, dest->target_Z + 3.f, true, 12.f);
        std::cout << "POINT " << spell << ' ' << map.GetAreaId(dest->target_X, dest->target_Y, dest->target_Z) << ' ' << ground << '\n';
        Require(map.GetAreaId(dest->target_X, dest->target_Y, dest->target_Z) == area && ground > INVALID_HEIGHT &&
            std::abs(dest->target_Z - ground) <= 2.f, "An excursion destination missed the authored area or solid terrain");
    }

    auto& bloodpetal = Lever(map, 202187, 13693);
    auto* thresher = Spawn(map, 6511, 177176);
    Move(player, thresher->GetPosition());
    UpdateObservation(player);
    LethalHit(player, *thresher);
    UpdateObservation(player);
    Require(!player.GetQuestObjectiveData(QuestId, BloodpetalCredit), "An untransformed player received observation kill credit");
    Move(player, nablya->GetPosition());
    UpdateObservation(player);
    Click(player, bloodpetal);
    Arrive(player, BloodpetalArea);
    Require(player.HasAura(Bloodpetal) && player.HasAura(BloodpetalTravel) && !player.GetQuestObjectiveData(QuestId, BloodpetalCredit),
        "The Bloodpetal lever awarded credit without the kill or did not transform");
    Group group;
    LootPlayer observer(KeepSession(map, "Transformed group member"), map, 6601941, nablya->GetPosition());
    LootPlayer bystander(KeepSession(map, "Untransformed group member"), map, 6601942, nablya->GetPosition());
    LootPlayer horde(KeepSession(map, "Horde observation retry"), map, 6601943, nablya->GetPosition());
    for (LootPlayer* companion : {&observer, &bystander, &horde})
    {
        PrepareVisitor(*companion, companion == &horde ? RACE_ORC : RACE_HUMAN);
        companion->SetLevel(54);
        companion->SetClientControl(companion, true);
        companion->SetRewardedQuest(24694);
        Accept(*companion, *nablya, QuestId);
        Require(companion->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Nablya rejected a valid group or faction variant");
    }
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(24695, 0);
    for (LootPlayer* member : {&player, &observer, &bystander})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    Click(observer, bloodpetal);
    Arrive(observer, BloodpetalArea);
    auto* lasher = Spawn(map, 6509, 177301);
    for (LootPlayer* member : {&observer, &bystander})
    {
        Move(*member, lasher->GetPosition());
        UpdateObservation(*member);
    }
    Move(player, lasher->GetPosition());
    UpdateObservation(player);
    player.KilledMonsterCredit(BloodpetalCredit, lasher->GetGUID());
    Require(!player.GetQuestObjectiveData(QuestId, BloodpetalCredit), "The live Bloodpetal could give direct observation credit");
    ObservationPet pet(player, map);
    LethalHit(pet, *lasher);
    UpdateObservation(player);
    UpdateObservation(observer);
    UpdateObservation(bystander);
    Require(player.GetQuestObjectiveData(QuestId, BloodpetalCredit) == 1 &&
        observer.GetQuestObjectiveData(QuestId, BloodpetalCredit) == 1 && !bystander.GetQuestObjectiveData(QuestId, BloodpetalCredit),
        "The pet's true Bloodpetal kill did not respect owner and group disguise eligibility");
    for (LootPlayer* member : {&player, &observer, &bystander})
        member->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Return(player, Bloodpetal);
    Return(observer, Bloodpetal);

    Click(player, flight);
    Arrive(player, 4884);
    Require(player.HasAura(72174) && !player.GetQuestObjectiveData(QuestId, 38520), "Flight was credited on the ground");
    CastFromBar(player, 72177, &player);
    Require(player.HasAura(72177) && !player.GetQuestObjectiveData(QuestId, 38520), "Pterrordash did not work independently of flight credit");
    Position airborne = player.GetPosition();
    airborne.RelocateOffset(Position(0.f, 0.f, 70.f));
    Move(player, airborne);
    UpdateObservation(player);
    Require(!player.GetQuestObjectiveData(QuestId, 38520), "Altitude alone counted without a flying mover");
    player.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    UpdateObservation(player);
    Require(player.GetQuestObjectiveData(QuestId, 38520) == 1 && !player.GetQuestObjectiveData(QuestId, 38521),
        "Flight above the canopy failed or credited the wrong objective");
    Return(player, 72174);
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);

    auto& gorilla = Lever(map, 202196, 13694);
    Click(horde, gorilla);
    Arrive(horde, 542);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(QuestId);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    UpdateObservation(horde);
    Require(!horde.HasAura(72181) && !horde.HasAura(GorillaTravel) && !horde.HasActiveSpell(ReturnToNablya),
        "Abandoning left the Horde observer transformed or restricted");
    Move(horde, nablya->GetPosition());
    UpdateObservation(horde);
    Accept(horde, *nablya, QuestId);
    Click(horde, gorilla);
    Arrive(horde, 542);
    Require(!horde.GetQuestObjectiveData(QuestId, 38519), "A fresh Horde attempt inherited an observation");
    Return(horde, 72181);

    Click(player, gorilla);
    Arrive(player, 542);
    auto* stomper = Spawn(map, 6513, 177265);
    auto* common = Spawn(map, 6514, 177266);
    auto* thunderer = Spawn(map, 6516, 177439);
    Listen(player, *stomper, 72184);
    Listen(player, *stomper, 72184);
    Listen(player, *common, 72183);
    Require(!player.GetQuestObjectiveData(QuestId, 38519), "Repeated or partial gorilla gossip completed the observation");
    Listen(player, *thunderer, 72185);
    Require(player.GetQuestObjectiveData(QuestId, 38519) == 1, "The three actual gorilla conversations did not complete the observation");
    Return(player, 72181);
    Require(!player.HasAura(72183) && !player.HasAura(72184) && !player.HasAura(72185), "Return retained the gorilla knowledge auras");

    auto& diemetradon = Lever(map, 202197, 13691);
    Click(player, diemetradon);
    Arrive(player, 4882);
    auto* marshal = Spawn(map, 9270, 177174);
    Move(player, marshal->GetPosition());
    Move(horde, player.GetPosition());
    horde.SetPvP(true);
    player.SetPvP(true);
    Require(!player.IsValidAttackTarget(&horde) && player.CastSpell(&horde, 72188, false) != SPELL_CAST_OK,
        "The Diemetradon form could attack another player");
    Require(!player.HasAura(72190), "A rejected player bite increased the humanoid counter");
    CastFromBar(player, 72210, &player);
    Require(player.HasAura(72210) && !player.GetQuestObjectiveData(QuestId, 38521), "Bony Armor did not work independently of bite credit");
    for (uint8 count = 1; count <= 5; ++count)
    {
        CastFromBar(player, 72188, marshal);
        Aura const* bites = player.GetAura(72190);
        std::cout << "BITES " << unsigned(count) << ' ' << (bites ? bites->GetStackAmount() : 0) << ' '
            << marshal->GetHealth() << ' ' << player.GetSpellCooldownDelay(72188) << '\n';
        Require(bites && bites->GetStackAmount() == count, "A valid landed bite failed to add exactly one native counter stack");
        Require(player.GetQuestObjectiveData(QuestId, 38521) == (count == 5), "Diemetradon credit did not require all five landed bites");
    }
    Return(player, 72189);
    Require(!player.HasAura(72190) && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "All four genuine observations did not complete the quest after returning");
    Move(player, nablya->GetPosition());
    Reward(player, *nablya, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The real Nablya did not reward the four observations");
    horde.GetSession()->SetPlayer(nullptr);
    bystander.GetSession()->SetPlayer(nullptr);
    observer.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS four levers, native forms and returns, pet and group kill, flight, gorilla gossip, five bites and Nablya reward\n";
    std::cout << "PASS Horde abandon and retry, untransformed group exclusion and Diemetradon PvP rejection\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckObservations, false); }
