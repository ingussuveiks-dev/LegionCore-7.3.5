#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectPackets.h"
#include "MotionMaster.h"

void AddSC_wod_nagrand_bazwix();

namespace
{
constexpr uint32 Precious = 34516, Caravan = 34598, Goods = 34514, Gobnapped = 34515;
constexpr uint32 Guide = 79899, Receiver = 79897, Treasure = 230712, Inspected = 86615, Found = 79965;
Position const Trail{2599.0f, 5069.0f, 136.08f, 3.14f};

void LoadBazwix()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34598,34514,34515,34516)");
    LoadBarrensQuests(query.c_str(), 4);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34598,34514,34515,34516)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34598,34514,34515,34516)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(79897,79899)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature* GetBazwix(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

GameObject* PlayerTreasure(Player& player)
{
    return player.FindNearestGameObject(Treasure, 25.0f);
}

GameObject* WaitForTreasure(LootPlayer& player, Creature& guide)
{
    for (uint32 t = 0; t < 3000; t += 100)
    {
        guide.Update(100);
        Tick(player, 100);
        if (GameObject* treasure = player.GetMap()->GetGameObject(guide.AI()->GetGUID(Treasure)))
            return treasure;
    }
    return nullptr;
}

void UseTreasure(LootPlayer& player, GameObject& treasure)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = treasure.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Tick(player, 200);
}

void CheckBazwix()
{
    LoadBazwix();
    bool const baseline = std::getenv("BAZWIX_ORIGINAL_DATA") != nullptr;
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_wod_nagrand_bazwix();
        sScriptMgr->SwapScriptContext(true);
    }
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto const race = std::getenv("SABERMAW_HORDE_FIXTURE") ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(field, "Bazwix owner"), field, 345160, Trail);
    LootPlayer guest(KeepSession(field, "Bazwix visitor"), field, 345161, Trail);
    PrepareVisitor(player, race);
    PrepareVisitor(guest, race);
    player.SetLevel(110);
    guest.SetLevel(110);
    player.UpdateZone(6755, 7052);
    guest.UpdateZone(6755, 7052);

    sScriptMgr->OnUpdate(&player, 1100);
    Require(!GetBazwix(player, Guide), "Bazwix appeared before The Missing Caravan");
    player.SetRewardedQuest(Caravan);
    sScriptMgr->OnUpdate(&player, 1100);
    Require(!GetBazwix(player, Guide), "Bazwix appeared before either Sabermaw follow-up");
    player.AddQuest(sQuestDataStore->GetQuestTemplate(race == RACE_ORC ? Gobnapped : Goods), nullptr);
    sScriptMgr->OnUpdate(&player, 1100);
    auto* guide = GetBazwix(player, Guide);
    if (baseline)
    {
        Require(!guide && !PlayerTreasure(player), "The original implementation unexpectedly published Bazwix or the treasure");
        std::cout << "EXPECTED COUNTERFACTUAL missing Bazwix and treasure after legitimate Sabermaw admission\n";
        player.GetSession()->SetPlayer(nullptr);
        guest.GetSession()->SetPlayer(nullptr);
        return;
    }

    Require(guide && guide->hasQuest(Precious) && guide->IsInPersonnalVisibilityList(player.GetGUID()) && !guest.canSeeOrDetect(guide),
        "Bazwix did not present a private original questgiver");
    auto firstGuide = guide->GetGUID();
    Move(player, guide->GetPosition());
    Accept(player, *guide, Precious);
    Require(player.GetQuestStatus(Precious) == QUEST_STATUS_INCOMPLETE && guide->HasQuestObjectScope(),
        "Bazwix did not bind the actual accepted quest attempt");
    auto* firstTreasure = WaitForTreasure(player, *guide);
    Require(firstTreasure && firstTreasure->CanTargetQuestObject(&player) && !firstTreasure->CanCollideWith(&guest) && firstTreasure->CanCollideWith(&player),
        "The private treasure did not use the owner's inspection and collision scope");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Precious);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(guide->IsQuestObjectExpired() && firstTreasure->IsQuestObjectExpired(), "Abandoning left the prior actor or treasure active");
    field.RemoveAllObjectsInRemoveList();
    sScriptMgr->OnUpdate(&player, 1100);
    guide = GetBazwix(player, Guide);
    Require(guide && guide->GetGUID() != firstGuide, "Bazwix did not offer the quest after abandonment");
    Move(player, guide->GetPosition());
    Accept(player, *guide, Precious);
    auto* treasure = WaitForTreasure(player, *guide);
    Require(treasure && treasure->HasQuestObjectScope() && !guest.canSeeOrDetect(treasure), "Reacceptance did not publish the owner's new treasure");
    Require(std::abs(field.GetHeight(treasure->GetPositionX(), treasure->GetPositionY(), 165.f, true, 80.f) - treasure->GetPositionZ()) < 0.15f,
        "The treasure is not on the POI's upper ledge");

    Position click = treasure->GetPosition();
    click.m_positionX += 1.15f;
    Move(guest, click);
    UseTreasure(guest, *treasure);
    Require(!player.GetQuestObjectiveData(Precious, Inspected), "A visitor triggered the owner's treasure");
    Move(player, click);
    treasure->Update(100);
    UseTreasure(player, *treasure);
    UseTreasure(player, *treasure);
    Require(player.GetQuestObjectiveData(Precious, Inspected) == 1 && !player.GetQuestObjectiveData(Precious, Found),
        "Clicking the actual treasure did not record only the native inspection objective");

    if (race == RACE_ORC)
    {
        auto const interruptedGuide = guide->GetGUID();
        guide->DespawnOrUnsummon();
        field.RemoveAllObjectsInRemoveList();
        sScriptMgr->OnUpdate(&player, 1100);
        guide = GetBazwix(player, Guide);
        Require(guide && guide->GetGUID() != interruptedGuide && player.GetQuestObjectiveData(Precious, Inspected) == 1,
            "A lost companion did not recover the genuine inspection milestone");
    }
    for (uint32 t = 0; t < 14000 && player.GetQuestStatus(Precious) == QUEST_STATUS_INCOMPLETE; t += 100)
    {
        guide->Update(100);
        Tick(player, 100);
        field.MoveAllCreaturesInMoveList();
    }
    Require(player.GetQuestStatus(Precious) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Precious, Found) == 1,
        "Bazwix did not walk to the treasure and complete discovery");
    sScriptMgr->OnUpdate(&player, 1100);
    auto* receiver = GetBazwix(player, Receiver);
    Require(receiver && receiver->hasInvolvedQuest(Precious) && !guest.canSeeOrDetect(receiver), "The original private receiver did not appear");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, Precious);
    Require(player.GetQuestRewardStatus(Precious) && receiver->IsQuestObjectExpired() && treasure->IsQuestObjectExpired(),
        "The reward did not clear the quest's private actor and treasure");
    std::cout << "PASS Bazwix comes from both caravan follow-ups, allows reacceptance, walks to a private treasure and rewards the quest for "
        << (race == RACE_ORC ? "Horde" : "Alliance") << '\n';
    player.GetSession()->SetPlayer(nullptr);
    guest.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBazwix, false); }
