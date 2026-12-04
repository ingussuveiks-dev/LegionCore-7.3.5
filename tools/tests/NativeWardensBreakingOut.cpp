#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Conversation.h"
#include "ConversationData.h"
#include "TemporarySummon.h"

void AddSC_warden_prison();

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Cells = 7873, QuestId = 38672;
constexpr uint32 Altruis = 99632, Kayn = 99631;

void LoadBreakingOut(bool baseline)
{
    LoadBarrensQuests(
#include "NativeWardensBreakingOut.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(366418,366424,366425,366382,366398)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(131109,131113,131118,131119,131125)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38669,38672)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=38672");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(103655,103658)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=195075 AND area=7873 AND quest_start=38672");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=195075");
    if (baseline)
    {
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end=38672,quest_end_status=64 WHERE spell=195075");
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id=195075");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Maiev's original offer strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellAreas();
    sConversationDataStore->LoadConversationData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    HashMapHolder<Conversation>::SetSize(64);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Prison,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Prison,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_warden_prison();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
}

Creature& Actor(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->zoneId == Zone, "An original prison actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, placement->id, spawn));
    Require(actor && actor->IsAlive(), "An original prison actor did not publish");
    return *actor;
}

GameObject& Object(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original weapon or lever placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Prison, placement->id, spawn));
    Require(object && object->isSpawned(), "An original weapon or lever did not publish");
    object->Update(1000);
    return *object;
}

void Update(LootPlayer& player, Creature& kaynCell, Creature& altruisCell, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.SetPhaseId(kaynCell.GetPhases(), false);
        player.Unit::Update(100);
        kaynCell.AI()->MoveInLineOfSight_Safe(&player);
        altruisCell.AI()->MoveInLineOfSight_Safe(&player);
        for (auto entry : {Altruis, Kayn})
            if (auto actor = Owned(player, entry))
                actor->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void OpenCell(LootPlayer& player, Creature& cell)
{
    Move(player, cell.GetPosition());
    player.SetPhaseId(cell.GetPhases(), false);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = cell.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void CheckBreakingOut()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeWardensBreakingOut.Baseline", false);
    LoadBreakingOut(baseline);
    for (uint8 race : {RACE_NIGHTELF, RACE_BLOODELF})
    {
        Map map(Prison, 386720 + race, 0, DIFFICULTY_NONE);
        auto& maiev = Actor(map, 366418);
        auto& kaynCell = Actor(map, 366424);
        auto& altruisCell = Actor(map, 366425);
        auto& lever = Object(map, 131125);
        Object(map, 131118);
        Object(map, 131119);

        LootPlayer player(KeepSession(map, "Breaking Out participant"), map, 1040, maiev.GetPosition());
        LootPlayer observer(KeepSession(map, "Breaking Out bystander"), map, 1041, lever.GetPosition());
        for (auto visitor : {&player, &observer})
        {
            visitor->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
            PrepareVisitor(*visitor, race);
            visitor->SetLevel(98);
            visitor->SetRewardedQuest(38669);
            visitor->UpdateZone(Zone, Cells);
        }
        player.SetPhaseId(maiev.GetPhases(), false);
        Accept(player, maiev, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Maiev did not offer Breaking Out");
        auto count = [&player](uint32 entry) { return player.GetQuestObjectiveData(QuestId, entry); };

        auto& first = race == RACE_NIGHTELF ? altruisCell : kaynCell;
        auto& second = race == RACE_NIGHTELF ? kaynCell : altruisCell;
        uint32 const firstFreed = first.GetEntry() == 103655 ? 92849 : 92848;
        uint32 const firstEscort = first.GetEntry() == 103655 ? Altruis : Kayn;
        OpenCell(player, first);
        Update(player, kaynCell, altruisCell, 1400);
        if (!count(firstFreed))
        {
            uint32 const unlock = first.GetEntry() == 103655 ? 184012 : 177803;
            auto click = sObjectMgr->GetSpellClickInfoMapBounds(first.GetEntry());
            std::cout << "Cell " << first.GetEntry() << " rows=" << std::distance(click.first, click.second)
                << " cast=" << player.CastSpell(&first, unlock, false) << " area=" << player.GetAreaId() << '\n';
        }
        Require(count(firstFreed) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
            "The native spell click did not free the first prisoner");
        if (!baseline)
        {
            auto actor = Owned(player, firstEscort);
            Require(actor && actor->HasQuestObjectScope() && !observer.canSeeOrDetect(actor), "The opened cell did not create an owner-scoped escort");
            actor->ToTempSummon()->UnSummon();
            map.RemoveAllObjectsInRemoveList();
            Update(player, kaynCell, altruisCell, 4200);
            Require(Owned(player, firstEscort) != nullptr, "An actual freed prisoner was not recovered after escort loss");
        }

        OpenCell(player, second);
        Update(player, kaynCell, altruisCell, 1400);
        uint32 const secondEscort = second.GetEntry() == 103655 ? Altruis : Kayn;
        std::cout << "Second cell " << second.GetEntry() << ' ' << second.GetDBTableGUIDLow() << " player area=" << player.GetAreaId()
            << " distance=" << player.GetDistance(&second) << " phase=" << player.InSamePhase(&second) << " class=" << unsigned(player.getClass())
            << " alive=" << player.IsAlive() << " pending=" << player.HasPendingTeleport() << " status=" << unsigned(player.GetQuestStatus(QuestId))
            << " script=" << sObjectMgr->GetScriptName(second.GetScriptId()) << " summons=" << player.GetSummonList(secondEscort)->size()
            << " native credits=" << count(92848) << ',' << count(92849) << '\n';
        if (auto actor = Owned(player, secondEscort))
            std::cout << "Second escort after unlock " << actor->GetEntry() << ' ' << actor->GetPositionX() << ' '
                << actor->GetPositionY() << ' ' << actor->GetPositionZ() << '\n';
        Move(player, lever.GetPosition());
        Update(player, kaynCell, altruisCell, 6000);
        if (auto actor = Owned(player, secondEscort))
            std::cout << "Second escort at reward " << actor->GetEntry() << ' ' << actor->GetPositionX() << ' '
                << actor->GetPositionY() << ' ' << actor->GetPositionZ() << '\n';
        std::cout << "Breaking Out counts " << count(92848) << ' ' << count(92849) << ' ' << count(112276) << ' '
            << count(112277) << ' ' << count(99326) << ' ' << count(112287) << '\n';
        Require(count(92848) == 1 && count(92849) == 1, "One native cell unlock was lost");
        if (baseline)
        {
            Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !count(112276) && !count(112277),
                "The prior script did not reproduce completion with the weapon objectives still empty");
            continue;
        }
        Require(count(112276) == 1 && count(112277) == 1 && count(99326) == 1 && count(112287) == 1 &&
            player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The original weapons and rendezvous did not finish Breaking Out");
        player.UpdateArea(Cells);
        Conversation* reunion = nullptr;
        for (uint32 low = 0; low < 64; ++low)
            if (auto story = HashMapHolder<Conversation>::FindLow(low); story && story->GetEntry() == 506 &&
                story->GetCasterGUID() == player.GetGUID())
                reunion = story;
        Require(reunion && reunion->IsInWorld() && player.HasAura(195075), "The original lever-ready conversation did not publish");
        player.SetPhaseId(lever.GetPhases(), false);
        Reward(player, lever, QuestId);
        Require(player.GetQuestRewardStatus(QuestId), "The native lever did not reward Breaking Out");
        reunion->Remove();
        map.RemoveAllObjectsInRemoveList();

        auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
        observer.AddQuest(quest, nullptr);
        for (auto const& objective : quest->GetObjectives())
            if (objective.ObjectID == 92848 || objective.ObjectID == 92849)
                observer.SetQuestObjectiveData(quest, &objective, 1);
        observer.SetQuestStatus(QuestId, QUEST_STATUS_COMPLETE);
        observer.SetPhaseId(lever.GetPhases(), false);
        Require(!observer.CanRewardQuest(quest, false) && observer.CastSpell(&observer, 195075, false) != SPELL_CAST_OK,
            "An old complete status bypassed the missing weapon and reunion guards");
        kaynCell.AI()->MoveInLineOfSight_Safe(&observer);
        Require(observer.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && Owned(observer, Kayn),
            "The real previously opened cell did not resume an old incomplete escape");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: both native cell clicks alone completed the old quest with neither weapon recovered\n" :
        "PASS native Breaking Out: actual cell clicks, escorted weapon pickup, recovery, both orders and lever reward\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckBreakingOut, false);
}
