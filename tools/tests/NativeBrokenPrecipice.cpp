#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "BrokenPrecipice.h"
#include "DynamicTree.h"
#include "GameObjectModel.h"
#include "GameObjectPackets.h"
#include "GossipData.h"
#include "Mail.h"
#include "NPCPackets.h"

void AddSC_wod_nagrand();

namespace
{
namespace Precipice = BrokenPrecipice;
constexpr uint32 Preservation = 35970;
constexpr uint32 Onslaught = 35972;
constexpr uint32 Dizzy = 37511;
constexpr uint32 BrokyoQuest = 35973;
constexpr uint32 Brokyo = 83655;
constexpr uint32 Possession = 83750;
constexpr uint32 Ring = 114121;
Position const Trail{3995.0f, 7060.0f, 66.686f, 3.14f};

void LoadPrecipice(std::string const& migration, std::string const& brokyo, std::string const& nixxie)
{
    auto const questIds = std::string("(35945,35970,35972,35973,35985,36117,37511,37516,37517,37671)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowWorldTable(table, "ID IN" + questIds);
    ShadowWorldTable("quest_objectives", "QuestID IN" + questIds);
    ShadowWorldTable("quest_visual_effect", "ID IN (SELECT ID FROM quest_objectives)");
    ShadowWorldTable("creature", "(map=1116 AND id IN(76508,83570,83641,83655,83686,83695,83734,83750)) OR (map IN(1330,1331) AND id=88892)");
    ShadowWorldTable("creature_template", "entry IN(299,76508,83570,83641,83655,83686,83695,83734,83750,88892)");
    ShadowWorldTable("creature_template_addon", "entry IN(76508,83570,83641,83655,83686,83695,83734,83750,88892)");
    ShadowWorldTable("creature_queststarter", "quest IN" + questIds);
    ShadowWorldTable("creature_questender", "quest IN" + questIds);
    ShadowWorldTable("gameobject", "map=1116 AND id IN(232568,233510,233516,233554)");
    ShadowWorldTable("gameobject_template", "entry IN(232568,233510,233516,233554)");
    ShadowWorldTable("gameobject_loot_template", "Entry IN(54522,54525,54540)");
    ShadowWorldTable("creature_loot_template", "Entry IN(83570,83641,83655)");
    ShadowWorldTable("mail_loot_template", "Entry=407");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=13 AND SourceEntry=167545) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN" + questIds + ")");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    if (!brokyo.empty())
    {
        ApplyMigration(brokyo);
        ApplyMigration(brokyo);
    }
    if (!nixxie.empty())
    {
        ApplyMigration(nixxie);
        ApplyMigration(nixxie);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadGameObjectTemplate();
    if (!migration.empty())
    {
        sConditionMgr->LoadConditions();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_wod_nagrand();
        sScriptMgr->SwapScriptContext(true);
    }
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25310671);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25310674);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 3, "The original chest loot tables did not load");
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Brokyo's native loot table did not load");
    if (!nixxie.empty())
        Require((LootTemplates_Mail.*Access(LoadLootTableTag{}))() == 1, "Nixxie's original mail attachment did not load");
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Precipice::MapId, {}}, {1330, {}}, {1331, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Precipice::MapId, {}}, {1330, {}}, {1331, {}}});
}

void MovePrecipice(LootPlayer& player, Position const& location)
{
    auto* map = player.GetMap();
    map->LoadGrid(location.GetPositionX(), location.GetPositionY());
    map->PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void ClickPrecipice(LootPlayer& player, GameObject const& object)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void ApproachGlider(LootPlayer& player, GameObject const& glider)
{
    unsigned int reachable = 0;
    for (float distance : {1.5f, 2.5f, 3.5f, 4.5f})
        for (unsigned int direction = 0; direction < 12; ++direction)
        {
            float const angle = float(direction) * float(M_PI) / 6.f;
            float const x = glider.GetPositionX() + std::cos(angle) * distance;
            float const y = glider.GetPositionY() + std::sin(angle) * distance;
            float const z = player.GetHeight(x, y, glider.GetPositionZ() + 1.f);
            if (std::abs(z - glider.GetPositionZ()) > 7.f)
                continue;
            MovePrecipice(player, {x, y, z, angle + float(M_PI)});
            if (!glider.IsWithinDistInMap(&player, glider.GetInteractionDistance()))
                continue;
            ++reachable;
            DynamicTreeCallback collision;
            collision.filter = [&glider](GameObject const* obstacle) { return obstacle != &glider; };
            auto const contact = glider.GetHitSpherePointFor(player.GetPosition());
            if (player.GetMap()->isInLineOfSight(x, y, z + 2.0f, contact.GetPositionX(), contact.GetPositionY(),
                contact.GetPositionZ() + 2.0f, player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &collision, &player))
                return;
        }
    throw std::runtime_error("No reachable terrain at the glider with line of sight; in range=" + std::to_string(reachable));
}

void AcceptPrecipice(LootPlayer& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void RewardPrecipice(LootPlayer& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void RewardPrevious(LootPlayer& player, Creature& giver, uint32 quest)
{
    auto const* intro = sQuestDataStore->GetQuestTemplate(quest);
    player.AddQuest(intro, &giver);
    player.SetQuestStatus(quest, QUEST_STATUS_COMPLETE);
    RewardPrecipice(player, giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The matching faction introduction did not turn in at Greblin");
}

void LootPrecipiceChest(LootPlayer& player, GameObject& source, uint32 item)
{
    source.Update(5000);
    Require(source.ActivateToQuest(&player), "A native chest did not activate for the preservation quest");
    Require(player.CastSpell(&source, 6477, false) == SPELL_CAST_OK, "The ordinary chest opening cast failed");
    for (uint32 tick = 0; tick < 40 && player.GetLootGUID() != source.GetGUID(); ++tick)
        Advance(player, 100);
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(player.GetLootGUID() == source.GetGUID() && loot, "The original opening spell did not reach chest loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == item && response.Items.front().Quantity == 1,
        "A native chest offered the wrong quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(item) == 1, "The ordinary loot packet failed to store the relic");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

Creature& PlacedEnemy(LootPlayer& player, uint64 spawn, uint32 entry)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "Missing original enemy placement");
    MovePrecipice(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* creature = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(Precipice::MapId, entry, spawn));
    Require(creature && creature->IsAlive(), "Original enemy did not load");
    return *creature;
}

void KillPrecipice(LootPlayer& owner, Unit& killer, Creature& enemy)
{
    enemy.LowerPlayerDamageReq(uint32(enemy.GetMaxHealth()));
    enemy.SetLootRecipient(&owner);
    killer.Kill(&enemy, false);
    Require(enemy.isDead(false), "Native killing blow did not reach death");
    Advance(owner, 100);
}

void ClickPossession(LootPlayer& player, Creature const& possession)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = possession.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckBrokyo(LootPlayer& player, LootPlayer& bystander, Creature& greblin)
{
    AcceptPrecipice(player, greblin, Onslaught);
    for (auto const& [entry, spawns] : std::array<std::pair<uint32, std::array<uint64, 3>>, 2>{{
        {83570, {322296, 322299, 322300}}, {83641, {322341, 322342, 322354}}}})
        for (auto spawn : spawns)
        {
            Creature& enemy = PlacedEnemy(player, spawn, entry);
            KillPrecipice(player, player, enemy);
        }
    Require(player.GetQuestStatus(Onslaught) == QUEST_STATUS_COMPLETE, "The original 3+3 enemies did not complete Ogre Onslaught");
    MovePrecipice(player, Trail);
    RewardPrecipice(player, greblin, Onslaught);
    Require(player.GetQuestRewardStatus(Onslaught) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Dizzy), false),
        "Returning both branches did not unlock Dizzy Sparkshift");
    AcceptPrecipice(player, greblin, Dizzy);
    Creature& dizzy = PlacedEnemy(player, 322408, 76508);
    RewardPrecipice(player, dizzy, Dizzy);
    AcceptPrecipice(player, dizzy, BrokyoQuest);
    Require(player.GetQuestStatus(BrokyoQuest) == QUEST_STATUS_INCOMPLETE, "Dizzy did not offer Brokyo Beatdown");

    Creature& head = PlacedEnemy(player, 322399, Possession);
    Position const headPosition = head.GetPosition();
    MovePrecipice(bystander, headPosition);
    Creature& boss = PlacedEnemy(player, 322405, Brokyo);
    Position const throne = boss.GetPosition();
    ClickPossession(player, head);
    Require(!player.GetQuestObjectiveData(BrokyoQuest, Possession), "A distant player could provoke Brokyo");
    ClickPossession(bystander, head);
    Require(boss.GetExactDist(&throne) < 1.0f && !boss.isInCombat(), "An ineligible player started the fight");
    MovePrecipice(player, headPosition);

    for (unsigned attempt = 0; attempt < 16 && !player.HasItemCount(Ring); ++attempt)
    {
        ClickPossession(player, head);
        Advance(player, 100);
        Require(player.GetQuestObjectiveData(BrokyoQuest, Possession) == 1, "The original possession did not cast provocation credit");
        ClickPossession(player, head);
        for (unsigned tick = 0; tick < 60 && !boss.getVictim(); ++tick)
        {
            boss.Update(100);
            player.GetMap()->MoveAllCreaturesInMoveList();
        }
        if (boss.getVictim() != &player || boss.GetExactDist(&headPosition) >= 2.0f)
            throw std::runtime_error("Brokyo did not land and engage at attempt " + std::to_string(attempt + 1) +
                ", distance from possession " + std::to_string(boss.GetExactDist(&headPosition)) +
                ", victim " + std::to_string(boss.getVictim() ? boss.getVictim()->GetGUIDLow() : 0));

        LootPet pet(player, *player.GetMap());
        KillPrecipice(player, pet, boss);
        player.SendLoot(boss.GetGUID(), LOOT_CORPSE);
        Loot* loot = boss.IsPersonal() ? player.GetPersonalLoot(boss.GetGUID()) : &boss.loot;
        if (loot && player.GetLootGUID() == boss.GetGUID())
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
            for (auto const& item : response.Items)
                if (item.Loot.ItemID == Ring)
                {
                    WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
                    request.Loot.push_back({loot->GetGUID(), item.LootListID});
                    player.GetSession()->HandleAutostoreLootItemOpcode(request);
                    break;
                }
            WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
            release.Unit = boss.GetGUID();
            player.GetSession()->HandleLootRelease(release);
        }
        if (!player.HasItemCount(Ring))
        {
            boss.RemoveCorpse(false);
            player.GetMap()->MoveAllCreaturesInMoveList();
            boss.Respawn(false, 0);
            Require(boss.IsAlive(), "The original Brokyo did not respawn for the next loot roll");
            for (unsigned tick = 0; tick < 50; ++tick)
            {
                boss.Update(100);
                player.GetMap()->MoveAllCreaturesInMoveList();
            }
        }
    }
    Require(player.GetQuestStatus(BrokyoQuest) == QUEST_STATUS_COMPLETE, "Native Brokyo loot did not finish the ring objective");
    MovePrecipice(player, dizzy.GetPosition());
    RewardPrecipice(player, dizzy, BrokyoQuest);
    Require(player.GetQuestRewardStatus(BrokyoQuest) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(37517), false) &&
        !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(37516), false), "Dizzy offered the wrong faction return");
}

void CheckNixxieMail()
{
    constexpr uint32 Nixxie = 88892;
    for (auto const& [mapId, race, spawn, quest, otherQuest] : std::array<std::tuple<uint32, uint8, uint64, uint32, uint32>, 2>{{
        {1330, RACE_ORC, 347803, 37516, 37517}, {1331, RACE_HUMAN, 261120, 37517, 37516}}})
    {
        auto const* placement = sObjectMgr->GetCreatureData(spawn);
        Require(placement && placement->id == Nixxie && placement->mapid == mapId, "The faction garrison is missing Nixxie");
        Position const gate{placement->posX, placement->posY, placement->posZ, placement->orientation};
        Map map(mapId, 300, 0, DIFFICULTY_NORMAL);
        map.LoadGrid(gate.GetPositionX(), gate.GetPositionY());
        uint64 const guid = 9000000 + quest + uint64(GetCurrentProcessId()) * 100000;
        LootPlayer player(KeepSession(map, "Nixxie reward"), map, guid, gate);
        PrepareVisitor(player, race);
        player.SetLevel(105);
        MovePrecipice(player, gate);
        auto* nixxie = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(mapId, Nixxie, spawn));
        Require(nixxie, "The original garrison quest recipient did not load");
        auto const* offer = sQuestDataStore->GetQuestTemplate(quest);
        Require(offer && !player.CanTakeQuest(offer, false), "News for Nixxie opened before Brokyo's reward");
        player.SetRewardedQuest(BrokyoQuest);
        Require(player.CanTakeQuest(offer, false) && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(otherQuest), false),
            "The garrison reward did not preserve faction and quest gates");
        player.AddQuestAndCheckCompletion(offer, &player);
        auto const before = GameTime::GetGameTime();
        RewardPrecipice(player, *nixxie, quest);
        RewardPrecipice(player, *nixxie, quest);
        Require(player.GetQuestRewardStatus(quest), "The original Nixxie did not reward the faction return");

        auto findMail = [guid]
        {
            return CharacterDatabase.PQuery("SELECT m.id,m.sender,m.deliver_time,m.subject,i.itemEntry"
                " FROM mail m JOIN mail_items mi ON mi.mail_id=m.id JOIN item_instance i ON i.guid=mi.item_guid"
                " WHERE m.mailTemplateId=407 AND m.receiver=" UI64FMTD, guid);
        };
        auto mail = findMail();
        for (unsigned attempt = 0; !mail && attempt < 30; ++attempt)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            mail = findMail();
        }
        Require(mail && mail->GetRowCount() == 1, "The garrison reward did not produce exactly one delayed mail with an attachment");
        auto const* row = mail->Fetch();
        Require(row[1].GetUInt64() == Nixxie && row[2].GetUInt64() == uint64(before + 7200) &&
            row[3].GetString() == "Payroll Adjustment" && row[4].GetUInt32() == 119128,
            "The delayed mail did not retain the expected sender, time, subject and dividend item");
    }
}

void CheckPrecipice()
{
    auto const migration = sConfigMgr->GetStringDefault("BrokenPrecipice.Migration", "");
    auto const brokyo = sConfigMgr->GetStringDefault("BrokenPrecipice.Brokyo", "");
    auto const nixxie = sConfigMgr->GetStringDefault("BrokenPrecipice.Nixxie", "");
    LoadPrecipice(migration, brokyo, nixxie);
    Map map(Precipice::MapId, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(Trail.GetPositionX(), Trail.GetPositionY());
    LootPlayer alliance(KeepSession(map, "Broken Precipice Alliance"), map, 35945, Trail);
    LootPlayer horde(KeepSession(map, "Broken Precipice Horde"), map, 35946, Trail);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    for (auto* player : {&alliance, &horde})
    {
        player->SetLevel(105);
        MovePrecipice(*player, Trail);
    }

    auto* hanging = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Precipice::MapId, Precipice::HangingGreblin, Precipice::HangingSpawn));
    auto* rescued = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Precipice::MapId, Precipice::RescuedGreblin, Precipice::RescuedSpawn));
    auto* glider = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Precipice::MapId, Precipice::Glider, Precipice::GliderSpawn));
    Require(hanging && glider, "The original hanged Greblin and glider did not load");
    glider->Update(5000);
    RewardPrevious(alliance, *hanging, 35985);
    RewardPrevious(horde, *hanging, 36117);
    AcceptPrecipice(alliance, *hanging, Precipice::Rescue);
    AcceptPrecipice(horde, *hanging, Precipice::Rescue);
    Require(alliance.GetQuestStatus(Precipice::Rescue) == QUEST_STATUS_INCOMPLETE &&
        horde.GetQuestStatus(Precipice::Rescue) == QUEST_STATUS_INCOMPLETE, "Alliance or Horde could not accept Greblin's follow-up");

    if (migration.empty())
    {
        ClickPrecipice(alliance, *glider);
        Advance(alliance, 1000);
        Require(!rescued && !glider->ActivateToQuest(&alliance) &&
            !WorldDatabase.Query("SELECT 1 FROM gameobject WHERE id IN (233510,233516,233554) LIMIT 1") &&
            !alliance.GetQuestObjectiveData(Precipice::Rescue, Precipice::HangingGreblin),
            "The original missing rescue and receiver did not reproduce");
        std::cout << "BASELINE original glider has no active use and there is no ground receiver or preservation chest\n";
        return;
    }

    Require(rescued && alliance.canSeeOrDetect(hanging) && !alliance.canSeeOrDetect(rescued) &&
        glider->ActivateToQuest(&alliance), "The ground receiver or glider was exposed at the wrong stage");
    ApproachGlider(alliance, *glider);
    ClickPrecipice(alliance, *glider);
    Advance(alliance, 100);
    Creature* fall = Owned(alliance, Precipice::FallingGreblin);
    Require(fall, "The original glider did not publish the native fall");
    Require(fall->HasQuestObjectScope() && alliance.canSeeOrDetect(fall) && !horde.canSeeOrDetect(fall) &&
        !alliance.GetQuestObjectiveData(Precipice::Rescue, Precipice::HangingGreblin),
        "The original glider did not start a private native fall with the quest still pending");
    ClickPrecipice(alliance, *glider);
    Advance(alliance, 100);
    Require(Owned(alliance, Precipice::FallingGreblin) == fall &&
        alliance.GetSummonList(Precipice::FallingGreblin)->size() == 1, "Repeated glider use produced a second actor");
    for (uint32 tick = 0; tick < 70 && alliance.GetQuestStatus(Precipice::Rescue) == QUEST_STATUS_INCOMPLETE; ++tick)
    {
        fall->Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    if (alliance.GetQuestObjectiveData(Precipice::Rescue, Precipice::HangingGreblin) != 1)
        throw std::runtime_error("The native landing did not award Greblin credit at " +
            std::to_string(fall->GetPositionX()) + ", " + std::to_string(fall->GetPositionY()) + ", " +
            std::to_string(fall->GetPositionZ()));
    Require(alliance.GetQuestStatus(Precipice::Rescue) == QUEST_STATUS_COMPLETE, "Greblin credit did not complete the rescue quest");
    Require(alliance.canSeeOrDetect(rescued) && !alliance.canSeeOrDetect(hanging) && !glider->ActivateToQuest(&alliance) &&
        horde.GetQuestStatus(Precipice::Rescue) == QUEST_STATUS_INCOMPLETE && horde.canSeeOrDetect(hanging),
        "The native landing did not switch only the owner's Greblin and glider interaction");

    MovePrecipice(alliance, Trail);
    RewardPrecipice(alliance, *rescued, Precipice::Rescue);
    Require(alliance.GetQuestRewardStatus(Precipice::Rescue) &&
        alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Preservation), false) &&
        alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Onslaught), false) &&
        !alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Dizzy), false),
        "The rescue must open both branch quests and keep Dizzy locked");
    AcceptPrecipice(alliance, *rescued, Preservation);
    Advance(alliance, 2500); // The walk to the first chest outlasts the native rescue phase cast.

    for (auto const& [guid, entry, item] : std::array<std::tuple<uint64, uint32, uint32>, 3>{{
        {25310671, 233510, 113594}, {25310672, 233554, 113615}, {25310673, 233516, 113603}}})
    {
        auto const* placement = sObjectMgr->GetGOData(guid);
        Require(placement && placement->id == entry && placement->areaId == 7303, "A relic's terrain placement is missing");
        MovePrecipice(alliance, {placement->posX, placement->posY, placement->posZ, 0.f});
        auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Precipice::MapId, entry, guid));
        Require(chest && !chest->ActivateToQuest(&horde), "A relic was not published or was active for an ineligible player");
        LootPrecipiceChest(alliance, *chest, item);
    }
    Require(alliance.GetQuestStatus(Preservation) == QUEST_STATUS_COMPLETE, "The three distinct relics did not complete Preservation Capitalization");
    MovePrecipice(alliance, Trail);
    RewardPrecipice(alliance, *rescued, Preservation);
    Require(alliance.GetQuestRewardStatus(Preservation) &&
        !alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Dizzy), false), "One branch alone unlocked the next campaign quest");
    if (!brokyo.empty())
        CheckBrokyo(alliance, horde, *rescued);
    if (!nixxie.empty())
        CheckNixxieMail();
    std::cout << "PASS native Broken Precipice acceptance for both factions, landing, personal actor, three native relics and branch prerequisites";
    if (!brokyo.empty())
        std::cout << ", native Brokyo fight, pet kill, ring loot and matching Alliance return";
    if (!nixxie.empty())
        std::cout << ", both faction Nixxie hand-ins and one delayed dividend per player";
    std::cout << '\n';
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPrecipice, false); }
