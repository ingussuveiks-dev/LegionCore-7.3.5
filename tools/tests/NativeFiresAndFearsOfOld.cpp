#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "GameObjectModel.h"
#include "MoveSpline.h"
#include <array>
#include <fstream>

void AddSC_fires_and_fears_of_old();

namespace
{
constexpr uint32 MapId = 870, QuestId = 31085, Prerequisite = 31084, Parallel = 31086;
constexpr uint32 Fork = 84771, ForkSpell = 123226, ForkCredit = 63107, EscapeCredit = 63108;
constexpr uint32 Iyyokuk = 62773, Mama = 62778, Chen = 36912, Landslide = 212738;
constexpr uint32 LandslideSpawn = 90963;
constexpr std::array<uint32, 3> Enemies{63102, 63103, 63104};
Position const Chamber{208.0f, 4395.5f, 155.2f, 4.7f};
Position const EscapePoint{232.122f, 4430.18f, 157.677f};
std::string UpdateFile;

void LoadHibernalData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(31084,31085,31086)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(92031085,237354,237362,239413,239414)");
    WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31084,31085,31086)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(31084,31085,31086)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(62773,62778,36912)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(63102,63103,63104)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(212738,212902)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(90963,90966)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(123220,123226,123270)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(123220,123226)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Hibernal migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete Hibernal migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(31084,31085,31086)");
    LoadBarrensQuests(sql.c_str(), 3);
    auto addon = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=31085");
    Require(addon && addon->Fetch()[15].GetUInt8() == 1, "The original Ruining Fork source item count is missing");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    // LoadQuests derives these flags from the objectives after loading the addon.
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_fires_and_fears_of_old();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 92031086);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 90967);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 27, "All three real adjunct loot tables must load");
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature& ChamberSpawn(Map& map, uint32 entry, uint64 guid)
{
    auto const* pose = sObjectMgr->GetCreatureData(guid);
    Require(pose, "An original Hibernal NPC spawn is missing");
    map.LoadGrid(pose->posX, pose->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor, "A configured Hibernal NPC did not publish");
    return *actor;
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    std::list<Creature*> candidates;
    player.GetCreatureListWithEntryInGrid(candidates, entry, 90.0f);
    Creature* result = nullptr;
    for (auto* creature : candidates)
        if (auto* actor = creature->ToTempSummon(); actor && actor->GetSummonerGUID() == player.GetGUID() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
        {
            Require(!result, "Duplicate personal chamber actor");
            result = actor;
        }
    return result;
}

void WaitForDoor(GameObject& rock)
{
    for (uint8 tick = 0; tick < 20 && rock.getLootState() != GO_READY; ++tick)
        rock.Update(1000);
    Require(rock.getLootState() == GO_READY, "The original rock did not reach its native ready state");
}

void UseFork(LootPlayer& player, Creature& target)
{
    auto* item = player.GetItemByEntry(Fork);
    Require(item && item->IsInWorld(), "Quest acceptance did not provide the native Ruining Fork");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ForkSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

void WaitForFork(LootPlayer& player)
{
    auto const* spell = sSpellMgr->GetSpellInfo(ForkSpell);
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::minutes(3);
    auto coolingDown = [&] {
        return player.GetSpellCooldownDelay(ForkSpell) > 0.0 || player.GetGlobalCooldownMgr().HasGlobalCooldown(spell);
    };
    while (coolingDown() && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(!coolingDown(), "The Ruining Fork's native cooldown did not expire");
}

void Tick(Map& map, Creature& captive, Creature& mama, std::initializer_list<LootPlayer*> players, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        for (auto* player : players)
        {
            player->Unit::Update(100);
            for (auto const entry : {Iyyokuk, Mama, Chen, Enemies[0], Enemies[1], Enemies[2]})
                if (auto* actor = PersonalActor(*player, entry))
                    actor->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        captive.Update(100);
        mama.Update(100);
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckHibernal()
{
    LoadHibernalData();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& offer = ChamberSpawn(map, 63055, 92031085);
    auto& receiver = ChamberSpawn(map, 62667, 237354);
    auto& amberGiver = ChamberSpawn(map, 62666, 237362);
    auto& captive = ChamberSpawn(map, Iyyokuk, 239414);
    auto& mama = ChamberSpawn(map, Mama, 239413);
    auto const* rockData = sObjectMgr->GetGOData(LandslideSpawn);
    Require(rockData, "Native Hibernal landslide spawn is missing");
    map.LoadGrid(rockData->posX, rockData->posY);
    auto* rock = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Landslide, LandslideSpawn));
    Require(rock && rock->GetGOInfo()->GetLockId() == 2056, "Native Hibernal landslide lock was lost");
    WaitForDoor(*rock);

    LootPlayer alliance(KeepSession(map, "Hibernal Alliance"), map, 3108501, offer.GetPosition());
    LootPlayer horde(KeepSession(map, "Hibernal Horde"), map, 3108502, offer.GetPosition());
    LootPlayer guest(KeepSession(map, "Hibernal observer"), map, 3108503, amberGiver.GetPosition());
    for (auto* player : {&alliance, &horde, &guest})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(90);
        player->SetMaxHealth(10000000);
        player->SetHealth(10000000);
    }
    auto const* prior = sQuestDataStore->GetQuestTemplate(Prerequisite);
    for (auto* player : {&alliance, &horde})
    {
        Require(!player->canSeeOrDetect(&offer, true), "Lya is visible before Bind the Glamour");
        Accept(*player, offer, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Unqualified player accepted the rescue");
        player->RewardQuest(prior, 0, &offer, false);
        Require(player->canSeeOrDetect(&offer, true), "Lya remained hidden after Bind the Glamour");
        Accept(*player, offer, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player->GetItemCount(Fork) == 1,
            "The original Lya variant did not accept the quest and provide the fork");
    }

    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = rock->GetGUID();
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = rock->GetGUID();
    Position const entry{290.0f, 4532.02f, 188.48f, 0.0f};
    Move(guest, entry);
    guest.GetSession()->HandleGameObjectUse(use);
    guest.GetSession()->HandleGameobjectReportUse(report);
    Advance(guest, 5000);
    Require(rock->GetGoState() == GO_STATE_READY, "An ineligible visitor opened the shared landslide");
    Move(alliance, entry);
    alliance.GetSession()->HandleGameObjectUse(use);
    Advance(alliance, 7000);
    Require(rock->GetGoState() == GO_STATE_ACTIVE && !alliance.GetQuestObjectiveData(QuestId, ForkCredit),
        "The genuine Incantation did not open the native lock or gave premature credit");
    rock->ResetDoorOrButton();
    WaitForDoor(*rock);
    Move(guest, amberGiver.GetPosition());
    Accept(guest, amberGiver, Parallel);
    Require(guest.GetQuestStatus(Parallel) == QUEST_STATUS_INCOMPLETE, "Blood of Ancients is unavailable without the fork quest");
    Move(guest, entry);
    guest.GetSession()->HandleGameobjectReportUse(report);
    Advance(guest, 7000);
    Require(rock->GetGoState() == GO_STATE_READY && guest.CastSpell(rock, 123270, false) == SPELL_FAILED_TOTEMS,
        "The parallel amber quest bypassed the native Incantation reagent");
    Move(horde, entry);
    horde.GetSession()->HandleGameobjectReportUse(report);
    Advance(horde, 7000);
    Require(rock->GetGoState() == GO_STATE_ACTIVE, "Native report use could not reopen the rock");

    for (auto* player : {&alliance, &horde, &guest})
        Move(*player, Chamber);
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 3000);
    Require(captive.HasAura(122945) && mama.HasAura(123220, captive.GetGUID()),
        "The original chamber lost the amber or Mama's grip");
    Require(alliance.CastSpell(&captive, ForkSpell, false) != SPELL_CAST_OK, "The scripted spell worked without a carried Ruining Fork");
    UseFork(alliance, mama);
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 500);
    Require(!alliance.GetQuestObjectiveData(QuestId, ForkCredit), "The Ruining Fork worked on a different target");
    for (auto* player : {&alliance, &horde})
    {
        UseFork(*player, captive);
        Tick(map, captive, mama, {&alliance, &horde, &guest}, 6000);
        Require(player->GetQuestObjectiveData(QuestId, ForkCredit) == 1 &&
            !player->GetQuestObjectiveData(QuestId, EscapeCredit), "The genuine fork hit did not start an independent rescue");
        Require(!player->canSeeOrDetect(&captive, true) && !player->canSeeOrDetect(&mama, true) && PersonalActor(*player, Iyyokuk) &&
            PersonalActor(*player, Mama), "Private chamber actors did not replace the owner's public pair");
    }
    Require(guest.canSeeOrDetect(&captive, true) && guest.canSeeOrDetect(&mama, true), "Another visitor lost the public chamber");
    auto* first = PersonalActor(alliance, Enemies[0]);
    Require(first && !horde.canSeeOrDetect(first), "An adjacent player can see another player's adjunct");
    uint32 foreignDamage = 1000000;
    first->AI()->DamageTaken(&horde, foreignDamage, DIRECT_DAMAGE);
    Require(!foreignDamage, "An unrelated player can kill someone else's adjunct");
    auto const firstGuid = first->GetGUID();
    Move(alliance, receiver.GetPosition());
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 500);
    Require(!map.GetCreature(firstGuid) && alliance.GetQuestObjectiveData(QuestId, ForkCredit) == 1,
        "Leaving the chamber lost the stored Fork milestone or retained hostile actors");
    auto* previous = PersonalActor(horde, Enemies[0]);
    Require(previous, "The Horde encounter disappeared when the Alliance player left");
    auto const previousGuid = previous->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(QuestId);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 500);
    Require(horde.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !map.GetCreature(previousGuid),
        "Abandoning left the previous accepted rescue active");
    Move(horde, offer.GetPosition());
    Accept(horde, offer, QuestId);
    Require(horde.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !horde.GetQuestObjectiveData(QuestId, ForkCredit),
        "Reaccepting restored stale progression");
    Move(horde, Chamber);
    Move(alliance, Chamber);
    WaitForFork(alliance);
    UseFork(alliance, captive);
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 6000);
    Require(PersonalActor(alliance, Enemies[0]) && alliance.GetQuestObjectiveData(QuestId, ForkCredit) == 1,
        "An unfinished rescue did not permit retry with the original carried fork");
    WaitForFork(horde);
    UseFork(horde, captive);
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 6000);
    Require(PersonalActor(horde, Enemies[0]) && horde.GetQuestObjectiveData(QuestId, ForkCredit) == 1,
        "The new Horde attempt could not start after abandonment");

    for (auto* player : {&alliance, &horde})
    {
        for (uint32 entryId : {Enemies[0], Enemies[1]})
        {
            auto* enemy = PersonalActor(*player, entryId);
            Require(enemy && enemy->IsAlive(), "The expected native adjunct is missing");
            player->DealDamage(enemy, 1000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            Require(enemy->isDead(false), "A strong native player hit did not kill the adjunct");
        }
        Tick(map, captive, mama, {&alliance, &horde, &guest}, 600);
        Require(!player->GetQuestObjectiveData(QuestId, EscapeCredit), "Two kills awarded the three-adjunct objective");
        auto* last = PersonalActor(*player, Enemies[2]);
        Require(last && last->IsAlive(), "The third adjunct is missing");
        if (player == &horde)
        {
            LootPet pet(*player, map);
            pet.SetLevel(player->getLevel());
            pet.SetEffectiveLevel(player->GetEffectiveLevel());
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player->SetMinion(&pet, true);
            pet.DealDamage(last, 1000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        else
            player->DealDamage(last, 1000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(last->isDead(false) && !player->GetQuestObjectiveData(QuestId, EscapeCredit),
            "The third real death failed to register or skipped Iyyokuk's escape");
    }

    for (uint32 elapsed = 0; elapsed < 48000 && horde.GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE; elapsed += 100)
        Tick(map, captive, mama, {&alliance, &horde, &guest}, 100);
    for (auto* player : {&alliance, &horde})
    {
        auto* free = PersonalActor(*player, Iyyokuk);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(QuestId, EscapeCredit) == 1 && free &&
            free->GetExactDist(EscapePoint) < 2.5f && PersonalActor(*player, Chen),
            "Iyyokuk did not arrive at the actual cave mouth and start the Chen reunion");
    }
    Tick(map, captive, mama, {&alliance, &horde, &guest}, 55000);
    for (auto* player : {&alliance, &horde})
    {
        Require(!PersonalActor(*player, Iyyokuk) && !PersonalActor(*player, Chen) && !PersonalActor(*player, Mama),
            "The private actors did not clean up after the genuine reunion");
        Move(*player, receiver.GetPosition());
        Reward(*player, receiver, QuestId);
        Require(player->GetQuestRewardStatus(QuestId), "Original Brewgarden Lya did not grant the native reward");
        std::cout << "PASS faction " << unsigned(player->getRace()) << " native acceptance, cave rescue and Brewgarden reward\n";
    }
    std::cout << "PASS isolated simultaneous owners, original lock and reagent, strong direct and pet kills, departure and carried-fork retry\n";
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckHibernal, false);
}
