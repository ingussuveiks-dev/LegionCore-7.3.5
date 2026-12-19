#define LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "NativeVashjirRescueSupplies.cpp"
#undef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "GameObjectPackets.h"
#include "GroupMgr.h"
#include "QuestObjectScope.h"

void AddSC_SmartScripts();
void AddSC_vashjir_ickthys();

namespace
{
constexpr uint32 ShroomsQuest = 26096;
constexpr uint32 ConfinementQuest = 26072;
constexpr uint32 LureQuest = 26111;
constexpr uint32 Mushroom = 56810;
constexpr uint32 TotemItem = 56801;
constexpr uint32 TotemSpell = 78365;
constexpr uint32 TotemActor = 42054;
constexpr uint32 CaptureCredit = 42027;
constexpr uint32 Brain = 56822;
constexpr uint32 Ickthys = 41648;
constexpr uint32 LuringTotem = 203456;
constexpr uint64 LuringTotemSpawn = 240194;

void LoadScaldingChasm(char const* confinementMigration, char const* lureMigration)
{
    std::string const quests = "(26072,26096,26111,26130,26132,26133)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(158946,158990,162857,158992,162595,158991,159148,159149) OR guid BETWEEN 162840 AND 162853 OR (map=0 AND zoneId=5145 AND areaId=5103 AND id IN(41644,42051))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN(203453,203456)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(41600,41639,41644,41648,42051,42054,42128,42145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(41644,41648,42051,42054)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41644,41648,42051)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=203453");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=41648");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry IN(78523,78605)) OR (SourceTypeOrReferenceId=17 AND SourceEntry=78365)");
    if (confinementMigration || lureMigration)
    {
        for (auto const* table : {"creature", "gameobject", "creature_template", "gameobject_template", "creature_template_addon",
            "quest_template_addon", "creature_loot_template", "smart_scripts", "conditions", "creature_text"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "A Scalding Chasm migration must use connection-local tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
        if (confinementMigration)
            ApplyRescueMigration(confinementMigration);
        if (lureMigration)
        {
            ApplyRescueMigration(lureMigration);
            ApplyRescueMigration(std::getenv("LEGION_VASHJIR_FIENDS_MIGRATION"));
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    auto* confinement = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(ConfinementQuest));
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=26072");
    Require(provided && confinement->SourceItemId == TotemItem, "The confinement quest's native source item is absent");
    confinement->SourceItemIdCount = provided->Fetch()[0].GetUInt32();

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    loaded.clear();
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(203453), "The native Scalding Shroom loot table is absent");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (lureMigration)
        AddSC_vashjir_ickthys();
    sScriptMgr->SwapScriptContext(true);
}

Creature* DropConfinementTotem(LootPlayer& player, Creature& target)
{
    auto* item = player.GetItemByEntry(TotemItem);
    Require(item && item->IsInWorld(), "The real Erunak quest item was not in the backpack");
    Position position = target.GetPosition();
    position.m_positionZ += 2.f;
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.RemoveSpellCooldown(TotemSpell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(TotemSpell));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = TotemSpell;
    auto const* nativeSpell = sSpellMgr->GetSpellInfo(TotemSpell);
    std::cout << "POINT confinement cast area=" << player.GetAreaId() << " combat=" << player.isInCombat()
        << " usable in combat=" << nativeSpell->CanBeUsedInCombat() << " cast time=" << nativeSpell->CalcCastTime()
        << " misc=" << nativeSpell->GetEffect(EFFECT_0)->MiscValue << '/' << nativeSpell->GetEffect(EFFECT_0)->MiscValueB
        << " item in use=" << item->IsInUse() << " required group=" << nativeSpell->CastingReq.RequiredAreasID << '\n';
    std::cout << "POINT confinement native allowed areas";
    for (auto area : sDB2Manager.GetAreasForGroup(nativeSpell->CastingReq.RequiredAreasID))
        std::cout << ' ' << area;
    std::cout << '\n';
    player.GetSession()->HandleUseItemOpcode(use);
    std::cout << "POINT confinement casting=" << bool(player.GetCurrentSpell(CURRENT_GENERIC_SPELL)) << '\n';
    Advance(player, 4500);
    std::list<Creature*> actualTotems;
    player.GetCreatureListWithEntryInGrid(actualTotems, TotemActor, 35.f);
    std::cout << "POINT confinement owned=" << player.GetSummonList(TotemActor)->size() << " nearby=" << actualTotems.size() << '\n';
    Creature* closest = nullptr;
    for (auto const& guid : *player.GetSummonList(TotemActor))
        if (auto* totem = player.GetMap()->GetCreature(guid); totem && totem->IsAlive())
        {
            auto const* summon = totem->ToTempSummon();
            auto const scope = totem->GetQuestObjectScope().lock();
            std::cout << "POINT confinement totem " << totem->GetGUID().ToString() << " distance=" << totem->GetExactDist(&target)
                << " aura=" << totem->HasAura(78368) << " spell=" << totem->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL)
                << " summoned by caller=" << (summon && summon->GetSummoner() == &player)
                << " scope=" << bool(scope) << " receipt match=" << (scope && scope->CancellationReceipt() == player.GetQuestCancellationReceipt(ConfinementQuest))
                << " phase=" << totem->InSamePhase(&target) << " range=" << totem->IsWithinDistInMap(&target, 15.f) << '\n';
            if (!closest || totem->GetExactDist(&target) < closest->GetExactDist(&target))
                closest = totem;
        }
    return closest && closest->GetExactDist(&target) < 15.f ? closest : nullptr;
}

void KillDefiler(LootPlayer& player, Unit& killer, Creature& target)
{
    Move(player, target.GetPosition());
    double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1.0;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A defiler had invalid native scaling");
    killer.DealDamage(&target, uint32(damage));
    player.Unit::Update(200);
    Require(target.getDeathState() == CORPSE, "A real defiler final blow did not leave its corpse");
}

void UseLure(LootPlayer& player, GameObject& lure)
{
    Move(player, lure.GetPosition());
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = lure.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckLuringTotem(Map& map, LootPlayer& player, LootPlayer& outsider, Creature& erunak, bool horde)
{
    Require(!sObjectMgr->GetCreatureData(159148) && !sObjectMgr->GetCreatureData(159149),
        "A static Ick'thys can still supply an unearned brain");
    auto const* placement = sObjectMgr->GetGOData(LuringTotemSpawn);
    Require(placement && placement->id == LuringTotem, "The archived Luring Totem did not load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* lure = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), LuringTotem, LuringTotemSpawn));
    Require(lure && lure->AI() && lure->isSpawned() && lure->GetAreaId() == 5103, "The native Luring Totem is unavailable at the real site");
    auto& center = Actor(map, 42145, 162840);
    auto& beamActor = Actor(map, 42128, 162841);
    auto tick = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        {
            lure->Update(100);
            beamActor.Update(100);
            if (auto* boss = map.GetCreature(lure->AI()->GetGUID(0)))
                boss->Update(100);
            map.MoveAllCreaturesInMoveList();
            map.RemoveAllObjectsInRemoveList();
            player.Unit::Update(100);
        }
    };
    tick(200);
    UseLure(outsider, *lure);
    tick(13000);
    Require(lure->getLootState() == GO_READY && lure->AI()->GetGUID(0).IsEmpty() && !beamActor.HasAura(78604),
        "A visitor without the quest started the Luring Totem");

    UseLure(player, *lure);
    Require(lure->getLootState() == GO_ACTIVATED && beamActor.HasAura(78604), "The native use packet did not activate Ick'thys's lure and beams");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = uint8(player.FindQuestSlot(LureQuest));
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    tick(13000);
    Require(lure->getLootState() == GO_READY && lure->AI()->GetGUID(0).IsEmpty() && !beamActor.HasAura(78604),
        "An abandoned lure published an encounter or left the totem locked");
    Move(player, erunak.GetPosition());
    Accept(player, erunak, LureQuest);
    UseLure(player, *lure);
    tick(11500);
    Require(lure->AI()->GetGUID(0).IsEmpty() && !player.HasItemCount(Brain), "The lure skipped the native camp presentation");
    UseLure(player, *lure);
    tick(600);
    ObjectGuid const bossGuid = lure->AI()->GetGUID(0);
    auto* boss = map.GetCreature(bossGuid);
    Require(boss && boss->IsAlive() && boss->GetEntry() == Ickthys && boss->GetExactDist(&center) < 3.f &&
        boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "The real event did not publish the guarded rising boss");
    tick(7500);
    boss = map.GetCreature(bossGuid);
    Require(boss && boss->IsAlive() && boss->GetPositionZ() > -1067.f &&
        !boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && boss->isInCombat() && !beamActor.HasAura(78604) &&
        lure->AI()->GetGUID(0) == bossGuid && !player.HasItemCount(Brain), "The genuine rise and hostile approach did not complete exactly once");
    CollectionPet pet(player, map);
    pet.Relocate(boss->GetPosition());
    Require(KillAndTake(player, pet, *boss, Brain) && player.HasItemCount(Brain) &&
        player.GetQuestStatus(LureQuest) == QUEST_STATUS_COMPLETE, "The lured boss did not yield native quest loot on a pet final blow");
    Move(player, erunak.GetPosition());
    Reward(player, erunak, LureQuest);
    Require(player.GetQuestRewardStatus(LureQuest) && !player.HasItemCount(Brain) &&
        (player.IsActiveQuest(26130) || player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(26130), false)) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(horde ? 26133 : 26132), false),
        "The real reward did not unlock the original Unplug and Netherworld follow-ups");
    std::cout << "PASS native Luring Totem use, abandon and re-entry, rise, pet loot, reward and both follow-up gates\n";
}

void CheckScaldingChasm()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_SCALDING_MIGRATION");
    auto const* lureMigration = std::getenv("LEGION_VASHJIR_LURE_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    LoadScaldingChasm(migration, lureMigration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& erunak = Actor(map, 41600, 162857);
    auto& tulra = Actor(map, 41639, 158992);
    LootPlayer player(KeepSession(map, "Vashj'ir Scalding Chasm visitor"), map, 6601996, tulra.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(82);
    Accept(player, tulra, ShroomsQuest);
    Require(player.IsActiveQuest(ShroomsQuest), "The original Promontory Tulra did not offer Scalding Shrooms");

    auto shrooms = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203453 AND map=0 AND areaId=5103 ORDER BY guid");
    Require(shrooms && shrooms->GetRowCount() == 10, "The known Scalding Shroom population is missing");
    do
    {
        auto& shroom = SupplyAt(map, 203453, shrooms->Fetch()[0].GetUInt64());
        if (!player.HasItemCount(Mushroom, 5))
            TakeSupplies(player, shroom, Mushroom);
    } while (shrooms->NextRow() && !player.HasItemCount(Mushroom, 5));
    Require(player.GetItemCount(Mushroom) == 5 && player.GetQuestStatus(ShroomsQuest) == QUEST_STATUS_COMPLETE,
        "The existing native shrooms did not provide five genuine quest items");
    Move(player, tulra.GetPosition());
    Reward(player, tulra, ShroomsQuest);
    Require(player.GetQuestRewardStatus(ShroomsQuest) && !player.HasItemCount(Mushroom), "The original Tulra did not accept the true collection reward");
    std::cout << "PASS five genuine Scalding Shrooms from existing objects and native Tulra reward\n";

    Move(player, erunak.GetPosition());
    Accept(player, erunak, LureQuest);
    Require(!player.IsActiveQuest(LureQuest), "The Ick'thys quest skipped the confinement prerequisite");
    Accept(player, erunak, ConfinementQuest);
    Require(player.GetQuestStatus(ConfinementQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(TotemItem),
        "The native Erunak offer did not deliver the real confinement item");
    auto& first = Actor(map, 42051, 159465);
    KillDefiler(player, player, first);
    Require(!player.GetQuestObjectiveData(ConfinementQuest, CaptureCredit), "A raw death without the totem granted confinement credit");

    LootPlayer outsider(KeepSession(map, "Vashj'ir unrelated Scalding Chasm visitor"), map, 6601997, first.GetPosition());
    PrepareVisitor(outsider, race);
    outsider.SetLevel(82);
    auto& outsiderKill = Actor(map, 42051, 159466);
    auto* totem = DropConfinementTotem(player, outsiderKill);
    Require(totem, "The initial native cast did not publish the confinement totem within range");
    if (totem)
    {
        KillDefiler(outsider, outsider, outsiderKill);
        totem->Update(200);
        player.Unit::Update(200);
        uint32 const externalCredit = player.GetQuestObjectiveData(ConfinementQuest, CaptureCredit);
        std::cout << "POINT unrelated death near the actual totem credit=" << externalCredit << '\n';

        Require(externalCredit == (migration && *migration ? 0u : 1u), "Unrelated kill did not have the expected confinement outcome");
        LootPlayer companion(KeepSession(map, "Vashj'ir Scalding Chasm party member"), map, 6601998, erunak.GetPosition());
        PrepareVisitor(companion, race);
        companion.SetLevel(82);
        auto removeGroup = [&player, &companion](Group* group)
        {
            player.SetGroup(nullptr);
            companion.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(group);
            delete group;
        };
        std::unique_ptr<Group, decltype(removeGroup)> group(nullptr, removeGroup);
        if (migration)
        {
            Accept(companion, erunak, ConfinementQuest);
            Require(companion.GetQuestStatus(ConfinementQuest) == QUEST_STATUS_INCOMPLETE, "The party member could not accept Erunak's quest");
            group.reset(new Group());
            (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(ConfinementQuest, 0);
            for (auto* member : {&player, &companion})
            {
                Group::MemberSlot slot;
                slot.Guid = member->GetGUID();
                slot.Class = member->getClass();
                const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
                member->SetGroup(group.get(), 0);
            }
            sGroupMgr->AddGroup(group.get());
        }
        uint32 expected = externalCredit;
        for (uint64 guid : {159467ULL, 159468ULL, 159470ULL, 159471ULL, 160444ULL, 159472ULL})
        {
            if (player.GetQuestStatus(ConfinementQuest) != QUEST_STATUS_INCOMPLETE)
                break;
            auto& defiler = Actor(map, guid == 160444 ? 41644 : 42051, guid);
            totem = DropConfinementTotem(player, defiler);
            Require(totem, "A subsequent native cast did not publish the confinement totem within range");
            if (group)
            {
                bool const shared = guid == 159467;
                Move(companion, shared ? defiler.GetPosition() : erunak.GetPosition());
                Require(companion.IsAtGroupRewardDistance(&defiler) == shared, "The fixture did not put the group member at the intended distance");
                if (shared)
                    Require(DropConfinementTotem(companion, defiler), "The second native totem did not publish within range");
            }
            if (guid % 2)
            {
                CollectionPet pet(player, map);
                pet.Relocate(defiler.GetPosition());
                KillDefiler(player, pet, defiler);
            }
            else
                KillDefiler(player, player, defiler);
            totem->Update(200);
            player.Unit::Update(200);
            companion.Unit::Update(200);
            Require(player.GetQuestObjectiveData(ConfinementQuest, CaptureCredit) == ++expected,
                "A legitimate native death did not yield exactly one confinement credit");
            if (group)
                Require(companion.GetQuestObjectiveData(ConfinementQuest, CaptureCredit) == 1,
                    "Several totems duplicated credit or a distant group member received confinement");
        }
        group.reset();
        companion.GetSession()->SetPlayer(nullptr);
    }
    std::cout << "POINT final confinement credit=" << player.GetQuestObjectiveData(ConfinementQuest, CaptureCredit) << '\n';
    Move(player, erunak.GetPosition());
    if (player.GetQuestStatus(ConfinementQuest) == QUEST_STATUS_COMPLETE)
    {
        Reward(player, erunak, ConfinementQuest);
        Require(player.GetQuestRewardStatus(ConfinementQuest) && !player.HasItemCount(TotemItem), "Erunak did not accept the actual fulfilled totem");
        std::cout << "PASS the existing confinement quest can be rewarded through the real totem and deaths\n";
    }
    else
    {
        Require(false, "The totem and actual player or pet deaths did not finish confinement");
    }
    Accept(player, erunak, LureQuest);
    Require(player.GetQuestStatus(LureQuest) == QUEST_STATUS_INCOMPLETE, "The actual confinement reward did not unlock the Ick'thys quest");

    if (!lureMigration)
    {
        Require(!WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203456"), "The original missing luring totem did not reproduce");
        bool lootedWithoutActivation = false;
        for (uint64 guid : {159148ULL, 159149ULL})
        {
            auto& caster = Actor(map, Ickthys, guid);
            Require(caster.IsAlive(), "The original static Ick'thys was missing");
            if (KillAndTake(player, player, caster, Brain))
            {
                lootedWithoutActivation = true;
                break;
            }
        }
        Require(lootedWithoutActivation && player.HasItemCount(Brain) && player.GetQuestStatus(LureQuest) == QUEST_STATUS_COMPLETE,
            "The absent activation and static Ick'thys bypass did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL no authored Luring Totem; static Ick'thys gives actual brain loot without activation\n";
    }
    else
        CheckLuringTotem(map, player, outsider, erunak, horde);
    outsider.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckScaldingChasm, false); }
