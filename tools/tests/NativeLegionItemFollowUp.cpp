#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "ConditionMgr.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 MapId = 1220;
constexpr uint32 Stories = 39405, Verse = 126946, Priestess = 94856;
constexpr uint32 Maritime = 37654, FootLocker = 37659, CaptainLog = 122570;
constexpr uint32 EnchantingIntro = 39874, LastFew = 39875, HelpingHunters = 39876;
constexpr uint32 RingEnchant = 190869, Vellum = 38682, EnchantedVellum = 128540;

void LoadItemRoutes()
{
    GameTime::UpdateGameTimers();
    sWorld->*Access(CoinResetClock{}) = GameTime::GetGameTime() + DAY;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37654,37659,39405,39874,39875,39876,40794,42244)");
    LoadBarrensQuests(sql.c_str(), 8);
    for (uint32 id : {Maritime, FootLocker, Stories, EnchantingIntro, LastFew, HelpingHunters, 40794u, 42244u})
    {
        auto addons = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        if (addons)
            quest->LoadQuestTemplateAddon(addons->Fetch());
        if (id == Stories || id == LastFew)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(272689,272699,270486,376400,272511)"
        " OR (map=1220 AND id=94856)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(109419,115386,115402)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(37659,39874,39875,39876)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(37659,39874,39875,39876,40794,42244)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter "
        "WHERE quest IN(39405,40794,42244)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender SELECT * FROM legion_world.gameobject_questender WHERE quest=37659");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(37659,39405,39874,39875,39876,40794,42244)) "
        "OR (SourceTypeOrReferenceId=1 AND SourceGroup=94856 AND SourceEntry=126946)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
        "WHERE entryorguid IN(93530,-272689) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry=94856 AND Item=126946");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSkillLineAbilityMap();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    Require(LootTemplates_Creature.HaveLootFor(Priestess), "Priestess verse loot did not load");
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660299000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {MapId, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& ItemActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original item route actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor, "Original item route actor failed to load");
    return *actor;
}

GameObject& ItemObject(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original item route object placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(object && object->isSpawned(), "Original item route object failed to load");
    return *object;
}

void PrepareQuestVisitor(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
}

bool LootVerse(LootPlayer& player, Creature& enemy)
{
    Move(player, enemy.GetPosition());
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    enemy.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == Verse; });
    bool const available = slot != response.Items.end();
    if (available)
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(enemy.loot.GetGUID(), slot->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = enemy.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    player.RemoveLoot(enemy.GetGUID());
    return available;
}

void CheckStories(Map& map, uint8 race, uint64 startSpawn, uint64 guid)
{
    auto& scroll = ItemObject(map, 251571, startSpawn);
    LootPlayer reader(KeepSession(map, "Stormheim reader"), map, guid, scroll.GetPosition());
    LootPlayer guest(KeepSession(map, "Stormheim bystander"), map, guid + 1, scroll.GetPosition());
    PrepareQuestVisitor(reader, race);
    PrepareQuestVisitor(guest, race);
    Require(scroll.hasQuest(Stories), "The original Ashilvara scroll does not offer Stories of Battle");
    Accept(reader, scroll, Stories);
    Require(reader.IsActiveQuest(Stories) && reader.GetItemCount(Verse) == 1, "The original scroll must supply verse one exactly once");
    Accept(reader, scroll, Stories);
    Require(reader.GetItemCount(Verse) == 1, "The same accepted scroll duplicated the first verse");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = reader.FindQuestSlot(Stories);
    reader.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!reader.IsActiveQuest(Stories) && !reader.HasItemCount(Verse), "Abandoning the quest did not clear its starter verse");
    Accept(reader, scroll, Stories);
    Require(reader.IsActiveQuest(Stories) && reader.GetItemCount(Verse) == 1, "The original scroll did not restore one verse after abandonment");
    Reward(reader, reader, Stories);
    Require(!reader.GetQuestRewardStatus(Stories), "One verse must not reward Stories of Battle");

    unsigned collectedByPlayer = 0, collectedByPet = 0;
    for (uint64 spawn : {293457,293517,293372,293380,293385,293433,293435,293436,293456,293463,293485,293489,293492,293512,293587,293589})
    {
        if (reader.GetItemCount(Verse) >= 8)
            break;
        auto& priestess = ItemActor(map, Priestess, spawn);
        if (!priestess.IsAlive())
        {
            priestess.RemoveCorpse(false);
            priestess.Respawn(false);
        }
        Move(guest, priestess.GetPosition());
        priestess.LowerPlayerDamageReq(priestess.GetHealth());
        guest.Kill(&priestess, false);
        Require(!LootVerse(guest, priestess) && !guest.HasItemCount(Verse), "A player without the quest received a Priestess verse");
        priestess.RemoveCorpse(false);
        priestess.Respawn(false);

        Move(reader, priestess.GetPosition());
        priestess.LowerPlayerDamageReq(priestess.GetHealth());
        bool const petFinisher = collectedByPlayer > collectedByPet;
        if (petFinisher)
        {
            LootPet pet(reader, map);
            pet.*Access(CoinPetOwner{}) = true;
            pet.Kill(&priestess, false);
        }
        else
            reader.Kill(&priestess, false);
        Require(priestess.getDeathState() == CORPSE, "The original Priestess did not leave her ordinary corpse");
        uint32 const before = reader.GetItemCount(Verse);
        if (LootVerse(reader, priestess))
        {
            Require(reader.GetItemCount(Verse) == before + 1, "An original corpse must store one verse even after a repeated slot request");
            ++(petFinisher ? collectedByPet : collectedByPlayer);
        }
    }
    Require(collectedByPlayer && collectedByPet && reader.GetItemCount(Verse) == 8 && reader.GetQuestStatus(Stories) == QUEST_STATUS_COMPLETE,
        "Stories of Battle must complete at eight carried verses from player and pet kills");
    Reward(reader, reader, Stories);
    Require(reader.GetQuestRewardStatus(Stories) && !reader.HasItemCount(Verse), "The ordinary self turn-in must consume eight verses");
    std::cout << "PASS 39405 race=" << unsigned(race) << " original scroll, seven corpse verses, player and pet, bystander and duplicate denial, self turn-in\n";
}

void CheckCaptainLog(Map& map, uint8 race, uint32 quest, uint32 receiver, uint64 receiverSpawn, uint64 guid)
{
    auto& looper = ItemActor(map, 106881, 270486);
    LootPlayer player(KeepSession(map, "Captain's log carrier"), map, guid, looper.GetPosition());
    PrepareQuestVisitor(player, race);
    Accept(player, looper, FootLocker);
    Require(!player.IsActiveQuest(FootLocker), "The Foot Locker admitted a player before Maritime Law");
    player.SetRewardedQuest(Maritime);
    Accept(player, looper, FootLocker);
    Require(player.IsActiveQuest(FootLocker), "Looper Allen's original quest did not accept");
    auto& locker = ItemObject(map, 239328, 109419);
    Move(player, locker.GetPosition());
    Reward(player, locker, FootLocker);
    Require(player.GetQuestRewardStatus(FootLocker), "The original Locker did not reward its discovery quest");

    uint32 const other = quest == 40794 ? 42244 : 40794;
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(other), false), "The opposite faction's Captain's Log offer remains actionable");
    Accept(player, locker, other);
    Require(!player.IsActiveQuest(other) && !player.HasItemCount(CaptainLog), "The opposite faction's quest issued the log");
    Accept(player, locker, quest);
    Require(player.IsActiveQuest(quest) && player.GetItemCount(CaptainLog) == 1, "The original Locker did not issue the Captain's Log");
    Accept(player, locker, quest);
    Require(player.GetItemCount(CaptainLog) == 1, "A repeated acceptance duplicated the Captain's Log");
    auto& endpoint = ItemActor(map, receiver, receiverSpawn);
    Require(endpoint.hasInvolvedQuest(quest), "The original faction receiver lost its quest relation");
    Move(player, endpoint.GetPosition());
    Reward(player, endpoint, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(CaptainLog), "The original Dalaran turn-in did not take the log");
    std::cout << "PASS " << quest << " Looper Allen prerequisite, original Locker, faction admission, one Captain's Log and faction receiver\n";
}

void CheckEnchanting(Map& map)
{
    auto& nalthanis = ItemActor(map, 93531, 272699);
    auto& ildine = ItemActor(map, 93530, 272689);
    LootPlayer enchanter(KeepSession(map, "Dalaran enchanter"), map, 3987501, nalthanis.GetPosition());
    PrepareQuestVisitor(enchanter, RACE_HUMAN);
    Accept(enchanter, nalthanis, EnchantingIntro);
    Require(!enchanter.IsActiveQuest(EnchantingIntro), "The original enchanting intro admitted an untrained player");
    enchanter.SetSkill(SKILL_ENCHANTING, 1, 1, 75);
    Move(enchanter, ildine.GetPosition());
    Accept(enchanter, ildine, LastFew);
    Require(!enchanter.IsActiveQuest(LastFew) && !enchanter.HasSpell(RingEnchant), "Ildine taught the formula before the introductory handoff");
    Move(enchanter, nalthanis.GetPosition());
    Accept(enchanter, nalthanis, EnchantingIntro);
    Require(enchanter.IsActiveQuest(EnchantingIntro), "The original enchanting intro rejected a trained enchanter");
    Move(enchanter, ildine.GetPosition());
    Reward(enchanter, ildine, EnchantingIntro);
    Tick(enchanter, 500);
    Require(enchanter.GetQuestRewardStatus(EnchantingIntro) && enchanter.HasSpell(195096) && !enchanter.HasSpell(RingEnchant),
        "The original introduction must unlock Legion Enchanting while leaving the ring lesson to The Last Few");
    Accept(enchanter, ildine, LastFew);
    Tick(enchanter, 500);
    Require(enchanter.IsActiveQuest(LastFew) && enchanter.HasSpell(RingEnchant), "Ildine's original acceptance did not teach the Rank 1 ring formula");
    auto const* recipe = sSpellMgr->GetSpellInfo(RingEnchant);
    Require(recipe && enchanter.AddItem(6218, 1) && enchanter.AddItem(124440, 30) && enchanter.AddItem(Vellum, 2),
        "The original ring recipe and ordinary trade materials must exist");
    for (uint32 made = 0; made < 2; ++made)
    {
        SpellCastTargets targets;
        targets.SetItemTarget(enchanter.GetItemByEntry(Vellum));
        auto result = enchanter.CastSpell(targets, recipe, nullptr, TRIGGERED_NONE);
        Tick(enchanter, recipe->CalcCastTime(&enchanter) + 600);
        Require(result == SPELL_CAST_OK && enchanter.GetItemCount(EnchantedVellum) == made + 1,
            Trinity::StringFormat("Original ring enchant failed: cast=%u vellum=%u resulting stack=%u", unsigned(result),
                enchanter.GetItemCount(Vellum), enchanter.GetItemCount(EnchantedVellum)).c_str());
        if (!made)
        {
            Reward(enchanter, ildine, LastFew);
            Require(!enchanter.GetQuestRewardStatus(LastFew), "A single original enchanted vellum rewarded the quest");
        }
    }
    Require(!enchanter.HasItemCount(Vellum) && !enchanter.HasItemCount(124440), "The two spells must consume both vellums and the original reagents");
    Reward(enchanter, ildine, LastFew);
    Require(enchanter.GetQuestRewardStatus(LastFew) && !enchanter.HasItemCount(EnchantedVellum), "Ildine must take both crafted vellums");
    Accept(enchanter, ildine, HelpingHunters);
    Require(enchanter.IsActiveQuest(HelpingHunters) && enchanter.GetItemCount(137186) == 1, "The native follow-up must issue the delivery crate");
    std::cout << "PASS 39875 real skill admission and 39874 reward, Ildine teaches Rank 1, two native enchants, real reward and 39876 crate\n";
}

void CheckLegionItemFollowUp()
{
    LoadItemRoutes();
    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    CheckStories(map, RACE_HUMAN, 115386, 3940501);
    CheckStories(map, RACE_ORC, 115402, 3940503);
    CheckCaptainLog(map, RACE_HUMAN, 40794, 106930, 376400, 4079401);
    CheckCaptainLog(map, RACE_ORC, 42244, 106951, 272511, 4224401);
    CheckEnchanting(map);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLegionItemFollowUp, false); }
