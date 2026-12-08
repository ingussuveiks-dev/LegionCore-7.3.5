#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AreaTriggerData.h"
#include "AreaTrigger.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectModel.h"
#include "InstanceSaveMgr.h"
#include "LFGMgr.h"
#include "MapInstanced.h"
#include "QuestPackets.h"
#include "ScriptsData.h"
#include "../../src/server/scripts/Pandaria/TempleJadeSerpent/temple_of_jade_serpent.h"

void AddSC_boss_sha_of_doubt();
void AddSC_instance_temple_of_jade_serpent();

namespace
{
using namespace LinFamilyScrollQuest;
constexpr uint32 LostSecret = 33020;
constexpr uint32 TempleMap = LinFamilyScrollQuest::MapId;
constexpr uint32 DefeatGhost = 33107;
constexpr uint32 ReturnToHalfhill = 33021;
constexpr uint32 Sha = 56439;
constexpr uint32 Ghost = 72726;
constexpr uint32 NoodleSecrets = 33018;
constexpr uint32 OldSign = 221376;
constexpr uint32 LinChaoWei = 72426;
constexpr uint32 Pandaria = 870;
Position const ScrollApproach{907.f, -2694.f, 193.812f};
Position const SignApproach{-504.932f, -5333.42f, 6.394f};
Position const LinApproach{-948.763f, -5070.81f, 2.05555f};

struct Member
{
    Member(Player& player, Map& map) : PlayerRef(player), Dungeon(map) { player.GetMapRef().link(&map, &player); }
    ~Member()
    {
        PlayerRef.UnbindInstance(Dungeon.GetId(), Dungeon.GetDifficultyID(), true);
        PlayerRef.GetMapRef().unlink();
    }
    Player& PlayerRef;
    Map& Dungeon;
};

struct Party
{
    Party(Player& leader, Player& companion) : Participants{&leader, &companion}
    {
        GroupData.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(leader.GetGUIDLow(), 0);
        for (auto* player : Participants)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(GroupData.GetMemberSlots()).push_back(slot);
            player->SetGroup(&GroupData, 0);
        }
        sGroupMgr->AddGroup(&GroupData);
    }

    ~Party()
    {
        for (auto* player : Participants)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&GroupData);
    }

    Group GroupData;
    std::array<Player*, 2> Participants;
};

void LoadScroll(std::string const& migration, bool checkTrail)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33018,33020,33107,33021)");
    ShadowWorldTable("quest_template_addon", "ID IN(33018,33020,33107,33021)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33018,33020,33107,33021)");
    ShadowWorldTable("gameobject_queststarter", checkTrail ? "(id,quest) IN((221413,33107),(221376,33018))" : "id=221413 AND quest=33107");
    ShadowWorldTable("gameobject_questender", "id=221413 AND quest=33020");
    ShadowWorldTable("creature_template", checkTrail ? "entry IN(56439,72726,56792,72426)" : "entry IN(56439,72726,56792)");
    ShadowWorldTable("creature", checkTrail ? "(map,guid) IN((960,198688),(870,221925))" : "map=960 AND guid=198688");
    ShadowWorldTable("creature_text", "CreatureID=56439");
    ShadowWorldTable("creature_loot_template", "Entry=56439");
    ShadowWorldTable("instance_template", "map=960");
    ShadowWorldTable("instance_encounters", "creditEntry=56439");
    ShadowWorldTable("gameobject", checkTrail ? "(map,guid) IN((960,106595),(870,96450))" : "map=960 AND guid=106595");
    ShadowWorldTable("gameobject_template", checkTrail ? "entry IN(221413,221376)" : "entry=221413");
    if (checkTrail)
    {
        ShadowWorldTable("creature_queststarter", "id=72426 AND quest=33020");
        ShadowWorldTable("creature_questender", "id=72426 AND quest=33018");
    }
    ShadowWorldTable("spell_script_names", "spell_id IN(145884,146918)");
    ShadowWorldTable("areatrigger_scripts", "entry IN(5237,5240)");
    ShadowWorldTable("areatrigger_template", "entry IN(1276,1277)");
    ShadowWorldTable("areatrigger_actions", "entry IN(1276,1277) OR customEntry IN(5237,5240)");
    ShadowWorldTable("areatrigger_data", "entry IN(1276,1277) OR customEntry IN(5237,5240)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeHalfhillCartQuests.inc"
        " WHERE ID IN(33018,33020,33021,33107) ORDER BY ID"
        , 4);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, checkTrail ? 221926 : 198689);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 106596);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadInstanceTemplate();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    sObjectMgr->LoadInstanceEncounters();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    if (checkTrail)
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
    }
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    sScriptDataStore->LoadSpellScriptNames();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Sha of Doubt's normal loot did not load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_sha_of_doubt();
    AddSC_instance_temple_of_jade_serpent();
    sScriptMgr->SwapScriptContext(true);
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{TempleMap,{}}, {Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{TempleMap,{}}, {Pandaria,{}}});
}

void Move(LootPlayer& player, Position const& point)
{
    player.GetMap()->PlayerRelocation(&player, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
}

void Reward(LootPlayer& player, WorldObject& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestGiverGUID = giver.GetGUID();
    packet.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Advance(player, 200);
}

void Accept(LootPlayer& player, WorldObject& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void CheckTimelessTrail(uint8 race)
{
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(SignApproach.GetPositionX(), SignApproach.GetPositionY());
    map.LoadGrid(LinApproach.GetPositionX(), LinApproach.GetPositionY());
    LootPlayer cook(KeepSession(map, "Timeless Isle cook"), map, 33018 + race, SignApproach);
    PrepareVisitor(cook, race);
    cook.SetLevel(89);
    cook.SetSkill(SKILL_COOKING, 1, 600, 600);
    auto* sign = cook.FindNearestGameObject(OldSign, 5.f);
    Require(sign && sign->GetDBTableGUIDLow() == 96450 && sign->hasQuest(NoodleSecrets), "The actual Old Sign Fragment did not load");
    Accept(cook, *sign, NoodleSecrets);
    Require(cook.GetQuestStatus(NoodleSecrets) == QUEST_STATUS_NONE, "The Old Sign admitted a player below its minimum level");
    cook.SetLevel(90);
    sign->Use(&cook);
    if (cook.GetQuestStatus(NoodleSecrets) == QUEST_STATUS_NONE)
        Accept(cook, *sign, NoodleSecrets);
    Require(cook.GetQuestStatus(NoodleSecrets) == QUEST_STATUS_COMPLETE && !cook.GetQuestRewardStatus(NoodleSecrets),
        "The actual sign did not start its quest or bypassed the village handoff");

    Move(cook, LinApproach);
    auto* lin = cook.FindNearestCreature(LinChaoWei, 6.f);
    Require(lin && lin->GetDBTableGUIDLow() == 221925 && lin->hasInvolvedQuest(NoodleSecrets) && lin->hasQuest(LostSecret),
        "The original Old Pi'jiu receiver did not load with both relations");
    Accept(cook, *lin, LostSecret);
    Require(cook.GetQuestStatus(LostSecret) == QUEST_STATUS_NONE, "The Temple quest was offered before the village handoff");
    Reward(cook, *lin, NoodleSecrets);
    Require(cook.GetQuestRewardStatus(NoodleSecrets), "The original village actor could not reward the sign quest");
    if (cook.GetQuestStatus(LostSecret) == QUEST_STATUS_NONE)
        Accept(cook, *lin, LostSecret);
    Require(cook.GetQuestStatus(LostSecret) == QUEST_STATUS_INCOMPLETE && cook.GetQuestObjectiveData(LostSecret, Sha) == 0,
        "The original village actor did not start Lost Secret with a pending actual Sha encounter");
    std::cout << "PASS Timeless Isle faction " << uint32(race) << " original sign admission, Lin handoff and native Temple follow-up\n";
}

Creature* FindGhost(LootPlayer& player)
{
    return player.FindNearestCreature(Ghost, 80.f);
}

void CheckTerraceFields(LootPlayer& player, Creature& ghost)
{
    Require(ghost.CastSpell(&ghost, 145884, true) == SPELL_CAST_OK &&
        ghost.CastSpell(&ghost, 146918, true) == SPELL_CAST_OK, "The original ghost abilities did not cast");
    for (uint32 elapsed = 0; elapsed < 3000; elapsed += 100)
        ghost.Unit::Update(100);

    std::list<AreaTrigger*> noodles;
    std::list<AreaTrigger*> spice;
    ghost.GetAreaObjectList(noodles, 147143);
    ghost.GetAreaObjectList(spice, 147152);
    Require(!noodles.empty() && !spice.empty(), "The real missile spells did not produce both original fields");
    ghost.RemoveAllAreaObjects();

    Position const landing = ghost.GetNearPosition(1.f, 0.f);
    Move(player, landing);
    Require(ghost.CastSpell(landing, 147143, true) == SPELL_CAST_OK &&
        ghost.CastSpell(landing, 147143, true) == SPELL_CAST_OK &&
        ghost.CastSpell(landing, 147152, true) == SPELL_CAST_OK, "The native field overlap could not be exercised");
    noodles.clear();
    spice.clear();
    ghost.GetAreaObjectList(noodles, 147143);
    ghost.GetAreaObjectList(spice, 147152);
    std::vector<AreaTrigger*> overlapping;
    for (auto* noodle : noodles)
        if (noodle->GetExactDist(landing) < 0.1f)
            overlapping.push_back(noodle);
    auto burn = std::find_if(spice.begin(), spice.end(), [&](AreaTrigger const* field) { return field->GetExactDist(landing) < 0.1f; });
    Require(overlapping.size() == 2 && burn != spice.end(), "The original fields were not present at their cast destinations");
    for (auto* field : overlapping)
        field->Update(100);
    (*burn)->Update(100);
    Require(player.HasAura(145883, ghost.GetGUID()) && player.HasAura(146919, ghost.GetGUID()),
        "The original fields did not apply their native slow and periodic fire");
    overlapping.front()->Remove();
    Require(player.HasAura(145883, ghost.GetGUID()), "Leaving one overlapping noodle field removed the other field's slow");
    overlapping.back()->Remove();
    Require(!player.HasAura(145883, ghost.GetGUID()) && player.HasAura(146919, ghost.GetGUID()), "Field cleanup removed the wrong effect");
}

void CheckScroll(Difficulty difficulty, uint8 race, bool restored)
{
    MapInstanced parent(TempleMap, 300);
    InstanceMap map(TempleMap, 300, 33107 + difficulty, difficulty, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(TempleMap, map.GetInstanceId(), difficulty, 0, {}, 0, true, true);
    Require(save, "Native Temple admission needs a real in-memory instance save");
    map.CreateInstanceData(nullptr);
    auto* instance = map.GetInstanceScript();
    std::cout << "DATA Temple map " << map.GetId() << " script id " << map.GetScriptId() <<
        " registered name id " << sObjectMgr->GetScriptId("instance_temple_of_jade_serpent") << '\n';
    Require(instance, "The original Temple of the Jade Serpent instance did not load");
    map.LoadGrid(ScrollApproach.GetPositionX(), ScrollApproach.GetPositionY());
    LootPlayer cook(KeepSession(map, "Lin scroll visitor"), map, 33107 + difficulty, ScrollApproach);
    Member member(cook, map);
    PrepareVisitor(cook, race);
    cook.SetLevel(90);
    cook.SetSkill(SKILL_COOKING, 1, 600, 600);
    cook.SetRewardedQuest(33018);
    auto const* quest = sQuestDataStore->GetQuestTemplate(LostSecret);
    Require(cook.CanTakeQuest(quest, false), "The original Timeless Isle prerequisite did not admit Lost Secret");
    cook.AddQuestAndCheckCompletion(quest, nullptr);
    auto* scroll = cook.FindNearestGameObject(Scroll, 7.f);
    Require(scroll && scroll->GetDBTableGUIDLow() == ScrollSpawn, "The original map-960 scroll did not load");
    if (restored)
        Require(scroll->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE), "Scroll clickable before actual Sha defeat");
    scroll->Use(&cook);
    Require(!FindGhost(cook) && !HasShaVictory(instance), "An unopened encounter spawned the scroll's ghost");

    auto* sha = cook.FindNearestCreature(Sha, 60.f);
    Require(sha && sha->GetDBTableGUIDLow() == 198688 && sha->IsDungeonBoss(), "The original Sha of Doubt actor did not load");
    Move(cook, sha->GetNearPosition(3.f, 0.f));
    sha->LowerPlayerDamageReq(uint32(sha->GetMaxHealth()));
    sha->SetLootRecipient(&cook);
    cook.Kill(sha, false);
    Advance(cook, 600);
    Require(HasShaVictory(instance) && cook.GetQuestObjectiveData(LostSecret, Sha) == 1,
        "The actual Sha kill did not record the encounter and the active quest objective");
    if (restored)
        Require(save->GetCompletedEncounterMask() == instance->GetCompletedEncounterMask() && !save->GetData().empty(),
            "The scroll admission did not preserve the actual Sha victory in the native save");
    Move(cook, ScrollApproach);
    Reward(cook, *scroll, LostSecret);
    Require(cook.GetQuestRewardStatus(LostSecret), "The ordinary scroll reward packet did not finish Lost Secret");

    if (cook.GetQuestStatus(DefeatGhost) == QUEST_STATUS_NONE)
        Accept(cook, *scroll, DefeatGhost);
    Require(cook.GetQuestStatus(DefeatGhost) == QUEST_STATUS_INCOMPLETE, "The scroll did not offer the original ghost quest");
    if (!restored)
    {
        scroll->Use(&cook);
        Require(!FindGhost(cook), "The unbound baseline did not reproduce");
        std::cout << "BASELINE original scroll offered its quests but neither acceptance nor reading summoned Lin Da-Gu\n";
        return;
    }
    Require(!scroll->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE),
        "The real Sha defeat did not unlock the original scroll");
    std::cout << "DATA scroll script " << scroll->GetScriptId() <<
        " expected " << sObjectMgr->GetScriptId("go_jade_serpent_lin_family_scroll") <<
        " visible " << cook.canSeeOrDetect(scroll) << " near " <<
        scroll->IsWithinDistInMap(&cook, scroll->GetInteractionDistance()) <<
        " LOS " << cook.IsWithinLOS(scroll->GetPositionX(), scroll->GetPositionY(), scroll->GetPositionZ() + 1.f) <<
        " instance " << scroll->GetInstanceId() << '\n';
    std::cout << "DATA player position " << cook.GetPosition().ToString() << " scroll " << scroll->GetPosition().ToString() << '\n';
    auto* ghost = FindGhost(cook);
    Require(ghost && ghost->IsAlive(), "The actual scroll acceptance did not summon the ghost");
    ObjectGuid const first = ghost->GetGUID();
    scroll->Use(&cook);
    Require(FindGhost(cook) && FindGhost(cook)->GetGUID() == first, "Rereading the scroll duplicated a live ghost");
    Reward(cook, cook, DefeatGhost);
    Require(!cook.GetQuestRewardStatus(DefeatGhost), "The ghost quest paid a reward before its real kill");

    CheckTerraceFields(cook, *ghost);
    ghost->AI()->EnterEvadeMode();
    map.RemoveAllObjectsInRemoveList();
    Require(!FindGhost(cook) && !cook.HasAura(146919), "A failed ghost encounter did not release its actor and fields");
    Move(cook, ScrollApproach);
    scroll->Use(&cook);
    ghost = FindGhost(cook);
    Require(ghost && ghost->GetGUID() != first, "The original scroll failed to restart after a wipe");

    LootPlayer companion(KeepSession(map, "Lin scroll companion"), map, 33207 + difficulty, ScrollApproach);
    Member companionMembership(companion, map);
    PrepareVisitor(companion, race);
    companion.SetLevel(90);
    companion.SetSkill(SKILL_COOKING, 1, 600, 600);
    companion.SetRewardedQuest(LostSecret);
    auto const* ghostQuest = sQuestDataStore->GetQuestTemplate(DefeatGhost);
    Require(companion.CanTakeQuest(ghostQuest, false), "A party member with the prerequisite could not accept the ghost quest");
    companion.AddQuestAndCheckCompletion(ghostQuest, scroll);
    Party party(cook, companion);
    Move(cook, ghost->GetNearPosition(2.f, 0.f));
    Move(companion, ghost->GetNearPosition(3.f, 1.f));
    ghost->LowerPlayerDamageReq(uint32(ghost->GetMaxHealth()));
    ghost->SetLootRecipient(&cook);
    if (difficulty == DIFFICULTY_HEROIC)
    {
        LootPet pet(cook, map);
        pet.Kill(ghost, false);
    }
    else
        cook.Kill(ghost, false);
    Advance(cook, 300);
    Advance(companion, 300);
    Require(cook.GetQuestStatus(DefeatGhost) == QUEST_STATUS_COMPLETE && cook.GetQuestObjectiveData(DefeatGhost, Ghost) == 1,
        "The real ghost death did not grant exactly one native quest credit");
    Require(companion.GetQuestStatus(DefeatGhost) == QUEST_STATUS_COMPLETE &&
        companion.GetQuestObjectiveData(DefeatGhost, Ghost) == 1, "The eligible nearby party member did not receive normal ghost credit");
    Reward(cook, cook, DefeatGhost);
    Require(cook.GetQuestRewardStatus(DefeatGhost), "Native remote submission did not finish Bad Feeling, Worse Result");
    Require(cook.GetQuestStatus(ReturnToHalfhill) != QUEST_STATUS_NONE || cook.GetPopupQuestId() == ReturnToHalfhill,
        "The normal reward path did not present Secrets Lost, Forever?");
    std::cout << "PASS Temple difficulty " << uint32(difficulty) << " actual Sha kill, original scroll, ghost retry and Halfhill handoff\n";
}

void CheckLin()
{
    auto const migration = sConfigMgr->GetStringDefault("HalfhillLin.Migration", "");
    bool const trail = sConfigMgr->GetBoolDefault("HalfhillLin.TimelessTrail", false);
    LoadScroll(migration, trail);
    if (trail)
    {
        CheckTimelessTrail(RACE_HUMAN);
        CheckTimelessTrail(RACE_ORC);
    }
    CheckScroll(DIFFICULTY_NORMAL, RACE_HUMAN, !migration.empty());
    if (!migration.empty())
        CheckScroll(DIFFICULTY_HEROIC, RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLin, false); }
