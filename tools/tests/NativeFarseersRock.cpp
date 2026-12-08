#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "LootPackets.h"
#include "MapInstanced.h"
#include "ScenePackets.h"

void AddSC_frostfire_farseers_rock();

struct FarseerScenes
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(FarseerScenes);
};
template struct FixtureAccess<FarseerScenes, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Draenor = 1116, Frostwall = 1330, Arrival = 32979, Ritual = 32980;
constexpr uint32 Thrall = 74808, Draka = 72230, DrekThar = 74253;
constexpr uint64 ThrallSpawn = 347897, DrakaSpawn = 25393997, DrekTharSpawn = 25393998;
constexpr uint32 Eatercology = 33444, Mote = 102091, Icejaw = 72297;
constexpr uint64 AscentDrakaSpawn = 25393999;

void LoadArrival()
{
    LoadBarrensQuests(
#include "NativeFarseersRock.inc"
        , 7);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(347897,347859) OR guid BETWEEN 25393997 AND 25394006 OR (id=72297 AND map=1116 AND areaId=6784)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32979,32980,32983,32984,32985,33427,33444)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32979,32980,32983,32984,32985,33427,33444)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(74689,72631) OR (Entry=72297 AND Item=102091)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(72631,74330)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(226,227,230,231,306)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(226,227,230,231,306)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(74589,74591)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=18 AND SourceGroup IN(74589,74591)) OR (SourceTypeOrReferenceId=19 AND SourceEntry=32984)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellScene();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (std::getenv("FARSEERS_GIANTS_FIXED") || std::getenv("FARSEERS_ASCENT_BASELINE") || std::getenv("FARSEERS_ASCENT_FIXED") ||
        std::getenv("FARSEERS_KRON_BASELINE") || std::getenv("FARSEERS_KRON_FIXED"))
        sConditionMgr->LoadConditions();
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    if (!std::getenv("FARSEERS_ROCK_BASELINE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_frostfire_farseers_rock();
        sScriptMgr->SwapScriptContext(true);
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Draenor, {}}, {Frostwall, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void TravelToRock(LootPlayer& player, Map& map, Position const& position)
{
    player.GetMap()->RemovePlayerFromMap(&player, false);
    player.ResetMap();
    player.SetMap(&map);
    player.GetSession()->SetMap(&map);
    player.Relocate(position);
    Require(map.AddPlayerToMap(&player, false), "The player could not enter Frostfire Ridge");
    player.UpdateZone(6720, 6871);
}

void CheckRitual(LootPlayer& horde, Creature& draka, Creature& farseer)
{
    auto living = [&](uint32 entry)
    {
        std::list<Creature*> enemies;
        farseer.GetCreatureListWithEntryInGrid(enemies, entry, 40.0f);
        enemies.remove_if([](Creature* creature) { return !creature->IsAlive() || creature->IsDespawn(); });
        return enemies;
    };

    Map& map = *farseer.GetMap();
    Move(horde, farseer.GetPosition());
    if (std::getenv("FARSEERS_RITUAL_BASELINE"))
    {
        farseer.AI()->MoveInLineOfSight_Safe(&horde);
        farseer.AI()->UpdateAI(5000);
        Require(living(74689).empty() && !horde.GetQuestObjectiveData(Ritual, 74359),
            "The original ritual already had a wave");
        std::cout << "EXPECTED COUNTERFACTUAL: the accepted ritual had no enemies or way to earn its objectives\n";
        return;
    }

    Group group;
    LootPlayer partner(KeepSession(map, "Farseer ritual partner"), map, 329792, draka.GetPosition());
    LootPlayer outsider(KeepSession(map, "Ritual observer"), map, 329793, farseer.GetPosition());
    PrepareVisitor(partner, RACE_ORC);
    PrepareVisitor(outsider, RACE_ORC);
    partner.SetLevel(100);
    outsider.SetLevel(100);
    partner.SetRewardedQuest(Arrival);
    Accept(partner, draka, Ritual);
    Move(partner, farseer.GetPosition());
    Require(partner.GetQuestStatus(Ritual) == QUEST_STATUS_INCOMPLETE, "The partner could not accept the actual ritual");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(32980, 0);
    for (auto* member : {&horde, &partner})
    {
        member->SetGroup(&group, 0);
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
    }
    farseer.AI()->Reset();
    farseer.AI()->MoveInLineOfSight_Safe(&horde);
    farseer.AI()->MoveInLineOfSight_Safe(&partner);
    farseer.AI()->UpdateAI(1000);
    auto first = living(74689);
    Require(first.size() == 3 && !horde.GetQuestObjectiveData(Ritual, 74359), "The first wave did not spawn exactly once");
    for (auto* enemy : first)
        Require(enemy->HasQuestObjectScope() && horde.canSeeOrDetect(enemy) && partner.canSeeOrDetect(enemy) &&
            !outsider.canSeeOrDetect(enemy), "An enemy leaked outside the ritual party");
    auto* observed = first.front();
    auto const initialHealth = observed->GetHealth();
    outsider.DealDamage(observed, 1);
    Require(initialHealth == observed->GetHealth(), "An unrelated observer damaged a ritual enemy");

    auto defeat = [](Unit& attacker, Creature& enemy)
    {
        enemy.LowerPlayerDamageReq(enemy.GetMaxHealth());
        attacker.DealDamage(&enemy, uint32(enemy.GetHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!enemy.IsAlive(), "The ritual enemy did not die from real damage");
    };
    for (auto* enemy : first)
        defeat(horde, *enemy);
    for (auto* member : {&horde, &partner})
        Require(member->GetQuestObjectiveData(Ritual, 74359) == 1 && !member->GetQuestObjectiveData(Ritual, 74360),
            "The first wave did not grant exactly its own credit to the party");

    farseer.AI()->UpdateAI(2500);
    auto second = living(74689);
    Require(second.size() == 4, "The second wave did not follow the first");
    second.front()->DespawnOrUnsummon();
    Require(!horde.GetQuestObjectiveData(Ritual, 74360), "A despawn was treated as a kill");
    farseer.AI()->MoveInLineOfSight_Safe(&horde);
    farseer.AI()->UpdateAI(1000);
    second = living(74689);
    Require(second.size() == 4, "The ritual did not restart from its retained first milestone");
    for (auto* enemy : second)
        defeat(partner, *enemy);
    for (auto* member : {&horde, &partner})
        Require(member->GetQuestObjectiveData(Ritual, 74360) == 1 && !member->GetQuestObjectiveData(Ritual, 74352),
            "The second wave granted the wrong objective");
    farseer.AI()->UpdateAI(2500);
    auto finalWave = living(74689);
    Require(finalWave.size() == 2 && living(74352).empty(), "The Flaming Goren appeared before the last attack");
    for (auto* enemy : finalWave)
        defeat(horde, *enemy);
    farseer.AI()->UpdateAI(2500);
    auto boss = living(74352);
    Require(boss.size() == 1, "The Flaming Goren did not spawn after the final attack");
    {
        LootPet pet(horde, map);
        defeat(pet, *boss.front());
    }
    for (auto* member : {&horde, &partner})
    {
        Tick(*member, 300);
        Require(member->GetQuestStatus(Ritual) == QUEST_STATUS_COMPLETE && member->GetQuestObjectiveData(Ritual, 74352) == 1,
            "The actual pet kill did not complete the eligible party's ritual");
        Require(member->HasSceneStatus(230, SCENE_LAUNCH), "The native wave-end scene was not published after the death receipt");
        Reward(*member, farseer, Ritual);
        Require(member->GetQuestRewardStatus(Ritual), "The Farseer did not accept the completed defence");
        member->SetGroup(nullptr);
    }
    Require(!outsider.GetQuestObjectiveData(Ritual, 74352), "The boss credited an unrelated player");
    partner.GetSession()->SetPlayer(nullptr);
    outsider.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS the real waves, restart, personal visibility, party credit, pet kill and native turn-in\n";
}

void CheckEatercology(LootPlayer& player, Creature& rockDraka)
{
    auto& map = *rockDraka.GetMap();
    Move(player, rockDraka.GetPosition());
    Accept(player, rockDraka, Eatercology);
    Require(player.GetQuestStatus(Eatercology) == QUEST_STATUS_INCOMPLETE &&
        !player.GetItemCount(Mote), "Draka did not offer the original ten-mote quest");

    if (std::getenv("FARSEERS_MOTES_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(AscentDrakaSpawn), "The original database already had Draka at the Ascent");
        std::cout << "EXPECTED COUNTERFACTUAL: Eatercology starts at the rock but Draka is absent at the Ascent\n";
        return;
    }

    auto const* placement = sObjectMgr->GetCreatureData(AscentDrakaSpawn);
    Require(placement && placement->id == Draka, "The original Draka did not receive a turn-in placement");
    auto& receiver = *Spawn(map, Draka, AscentDrakaSpawn);
    Require(!player.canSeeOrDetect(&rockDraka), "Draka remained visible at the rock after assigning Eatercology");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Eatercology);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Move(player, receiver.GetPosition());
    Require(!player.canSeeOrDetect(&receiver), "Draka remained visible at the Ascent after abandonment");
    Move(player, rockDraka.GetPosition());
    Accept(player, rockDraka, Eatercology);
    Require(player.GetQuestStatus(Eatercology) == QUEST_STATUS_INCOMPLETE, "Eatercology failed to reopen after abandonment");

    constexpr uint64 gorenPlacements[] = {333845, 333846, 333850, 333851, 333855, 333856, 333860,
        333861, 333863, 333873, 333874, 333875, 333876, 333880, 333890, 333910, 333911, 333913, 333937,
        333950, 333957, 333959, 333961, 333964, 333965, 333967, 333969, 333982};
    for (auto guid : gorenPlacements)
    {
        auto& goren = *Spawn(map, Icejaw, guid);
        Move(player, goren.GetPosition());
        goren.LowerPlayerDamageReq(goren.GetMaxHealth());
        player.DealDamage(&goren, uint32(goren.GetHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!goren.IsAlive() && goren.GetLootRecipient() == &player, "Magnarok's original kill did not generate a player corpse tap");
        Tick(player, 150);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = goren.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse response;
        goren.loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
        for (auto const& drop : response.Items)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({goren.loot.GetGUID(), drop.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = goren.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        if (player.GetQuestStatus(Eatercology) == QUEST_STATUS_COMPLETE)
            break;
    }
    Require(player.GetQuestStatus(Eatercology) == QUEST_STATUS_COMPLETE && player.GetItemCount(Mote) == 10,
        "Ten actual Magnarok corpse drops did not complete Eatercology");
    Move(player, receiver.GetPosition());
    Require(player.canSeeOrDetect(&receiver), "Draka was hidden when ready to receive the motes");
    Reward(player, receiver, Eatercology);
    Require(player.GetQuestRewardStatus(Eatercology) && !player.GetItemCount(Mote) && !player.canSeeOrDetect(&receiver),
        "The native turn-in did not consume the ten motes and retire the Ascent actor");
    std::cout << "PASS Eatercology is offered at the rock, retries after abandonment and consumes ten original corpse drops at the Ascent\n";
}

void CheckGiants(LootPlayer& player, Creature& rockDraka, Creature& rockFarseer)
{
    constexpr uint32 QuestId = 32983, Ascent = 32984, Totem = 101774, Flamrog = 74589, Kindler = 74591, Scene = 306;
    constexpr uint64 AscentFarseerSpawn = 25394000, FlamrogSpawn = 25394001, KindlerSpawn = 25394002;
    auto& map = *rockFarseer.GetMap();
    Move(player, rockFarseer.GetPosition());
    Accept(player, rockFarseer, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Totem, 1),
        "In the Shadow of Giants did not offer the original fire totem and objectives");
    if (std::getenv("FARSEERS_GIANTS_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(FlamrogSpawn) && !sObjectMgr->GetCreatureData(KindlerSpawn) &&
            !sObjectMgr->GetCreatureData(AscentFarseerSpawn), "The original database already had the rescue actors");
        std::cout << "EXPECTED COUNTERFACTUAL: the rescue is offered but neither child nor the receiver is placed\n";
        return;
    }

    auto& fire = *Spawn(map, Flamrog, FlamrogSpawn);
    auto& ember = *Spawn(map, Kindler, KindlerSpawn);
    auto& farseer = *Spawn(map, DrekThar, AscentFarseerSpawn);
    auto click = [](Player& member, Creature const& child)
    {
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = child.GetGUID();
        member.GetSession()->HandleSpellClick(packet);
    };
    auto currentScene = [](Player& member)
    {
        uint32 latest = 0;
        for (auto const& [instance, key] : member.*Access(FarseerScenes{}))
            if (key == Scene)
                latest = std::max(instance, latest);
        return latest;
    };
    auto event = [](Player& member, uint32 instance, std::string name)
    {
        WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
        packet.SceneInstanceID = instance;
        packet.Event = std::move(name);
        member.GetSession()->HandleSceneTriggerEvent(packet);
    };
    auto const* ascent = sQuestDataStore->GetQuestTemplate(Ascent);
    Require(!player.CanTakeQuest(ascent, false) && !player.canSeeOrDetect(&rockFarseer),
        "The Ascent opened early or the Farseer did not move to its turn-in");
    click(player, fire);
    Require(!currentScene(player), "A distant click opened a rescue scene");

    Move(player, fire.GetPosition());
    Require(player.canSeeOrDetect(&fire), "Flamrog is hidden for the eligible player");
    event(player, 999999, "CREDIT");
    Require(!player.GetQuestObjectiveData(QuestId, Flamrog), "An unissued scene advanced Flamrog");
    click(player, fire);
    uint32 first = currentScene(player);
    Require(first && !player.GetQuestObjectiveData(QuestId, Flamrog), "The click must publish a scene before credit");
    click(player, fire);
    Require(first == currentScene(player), "Reclicking published a duplicate scene");
    WorldPackets::Scene::SceneInstance cancel{WorldPacket(CMSG_SCENE_PLAYBACK_CANCELED)};
    cancel.SceneInstanceID = first;
    player.GetSession()->HandleScenePlaybackCanceled(cancel);
    Require(!currentScene(player) && !player.GetQuestObjectiveData(QuestId, Flamrog), "Canceling granted rescue credit");
    click(player, fire);
    uint32 const retry = currentScene(player);
    Require(retry > first, "Flamrog could not be retried after cancellation");
    event(player, first, "CREDIT");
    Require(!player.GetQuestObjectiveData(QuestId, Flamrog), "An earlier canceled scene advanced Flamrog");
    event(player, retry, "CREDIT");
    event(player, retry, "CREDIT");
    Require(player.GetQuestObjectiveData(QuestId, Flamrog) == 1 && !player.GetQuestObjectiveData(QuestId, Kindler),
        "The first child credited the wrong objective or credited twice");

    Move(player, ember.GetPosition());
    click(player, ember);
    uint32 const second = currentScene(player);
    Require(second > retry, "Kindler did not open a distinct rescue");
    event(player, retry, "CREDIT");
    Require(!player.GetQuestObjectiveData(QuestId, Kindler), "A Flamrog scene advanced Kindler");
    event(player, second, "CREDIT");
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.HasItemCount(Totem, 1),
        "The second native scene credit did not finish the rescue with the source item intact");
    Move(player, farseer.GetPosition());
    Require(player.canSeeOrDetect(&farseer), "The original Farseer is hidden at the Ascent");
    Reward(player, farseer, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Totem, 1) &&
        !player.CanTakeQuest(ascent, false), "The rescue turn-in did not preserve the parallel Eatercology prerequisite");
    CheckEatercology(player, rockDraka);
    Require(player.CanTakeQuest(ascent, false), "The two completed branches did not unlock The Ascent");
    std::cout << "PASS both native rescue clicks, scene replay guards, the original turn-in and both ascent prerequisites\n";
}

void CheckAscent(LootPlayer& player)
{
    constexpr uint32 QuestId = 32984, Exurotus = 72377, DrekCompanion = 74426, DrakaCompanion = 72502;
    constexpr uint64 AscentFarseerSpawn = 25394000, AnvilFarseerSpawn = 25394003, ExurotusSpawn = 25394004;
    auto& map = *player.GetMap();
    auto& base = *Spawn(map, DrekThar, AscentFarseerSpawn);
    auto findFollowers = [&](uint32 entry)
    {
        std::vector<Creature*> followers;
        for (auto const& guid : *player.GetSummonList(entry))
            if (auto* creature = map.GetCreature(guid); creature && creature->IsAlive() && !creature->IsDespawn())
                followers.push_back(creature);
        return followers;
    };
    player.CombatStop(true);
    Move(player, base.GetPosition());
    Accept(player, base, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Drek'Thar did not admit the Ascent after both prerequisites");
    base.AI()->MoveInLineOfSight_Safe(&player);
    if (std::getenv("FARSEERS_ASCENT_BASELINE"))
    {
        Require(findFollowers(DrekCompanion).empty() && findFollowers(DrakaCompanion).empty() &&
            !sObjectMgr->GetCreatureData(ExurotusSpawn) && !sObjectMgr->GetCreatureData(AnvilFarseerSpawn),
            "The original database already had the Ascent escort and destination");
        std::cout << "EXPECTED COUNTERFACTUAL: the Ascent opens but has no followers or destination actors\n";
        return;
    }

    auto& spirit = *Spawn(map, Exurotus, ExurotusSpawn);
    auto& farseer = *Spawn(map, 74330, AnvilFarseerSpawn);
    base.AI()->MoveInLineOfSight_Safe(&player);
    auto drek = findFollowers(DrekCompanion);
    auto draka = findFollowers(DrakaCompanion);
    Require(drek.size() == 1 && draka.size() == 1, "The original follower forms were not summoned exactly once");
    Require(drek.front()->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE &&
        draka.front()->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "The original forms must enter follow motion");
    LootPlayer observer(KeepSession(map, "Ascent observer"), map, 329794, base.GetPosition());
    PrepareVisitor(observer, RACE_ORC);
    observer.SetLevel(100);
    Require(!observer.canSeeOrDetect(drek.front()) && !observer.canSeeOrDetect(draka.front()),
        "Followers leaked into a different player's visit");
    observer.GetSession()->SetPlayer(nullptr);

    auto atAnvil = [&](Creature& creature)
    {
        auto const& position = spirit.GetPosition();
        map.CreatureRelocation(&creature, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(),
            position.GetOrientation());
        map.MoveAllCreaturesInMoveList();
    };
    Move(player, spirit.GetPosition());
    spirit.AI()->MoveInLineOfSight_Safe(&player);
    Require(!player.GetQuestObjectiveData(QuestId, Exurotus) && !player.canSeeOrDetect(&farseer),
        "Reaching the Anvil alone completed the escort");
    atAnvil(*drek.front());
    draka.front()->DespawnOrUnsummon();
    spirit.AI()->MoveInLineOfSight_Safe(&player);
    Require(!player.GetQuestObjectiveData(QuestId, Exurotus), "The Ascent completed without the other follower");
    Move(player, base.GetPosition());
    base.AI()->MoveInLineOfSight_Safe(&player);
    drek = findFollowers(DrekCompanion);
    draka = findFollowers(DrakaCompanion);
    Require(drek.size() == 1 && draka.size() == 1 && drek.front()->GetExactDist(&player) < 10.f &&
        draka.front()->GetExactDist(&player) < 10.f, "The base did not recover missing or genuinely distant followers");
    Move(player, spirit.GetPosition());
    atAnvil(*drek.front());
    atAnvil(*draka.front());
    spirit.AI()->MoveInLineOfSight_Safe(&player);
    spirit.AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Exurotus) == 1 &&
        findFollowers(DrekCompanion).empty() && findFollowers(DrakaCompanion).empty(),
        "Arrival with both original followers did not issue exactly one credit and retire the escort");
    Move(player, farseer.GetPosition());
    Require(player.canSeeOrDetect(&farseer), "The original receiver is hidden after escort completion");
    Reward(player, farseer, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original First Anvil Farseer did not accept the completed escort");
    std::cout << "PASS the real private followers, regrouping after separation, guarded arrival and native First Anvil turn-in\n";
}

void CheckKron(LootPlayer& player, Map& frostwall)
{
    constexpr uint32 QuestId = 32985, Return = 33427, Kron = 72631, Totem = 72445, Thrall = 76622, Zog = 79740;
    constexpr uint32 Boon = 145342, FirefuryToy = 119145;
    constexpr uint64 AnvilFarseerSpawn = 25394003, KronSpawn = 25394005, FinaleThrallSpawn = 25394006, ZogSpawn = 347859;
    auto& map = *player.GetMap();
    auto& farseer = *Spawn(map, 74330, AnvilFarseerSpawn);
    auto const* followup = sQuestDataStore->GetQuestTemplate(Return);
    Move(player, farseer.GetPosition());
    Accept(player, farseer, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Drek'Thar did not admit Fury of Frostfire");
    if (std::getenv("FARSEERS_KRON_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(KronSpawn) && !sObjectMgr->GetCreatureData(FinaleThrallSpawn),
            "The original database already had the proper Kron and follow-up Thrall");
        std::cout << "EXPECTED COUNTERFACTUAL: Fury of Frostfire opens without Kron or the last Thrall\n";
        return;
    }

    auto& kron = *Spawn(map, Kron, KronSpawn);
    auto& thrall = *Spawn(map, Thrall, FinaleThrallSpawn);
    auto nearby = [&](uint32 entry)
    {
        std::list<Creature*> entries;
        kron.GetCreatureListWithEntryInGrid(entries, entry, 38.0f);
        entries.remove_if([](Creature* creature) { return !creature->IsAlive() || creature->IsDespawn(); });
        return entries;
    };
    Require(!player.CanTakeQuest(followup, false) && !player.canSeeOrDetect(&thrall),
        "The final return opened before Fury of Frostfire");
    LootPlayer outsider(KeepSession(map, "Kron observer"), map, 329795, kron.GetPosition());
    PrepareVisitor(outsider, RACE_ORC);
    outsider.SetLevel(100);
    Require(!outsider.canSeeOrDetect(&kron), "An unrelated observer saw Kron");
    auto const health = kron.GetHealth();
    outsider.DealDamage(&kron, 1);
    Require(kron.GetHealth() == health, "An unrelated observer could damage Kron");

    Move(player, kron.GetPosition());
    player.UpdateZone(6720, 6781);
    kron.AI()->MoveInLineOfSight_Safe(&player);
    Require(kron.getVictim() == &player && kron.isInCombat(), "Kron could not enter real combat with the eligible player");
    kron.AI()->UpdateAI(4000);
    auto totems = nearby(Totem);
    Require(totems.size() == 1, "The Farseer did not send a real Fire Totem");
    Move(player, totems.front()->GetPosition());
    kron.AI()->UpdateAI(1000);
    Tick(player, 200);
    Require(player.HasAura(Boon) && !outsider.HasAura(Boon), "The Fire Totem did not grant the native boon exclusively to the eligible player");
    Move(player, kron.GetPosition());
    kron.LowerPlayerDamageReq(kron.GetMaxHealth());
    player.DealDamage(&kron, uint32(health * 51 / 100), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(kron.IsAlive() && nearby(74282).size() == 1 && nearby(74283).size() == 1,
        "Crossing half health did not call Thrall's two frostwolves");
    {
        LootPet pet(player, map);
        pet.DealDamage(&kron, uint32(kron.GetHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    Tick(player, 300);
    Require(!kron.IsAlive() && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(QuestId, Kron) == 1 && !player.HasAura(Boon) && !outsider.GetQuestObjectiveData(QuestId, Kron),
        "Kron did not grant exactly one native pet kill objective and clean up combat buffs");
    Move(player, farseer.GetPosition());
    Reward(player, farseer, QuestId);
    Tick(player, 300);
    Require(player.GetQuestRewardStatus(QuestId) && player.HasItemCount(FirefuryToy, 1) &&
        player.HasSceneStatus(226, SCENE_LAUNCH), "The original reward did not grant the Firefury Totem and prison scene");

    Move(player, thrall.GetPosition());
    Require(player.canSeeOrDetect(&thrall) && player.CanTakeQuest(followup, false), "Thrall was hidden after the real Fury turn-in");
    Accept(player, thrall, Return);
    auto const* zogLocation = sObjectMgr->GetCreatureData(ZogSpawn);
    Require(zogLocation && zogLocation->id == Zog, "The original Frostwall Warmaster Zog was lost");
    frostwall.LoadGrid(zogLocation->posX, zogLocation->posY);
    TravelToRock(player, frostwall, {zogLocation->posX, zogLocation->posY, zogLocation->posZ, zogLocation->orientation});
    std::list<Creature*> receivers;
    player.GetCreatureListWithEntryInGrid(receivers, Zog, 5.f);
    Require(receivers.size() == 1 && receivers.front()->IsAlive() && receivers.front()->GetDBTableGUIDLow() == ZogSpawn,
        "The rank-three Frostwall Warmaster Zog did not load");
    Reward(player, *receivers.front(), Return);
    Require(player.GetQuestRewardStatus(Return), "The original Warmaster Zog did not accept the final return");
    outsider.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Kron's active quest combat, totem boon, half-health reinforcements, pet kill, toy and scene reward, and original Frostwall return\n";
}

void CheckArrival()
{
    LoadArrival();
    Map ridge(Draenor, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(Frostwall, 300);
    InstanceMap frostwall(Frostwall, 300, 329790, DIFFICULTY_NORMAL, &parent);
    auto const* placement = sObjectMgr->GetCreatureData(ThrallSpawn);
    Require(placement && placement->id == Thrall, "Frostwall lost the original Thrall offer");
    LootPlayer horde(KeepSession(frostwall, "Farseer's Rock visitor"), frostwall, 329790,
        Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    struct InstanceBinding
    {
        Player& player;
        ~InstanceBinding() { player.UnbindInstance(Frostwall, DIFFICULTY_NORMAL, true); }
    } resetBinding{horde};
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(100);
    std::list<Creature*> sources;
    horde.GetCreatureListWithEntryInGrid(sources, Thrall, 5.f);
    Require(sources.size() == 1 && sources.front()->GetDBTableGUIDLow() == ThrallSpawn, "The original Frostwall giver did not spawn");
    auto& thrall = *sources.front();
    Accept(horde, thrall, Arrival);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_INCOMPLETE, "Thrall's original offer did not activate a travel objective");
    if (std::getenv("FARSEERS_ROCK_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(DrakaSpawn) && !sObjectMgr->GetCreatureData(DrekTharSpawn),
            "The original data already spawned the arrival actors");
        horde.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL: Thrall offers the campaign but neither arrival actor exists\n";
        return;
    }

    auto& draka = *Spawn(ridge, Draka, DrakaSpawn);
    auto& drekThar = *Spawn(ridge, DrekThar, DrekTharSpawn);
    Require(draka.hasInvolvedQuest(Arrival) && draka.hasQuest(Ritual) && drekThar.hasInvolvedQuest(Ritual),
        "The original quest relations were lost");
    auto const& rock = draka.GetPosition();
    Position const distant(rock.GetPositionX() + 40.f, rock.GetPositionY(), rock.GetPositionZ());
    TravelToRock(horde, ridge, distant);
    draka.AI()->MoveInLineOfSight_Safe(&horde);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_INCOMPLETE, "Arrival gave credit from outside the site");
    Require(!horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Ritual), false) &&
        !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(32983), false) &&
        !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(33444), false), "A follow-up skipped the ritual prerequisite");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(Arrival);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_NONE && !horde.canSeeOrDetect(&draka), "Arrival actors leaked after abandonment");

    TravelToRock(horde, frostwall, thrall.GetPosition());
    Accept(horde, thrall, Arrival);
    TravelToRock(horde, ridge, rock);
    LootPlayer alliance(KeepSession(ridge, "Alliance visitor"), ridge, 329791, rock);
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(100);
    Require(!alliance.canSeeOrDetect(&draka) && !alliance.canSeeOrDetect(&drekThar), "The Horde arrival actors were visible to Alliance");
    draka.AI()->MoveInLineOfSight_Safe(&alliance);
    Require(alliance.GetQuestStatus(Arrival) == QUEST_STATUS_NONE, "An unrelated visitor received arrival credit");
    alliance.GetSession()->SetPlayer(nullptr);

    Require(horde.canSeeOrDetect(&draka) && horde.canSeeOrDetect(&drekThar), "The original arrival pair was hidden");
    draka.AI()->MoveInLineOfSight_Safe(&horde);
    draka.AI()->MoveInLineOfSight_Safe(&horde);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_COMPLETE && horde.GetQuestObjectiveData(Arrival, Draka) == 1,
        "Arrival did not credit the discovery exactly once");
    Reward(horde, draka, Arrival);
    Require(horde.GetQuestRewardStatus(Arrival), "Draka did not accept the completed travel quest");
    Accept(horde, draka, Ritual);
    Require(horde.GetQuestStatus(Ritual) == QUEST_STATUS_INCOMPLETE &&
        !horde.GetQuestObjectiveData(Ritual, 74359) && !horde.GetQuestObjectiveData(Ritual, 74360) &&
        !horde.GetQuestObjectiveData(Ritual, 74352), "The normal ritual offer did not retain the three objectives");
    if (std::getenv("FARSEERS_RITUAL_BASELINE") || std::getenv("FARSEERS_RITUAL_FIXED"))
        CheckRitual(horde, draka, drekThar);
    if (std::getenv("FARSEERS_MOTES_BASELINE") || std::getenv("FARSEERS_MOTES_FIXED"))
        CheckEatercology(horde, draka);
    if (std::getenv("FARSEERS_GIANTS_BASELINE") || std::getenv("FARSEERS_GIANTS_FIXED") ||
        std::getenv("FARSEERS_ASCENT_BASELINE") || std::getenv("FARSEERS_ASCENT_FIXED") ||
        std::getenv("FARSEERS_KRON_BASELINE") || std::getenv("FARSEERS_KRON_FIXED"))
        CheckGiants(horde, draka, drekThar);
    if (std::getenv("FARSEERS_ASCENT_BASELINE") || std::getenv("FARSEERS_ASCENT_FIXED") ||
        std::getenv("FARSEERS_KRON_BASELINE") || std::getenv("FARSEERS_KRON_FIXED"))
        CheckAscent(horde);
    if (std::getenv("FARSEERS_KRON_BASELINE") || std::getenv("FARSEERS_KRON_FIXED"))
        CheckKron(horde, frostwall);
    horde.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Thrall offers the quest, Draka credits the visit once after reaccepting, and the ritual opens with no free credit\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckArrival, false);
}
