#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ArboretumSerpent.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_the_jade_forest();

namespace
{
using namespace ArboretumSerpent;
constexpr uint32 Elder = 58564, Hatching = 30142, RaceClock = 129772;
constexpr uint32 DuelImage = 66147;
constexpr uint64 ElderSpawn = 226427;

void LoadTrainerDuels(bool baseline)
{
    LoadBarrensQuests(
#include "NativeArboretumTrainerDuels.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
        "(226427,226394,226384,226403,226449,226380)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest BETWEEN 31717 AND 31721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest BETWEEN 31717 AND 31721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option "
        "WHERE MenuID IN(58506,58508,58509,58510,58511)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text "
        "WHERE CreatureID IN(58506,58508,58509,58510,58511)");
    WorldDatabase.DirectExecute(baseline ?
        "CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.codex_trainer_duel_baseline" :
        "CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 "
        "AND entryorguid IN(58506,58508,58509,58510,58511)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup IN(58506,58508,58509,58510,58511)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry BETWEEN 31717 AND 31721)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_jade_forest();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sGossipDataStore->LoadGossipMenuItems();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 410000);
    HashMapHolder<Pet>::SetSize(10000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    sObjectMgr->LoadCreatures();
}

Creature& LoadActor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == MapId, "A native trainer or Elder Anli placement was missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor && actor->IsAlive(), "The native Arboretum actor did not publish");
    return *actor;
}

bool OpenDuelOption(LootPlayer& player, Creature const& trainer)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = trainer.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == trainer.GetEntry() && menu.GetItem(0);
}

void ChooseDuelOption(LootPlayer& player, Creature const& trainer)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = trainer.GetGUID();
    select.GossipID = trainer.GetEntry();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void WalkTo(LootPlayer& player, Position const& site)
{
    Move(player, site);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void AdvanceDuel(Creature& trainer, LootPlayer& player, LootPlayer& member, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        trainer.Update(100);
        std::vector<ObjectGuid> images;
        if (auto summons = player.GetSummonList(DuelImage))
            images.assign(summons->begin(), summons->end());
        for (auto const& guid : images)
            if (auto image = trainer.GetMap()->GetCreature(guid))
                image->Update(100);
        Tick(player, 100);
        Tick(member, 100);
        trainer.GetMap()->MoveAllCreaturesInMoveList();
        trainer.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void AbandonDuel(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
}

void CheckTrainerDuel()
{
    int32 const index = sConfigMgr->GetIntDefault("NativeArboretumTrainerDuels.Index", 0);
    Require(index >= 0 && size_t(index) < TrainerChallenges.size(), "Unknown trainer duel variant");
    bool const baseline = sConfigMgr->GetBoolDefault("NativeArboretumTrainerDuels.Baseline", false);
    LoadTrainerDuels(baseline);
    auto const& challenge = TrainerChallenges[index];
    Map map(MapId, 860 + index, 0, DIFFICULTY_NONE);
    auto& elder = LoadActor(map, Elder, ElderSpawn);
    auto& trainer = LoadActor(map, challenge.Entry, challenge.Spawn);
    uint32 const originalFaction = trainer.GetCreatureTemplate()->faction;
    LootPlayer player(KeepSession(map, "Arboretum challenger"), map, 8751 + index * 2, elder.GetPosition());
    LootPlayer member(KeepSession(map, "Arboretum nearby party member"), map, 8752 + index * 2, elder.GetPosition());
    Group party;
    auto unlinkGroup = [&](Group*)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        trainer.AI()->EnterEvadeMode();
    };
    auto partyLink = std::unique_ptr<Group, decltype(unlinkGroup)>(&party, unlinkGroup);
    player.SetGroup(&party, 0);
    member.SetGroup(&party, 0);
    auto faction = sFactionStore.LookupEntry(1271);
    Require(faction != nullptr, "The original reputation faction was missing");
    for (auto visitor : {&player, &member})
    {
        PrepareVisitor(*visitor, index % 2 ? RACE_ORC : RACE_HUMAN);
        visitor->SetLevel(90 + index);
        visitor->SetMaxHealth(1000000);
        visitor->SetFullHealth();
        auto& history = const_cast<RewardedQuestSet&>(visitor->getRewardedQuests());
        history.insert(Hatching);
        visitor->GetReputationMgr().SetReputation(faction, 20999);
        if (!baseline)
        {
            Accept(*visitor, elder, challenge.Quest);
            Require(visitor->GetQuestStatus(challenge.Quest) == QUEST_STATUS_NONE, "Anli offered a duel below Revered");
        }
        visitor->GetReputationMgr().SetReputation(faction, 21000);
        Accept(*visitor, elder, challenge.Quest);
        Require(visitor->GetQuestStatus(challenge.Quest) == QUEST_STATUS_INCOMPLETE, "Anli did not offer the original duel");
    }

    Position const site = trainer.GetPosition().GetPositionWithOffset({3.0f, 0.0f, 0.15f, 0.0f});
    Position const closer = trainer.GetPosition().GetPositionWithOffset({0.4f, 0.0f, 0.15f, 0.0f});
    WalkTo(player, site);
    WalkTo(member, closer);
    auto challengeTrainer = [&]()
    {
        Require(OpenDuelOption(player, trainer), "The original trainer did not offer the actual challenge option");
        ChooseDuelOption(player, trainer);
    };
    Require(OpenDuelOption(member, trainer), "The eligible party member did not have an independent initial option");
    challengeTrainer();
    if (baseline)
    {
        AdvanceDuel(trainer, player, member, 4000);
        Require(trainer.getVictim() != &player, "The original nearest-player duel unexpectedly preserved its actual challenger");
        std::cout << "EXPECTED COUNTERFACTUAL: the original trainer fails to bind combat to the selecting player\n";
        return;
    }

    ChooseDuelOption(member, trainer);
    player.KilledMonsterCredit(challenge.Entry, trainer.GetGUID());
    Require(!player.GetQuestObjectiveData(challenge.Quest, challenge.Entry) && !player.IsValidAttackTarget(&trainer),
        "A generic credit or pre-duel hostile action bypassed the challenge");
    AdvanceDuel(trainer, player, member, 3200);
    Require(trainer.getVictim() == &player && trainer.HasAura(RaceClock) && player.IsValidAttackTarget(&trainer) &&
        !member.IsValidAttackTarget(&trainer) && !trainer.IsValidAttackTarget(&member),
        "The trainer failed to start against the real challenger or targeted the closer party member");
    uint64 before = trainer.GetHealth();
    member.DealDamage(&trainer, uint32(before * 2), nullptr, DIRECT_DAMAGE);
    Require(trainer.GetHealth() == before && !member.GetQuestObjectiveData(challenge.Quest, challenge.Entry),
        "A party member interfered with the challenge");

    ObjectGuid imageGuid;
    if (index == 4)
    {
        AdvanceDuel(trainer, player, member, 7000);
        auto images = player.GetSummonList(DuelImage);
        Require(images && images->size() == 1, "Qua-Ro did not create an actual image during the fight");
        imageGuid = images->front();
        auto image = map.GetCreature(imageGuid);
        Require(image && image->IsAlive() && image->HasQuestObjectScope() && !image->CanTargetQuestObject(&member) &&
            image->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 130085 && image->HasAura(130101),
            "The original Qua-Ro image lacked its accepted quest scope or visual");
    }

    AbandonDuel(player, challenge.Quest);
    AdvanceDuel(trainer, player, member, 3000);
    Require(trainer.getFaction() == originalFaction && !trainer.HasAura(RaceClock) && !trainer.isInCombat() &&
        (!imageGuid || !map.GetCreature(imageGuid)), "Abandonment retained combat, the clock, an image or a different trainer faction");
    WalkTo(player, elder.GetPosition());
    Accept(player, elder, challenge.Quest);
    WalkTo(player, site);
    challengeTrainer();
    AdvanceDuel(trainer, player, member, 65000);
    Require(trainer.getFaction() == originalFaction && !trainer.HasAura(RaceClock) && !trainer.isInCombat() &&
        !player.GetQuestObjectiveData(challenge.Quest, challenge.Entry), "Timeout failed to reset the native bout");

    WalkTo(player, site);
    challengeTrainer();
    AdvanceDuel(trainer, player, member, 3200);
    Require(trainer.getVictim() == &player, "The trainer did not allow a clean retry");
    uint32 const lethal = uint32(trainer.GetHealth() * 4);
    if (index == 4)
    {
        auto guardian = map.SummonCreature(299, site, sSummonPropertiesStore.LookupEntry(61), 30000, &player);
        Require(guardian && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player && guardian->IsValidAttackTarget(&trainer),
            "The named challenger's guardian was not admitted");
        guardian->DealDamage(&trainer, lethal, nullptr, DIRECT_DAMAGE);
        guardian->DespawnOrUnsummon();
        map.RemoveAllObjectsInRemoveList();
    }
    else if (index % 2)
    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        Require(pet.IsValidAttackTarget(&trainer), "The challenger's own pet was barred from the actual duel");
        pet.DealDamage(&trainer, lethal, nullptr, DIRECT_DAMAGE);
    }
    else
        player.DealDamage(&trainer, lethal, nullptr, DIRECT_DAMAGE);
    Require(trainer.IsAlive() && trainer.GetHealth() == trainer.CountPctFromMaxHealth(5) &&
        !player.GetQuestObjectiveData(challenge.Quest, challenge.Entry), "A lethal hit bypassed the actual nonlethal surrender");
    AdvanceDuel(trainer, player, member, 1000);
    Require(player.GetQuestStatus(challenge.Quest) == QUEST_STATUS_COMPLETE && trainer.IsAlive() &&
        player.GetQuestObjectiveData(challenge.Quest, challenge.Entry) == 1 &&
        !member.GetQuestObjectiveData(challenge.Quest, challenge.Entry) && trainer.getFaction() == originalFaction,
        "Surrender did not award exactly one credit to the actual challenger");
    WalkTo(player, elder.GetPosition());
    Reward(player, elder, challenge.Quest);
    Require(player.GetQuestStatus(challenge.Quest) == QUEST_STATUS_REWARDED, "Elder Anli did not accept the completed daily duel");
    std::cout << "PASS trainer " << challenge.Entry << " challenger admission, original attack and surrender, correct owner, reset and daily reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckTrainerDuel, false);
}
