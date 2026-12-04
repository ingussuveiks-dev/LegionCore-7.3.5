#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "GroupMgr.h"
#include "LootPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_wod_shadowmoon_valley();
struct GulvarScenes { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(GulvarScenes); };
template struct FixtureAccess<GulvarScenes, &Player::m_sceneInstanceID>;
struct GulvarGroupGuid { using Type = ObjectGuid Group::*; friend Type Access(GulvarGroupGuid); };
template struct FixtureAccess<GulvarGroupGuid, &Group::m_guid>;

namespace
{
constexpr uint32 MapId = 1116, Shards = 33066, Portents = 33112, Heart = 33168, Forge = 33114;
constexpr uint32 Shadow = 33116, ShardBundle = 109224, SoulTrap = 109225, ForgeSpell = 147002;
constexpr uint32 ForgeFocus = 223080;
constexpr uint64 ForgeSpawn = 400832;
constexpr uint32 Guldan = 73857, Razuun = 72793, Trap = 109246, TrapSpell = 146915;

bool TestShadow()
{
    return sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.Shadow", false);
}

void LoadGulvar()
{
    LoadBarrensQuests(
#include "NativeGulvarSoulShards.inc"
        , 5);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(33114,33116)");
    Require(addons && addons->GetRowCount() == 2, "The original Gul'var quest items are missing");
    do
    {
        auto fields = addons->Fetch();
        uint32 const id = fields[0].GetUInt32();
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(id == Forge ? QUEST_SPECIAL_FLAGS_DELIVER : QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    }
    while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(307784,307786,307871,307917,400829,400831,307832,307870)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33066,33168,33114,33116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33066,33168,33114,33116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE (Entry IN(72647,72674,72677,77488) AND Item IN(106986,109186,109187,109205)) OR Entry=72793");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=223080");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=223080");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=17 AND SourceEntry=147002) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry=146915)");
    if (TestShadow())
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(73857,72793)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=522");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=522");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=146915");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry=6669");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template AS SELECT * FROM legion_world.areatrigger_template WHERE entry=2104");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_data AS SELECT * FROM legion_world.areatrigger_data WHERE entry=2104 OR customEntry=6669");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_actions AS SELECT * FROM legion_world.areatrigger_actions WHERE entry=2104 OR customEntry=6669");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template_circle AS SELECT * FROM legion_world.areatrigger_template_circle WHERE entry=2104");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template_sequence AS SELECT * FROM legion_world.areatrigger_template_sequence WHERE entry=2104");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (TestShadow())
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_wod_shadowmoon_valley();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
        sSpellMgr->LoadSpellScene();
        sObjectMgr->LoadCreatureTemplateAddons();
        sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
        sAreaTriggerDataStore->LoadAreaTriggerScripts();
        ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 10000);
    }
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400832);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, ForgeSpawn + 1);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadGameObjectTemplate();
    if (!sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.ForgeBaseline", false) &&
        !sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.Baseline", false))
    {
        sObjectMgr->LoadGameobjects();
        sConditionMgr->LoadConditions();
    }
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 7, "The original Gul'var loot rows did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == map.GetId(), "An original Gul'var placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original Gul'var actor failed to load");
    return *actor;
}

void LootQuestItem(LootPlayer& player, Creature& enemy, uint32 item, bool petKill, bool expected = true)
{
    Move(player, enemy.GetPosition());
    for (uint8 attempt = 0; attempt < 8 && !player.HasItemCount(item, 1, false); ++attempt)
    {
        if (!enemy.IsAlive())
        {
            enemy.RemoveCorpse(false);
            enemy.Respawn(false);
        }
        Require(enemy.IsAlive(), "The original enemy could not respawn");
        enemy.LowerPlayerDamageReq(uint32(enemy.GetMaxHealth()));
        enemy.SetLootRecipient(&player);
        if (petKill)
        {
            LootPet pet(player, *enemy.GetMap());
            pet.Kill(&enemy, false);
        }
        else
            player.Kill(&enemy, false);
        Require(enemy.getDeathState() == CORPSE, "The quest source did not leave its native corpse");

        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse response;
        enemy.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& slot : response.Items)
            if (slot.Loot.ItemID == item)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({enemy.loot.GetGUID(), slot.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }

        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        player.RemoveLoot(enemy.GetGUID());
        if (!expected)
            break;
    }
    Require(player.HasItemCount(item, 1, false) == expected, "The native quest loot did not respect acquisition eligibility");
}

void UseGulvarItem(LootPlayer& player, uint32 item, uint32 spell)
{
    auto bundle = player.GetItemByEntry(item);
    Require(bundle && bundle->IsInWorld() && player.CanUseItem(bundle) == EQUIP_ERR_OK, "The issued Gul'var quest item is unusable");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = bundle->GetGUID();
    use.bagIndex = bundle->GetBagSlot();
    use.slot = bundle->GetSlot();
    use.Cast.SpellID = spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell, item, SPELL_CAST_TYPE_NORMAL);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell == ForgeSpell ? 6000 : 100);
}

void CheckForge(LootPlayer& player, Creature& projection, Map& map)
{
    Require(player.GetItemCount(ShardBundle, false) == 1, "Accepting the forge quest did not provide the original shard bundle");
    Accept(player, projection, Shadow);
    Require(player.GetQuestStatus(Shadow) == QUEST_STATUS_NONE, "The projection offered the follow-up before forging");

    map.LoadGrid(1393.0f, 1001.0f);
    float const floor = map.GetHeight(1393.0f, 1001.0f, 140.0f, true, 30.0f);
    std::cout << "Native forge POI floor=" << floor << '\n';
    Require(floor > 125.0f && floor < 139.0f, "The original forge POI is not on the projection's level");

    if (sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.ForgeBaseline", false))
    {
        Require(!WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=223080"), "The baseline unexpectedly contains the forge");
        Move(player, {1393.0f, 1001.0f, floor, 0.0f});
        UseGulvarItem(player, ShardBundle, ForgeSpell);
        Require(player.HasItemCount(ShardBundle, 1, false) && !player.HasItemCount(SoulTrap),
            "The original packet created a trap without its spell focus");
        std::cout << "EXPECTED COUNTERFACTUAL: the original forge location cannot cast with its focus absent\n";
        return;
    }

    auto focus = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, ForgeFocus, ForgeSpawn));
    Require(focus && focus->isSpawned() && focus->GetGOInfo()->spellFocus.spellFocusType == 1829 &&
        focus->GetGOInfo()->spellFocus.radius == 12 && focus->GetAreaId() == 6857 &&
        std::abs(focus->GetPositionZ() - floor) < 0.1f,
        "The original spell focus is absent or not on the usable forge floor");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Forge);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_NONE && !player.HasItemCount(ShardBundle),
        "Abandonment retained an active quest or its issued bundle");
    LootPlayer visitor(KeepSession(map, "Gul'var visitor without the forge quest"), map, 8312, focus->GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetLevel(94);
    Require(visitor.AddItem(ShardBundle, 1), "Could not give the unqualified fixture visitor a stray shard bundle");
    UseGulvarItem(visitor, ShardBundle, ForgeSpell);
    Require(visitor.HasItemCount(ShardBundle, 1, false) && !visitor.HasItemCount(SoulTrap),
        "A visitor without the forge quest turned a stray bundle into a quest trap");
    Accept(player, projection, Forge);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(ShardBundle, false) == 1,
        "Reaccepting the quest did not replace the abandoned bundle once");

    Move(player, {1393.0f, 1001.0f, floor - 18.0f, 0.0f});
    UseGulvarItem(player, ShardBundle, ForgeSpell);
    Require(player.HasItemCount(ShardBundle, 1, false) && !player.HasItemCount(SoulTrap),
        "Forging worked from another floor or consumed the shard bundle at a distance");

    Move(player, {1393.0f, 1001.0f, floor, 0.0f});
    std::vector<uint8> filled;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            position.emplace_back((INVENTORY_SLOT_BAG_0 << 8) | slot, sObjectMgr->GetItemTemplate(2589)->GetMaxStackSize());
            Require(player.StoreNewItem(position, 2589, true), "Cannot fill the native bag for the forge retry");
            filled.push_back(slot);
        }
    UseGulvarItem(player, ShardBundle, ForgeSpell);
    Require(player.HasItemCount(ShardBundle, 1, false) && !player.HasItemCount(SoulTrap),
        "A full bag consumed the shard bundle before creating the trap");
    for (uint8 slot : filled)
        player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);

    UseGulvarItem(player, ShardBundle, ForgeSpell);
    Require(!player.HasItemCount(ShardBundle) && player.GetItemCount(SoulTrap, false) == 1 &&
        player.GetQuestStatus(Forge) == QUEST_STATUS_COMPLETE, "The native cast did not exchange the shard bundle for one quest trap");

    Move(player, projection.GetPosition());
    Reward(player, projection, Forge);
    Accept(player, projection, Shadow);
    Require(player.GetQuestRewardStatus(Forge) && !player.HasItemCount(SoulTrap) &&
        player.GetQuestStatus(Shadow) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(109246, 1, false),
        "The projection did not take the forged trap and issue the next quest trap");
    std::cout << "PASS original Gul'var spell focus, quest admission, abandonment and retries, native crafting, reward, and Shadow provision\n";
}

void WalkShadow(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void TickShadow(LootPlayer& player, Creature& guldan, Creature& razuun, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        Tick(player, 100);
        guldan.Update(100);
        razuun.Update(100);
    }
}

void CheckShadow(LootPlayer& player, Map& map, Creature& khadgar)
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.ShadowBaseline", false);
    auto& guldan = Actor(map, Guldan, 307832);
    auto& razuun = Actor(map, Razuun, 307870);
    auto castPosition = guldan.GetNearPosition(11.0f, guldan.GetAngle(&razuun) - guldan.GetOrientation());
    auto projection = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 77417, 400831));
    Require(projection, "The original projection did not remain loaded after forging");
    LootPlayer member(KeepSession(map, "Nearby Shadow Rise party member"), map, 8313, projection->GetPosition());
    LootPlayer away(KeepSession(map, "Distant Shadow Rise party member"), map, 8314, projection->GetPosition());
    LootPlayer outsider(KeepSession(map, "Solo Shadow Rise claimant"), map, 8315, projection->GetPosition());
    LootPlayer late(KeepSession(map, "Shadow Rise party member arriving after trap"), map, 8316, projection->GetPosition());
    for (auto visitor : {&member, &away, &outsider, &late})
    {
        PrepareVisitor(*visitor, RACE_HUMAN);
        visitor->SetLevel(94);
        visitor->SetMaxHealth(1000000);
        visitor->SetFullHealth();
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(Forge);
        Accept(*visitor, *projection, Shadow);
        Require(visitor->GetQuestStatus(Shadow) == QUEST_STATUS_INCOMPLETE, "The projection did not offer the group case");
    }

    player.SetMaxHealth(1000000);
    player.SetFullHealth();
    WalkShadow(player, castPosition);
    WalkShadow(member, castPosition);
    WalkShadow(outsider, castPosition);
    Require(player.GetAreaId() == 6857 && player.IsWithinLOSInMap(&guldan), "The original trap approach is not usable");
    Require(razuun.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC), "Razuun was attackable before the real trap");

    Group group;
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    sWorld->setFloatConfig(CONFIG_THREAT_RADIUS, sConfigMgr->GetFloatDefault("ThreatRadius", 60.0f));
    sWorld->setRate(RATE_CREATURE_AGGRO, sConfigMgr->GetFloatDefault("Rate.Creature.Aggro", 1.0f));
    group.*Access(GulvarGroupGuid{}) = ObjectGuid::Create<HighGuid::Party>(Shadow, 0);
    for (auto visitor : {&player, &member, &away, &late})
    {
        Group::MemberSlot slot;
        slot.Guid = visitor->GetGUID();
        slot.Class = visitor->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        visitor->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto unlinkGroup = [&](Group* linked)
    {
        for (auto visitor : {&player, &member, &away, &late})
            visitor->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linked);
    };
    auto groupLink = std::unique_ptr<Group, decltype(unlinkGroup)>(&group, unlinkGroup);

    if (!baseline)
    {
        UseGulvarItem(away, Trap, TrapSpell);
        TickShadow(away, guldan, razuun, 5500);
        Require(!away.GetQuestObjectiveData(Shadow, Guldan), "The trap reached Gul'dan from outside Shadow Rise");

        UseGulvarItem(outsider, Trap, TrapSpell);
        TickShadow(outsider, guldan, razuun, 10000);
        Require(outsider.GetQuestObjectiveData(Shadow, Guldan) == 1, "The original trap failed before the abandonment check");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = outsider.FindQuestSlot(Shadow);
        outsider.GetSession()->HandleQuestLogRemoveQuest(abandon);
        WalkShadow(outsider, projection->GetPosition());
        Accept(outsider, *projection, Shadow);
        TickShadow(outsider, guldan, razuun, 100);
        std::list<AreaTrigger*> canceledFields;
        guldan.GetAreaTriggersWithEntryInRange(canceledFields, 6669, guldan.GetGUID(), 15.0f);
        Require(canceledFields.empty() && razuun.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) &&
            !outsider.GetQuestObjectiveData(Shadow, Guldan) && !outsider.GetQuestObjectiveData(Shadow, Razuun),
            "The abandoned encounter carried actors or credit into its replacement");
        WalkShadow(outsider, castPosition);
    }

    UseGulvarItem(player, Trap, TrapSpell);
    TickShadow(player, guldan, razuun, 5400);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(Shadow, Guldan) && razuun.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
            "The original trap unexpectedly started the encounter");
        std::cout << "EXPECTED COUNTERFACTUAL: the item packet does not activate either original Shadow Rise actor\n";
        return;
    }
    Require(player.GetQuestObjectiveData(Shadow, Guldan) == 1 && !player.GetQuestObjectiveData(Shadow, Razuun) &&
        razuun.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC), "The actual trap failed to precede Razuun's combat");
    Require(member.GetQuestObjectiveData(Shadow, Guldan) == 1 && !away.GetQuestObjectiveData(Shadow, Guldan) &&
        !outsider.GetQuestObjectiveData(Shadow, Guldan), "The trap reached an unrelated or distant player");
    std::list<AreaTrigger*> fields;
    TickShadow(player, guldan, razuun, 4500);
    guldan.GetAreaTriggersWithEntryInRange(fields, 6669, guldan.GetGUID(), 15.0f);
    Require(fields.size() == 1 && fields.front()->GetSpellId() == 149085, "The original encounter bubble was not published");
    WalkShadow(member, fields.front()->GetPosition());
    fields.front()->Update(100);
    Require(member.HasAura(149120), "An eligible group member entering the field received no native repulsor visual");
    TickShadow(player, guldan, razuun, 11000);
    Require(razuun.HasAura(149135) && razuun.GetAuraCount(149126) == 5,
        "The original short growth aura did not apply all five stacks");
    TickShadow(player, guldan, razuun, 8000);
    Require(player.IsAlive() && razuun.getVictim() == &player &&
        !razuun.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && razuun.GetAuraCount(149126) == 5 &&
        razuun.HasAura(175507) && !player.GetQuestObjectiveData(Shadow, Razuun),
        "Razuun did not grow and start native Blaze of the Legion after the sequence");

    WalkShadow(player, razuun.GetNearPosition(2.0f, 0.0f));
    WalkShadow(member, razuun.GetNearPosition(2.0f, 0.0f));
    WalkShadow(late, razuun.GetNearPosition(2.0f, 0.0f));
    WalkShadow(outsider, razuun.GetNearPosition(2.0f, 0.0f));
    uint32 const health = uint32(razuun.GetHealth());
    outsider.DealDamage(&razuun, health);
    Require(razuun.IsAlive() && uint32(razuun.GetHealth()) == health, "An unrelated claimant defeated the party's Razuun");
    razuun.LowerPlayerDamageReq(uint32(razuun.GetMaxHealth()));
    razuun.SetLootRecipient(&player);
    if (sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.ShadowPet", false))
    {
        LootPet pet(player, map);
        pet.DealDamage(&razuun, health * 8, nullptr, DIRECT_DAMAGE);
    }
    else
        player.DealDamage(&razuun, health * 8, nullptr, DIRECT_DAMAGE);
    for (auto visitor : {&player, &member, &away, &late, &outsider})
        Tick(*visitor, 100);
    if (razuun.IsAlive() || player.GetQuestStatus(Shadow) != QUEST_STATUS_COMPLETE)
        std::cout << "Razuun result: health=" << razuun.GetHealth() << ", Gul'dan credit=" << player.GetQuestObjectiveData(Shadow, Guldan)
            << ", Razuun credit=" << player.GetQuestObjectiveData(Shadow, Razuun) << ", quest=" << player.GetQuestStatus(Shadow) << '\n';
    Require(!razuun.IsAlive() && player.GetQuestObjectiveData(Shadow, Razuun) == 1 &&
        player.GetQuestStatus(Shadow) == QUEST_STATUS_COMPLETE, "The actual Razuun death did not complete the encounter");
    Require(member.GetQuestStatus(Shadow) == QUEST_STATUS_COMPLETE && member.GetQuestObjectiveData(Shadow, Razuun) == 1 &&
        !late.GetQuestObjectiveData(Shadow, Razuun) && !away.GetQuestObjectiveData(Shadow, Razuun) &&
        !outsider.GetQuestObjectiveData(Shadow, Razuun), "Native group credit ignored encounter order, reward distance or party membership");
    TickShadow(player, guldan, razuun, 15000);
    fields.clear();
    guldan.GetAreaTriggersWithEntryInRange(fields, 6669, guldan.GetGUID(), 15.0f);
    Require(fields.empty(), "The repulsor survived the end of the encounter");

    WalkShadow(player, khadgar.GetPosition());
    Reward(player, khadgar, Shadow);
    Require(player.GetQuestRewardStatus(Shadow) && !player.HasItemCount(Trap) && player.HasAura(149124),
        "The original Starfall receiver did not reward the quest and publish its scene aura");
    uint32 sceneInstance = 0;
    for (auto const& [id, misc] : player.*Access(GulvarScenes{}))
        if (misc == 522)
            sceneInstance = id;
    Require(sceneInstance && player.HasSceneStatus(522, SCENE_LAUNCH), "The original outro package did not start");
    WorldPackets::Scene::SceneInstance complete{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    complete.SceneInstanceID = sceneInstance;
    player.GetSession()->HandleScenePlaybackComplete(complete);
    Require(player.HasSceneStatus(522, SCENE_COMPLETE), "The native outro terminal was not acknowledged");
    std::cout << "PASS native Gul'dan trap, delayed transformation, real Razuun death, Starfall reward and original outro\n";
}

void CheckGulvar()
{
    LoadGulvar();
    Map map(MapId, 421, 0, DIFFICULTY_NONE);
    if (sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.Baseline", false))
    {
        Require(!sObjectMgr->GetCreatureData(400831) && sQuestDataStore->GetQuestTemplate(Heart)->prevQuests.empty(),
            "The original absence of the projection or prerequisite was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Khadgar's original turn-in projection is missing and Heart on Fire has no predecessor\n";
        return;
    }

    auto& khadgar = Actor(map, 77184, 400829);
    auto& projection = Actor(map, 77417, 400831);
    auto const& site = projection.GetPosition();
    float const floor = map.GetHeight(site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 4.0f, true, 30.0f);
    if (std::abs(floor - site.GetPositionZ()) > 1.0f)
        std::cerr << "Native Khadgar projection floor=" << floor << '\n';
    Require(std::abs(floor - site.GetPositionZ()) < 1.0f, "The projection is not at usable Gul'var terrain");

    LootPlayer player(KeepSession(map, "Gul'var soul shard visitor"), map, 8311, khadgar.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(94);
    Accept(player, khadgar, Shards);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_NONE, "Khadgar skipped Ominous Portents");
    auto& hagra = Actor(map, 72677, 307786);
    LootQuestItem(player, hagra, 109186, false, false);
    Move(player, khadgar.GetPosition());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Portents);
    Accept(player, khadgar, Shards);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_INCOMPLETE, "Khadgar did not offer Soul Shards of Summoning");
    Move(player, projection.GetPosition());
    Accept(player, projection, Heart);
    Require(player.GetQuestStatus(Heart) == QUEST_STATUS_NONE, "The projection offered Heart on Fire before the shards");

    LootQuestItem(player, hagra, 109186, false);
    LootQuestItem(player, Actor(map, 72674, 307784), 109187, true);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_INCOMPLETE, "Two shards completed the three-source quest");
    LootQuestItem(player, Actor(map, 72647, 307917), 106986, false);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_COMPLETE, "The three genuine shards did not complete their quest");
    Move(player, projection.GetPosition());
    Reward(player, projection, Shards);
    Accept(player, projection, Heart);
    Require(player.GetQuestRewardStatus(Shards) && player.GetQuestStatus(Heart) == QUEST_STATUS_INCOMPLETE,
        "The original projection did not reward the shards and open Heart on Fire");
    Accept(player, projection, Forge);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_NONE, "The projection offered the forge before the heart");

    LootQuestItem(player, Actor(map, 77488, 307871), 109205, true);
    Require(player.GetQuestStatus(Heart) == QUEST_STATUS_COMPLETE, "Krosnis's actual loot did not complete Heart on Fire");
    Move(player, projection.GetPosition());
    Reward(player, projection, Heart);
    Accept(player, projection, Forge);
    Require(player.GetQuestRewardStatus(Heart) && player.GetQuestStatus(Forge) == QUEST_STATUS_INCOMPLETE,
        "The original projection did not reward the heart and open Forging the Soul Trap");
    std::cout << "PASS native Gul'var sources, player and pet loot, both original projection rewards, and the next quest gate\n";
    CheckForge(player, projection, map);
    if (TestShadow())
        CheckShadow(player, map, khadgar);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGulvar);
}
