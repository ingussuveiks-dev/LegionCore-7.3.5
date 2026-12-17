#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 MapId = 870, Ordo = 6124, Prisoner = 60038, BallAndChain = 115533;
constexpr uint32 AllianceQuest = 30650, HordeQuest = 30655, AlliancePrior = 30596, HordePrior = 30615;
constexpr uint32 AllianceBase = 30514, HordeBase = 30515;
constexpr ObjectGuid::LowType Prisoners[] = {508907,508908,508911,508912,508913,508914,508915,508916,508918,508919,508920};

Creature* FindActor(Map& map, uint32 entry, ObjectGuid::LowType guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    if (!spawn || spawn->id != entry || spawn->mapid != MapId)
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
}

void AcceptAfterPrerequisite(LootPlayer& player, Creature& giver, uint32 quest, uint32 prior)
{
    Move(player, giver.GetPosition());
    Accept(player, giver, quest);
    Require(!player.IsActiveQuest(quest), "The encounter skipped A Zandalari Troll?");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(prior);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The elder did not offer the original faction quest");
}

void Click(LootPlayer& player, Creature const& prisoner)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = prisoner.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Tick(player, 200);
}

void Approach(LootPlayer& player, Creature& prisoner)
{
    auto& map = *player.GetMap();
    for (float angle : {0.f, 1.57f, 3.14f, 4.71f})
    {
        Position approach = prisoner.GetPosition();
        approach.m_positionX += 1.6f * std::cos(angle);
        approach.m_positionY += 1.6f * std::sin(angle);
        auto floor = map.GetHeight(approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ() + 1.f, true, 4.f);
        if (floor <= INVALID_HEIGHT || std::abs(floor - approach.GetPositionZ()) > 1.6f)
            continue;
        approach.m_positionZ = floor + .05f;
        Move(player, approach);
        if (player.IsWithinLOSInMap(&prisoner))
            return;
    }
    std::cout << "SITE could not reach " << prisoner.GetDBTableGUIDLow() << " at " << prisoner.GetPositionZ() << '\n';
    Require(false, "The prisoner could not be approached on the Legion map floor");
}

void Release(LootPlayer& player, Creature& prisoner, uint32 quest, int32 nextCount)
{
    Approach(player, prisoner);
    Require(prisoner.HasAura(BallAndChain) && prisoner.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "The captive was missing its original chain or interaction");
    Click(player, prisoner);
    Require(player.GetQuestObjectiveData(quest,Prisoner) == nextCount && !prisoner.HasAura(BallAndChain) &&
        !prisoner.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "Release failed to count or clear the chains once");
    Click(player, prisoner);
    Require(player.GetQuestObjectiveData(quest,Prisoner) == nextCount, "A released prisoner counted twice");
}

void Republish(Creature& prisoner)
{
    prisoner.Update(3100);
    prisoner.Update(5100);
    Require(!prisoner.IsAlive(), "The freed prisoner remained available indefinitely");
    prisoner.Respawn(false, 0);
    for (unsigned elapsed = 0; elapsed < 2000 && !prisoner.HasAura(BallAndChain); elapsed += 100)
        prisoner.Update(100);
    if (!prisoner.IsAlive() || !prisoner.HasAura(BallAndChain) || !prisoner.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
        std::cout << "SITE respawn " << prisoner.GetDBTableGUIDLow() << " state=" << unsigned(prisoner.getDeathState())
            << " aura=" << prisoner.HasAura(BallAndChain) << " click=" << prisoner.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK)
            << " world=" << prisoner.IsInWorld() << " despawn=" << prisoner.IsDespawn() << '\n';
    Require(prisoner.IsAlive() && prisoner.HasAura(BallAndChain) &&
        prisoner.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "A real respawn did not restore the captive interaction");
}

void CheckPrisoners()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=870 AND areaId=6124 AND id=60038");
    Require(bool(rows), "Could not read the number of prisoners at Fire Camp Ordo");
    if (baseline)
    {
        Require(rows->Fetch()[0].GetUInt32() == 0, "The original map unexpectedly had prisoners at Fire Camp Ordo");
        std::cout << "EXPECTED COUNTERFACTUAL: no Pandaren Prisoners in the original camp fixture\n";
        return;
    }
    Require(rows->Fetch()[0].GetUInt32() == std::size(Prisoners), "The camp must load the eleven original prisoner slots once");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30514,30515,30596,30615,30650,30655)");
    LoadBarrensQuests(sql.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=870 AND (id=60038 OR guid IN(214504,240774,214468,240756,212568))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=870 AND areaId=6124 AND id=211446");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=60038");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry=60038) OR (SourceTypeOrReferenceId=18 AND SourceGroup=60038) OR (SourceTypeOrReferenceId=23 AND SourceGroup=5841 AND SourceEntry IN(16,17,19,20))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=5841 AND entry IN(1,16,17,19,20)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(60027,60038)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30650,30655)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30650,30655)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 520000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 85000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    LoadGameObjectModelList(sWorld->GetDataPath());
    auto map = std::make_unique<Map>(MapId, 320, 0, DIFFICULTY_NONE);
    auto tsulan = FindActor(*map, 63542, 214504);
    auto shiao = FindActor(*map, 63535, 240774);
    auto taylor = FindActor(*map, 59441, 214468);
    auto nazgrim = FindActor(*map, 59442, 240756);
    auto bindings = FindActor(*map, 60027, 212568);
    Require(tsulan && shiao && taylor && nazgrim && bindings && bindings->GetVehicleKit(), "The elders, faction leaders or unrelated bindings did not load");

    Group group;
    LootPlayer alliance(KeepSession(*map, "Ordo Alliance"), *map, 81, tsulan->GetPosition());
    LootPlayer partner(KeepSession(*map, "Ordo Partner"), *map, 82, tsulan->GetPosition());
    LootPlayer horde(KeepSession(*map, "Ordo Horde"), *map, 83, shiao->GetPosition());
    for (auto player : {&alliance, &partner, &horde})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(90);
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(player == &horde ? HordeBase : AllianceBase);
        player->GetPhaseMgr().Recalculate();
    }
    AcceptAfterPrerequisite(alliance, *tsulan, AllianceQuest, AlliancePrior);
    AcceptAfterPrerequisite(partner, *tsulan, AllianceQuest, AlliancePrior);
    AcceptAfterPrerequisite(horde, *shiao, HordeQuest, HordePrior);

    std::vector<Creature*> camp;
    for (auto guid : Prisoners)
    {
        auto prisoner = FindActor(*map, Prisoner, guid);
        Require(prisoner && prisoner->GetCreatureData()->areaId == Ordo, "An archived prisoner is missing from its camp");
        if (std::getenv("OPTIONAL_OBJECTIVES_GEOMETRY"))
        {
            float const x = prisoner->GetPositionX(), y = prisoner->GetPositionY(), z = prisoner->GetPositionZ();
            std::cout << "SITE " << guid << " archive " << x << ' ' << y << ' ' << z << " floor";
            for (float dx : {-1.6f, 0.f, 1.6f})
                for (float dy : {-1.6f, 0.f, 1.6f})
                    std::cout << ' ' << map->GetHeight(x + dx, y + dy, z + 1.f, true, 30.f);
            std::cout << '\n';
            continue;
        }
        Approach(alliance, *prisoner);
        camp.push_back(prisoner);
    }
    if (std::getenv("OPTIONAL_OBJECTIVES_GEOMETRY"))
        return;
    for (auto player : {&alliance, &partner})
        player->SetGroup(&group, 0);
    for (int32 i = 0; i != 8; ++i)
    {
        auto prisoner = camp[i];
        Move(partner, prisoner->GetPosition());
        Move(horde, prisoner->GetPosition());
        Release(alliance, *prisoner, AllianceQuest, i + 1);
        Require(partner.GetQuestObjectiveData(AllianceQuest,Prisoner) == i + 1 && !horde.GetQuestObjectiveData(HordeQuest,Prisoner),
            "Native group credit was lost or leaked to an unrelated player");
        Click(horde, *prisoner);
        Require(!horde.GetQuestObjectiveData(HordeQuest,Prisoner), "A released prisoner credited a second attempt from the other faction");
        Republish(*prisoner);
    }
    alliance.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    for (int32 i = 0; i != 8; ++i)
        Release(horde, *camp[i], HordeQuest, i + 1);
    for (auto player : {&alliance, &partner, &horde})
    {
        auto& giver = player == &horde ? *nazgrim : *taylor;
        auto quest = player == &horde ? HordeQuest : AllianceQuest;
        Move(*player, giver.GetPosition());
        Reward(*player, giver, quest);
        Require(player->GetQuestRewardStatus(quest), "The original faction leader did not accept eight rescues");
    }
    Approach(alliance, *camp.back());
    Click(alliance, *camp.back());
    Require(camp.back()->HasAura(BallAndChain), "A rewarded quest could still release a new captive");
    std::cout << "PASS all eleven camp sites, native rescue and respawn, eligible group and both faction rewards\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPrisoners, false); }
