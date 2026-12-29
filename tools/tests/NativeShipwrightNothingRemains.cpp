#define TANAAN_COUNCIL_NATIVE_SUPPORT_ONLY
#include "NativeTanaanCouncil.cpp"
#undef TANAAN_COUNCIL_NATIVE_SUPPORT_ONLY

#include "MapManager.h"
#include "MovementPackets.h"
#include "PhaseMgr.h"
#include "InstanceSaveMgr.h"
#include "SpellPackets.h"

void AddSC_garrison_general();

struct DockReturnMapsTag
{
    using Type = std::vector<Map*> MapManager::*;
    friend Type Access(DockReturnMapsTag);
};
template struct FixtureAccess<DockReturnMapsTag, &MapManager::i_maps>;

namespace
{
constexpr uint32 Draenor = 1116, Hearthstone = 171253, RoarkEntry = 91242, RoarkSpawn = 11039627;
constexpr uint32 AllianceNothing = 38258, HordeNothing = 38573, AllianceBuild = 38259, HordeBuild = 38574;
constexpr uint32 HearthstoneTestWindow = 15000;

void LoadDockReturn()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11039627,261238,261350)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38258,38259,38573,38574)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38258,38259,38573,38574)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=171253");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6721 AND entry=62");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=6721 AND SourceEntry=62");
    for (char const* table : {"creature", "creature_queststarter", "creature_questender", "spell_script_names", "phase_definitions", "conditions"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The return fixture requires isolated data");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38256,38258,38259,38572,38573,38574)");
    LoadBarrensQuests(sql.c_str(), 6);
    auto predecessors = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(38258,38259,38573,38574)");
    Require(predecessors && predecessors->GetRowCount() == 4, "The original return quest prerequisites are missing");
    do
    {
        auto* fields = predecessors->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetUInt32());
    } while (predecessors->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360530);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11039900);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(11039800);
    sObjectMgr->LoadCreatures();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{Draenor, {}}, {AllianceCouncil.Map, {}}, {HordeCouncil.Map, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor, {}}, {AllianceCouncil.Map, {}}, {HordeCouncil.Map, {}}});
}

void CheckDockReturn(Council const& faction)
{
    bool const horde = faction.Map == HordeCouncil.Map;
    uint32 const character = 360520 + uint32(horde);
    uint32 const neighbor = character + 2;
    uint32 const quest = horde ? HordeNothing : AllianceNothing;
    uint32 const previous = horde ? 38572 : 38256;
    uint32 const next = horde ? HordeBuild : AllianceBuild;
    Map world(Draenor, 346, 0, DIFFICULTY_NONE);
    MapInstanced parent(faction.Map, 346);
    GarrisonMap home(faction.Map, 346, character, &parent, ObjectGuid::Create<HighGuid::Player>(character));
    GarrisonMap otherHome(faction.Map, 346, neighbor, &parent, ObjectGuid::Create<HighGuid::Player>(neighbor));
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(Draenor) && !maps.at(faction.Map), "The return test needs isolated map slots");
    maps.at(Draenor) = &world;
    maps.at(faction.Map) = &parent;
    parent.m_GarrisonedMaps.emplace(neighbor, &otherHome);
    parent.m_GarrisonedMaps.emplace(character, &home);
    struct Detach
    {
        std::vector<Map*>& Maps;
        MapInstanced& Parent;
        uint32 Character;
        uint32 Neighbor;
        ~Detach()
        {
            Parent.m_GarrisonedMaps.erase(Character);
            Parent.m_GarrisonedMaps.erase(Neighbor);
            Maps.at(Parent.GetId()) = nullptr;
            Maps.at(Draenor) = nullptr;
        }
    } detach{maps, parent, character, neighbor};

    Position const origin{8680.27f, 928.042f, 56.589f};
    LootPlayer traveler(KeepSession(world, "Roark's garrison messenger"), world, character, origin);
    struct Unbind
    {
        LootPlayer& Traveler;
        uint32 MapId;
        ~Unbind()
        {
            Traveler.UnbindInstance(MapId, DIFFICULTY_NORMAL);
            sInstanceSaveMgr->UnloadInstanceSave(Traveler.GetGUIDLow());
        }
    } unbind{traveler, faction.Map};
    PrepareVisitor(traveler, horde ? RACE_ORC : RACE_HUMAN);
    OwnSite(traveler, faction.Map);
    traveler.SetLevel(100);
    traveler.GetSession()->SetServerControlledPlayer();
    traveler.GetSession()->SetMap(&world);
    traveler.GetZoneAndAreaId(traveler.m_zoneId, traveler.m_areaId);
    traveler.GetPhaseMgr().Recalculate();
    traveler.GetPhaseMgr().Update();
    auto* roark = world.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, RoarkEntry, RoarkSpawn));
    Require(roark && roark->hasQuest(quest), "The original dock-side messenger offer is missing");
    Accept(traveler, *roark, quest);
    Require(!traveler.IsActiveQuest(quest), "Roark opened the return quest before receiving Knar's plans");
    traveler.SetRewardedQuest(previous);
    traveler.GetPhaseMgr().Recalculate();
    traveler.GetPhaseMgr().Update();
    Accept(traveler, *roark, quest);
    Require(traveler.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The original Roark did not send the messenger home");

    Require(traveler.CastSpell(&traveler, Hearthstone, false) == SPELL_CAST_OK, "The native garrison Hearthstone did not begin");
    traveler.Unit::Update(1000);
    Require(traveler.IsNonMeleeSpellCast(false) && !traveler.IsBeingTeleportedFar(), "The Hearthstone must still be casting before cancellation");
    WorldPackets::Spells::CancelCast cancel{WorldPacket(CMSG_CANCEL_CAST)};
    cancel.SpellID = Hearthstone;
    traveler.GetSession()->HandleCancelCast(cancel);
    for (uint32 t = 0; t < HearthstoneTestWindow && !traveler.IsBeingTeleportedFar(); t += 100)
        traveler.Unit::Update(100);
    Require(!traveler.IsBeingTeleportedFar() && traveler.GetMap() == &world &&
        traveler.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !traveler.GetQuestRewardStatus(quest),
        "A canceled Hearthstone left the docks or changed the report's reward state");

    Require(traveler.CastSpell(&traveler, Hearthstone, false) == SPELL_CAST_OK, "The same traveler could not retry the canceled Hearthstone");
    for (uint32 t = 0; t < HearthstoneTestWindow && !traveler.IsBeingTeleportedFar(); t += 100)
        traveler.Unit::Update(100);
    Require(traveler.IsBeingTeleportedFar() && traveler.GetTeleportDest().GetMapId() == faction.Map && traveler.GetMap() == &world,
        "The original Hearthstone did not request the faction garrison");
    WorldPackets::Movement::SuspendTokenResponse suspend{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
    traveler.GetSession()->HandleSuspendTokenResponse(suspend);
    WorldPackets::Movement::WorldPortResponse load{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    traveler.GetSession()->HandleWorldPortResponse(load);
    Require(traveler.GetMap() == &home && traveler.IsInWorld(), "The Hearthstone did not arrive in the owner's garrison");
    Require(traveler.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !traveler.GetQuestRewardStatus(quest) && !traveler.IsActiveQuest(next),
        "Arriving in the garrison did not preserve the pending report and construction quest gate");

    Position const desk = horde ? Position{5557.55f, 4610.41f, 141.8f} : Position{1945.88f, 327.188f, 90.3638f};
    MoveVisitor(home, traveler, desk);
    traveler.GetZoneAndAreaId(traveler.m_zoneId, traveler.m_areaId);
    auto* leader = traveler.FindNearestCreature(faction.Leader, 6.f);
    Require(leader && leader->hasInvolvedQuest(quest) && leader->hasQuest(next), "The original faction leader did not receive the report");
    Accept(traveler, *leader, next);
    Require(!traveler.IsActiveQuest(next), "All Hands on Deck opened before the real report was delivered");
    TurnInCouncil(traveler, *leader, quest);
    Require(traveler.GetQuestRewardStatus(quest), "The original faction leader did not award Nothing Remains");
    Accept(traveler, *leader, next);
    Require(traveler.IsActiveQuest(next), "The original leader did not offer All Hands on Deck");
    std::cout << "PASS Nothing Remains, canceled Hearthstone retry, own garrison, faction reward and All Hands on Deck for " << quest << '\n';
}

void CheckDockReturns()
{
    LoadDockReturn();
    CheckDockReturn(AllianceCouncil);
    CheckDockReturn(HordeCouncil);
}
}

#ifndef NOTHING_REMAINS_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDockReturns, false); }
#endif
