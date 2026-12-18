#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "Mail.h"
#include "MovementPackets.h"
#include <chrono>
#include <fstream>
#include <thread>

void AddSC_rylak_rescue();

namespace
{
constexpr uint32 MapId = 1116;
constexpr uint32 QuestId = 34450;
constexpr uint32 Nisha = 78678;
constexpr uint32 ReturnNisha = 79106;
constexpr uint32 Rexxar = 78882;
constexpr uint32 Engineer = 78973;
constexpr uint32 Matriarch = 78899;
constexpr uint32 Scrap = 119130;

template<class Database>
void ApplyRescueUpdate(Database& db, char const* environmentKey)
{
    auto const* path = std::getenv(environmentKey);
    Require(path, "Set the staged Darktide Roost migration path");
    std::ifstream update(path);
    Require(bool(update), "A staged Darktide migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            db.DirectExecute(statement.c_str());
}

void LoadRescue()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(315466,315439,315427)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1116 AND id=229284 AND position_x BETWEEN -1370 AND -1360 AND position_y BETWEEN -1785 AND -1770",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=34450",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=34450",
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID=34450",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID=34450",
        "CREATE TEMPORARY TABLE native_rylak_mail_loot LIKE legion_world.mail_loot_template",
        "CREATE TEMPORARY TABLE mail_loot_template LIKE native_rylak_mail_loot",
        "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=78973",
        "CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(78258,78678,79106)",
        "CREATE TEMPORARY TABLE vehicle_template_accessory SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura IN(78258,78678,79106)"})
        WorldDatabase.DirectExecute(statement);
    ApplyRescueUpdate(WorldDatabase, "LEGION_RYLAK_UPDATE");
    ApplyRescueUpdate(WorldDatabase, "LEGION_RYLAK_MAIL_REWARD");
    ApplyRescueUpdate(WorldDatabase, "LEGION_RYLAK_MAIL_REWARD");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    HotfixDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    HotfixDatabase.DirectExecute("CREATE TEMPORARY TABLE native_rylak_mail_text LIKE legion_hotfixes.mail_template");
    HotfixDatabase.DirectExecute("CREATE TEMPORARY TABLE mail_template LIKE native_rylak_mail_text");
    ApplyRescueUpdate(HotfixDatabase, "LEGION_RYLAK_MAIL_TEXT");
    ApplyRescueUpdate(HotfixDatabase, "LEGION_RYLAK_MAIL_TEXT");
    HotfixDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sMailTemplateStore.LoadFromDB();
    Require(sMailTemplateStore.LookupEntry(QuestId), "The native loader did not read the Rexxar mail template");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=34450");
    LoadBarrensQuests(query.c_str(), 1);
    auto addon = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=34450");
    Require(bool(addon), "The original Darktide quest addendum is missing");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    Require(quest->RewardMailTemplateId == QuestId && !quest->RewardMailTitle.empty(),
        "The original Darktide quest does not link to the new mail");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_rylak_rescue();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Ricketroz's original loot table is missing");
    Require((LootTemplates_Mail.*Access(LoadLootTableTag{}))() == 1, "The Rexxar mail attachment is missing");
    sObjectMgr->SetHighestGuids();
    auto largest = WorldDatabase.Query("SELECT MAX(guid) FROM gameobject");
    Require(largest && largest->Fetch()[0].GetUInt64(), "The real control machinery did not load");
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, largest->Fetch()[0].GetUInt64() + 1);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616935);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void CheckRewardMail(LootPlayer& player)
{
    Require(player.GetMailSize() == 1, "Only one letter should arrive from the Darktide turn-in");
    auto const* mail = *player.GetMailBegin();
    Require(mail->mailTemplateId == QuestId && mail->messageType == MAIL_CREATURE && mail->sender == 78937 &&
        mail->subject == "Useless Goblin Inventions" && !mail->body.empty() &&
        mail->deliver_time <= GameTime::GetGameTime() && mail->items.size() == 1 &&
        mail->items.front().item_template == Scrap, "Rexxar's letter did not contain the original scrap reward");
    uint32 const mailId = mail->messageID;
    for (uint8 attempt = 0; attempt < 50; ++attempt)
    {
        auto saved = CharacterDatabase.PQuery("SELECT m.sender,i.itemEntry,i.count FROM mail m "
            "JOIN mail_items mi ON mi.mail_id=m.id JOIN item_instance i ON i.guid=mi.item_guid WHERE m.id=%u", mailId);
        if (saved)
        {
            Require(saved->GetRowCount() == 1 && saved->Fetch()[0].GetUInt64() == mail->sender &&
                saved->Fetch()[1].GetUInt32() == Scrap && saved->Fetch()[2].GetUInt32() == 1,
                "The saved mail did not retain exactly one original attachment");
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    Require(false, "The native quest reward mail transaction did not persist");
}

Creature& FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->mapid == map.GetId() && placement->id == entry, "A real Darktide placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original Darktide actor did not load");
    return *actor;
}

void TickRescue(LootPlayer& player, uint32 duration, Creature* engineer = nullptr)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        sScriptMgr->OnUpdate(&player, 100);
        for (auto entry : {Nisha, ReturnNisha, Rexxar, Matriarch})
        {
            auto const actors = *player.GetSummonList(entry);
            for (auto guid : actors)
                if (auto* actor = map.GetCreature(guid))
                    actor->Update(100);
        }
        if (engineer)
            engineer->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Click(Player& player, Creature const& actor)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = actor.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void Land(LootPlayer& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    TickRescue(player, 1000);
}

void StartFlight(LootPlayer& player, Creature& perch, bool firstLeg)
{
    bool const complete = player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE;
    auto const previousRide = player.GetQuestObjectiveData(QuestId, Nisha);
    Require(perch.AI()->CanBeVisibleFor(&player) && player.canSeeSpellClickOn(&perch), "An eligible Nisha interaction is hidden");
    Click(player, perch);
    Click(player, perch);
    TickRescue(player, 2000);
    auto* bird = player.GetVehicleCreatureBase();
    Require(bird && bird->GetEntry() == (firstLeg ? Nisha : ReturnNisha) && bird->HasQuestObjectScope() &&
        player.GetUnitBeingMoved() == &player && bird->GetVehicleKit()->GetPassenger(1) == &player && !bird->movespline->Finalized(),
        "Nisha failed to board the player in the actual passenger seat");
    auto* rexxar = bird->GetVehicleKit()->GetPassenger(0);
    Require(firstLeg ? rexxar && rexxar->GetEntry() == Rexxar : !rexxar, "Rexxar used the wrong native passenger seat");
    Require(player.GetQuestObjectiveData(QuestId, Nisha) == (complete ? previousRide : 1),
        "The optional riding objective changed unexpectedly during the actual boarding");
}

void CheckRoute(uint8 race, bool petKill)
{
    Map map(MapId, 34450 + race, 0, DIFFICULTY_NONE);
    auto& host = FindActor(map, 78258, 315466);
    auto& perch = FindActor(map, Nisha, 19616929);
    auto& summit = FindActor(map, ReturnNisha, 19616930);
    auto& engineer = FindActor(map, Engineer, 315439);
    auto& receiver = FindActor(map, 78937, 19616931);
    auto& captive = FindActor(map, Matriarch, 315427);
    LootPlayer player(KeepSession(map, "Darktide rescuer"), map, 3445000 + race, host.GetPosition());
    PrepareVisitor(player, race);
    player.m_mailsLoaded = true;
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    Move(player, perch.GetPosition());
    Click(player, perch);
    TickRescue(player, 1000);
    Require(!perch.AI()->CanBeVisibleFor(&player) && !Owned(player, Nisha) && !receiver.AI()->CanBeVisibleFor(&player),
        "An inactive player started the rescue or saw the reward actor");
    Move(player, host.GetPosition());
    Accept(player, host, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Nisha),
        "The original Rexxar failed to start the quest without precredit");
    Move(player, perch.GetPosition());
    StartFlight(player, perch, true);

    if (petKill)
    {
        sScriptMgr->OnPlayerBeforeLogout(&player);
        Require(!player.GetVehicle() && player.IsBeingTeleportedFar() &&
            player.GetTeleportDest().GetExactDist(perch.GetPosition()) < 2.f,
            "The airborne disconnect did not retain the safe starting shore");
        Position const reload = player.GetTeleportDest();
        player.SetSemaphoreTeleportFar(false);
        player.StopMoving();
        player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
        Move(player, reload);
        TickRescue(player, 1000);
        StartFlight(player, perch, true);
    }
    else
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(QuestId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TickRescue(player, 2000);
        Land(player);
        Require(!player.GetVehicle() && !Owned(player, Nisha) && !Owned(player, Rexxar) &&
            player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && player.GetExactDist(perch.GetPosition()) < 2.f,
            "Abandoning left the passenger or Rexxar in the previous flight");
        Move(player, host.GetPosition());
        Accept(player, host, QuestId);
        Move(player, perch.GetPosition());
        StartFlight(player, perch, true);
    }

    TickRescue(player, 50000);
    Land(player);
    auto* rexxar = Owned(player, Rexxar);
    auto* matriarch = Owned(player, Matriarch);
    Require(player.GetExactDist(summit.GetPosition()) < 6.f && !player.GetVehicle() && rexxar && matriarch &&
        !captive.AI()->CanBeVisibleFor(&player) && !summit.AI()->CanBeVisibleFor(&player),
        "The outbound flight failed to land at the real captive before opening return travel");

    Move(player, engineer.GetPosition());
    TickRescue(player, 1200, &engineer);
    Require(engineer.IsAlive() && !player.GetQuestObjectiveData(QuestId, Engineer), "Rexxar credited the actual engineer before the character won");
    if (petKill)
    {
        LootPet pet(player, map);
        pet.SetLevel(player.getLevel());
        pet.SetEffectiveLevel(player.GetEffectiveLevel());
        pet.setFaction(player.getFaction());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.DealDamage(&engineer, uint32(engineer.GetMaxHealth() * 2), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
    {
        player.DealDamage(&engineer, uint32(engineer.GetMaxHealth() * 2), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    TickRescue(player, 200);
    Require(!engineer.IsAlive() && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(QuestId, Engineer) == 1 && player.GetQuestObjectiveData(QuestId, Nisha) == 1,
        "The native kill did not complete both original objectives");
    TickRescue(player, 9500);
    Require(rexxar->GetVehicleBase() == matriarch && !matriarch->movespline->Finalized(),
        "Rexxar did not reach the control machinery and take the actual matriarch to safety");
    Move(player, summit.GetPosition());
    StartFlight(player, summit, false);
    TickRescue(player, 45000);
    Land(player);
    Require(!player.GetVehicle() && player.GetExactDist(receiver.GetPosition()) < 6.f && receiver.AI()->CanBeVisibleFor(&player),
        "Nisha did not reveal the original Rexxar on the eastern island");
    Move(player, receiver.GetPosition());
    Require(!player.GetMailSize(), "Rexxar mailed the scrap before turn-in");
    auto const money = player.GetMoney();
    Reward(player, receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetMoney() > money, "The actual island Rexxar did not pay the reward");
    auto const paid = player.GetMoney();
    Reward(player, receiver, QuestId);
    Require(player.GetMoney() == paid, "The same turn-in paid twice");
    CheckRewardMail(player);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE Nisha outbound, native engineer death via " << (petKill ? "pet, logout retry" : "player, abandoned attempt retried") <<
        ", actual matriarch and island reward, race=" << unsigned(race) << '\n';
}

void CheckGroundApproach()
{
    Map map(MapId, 34490, 0, DIFFICULTY_NONE);
    auto& host = FindActor(map, 78258, 315466);
    auto& summit = FindActor(map, ReturnNisha, 19616930);
    auto& engineer = FindActor(map, Engineer, 315439);
    auto& receiver = FindActor(map, 78937, 19616931);
    FindActor(map, Matriarch, 315427);
    LootPlayer player(KeepSession(map, "Darktide foot approach"), map, 3445100, host.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.m_mailsLoaded = true;
    player.SetLevel(100);
    Accept(player, host, QuestId);
    Move(player, engineer.GetPosition());
    TickRescue(player, 1000);
    player.DealDamage(&engineer, uint32(engineer.GetMaxHealth() * 2), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    TickRescue(player, 200);
    Require(!engineer.IsAlive() && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(QuestId, Engineer) == 1 && !player.GetQuestObjectiveData(QuestId, Nisha),
        "A ground kill did not complete the quest independently of the optional ride");
    Move(player, summit.GetPosition());
    player.CombatStop(true);
    StartFlight(player, summit, false);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The return ride disturbed the completed combat objective");
    TickRescue(player, 45000);
    Land(player);
    Require(player.GetExactDist(receiver.GetPosition()) < 6.f && receiver.AI()->CanBeVisibleFor(&player),
        "The alternate route did not reach island Rexxar");
    Reward(player, receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Island Rexxar did not reward the alternate route");
    CheckRewardMail(player);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE Native ground approach, late boarding and the island reward\n";
}

void CheckRescue()
{
    LoadRescue();
    CheckRoute(RACE_HUMAN, false);
    CheckRoute(RACE_ORC, true);
    CheckGroundApproach();
    std::cout << "PASS Darktide Roost ride, real kills, rescue, Rexxar reward and persisted scrap mail, Alliance and Horde\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRescue, false); }
