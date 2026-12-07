#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "SmartAI.h"

namespace
{
constexpr uint32 Tanaan = 1464;
constexpr uint32 EyeQuest = 38274;
constexpr uint32 Prerequisite = 38272;
constexpr uint32 ChieftainEye = 122575;
constexpr uint32 KilroggEye = 122574;

void LoadRitualInputs()
{
    LoadBarrensQuests(
#include "NativeEyeOfKilroggRitual.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN (297741,11330897)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38274");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=38274");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map IN (1464,1774) AND id=241611");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=241611");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN (241611,91324,91390,91421,91475,91542,91573,92318,9142100,9154200)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN (91324,91390,91421,91475,91542,91573,92318)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=17 AND SourceEntry=189037) OR (SourceTypeOrReferenceId=23 AND SourceGroup=6723 AND SourceEntry BETWEEN 15 AND 17)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE ABS(spell_trigger) IN (189037,188440,184282,181680,181681,181672,181682,181673)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN (181673,181682,182942,181727)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN (91542,91573,92318)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6723 AND entry BETWEEN 15 AND 17");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadPhaseDefinitions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Tanaan,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tanaan,{}}});
}

struct RitualPet : LootPet
{
    RitualPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void ClickRitual(LootPlayer& player, GameObject const& go)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = go.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void ReadyForRitual(LootPlayer& player, Creature& giver, GameObject& ritual, uint8 race)
{
    Move(player, giver.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(100);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Prerequisite);
    Accept(player, giver, EyeQuest);
    Require(player.GetQuestStatus(EyeQuest) == QUEST_STATUS_INCOMPLETE, "Missing active quest");
    for (auto item : {ChieftainEye, KilroggEye})
    {
        uint32 const needed = item == ChieftainEye ? 5 : 1;
        uint32 const carried = player.GetItemCount(item, false);
        if (carried >= needed)
            continue;
        ItemPosCountVec position;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, item, needed - carried) == EQUIP_ERR_OK &&
            player.StoreNewItem(position, item, true), "Cannot stage the separately tested item receipt");
    }
    Move(player, ritual.GetPosition());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    Require(player.InSamePhase(&ritual) && player.IsWithinLOSInMap(&ritual), "Native ritual site is unreachable");
}

void CheckRitual()
{
    LoadRitualInputs();
    Map map(Tanaan, 539, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetCreatureData(297741);
    Require(placement, "Missing Braknoth");
    map.LoadGrid(placement->posX, placement->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, 91324, 297741));
    Require(giver && giver->hasQuest(EyeQuest), "Missing Braknoth offer");
    auto const* spawn = sObjectMgr->GetGOData(116234);
    Require(spawn && spawn->id == 241611, "Missing the original ritual site");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto ritual = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Tanaan, 241611, 116234));
    Require(ritual, "Missing ritual actor");
    ritual->Update(5000);
    bool const baseline = std::getenv("EYE_RITUAL_BASELINE") != nullptr;
    LootPlayer player(KeepSession(map, "Eye Ritual visitor"), map, 834, giver->GetPosition());
    LootPlayer second(KeepSession(map, "Eye Ritual second visitor"), map, 835, giver->GetPosition());
    ReadyForRitual(player, *giver, *ritual, RACE_HUMAN);
    ReadyForRitual(second, *giver, *ritual, RACE_ORC);
    if (!baseline)
    {
        Move(second, giver->GetPosition());
        ClickRitual(second, *ritual);
        Require(!second.HasAura(189037), "A distant request started the ritual");
        Move(second, ritual->GetPosition());
        ClickRitual(second, *ritual);
        Tick(second, 6000);
        Require(second.GetSummonList(91542)->size() == 1, "The original scene did not begin");
        WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        remove.Entry = second.FindQuestSlot(EyeQuest);
        second.GetSession()->HandleQuestLogRemoveQuest(remove);
        Require(!second.IsActiveQuest(EyeQuest) && !second.HasAura(181681) && !second.HasAura(181672),
            "Abandonment retained the prior ritual controller");
        map.RemoveAllObjectsInRemoveList();
        ClickRitual(second, *ritual);
        Require(!second.HasAura(189037), "An abandoned quest started another vision");
        ReadyForRitual(second, *giver, *ritual, RACE_ORC);
    }
    ClickRitual(player, *ritual);
    ClickRitual(second, *ritual);
    ClickRitual(player, *ritual);
    Require(player.HasAura(189037) && second.HasAura(189037) != baseline, "The ritual did not honor independent interactions");
    for (uint32 time = 0; time <= 57000; time += 100)
    {
        player.Unit::Update(100);
        second.Unit::Update(100);
        for (auto entry : {91390, 91542, 91475})
        {
            std::list<Creature*> actors;
            player.GetCreatureListWithEntryInGrid(actors, entry, 70.0f);
            for (auto actor : actors)
                actor->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    for (auto visitor : {&player, &second})
    {
        auto other = visitor == &player ? &second : &player;
        std::list<Creature*> eyes;
        visitor->GetCreatureListWithEntryInGrid(eyes, 91475, 70.0f);
        auto const choose = std::find_if(eyes.begin(), eyes.end(), [visitor](Creature* who) { return who->CanTargetQuestObject(visitor); });
        Require(choose != eyes.end(), "Original Eye actor not found for the visitor");
        auto& eye = **choose;
        bool const sharing = eye.CanTargetQuestObject(other);
        std::cout << "SITE Eye z=" << eye.GetPositionZ() << " ground=" << map.GetHeight(eye.GetPositionX(), eye.GetPositionY(), eye.GetPositionZ(), true, 55.f)
                  << " seen=" << visitor->canSeeOrDetect(&eye) << other->canSeeOrDetect(&eye)
                  << " targetable=" << !sharing << " health=" << eye.GetHealth() << " victim=" << (eye.getVictim() != nullptr) << '\n';
        Require(sharing == baseline && visitor->canSeeOrDetect(&eye) && other->canSeeOrDetect(&eye) == baseline,
            "Eye visibility did not match the actual accepted attempt");
        Move(*visitor, eye.GetPosition());
        if (visitor == &player)
        {
            RitualPet pet(*visitor, map);
            pet.setFaction(visitor->getFaction());
            pet.DealDamage(&eye, std::max(eye.GetHealth(), eye.GetHealth(&pet)));
        }
        else
            visitor->DealDamage(&eye, std::max(eye.GetHealth(), eye.GetHealth(visitor)));
        Advance(*visitor, 250);
        auto const credit = visitor->GetQuestObjectiveData(EyeQuest, 91475);
        size_t const arioks = visitor->GetSummonList(92318)->size();
        std::cout << "SITE death=" << !eye.IsAlive() << " credit=" << credit << " Ariok=" << arioks << '\n';
        Require(!eye.IsAlive() && credit == 1, "Actual death did not progress the owner's objective");
        Require(arioks == size_t(!baseline), "Death did not summon exactly one player-owned escort");
        if (baseline)
        {
            std::cout << "EXPECTED COUNTERFACTUAL: one shared interaction, public Eye, and the pet kill did not escort the owner\n";
            return;
        }
        visitor->GetPhaseMgr().Recalculate();
        auto const* placement = sObjectMgr->GetCreatureData(11330897);
        Require(placement, "Missing the original Ariok turn-in placement");
        map.LoadGrid(placement->posX, placement->posY);
        auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, 92317, 11330897));
        Require(receiver && receiver->hasInvolvedQuest(EyeQuest), "Missing the original Ariok turn-in relation");
        Move(*visitor, receiver->GetPosition());
        Require(visitor->InSamePhase(receiver), "Completed quest did not expose Ariok's turn-in phase");
        Reward(*visitor, *receiver, EyeQuest);
        Require(visitor->GetQuestRewardStatus(EyeQuest) && !visitor->HasItemCount(KilroggEye), "Ariok did not reward the quest");
    }
    std::cout << "PASS simultaneous ritual, two private Eyes, player and pet kills, abandonment retry, eligible escort and original phased reward\n";
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRitual, false); }
