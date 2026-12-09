#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "GameObjectPackets.h"
#include "Group.h"
#include "PhaseMgr.h"

void AddSC_umbrafen_gather_spore();

namespace
{
constexpr uint32 Zone = 6719;

void LoadUmbrafen()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34781,34782,34783,34784,34787)");
    LoadBarrensQuests(query.c_str(), 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE "
        "guid IN(353160,310256,310261,310264,310265,310301,310304,310306,310307,310311,310348,310350,310351,310352)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=118781");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34784)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34784)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=82328");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry=55");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry=55) "
        "OR (SourceTypeOrReferenceId=18 AND SourceGroup=82328 AND SourceEntry=166018)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=166018");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_umbrafen_gather_spore();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();


    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& FindShimmershroom(LootPlayer& player)
{
    auto const* placement = sObjectMgr->GetGOData(118781);
    Require(placement, "An original workshop object placement is missing");
    Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* object = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, 232533, 118781));
    Require(object && object->isSpawned(), "An original workshop object did not load");
    object->Update(3000);
    Require(object->getLootState() == GO_READY, "The original workshop object did not enter its ready state");
    return *object;
}

void CheckUmbrafen()
{
    LoadUmbrafen();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto const origin = SpawnPoint(353160);
    LootPlayer player(KeepSession(field,"Umbrafen collector"), field, 347840, origin);
    LootPlayer partner(KeepSession(field,"Umbrafen partner"), field, 347841, origin);
    for (LootPlayer* member : {&player, &partner})
    {
        PrepareVisitor(*member,RACE_HUMAN);
        member->SetLevel(91);
        member->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP,sObjectMgr->GetXPForLevel(member->getLevel()));
        member->GetAchievementMgr()->CheckAllAchievementCriteria(member);
        member->SetRewardedQuest(34783);
        member->UpdateZone(Zone,7119);
        member->GetPhaseMgr().Recalculate();
        member->GetPhaseMgr().Update();
    }

    auto& naielle = FindActor(player,80079,353160);
    Accept(player,naielle,34784);
    Require(player.GetQuestStatus(34784) == QUEST_STATUS_INCOMPLETE,"The original Naielle did not offer Fun with Fungus");

    auto originalSpore = [&](uint64 spawn)
    {
        auto* spore = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116,82328,spawn));
        Require(spore && spore->IsAlive(),"An original Umbrafen spore did not load");
        return spore;
    };
    auto interact = [&](LootPlayer& collector, uint64 spawn)
    {
        WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
        click.SpellClickUnitGuid = ObjectGuid::Create<HighGuid::Creature>(1116,82328,spawn);
        collector.GetSession()->HandleSpellClick(click);
        Advance(collector,1700);
    };

    Move(player,SpawnPoint(310256));
    player.UpdateZone(Zone,7225);
    auto* sample = originalSpore(310256);
    interact(player,310256);
    player.CastSpell(sample,166018,true);
    Advance(player,1700);
    Require(!player.GetQuestObjectiveData(34784,91062) && sample->IsAlive() && !sample->IsDespawn(),
        "An undisguised click or direct spell advanced the quest or consumed the spore");

    auto& mushroom = FindShimmershroom(player);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = mushroom.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Advance(player,1500);
    Require(player.HasAura(165892),"The original Shimmershroom did not apply its disguise");
    interact(player,310256);
    Require(!player.GetQuestObjectiveData(34784,91062) && sample->IsAlive() && !sample->IsDespawn(),
        "The distant disguised click advanced the quest or consumed the spore");

    Accept(partner,naielle,34784);
    Require(partner.GetQuestStatus(34784) == QUEST_STATUS_INCOMPLETE,"The nearby partner could not accept Fun with Fungus");
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(347840, 0);
    for (LootPlayer* member : {&player,&partner})
    {
        member->SetGroup(&party,0);
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        Move(*member,SpawnPoint(310256));
        member->UpdateZone(Zone,7225);
    }
    interact(player,310256);
    Require(player.GetQuestObjectiveData(34784,91062) == 1 && partner.GetQuestObjectiveData(34784,91062) == 1,
        "A single original spore did not award exactly one credit to both nearby party members");
    if (auto* object = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116,82328,310256)))
        Require(object->IsDespawn() || !object->IsAlive(), "The successfully collected spore remained usable");
    interact(player,310256);
    Require(player.GetQuestObjectiveData(34784,91062) == 1 && partner.GetQuestObjectiveData(34784,91062) == 1,
        "Repeating the packet on the consumed spore credited it again");
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);

    for (uint64 spawn : {310261u,310264u,310265u,310301u,310304u,310306u,310307u,310311u,
            310348u,310350u,310351u})
    {
        Move(player,SpawnPoint(spawn));
        originalSpore(spawn);
        interact(player,spawn);
    }
    Require(player.GetQuestStatus(34784) == QUEST_STATUS_COMPLETE,"The twelve original spores did not finish Fun with Fungus");
    Move(player,SpawnPoint(310352));
    auto* spare = originalSpore(310352);
    interact(player,310352);
    Require(spare->IsAlive() && !spare->IsDespawn(),"A finished collector consumed another player's spore");
    Move(player,origin);
    player.UpdateZone(Zone,7119);
    Reward(player,naielle,34784);
    Require(player.GetQuestRewardStatus(34784),"The original Naielle did not reward Fun with Fungus");

    partner.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original Shimmershroom, guarded personal and party spore credit, twelve spore collections and Naielle turn-in\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckUmbrafen, false); }
