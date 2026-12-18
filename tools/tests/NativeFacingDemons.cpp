#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CombatAI.h"
#include "GameObjectAI.h"
#include "GameObjectModel.h"
#include <fstream>

void AddSC_facing_demons();

namespace
{
constexpr uint32 MapId = 1116;
constexpr uint32 QuestId = 35194;
constexpr uint32 NextQuest = 35195;
constexpr uint32 Laanda = 81530;
constexpr uint32 Invokaz = 81697;
constexpr uint32 Gate = 88397;
constexpr uint32 GateCredit = 88396;
constexpr uint32 Charge = 88399;

void LoadFacingDemons()
{
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(312996,312999,313066,313068)",
        "CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(81530,81697,88397,88399)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35194,35195)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(35194,35195)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=231918",
        "CREATE TEMPORARY TABLE native_facing_demons_go LIKE legion_world.gameobject",
        "CREATE TEMPORARY TABLE gameobject LIKE native_facing_demons_go",
        "CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter WHERE quest=35195",
        "CREATE TEMPORARY TABLE gameobject_questender SELECT * FROM legion_world.gameobject_questender WHERE quest=35194",
        "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=81697",
        "CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=88397",
        "CREATE TEMPORARY TABLE native_facing_demons_conditions LIKE legion_world.conditions",
        "CREATE TEMPORARY TABLE conditions LIKE native_facing_demons_conditions",
        "CREATE TEMPORARY TABLE native_facing_demons_scripts LIKE legion_world.spell_script_names",
        "CREATE TEMPORARY TABLE spell_script_names LIKE native_facing_demons_scripts",
        "CREATE TEMPORARY TABLE native_facing_demons_positions LIKE legion_world.spell_target_position",
        "CREATE TEMPORARY TABLE spell_target_position LIKE native_facing_demons_positions"})
        WorldDatabase.DirectExecute(statement);
    auto* migration = std::getenv("LEGION_FACING_DEMONS_UPDATE");
    Require(migration, "Set the staged Facing Demons migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Facing Demons migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35189,35194,35195)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_facing_demons();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616933);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 19616933);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

Creature& FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "An original Socrethar's Rise creature is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The real Socrethar's Rise creature did not load");
    return *actor;
}

void ClickGate(LootPlayer& player, Creature const& gate)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = gate.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
}

void AdvanceGate(LootPlayer& player, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        auto const charges = *player.GetSummonList(Charge);
        for (auto const& guid : charges)
            if (auto* bomb = map.GetCreature(guid))
                bomb->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

struct NativeParty
{
    NativeParty(LootPlayer& caster, LootPlayer& companion, LootPlayer& distant)
        : participants{&caster, &companion, &distant}
    {
        group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(35194, 0);
        for (auto* player : participants)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            player->SetGroup(&group, 0);
        }
        sGroupMgr->AddGroup(&group);
    }

    ~NativeParty()
    {
        for (auto* player : participants)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
    }

    std::array<LootPlayer*, 3> participants;
    Group group;
};

void DefeatInvokaz(LootPlayer& player, Creature& boss, bool usePet)
{
    if (usePet)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetLevel(player.getLevel());
        pet.SetEffectiveLevel(player.GetEffectiveLevel());
        pet.setFaction(player.getFaction());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.DealDamage(&boss, uint32(boss.GetMaxHealth() * 2), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(&boss, uint32(boss.GetMaxHealth() * 2), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    AdvanceGate(player, 200);
    Require(!boss.IsAlive() && player.GetQuestObjectiveData(QuestId, Invokaz) == 1, "The real Invokaz kill did not count");
}

void CheckFacingDemons(uint8 race, bool gateFirst)
{
    Map map(MapId, 35194 + race, 0, DIFFICULTY_NONE);
    auto& laanda = FindActor(map, Laanda, 312999);
    auto& earlierLaanda = FindActor(map, Laanda, 312996);
    auto& gate = FindActor(map, Gate, 313066);
    auto& boss = FindActor(map, Invokaz, 313068);
    Require(dynamic_cast<CombatAI*>(boss.AI()) && boss.HasAura(171067) && boss.m_templateSpells[0] == 170313 &&
        boss.m_templateSpells[1] == 171071 && boss.m_templateSpells[2] == 185293,
        "Invokaz did not retain the native aura and combat repertoire");
    auto* scroll = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, 231918, 19616932));
    Require(scroll && scroll->hasInvolvedQuest(QuestId) && scroll->hasQuest(NextQuest) &&
        !laanda.hasInvolvedQuest(QuestId) && laanda.hasInvolvedQuest(NextQuest), "The original scroll handoff is not available");

    LootPlayer player(KeepSession(map, "Facing Demons caster"), map, 3519400 + race, laanda.GetPosition());
    LootPlayer nearby(KeepSession(map, "Facing Demons party"), map, 3519500 + race, laanda.GetPosition());
    LootPlayer distant(KeepSession(map, "Facing Demons distant"), map, 3519600 + race, laanda.GetPosition());
    LootPlayer visitor(KeepSession(map, "Facing Demons visitor"), map, 3519700 + race, gate.GetPosition());
    for (auto* member : {&player, &nearby, &distant, &visitor})
    {
        PrepareVisitor(*member, race);
        member->SetLevel(100);
        member->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(member->getLevel()));
    }
    ClickGate(visitor, gate);
    AdvanceGate(visitor, 5000);
    Require(!Owned(visitor, Charge) && !scroll->AI()->CanBeVisibleFor(&visitor), "A visitor used a quest gate or saw the scroll early");
    for (auto* member : {&player, &nearby, &distant})
    {
        member->SetRewardedQuest(35189);
        Accept(*member, laanda, QuestId);
        Require(member->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Laanda did not start Facing Demons");
    }

    ClickGate(player, gate);
    AdvanceGate(player, 5000);
    Require(!Owned(player, Charge) && !player.GetQuestObjectiveData(QuestId, GateCredit), "A distant click placed the charge");
    Move(player, gate.GetPosition());
    ClickGate(player, gate);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    AdvanceGate(player, 5000);
    Require(!Owned(player, Charge) && player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "An abandoned cast left a charge");
    Move(player, laanda.GetPosition());
    Accept(player, laanda, QuestId);
    AdvanceGate(player, 2000);
    Move(player, gate.GetPosition());
    Move(nearby, gate.GetPosition());
    NativeParty party(player, nearby, distant);

    if (!gateFirst)
    {
        Move(player, boss.GetPosition());
        DefeatInvokaz(player, boss, true);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Defeating Invokaz skipped the gate");
        Move(player, gate.GetPosition());
    }
    Require(player.canSeeSpellClickOn(&gate), "A nearby eligible player cannot click the real gate");
    ClickGate(player, gate);
    for (unsigned tick = 0; tick < 38 && !player.GetQuestObjectiveData(QuestId, GateCredit); ++tick)
        AdvanceGate(player, 100);
    auto* charge = Owned(player, Charge);
    if (!player.GetQuestObjectiveData(QuestId, GateCredit))
        std::cout << "SITE gate credit=0 charges=" << player.GetSummonList(Charge)->size() << " nearest=" << bool(charge) <<
            " distance=" << (charge ? charge->GetExactDist(&gate) : -1.f) << " despawn=" << (charge && charge->IsDespawn()) <<
            " spell=" << (charge ? charge->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) : 0) << '\n';
    Require(charge && charge->GetExactDist(&gate) < 1.f && charge->AI()->CanBeVisibleFor(&player) &&
        !charge->AI()->CanBeVisibleFor(&visitor) && !gate.AI()->CanBeVisibleFor(&player) &&
        gate.AI()->CanBeVisibleFor(&visitor), "The real charge or personal portal destruction did not render for the right players");
    AdvanceGate(nearby, 200);
    AdvanceGate(distant, 200);
    AdvanceGate(visitor, 200);
    std::cout << "SITE group gate credit " << player.GetQuestObjectiveData(QuestId, GateCredit) << '/' <<
        nearby.GetQuestObjectiveData(QuestId, GateCredit) << '/' << distant.GetQuestObjectiveData(QuestId, GateCredit) << '/' <<
        visitor.GetQuestObjectiveData(QuestId, GateCredit) << ", distance " << nearby.GetDistance(&player) << '/' <<
        distant.GetDistance(&player) << ", group radius " << sWorld->getFloatConfig(CONFIG_GROUP_XP_DISTANCE) << '\n';
    Require(player.GetQuestObjectiveData(QuestId, GateCredit) == 1 && !nearby.GetQuestObjectiveData(QuestId, GateCredit) &&
        !distant.GetQuestObjectiveData(QuestId, GateCredit) && !visitor.GetQuestObjectiveData(QuestId, GateCredit),
        "The native personal gate credit leaked to a group member or another player");
    Require(gate.AI()->CanBeVisibleFor(&nearby) && nearby.canSeeSpellClickOn(&gate),
        "The eligible party member cannot use their own gate after another player planted a charge");
    ClickGate(nearby, gate);
    AdvanceGate(nearby, 3600);
    Require(nearby.GetQuestObjectiveData(QuestId, GateCredit) == 1 && !gate.AI()->CanBeVisibleFor(&nearby),
        "The group member's own charge did not complete their portal objective");
    ClickGate(player, gate);
    AdvanceGate(player, 5200);
    Require(!Owned(player, Charge) && player.GetQuestObjectiveData(QuestId, GateCredit) == 1,
        "A repeated click duplicated the charge or the first charge remained");
    if (gateFirst)
    {
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !scroll->AI()->CanBeVisibleFor(&player),
            "The gate skipped the actual combat objective");
        Move(player, boss.GetPosition());
        DefeatInvokaz(player, boss, false);
    }
    AdvanceGate(nearby, 200);
    Require(nearby.GetQuestObjectiveData(QuestId, Invokaz) == 1 && !distant.GetQuestObjectiveData(QuestId, Invokaz) &&
        !visitor.GetQuestObjectiveData(QuestId, Invokaz), "The nearby group member missed the real Invokaz kill credit");
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && scroll->AI()->CanBeVisibleFor(&player) &&
        !laanda.AI()->CanBeVisibleFor(&player) && earlierLaanda.AI()->CanBeVisibleFor(&player), "Laanda's local disappearance or scroll reveal failed");
    Move(player, scroll->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = laanda.GetGUID();
    reward.QuestID = QuestId;
    auto const startingXP = player.GetUInt32Value(PLAYER_FIELD_XP);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(!player.GetQuestRewardStatus(QuestId), "Laanda gave the reward meant for her scroll");
    reward.QuestGiverGUID = scroll->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    auto const awardedXP = player.GetUInt32Value(PLAYER_FIELD_XP);
    Require(player.GetQuestRewardStatus(QuestId) && awardedXP > startingXP, "Laanda's scroll failed to reward the real quest");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetUInt32Value(PLAYER_FIELD_XP) == awardedXP, "The scroll granted the same reward twice");

    WorldPackets::Quest::QuestGiverAcceptQuest follow{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    follow.QuestGiverGUID = scroll->GetGUID();
    follow.QuestID = NextQuest;
    player.GetSession()->HandleQuestGiverAcceptQuest(follow);
    Require(player.GetQuestStatus(NextQuest) == QUEST_STATUS_INCOMPLETE, "The real scroll did not start Socrethar's Fury");
    for (auto* member : {&player, &nearby, &distant, &visitor})
        member->GetSession()->SetPlayer(nullptr);
    std::cout << "SITE Facing Demons, " << (gateFirst ? "gate first and direct kill" : "pet kill first") <<
        ", group visibility, scroll reward and next offer, race=" << unsigned(race) << '\n';
}

void TestFacingDemons()
{
    LoadFacingDemons();
    CheckFacingDemons(RACE_HUMAN, true);
    CheckFacingDemons(RACE_ORC, false);
    std::cout << "PASS both objective orders, personal charges, native Invokaz group credit, scroll reward and Socrethar's Fury\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestFacingDemons, false); }
