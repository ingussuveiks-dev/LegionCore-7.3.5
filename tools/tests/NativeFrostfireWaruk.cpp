#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_wod_frostfire_ridge();

namespace
{
constexpr uint32 Draenor = 1116, Fractured = 36205, FindGrave = 36207, Restless = 36230, Reconcile = 36238;
constexpr uint32 Kugra = 78989, Gravesite = 84682, Waruk = 84494, Kurgthuk = 84506, Grappler = 72270;
constexpr uint32 KugraSpawn = 25319981, GraveSpawn = 25319982, KurgthukSpawn = 334231;
constexpr uint32 FracturedHammer = 114965, SalvageHammer = 114969, SalvagedMetal = 114977, Notes = 114964, Salvage = 169335;
constexpr uint32 GrapplerSpawns[] = {334179,334180,334181,334186,334193,334194,334204,334219,
    334221,334223,334229,334230,334232,334233,334235,334254,334527,334536};

class WarukPet : public LootPet
{
public:
    WarukPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

void LoadWaruk(char const* migration)
{
    std::string quests = "(36205,36207,36230,36238";
    uint64 questCount = 4;
    auto phaseQuests = WorldDatabase.Query("SELECT DISTINCT q.ID FROM legion_world.quest_template q JOIN legion_world.conditions c "
        "ON c.ConditionValue1=q.ID WHERE c.SourceTypeOrReferenceId=23 AND c.SourceGroup=6720 "
        "AND c.ConditionTypeOrReference IN(8,9,14,28,41,47) AND q.ID NOT IN(36205,36207,36230,36238)");
    if (phaseQuests)
        do
        {
            quests += ',' + std::to_string(phaseQuests->Fetch()[0].GetUInt32());
            ++questCount;
        } while (phaseQuests->NextRow());
    quests += ')';
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template","quest_template_addon","creature_queststarter","creature_questender","quest_objectives"})
    {
        std::string const key = std::string_view(name).starts_with("quest_template") ? "ID" :
            std::string_view(name) == "quest_objectives" ? "QuestID" : "quest";
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + key + " IN" + quests).c_str());
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1116 AND (id IN(78989,84682,84494,84506) OR (id=72270 AND areaId=6775))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(72270,84506)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(125454,130124)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(221379,231977)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=6720) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(36205,36207,36230,36238)) OR (SourceTypeOrReferenceId=13 AND SourceEntry=169335)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(78989,84494)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=169335");
    if (migration)
    {
        for (auto const* name : {"creature","creature_template","quest_template","quest_template_addon","conditions","spell_script_names","creature_text"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration must target fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY (guid)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID,Text(250))");
        std::ifstream input(migration);
        Require(bool(input), "The staged Waruk data must be readable");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, questCount);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25320500);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor, {}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_frostfire_ridge();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
}

void AcceptHammer(LootPlayer& player)
{
    auto* hammer = player.GetItemByEntry(FracturedHammer);
    Require(hammer, "The test character must hold the original starting item");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = hammer->GetGUID();
    accept.QuestID = Fractured;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

Creature* PersonalWaruk(LootPlayer& player)
{
    std::list<Creature*> ghosts;
    player.GetCreatureListWithEntryInGrid(ghosts, Waruk, 30.0f);
    for (auto* ghost : ghosts)
        if (auto* summon = ghost->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID() && !ghost->IsDespawn())
            return ghost;
    return nullptr;
}

void BeginSalvage(LootPlayer& player)
{
    auto* hammer = player.GetItemByEntry(SalvageHammer);
    Require(hammer && hammer->IsInWorld() && player.CanUseItem(hammer) == EQUIP_ERR_OK, "The quest must provide a usable salvage hammer");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = hammer->GetGUID();
    use.bagIndex = hammer->GetBagSlot();
    use.slot = hammer->GetSlot();
    use.Cast.SpellID = Salvage;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(Draenor, Salvage, Restless, SPELL_CAST_TYPE_NORMAL);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Salvage));
    player.GetSession()->HandleUseItemOpcode(use);
}

void UseSalvage(LootPlayer& player)
{
    BeginSalvage(player);
    Tick(player, 4000);
}

void Defeat(Creature& actor, Unit& finisher)
{
    auto const damage = uint32(std::ceil(double(actor.GetHealth(&finisher)) * std::max(1.0f, actor.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&actor, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(actor.getDeathState() == CORPSE && actor.hasLootRecipient(), "A native final blow must leave a tapped corpse");
}

void ApproachCorpse(LootPlayer& player, Creature const& actor)
{
    Position position = actor.GetPosition();
    position.m_positionX += 0.75f;
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    Require(player.GetExactDist(&actor) < 2.0f && player.IsWithinLOSInMap(&actor),
        "The caster must stand on the corpse's own terrain level");
}

bool LootNotes(LootPlayer& player, Creature& boss)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = boss.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    for (auto* loot : {&boss.loot, player.GetPersonalLoot(boss.GetGUID())})
    {
        if (!loot)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto const notes = std::ranges::find_if(response.Items, [](auto const& item) { return item.Loot.ItemID == Notes; });
        if (notes != response.Items.end())
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(loot->GetGUID(), notes->LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            break;
        }
    }
    player.GetSession()->DoLootRelease(boss.GetGUID());
    return player.HasItemCount(Notes, 1);
}

void GetKurgthukNotes(LootPlayer& player, WarukPet& pet, Creature& boss)
{
    VisitMulgore(player, boss);
    for (uint32 attempt = 0; attempt < 20 && !player.HasItemCount(Notes, 1); ++attempt)
    {
        if (!boss.IsAlive())
        {
            boss.RemoveCorpse(false);
            boss.Respawn();
            boss.Update(500);
        }
        pet.NearTeleportTo(player.GetPosition());
        Defeat(boss, pet);
        Tick(player, 500);
        LootNotes(player, boss);
    }
    if (!player.HasItemCount(Notes, 1) || player.GetQuestObjectiveData(Restless, Kurgthuk) != 1)
        std::cerr << "Kurgthuk final notes=" << player.GetItemCount(Notes)
            << " objective=" << player.GetQuestObjectiveData(Restless, Kurgthuk)
            << " flags=" << sQuestDataStore->GetQuestTemplate(Restless)->SpecialFlags
            << " pet owner=" << (pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player) << std::endl;
    Require(player.HasItemCount(Notes, 1) && player.GetQuestObjectiveData(Restless, Kurgthuk) == 1,
        "The original boss must give native pet kill credit and ordinary note loot");
}

void CheckWaruk()
{
    bool const baseline = std::getenv("LEGION_WARUK_BASELINE");
    LoadWaruk(std::getenv("LEGION_WARUK_MIGRATION"));
    if (baseline)
    {
        Require(!sObjectMgr->GetCreatureData(KugraSpawn) && !sObjectMgr->GetCreatureData(GraveSpawn) &&
            !WorldDatabase.Query("SELECT 1 FROM spell_script_names WHERE spell_id=169335"),
            "The old route must lack its actual receivers and the hammer's salvage binding");
        std::cout << "EXPECTED COUNTERFACTUAL Waruk's chain has no placed Kugra or grave and the salvage hammer has no handler" << std::endl;
        return;
    }

    Map map(Draenor, 397, 0, DIFFICULTY_NONE);
    auto* kugra = Spawn(map, Kugra, KugraSpawn);
    auto* grave = Spawn(map, Gravesite, GraveSpawn);
    auto* boss = Spawn(map, Kurgthuk, KurgthukSpawn);
    Require(kugra && grave && boss, "Both restored anchors and the original Kurgthuk must publish");
    LootPlayer quester(KeepSession(map, "Waruk blacksmith"), map, 361447, kugra->GetPosition());
    LootPlayer bystander(KeepSession(map, "Waruk bystander"), map, 361448, kugra->GetPosition());
    LootPlayer alliance(KeepSession(map, "Alliance blacksmith"), map, 361449, kugra->GetPosition());
    for (auto* player : {&quester, &bystander, &alliance})
    {
        PrepareVisitor(*player, player == &alliance ? RACE_HUMAN : RACE_ORC);
        player->SetClass(CLASS_HUNTER);
        player->SetLevel(100);
        player->GetSession()->SetServerControlledPlayer();
        VisitMulgore(*player, *kugra);
    }
    Require(quester.AddItem(FracturedHammer, 1) && bystander.AddItem(FracturedHammer, 1),
        "Both players must hold the original starter item for authorisation checks");
    AcceptHammer(bystander);
    Require(bystander.GetQuestStatus(Fractured) == QUEST_STATUS_NONE, "A player without Blacksmithing must be refused");
    alliance.SetSkill(SKILL_BLACKSMITHING, 1, 1, 75);
    Require(alliance.AddItem(FracturedHammer, 1), "The Alliance check must hold the original starter item");
    AcceptHammer(alliance);
    Require(alliance.GetQuestStatus(Fractured) == QUEST_STATUS_NONE, "The Blacksmithing requirement must not admit the opposite faction");
    quester.SetSkill(SKILL_BLACKSMITHING, 1, 1, 75);
    AcceptHammer(quester);
    Require(quester.GetQuestStatus(Fractured) == QUEST_STATUS_COMPLETE, "The real starter item must open the first handoff");
    Reward(quester, *kugra, Fractured);
    Accept(quester, *kugra, FindGrave);
    Require(quester.GetQuestStatus(FindGrave) == QUEST_STATUS_INCOMPLETE, "Kugra must offer the grave quest after the original reward");

    VisitMulgore(bystander, *grave);
    VisitMulgore(quester, *grave);
    grave->AI()->UpdateAI(500);
    auto* ghost = PersonalWaruk(quester);
    Require(ghost && !bystander.canSeeOrDetect(ghost) && !PersonalWaruk(bystander) && quester.GetQuestStatus(FindGrave) == QUEST_STATUS_COMPLETE,
        "Real arrival must reveal a personal Waruk and credit the grave once");
    VisitMulgore(bystander, *ghost);
    Require(!bystander.GetNPCIfCanInteractWith(ghost->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
        "A nearby visitor must not interact with another player's questgiver");
    VisitMulgore(quester, *ghost);
    Reward(quester, *ghost, FindGrave);
    Accept(quester, *ghost, Restless);
    Require(quester.GetQuestStatus(Restless) == QUEST_STATUS_INCOMPLETE, "Waruk must issue The Restless Spirit and its hammer");

    VisitMulgore(quester, *boss);
    UseSalvage(quester);
    Require(!quester.HasItemCount(SalvagedMetal, 1), "An alive target must never yield metal");
    WarukPet pet(quester, map);
    GetKurgthukNotes(quester, pet, *boss);

    auto* first = Spawn(map, Grappler, GrapplerSpawns[0]);
    Require(first, "The first authentic Thunderlord Grappler must publish");
    ApproachCorpse(quester, *first);
    Defeat(*first, quester);
    constexpr uint32 FillerSword = 25;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < quester.GetInventoryEndSlot(); ++slot)
        if (!quester.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            Require(quester.AddItem(FillerSword, 1), "Could not fill the fixture backpack");
    UseSalvage(quester);
    Require(!first->HasAura(Salvage) && !quester.HasItemCount(SalvagedMetal, 1), "A full backpack must leave the corpse available for retry");
    quester.DestroyItemCount(FillerSword, quester.GetItemCount(FillerSword), true);
    UseSalvage(quester);
    if (quester.GetItemCount(SalvagedMetal) != 3 || !first->HasAura(Salvage))
        std::cerr << "Grappler metal=" << quester.GetItemCount(SalvagedMetal) << " marked=" << first->HasAura(Salvage)
            << " distance=" << quester.GetExactDist(first) << " LOS=" << quester.IsWithinLOSInMap(first)
            << " area=" << first->GetAreaId() << " quest objective=" << quester.HasQuestForItem(SalvagedMetal) << std::endl;
    Require(quester.GetItemCount(SalvagedMetal) == 3 && first->HasAura(Salvage), "The normal item cast must salvage and mark an actual corpse");
    UseSalvage(quester);
    Require(quester.GetItemCount(SalvagedMetal) == 3, "A corpse can be salvaged only once");

    auto* pending = Spawn(map, Grappler, GrapplerSpawns[1]);
    Require(pending, "The abandoned cast must target a second original corpse");
    ApproachCorpse(quester, *pending);
    Defeat(*pending, quester);
    BeginSalvage(quester);
    Require(quester.GetItemCount(SalvagedMetal) == 3 && !pending->HasAura(Salvage), "The second cast must still be pending before abandonment");
    Abandon(quester, Restless);
    Require(!quester.HasItemCount(Notes, 1) && !quester.HasItemCount(SalvagedMetal, 1) && !quester.HasItemCount(SalvageHammer, 1),
        "Abandoning The Restless Spirit must clear its three distinct carried items");
    VisitMulgore(quester, *grave);
    grave->AI()->UpdateAI(500);
    ghost = PersonalWaruk(quester);
    Require(ghost, "Waruk must be available to restart after abandoning the salvage quest");
    VisitMulgore(quester, *ghost);
    Accept(quester, *ghost, Restless);
    Require(quester.GetQuestStatus(Restless) == QUEST_STATUS_INCOMPLETE, "The native restart must deliver a new hammer without old progress");
    Tick(quester, 4000);
    Require(!pending->HasAura(Salvage) && !quester.HasItemCount(SalvagedMetal, 1), "An abandoned cast must not consume the corpse or advance a retaken quest");
    GetKurgthukNotes(quester, pet, *boss);

    for (uint32 index = 1; quester.GetItemCount(SalvagedMetal) < 50 && index < std::size(GrapplerSpawns); ++index)
    {
        auto* actor = index == 1 ? pending : Spawn(map, Grappler, GrapplerSpawns[index]);
        ApproachCorpse(quester, *actor);
        if (actor->IsAlive())
            Defeat(*actor, quester);
        auto const before = quester.GetItemCount(SalvagedMetal);
        UseSalvage(quester);
        if (quester.GetItemCount(SalvagedMetal) != std::min(before + 3, 50u))
            std::cerr << "Grappler " << GrapplerSpawns[index] << " before=" << before << " after=" << quester.GetItemCount(SalvagedMetal)
                << " aura=" << actor->HasAura(Salvage) << " distance=" << quester.GetExactDist(actor) << " LOS=" << quester.IsWithinLOSInMap(actor)
                << " cast area=" << quester.GetAreaId() << " corpse area=" << actor->GetAreaId() << " tap=" << actor->isTappedBy(&quester)
                << " phase=" << quester.InSamePhase(actor) << " combat=" << quester.isInCombat() << " quest=" << quester.GetQuestStatus(Restless)
                << " needs metal=" << quester.HasQuestForItem(SalvagedMetal) << std::endl;
        Require(quester.GetItemCount(SalvagedMetal) == std::min(before + 3, 50u), "A newly tapped corpse must grant one capped stack");
    }
    Require(quester.GetQuestStatus(Restless) == QUEST_STATUS_COMPLETE, "The three native objectives and 50 legitimate metal must finish The Restless Spirit");
    VisitMulgore(quester, *grave);
    grave->AI()->UpdateAI(500);
    ghost = PersonalWaruk(quester);
    Require(ghost, "The ghost must be available at the original grave for handoff");
    VisitMulgore(quester, *ghost);
    Reward(quester, *ghost, Restless);
    Accept(quester, *ghost, Reconcile);
    Require(quester.GetQuestStatus(Reconcile) == QUEST_STATUS_COMPLETE, "The original reconciliation must provide its own materials");
    VisitMulgore(quester, *kugra);
    Reward(quester, *kugra, Reconcile);
    Require(quester.GetQuestRewardStatus(Reconcile) && quester.HasItemCount(111813, 1) && quester.HasItemCount(115356, 1),
        "Kugra must grant both actual forge and profession rewards");
    auto* visitor = PersonalWaruk(quester);
    Require(visitor && !bystander.canSeeOrDetect(visitor), "The reconciliation actor must belong to the eligible reward recipient");
    for (uint32 tick = 0; tick < 10; ++tick)
        visitor->AI()->UpdateAI(5000);
    visitor->AI()->UpdateAI(5000);
    Require(visitor->IsDespawn(), "The dialogue actor must leave after the full reconciliation");

    std::cout << "PASS Waruk original starter handoffs, personal gravesite, salvage, native Kurgthuk loot and forge rewards" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWaruk, false); }
