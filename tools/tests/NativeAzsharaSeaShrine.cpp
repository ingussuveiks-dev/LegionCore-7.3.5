#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Shrine = 14267;
constexpr uint32 Keystone = 14270;
constexpr uint32 Report = 14271;
constexpr uint32 Sisters = 14295;
constexpr uint32 Shard = 49094;
constexpr uint32 Opening = 6477;
constexpr uint32 RewardAura = 68185;

class ShrinePet : public LootPet
{
public:
    ShrinePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void LoadSeaShrine()
{
    std::string const quests = "(14267,14270,14271,14295,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* table : {"creature_queststarter", "creature_questender", "gameobject_queststarter", "gameobject_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(98691,98782,98786)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35657,35880,35881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid IN(34909,34910)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195642,201579)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=201579");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35880,35881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35880,35881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=4 AND SourceGroup=201579) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14267,14270,14271,14295)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35880,35881))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

GameObject& ShrineObject(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->areaId == 4827, "The original Sea Shrine placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object && object->IsInWorld(), "The original Shrine object must be present");
    return *object;
}

bool OpenShard(LootPlayer& player, GameObject& source)
{
    VisitMulgore(player, source);
    source.Update(10000);
    player.CastSpell(&source, Opening, false);
    Tick(player, 6000);
    return player.GetLootGUID() == source.GetGUID();
}

void ReleaseShard(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease packet{WorldPacket(CMSG_LOOT_RELEASE)};
    packet.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(packet);
}

void RespawnShard(GameObject& source)
{
    source.Update(10000);
    source.Respawn();
    source.Update(10000);
    Require(source.getLootState() == GO_READY && source.isSpawned(), "The original shrine source must respawn");
}

void GatherShard(LootPlayer& player, GameObject& source)
{
    Require(source.ActivateToQuest(&player), "An unfinished objective must show the original shard interaction");
    Require(OpenShard(player, source), "The genuine shard source must open through lock 93 and spell 6477");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native shrine loot is missing");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto found = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Shard; });
    Require(found != response.Items.end(), "The original shrine chest must carry the keystone");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), found->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Shard) == 1 && player.GetQuestStatus(Keystone) == QUEST_STATUS_COMPLETE,
        "Looting the native keystone must fulfill its one-item objective");
    ReleaseShard(player, source);
}

void DefeatSister(LootPlayer& owner, Unit& finisher, Creature& sister)
{
    Require(finisher.IsValidAttackTarget(&sister), "The authentic sister must be attackable by the eligible owner or pet");
    uint32 const damage = uint32(std::ceil(double(sister.GetHealth(&finisher)) * std::max(1.0f, sister.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&sister, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(owner, 500);
    Require(!sister.IsAlive() && owner.GetQuestObjectiveData(Sisters, sister.GetEntry()) == 1,
        "A genuine sister defeat must award its matching objective to the player or pet owner");
}

void CheckSisters(Map& map, LootPlayer& player, LootPlayer& observer, Creature& torg)
{
    // The second participant starts with the completed prerequisite history, then takes the quest normally.
    observer.SetRewardedQuest(Report);
    VisitMulgore(observer, torg);
    Accept(observer, torg, Sisters);
    Require(observer.IsActiveQuest(Sisters), "A second eligible player must be able to take the encounter quest");

    auto& silisthra = *Spawn(map, 35880, 98786);
    auto& vesthra = *Spawn(map, 35881, 98782);
    VisitMulgore(player, silisthra);
    VisitMulgore(observer, silisthra);
    DefeatSister(player, player, silisthra);
    Require(player.GetQuestStatus(Sisters) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Sisters, vesthra.GetEntry()) &&
        !observer.GetQuestObjectiveData(Sisters, silisthra.GetEntry()), "The first defeat must award only its own objective and recipient");

    VisitMulgore(player, vesthra);
    VisitMulgore(observer, vesthra);
    {
        ShrinePet pet(player, map);
        DefeatSister(player, pet, vesthra);
    }
    Require(player.GetQuestStatus(Sisters) == QUEST_STATUS_COMPLETE && !observer.GetQuestObjectiveData(Sisters, vesthra.GetEntry()),
        "The pet must complete the eligible owner's quest without crediting a bystander");
    VisitMulgore(player, torg);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Sisters);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Sisters;
    reward.QuestGiverGUID = torg.GetGUID();
    reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (!reward.ItemChoiceID)
        if (auto package = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto item : *package)
                if (player.CanSelectQuestPackageItem(item))
                {
                    reward.ItemChoiceID = item->ItemID;
                    break;
                }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    Require(reward.ItemChoiceID, "The genuine Sisters reward must offer an eligible choice");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Sisters) && player.GetItemCount(reward.ItemChoiceID) == 1,
        "Torg must reward both real deaths and grant the chosen item");
    std::cout << "PASS Sisters original placed bosses, direct and pet kills, bystander isolation, and reward" << std::endl;
}

void CheckSeaShrine()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_SEA_SHRINE_BASELINE");
    LoadSeaShrine();
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& torg = *Spawn(map, 35657, 98691);
    auto& powerStone = ShrineObject(map, 195642, 34910);
    auto& source = ShrineObject(map, 201579, 34909);
    Require(source.GetGOInfo()->GetLockId() == 93, "The original keystone lock must be intact");

    LootPlayer player(KeepSession(map, "Sea Shrine investigator"), map, 361435, torg.GetPosition());
    LootPlayer visitor(KeepSession(map, "Sea Shrine passerby"), map, 361436, torg.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    VisitMulgore(player, powerStone);
    Accept(player, powerStone, Keystone);
    Require(!player.IsActiveQuest(Keystone), "The shrine must require a legitimate investigation before the keystone offer");
    VisitMulgore(player, torg);
    Accept(player, torg, Shrine);
    Require(player.GetQuestStatus(Shrine) == QUEST_STATUS_COMPLETE, "Torg's investigation must lead to the original power stone");
    VisitMulgore(player, powerStone);
    Reward(player, powerStone, Shrine);
    Require(player.GetQuestRewardStatus(Shrine), "The original Naga Power Stone must accept the completed investigation");
    Accept(player, powerStone, Keystone);
    Require(player.GetQuestStatus(Keystone) == QUEST_STATUS_INCOMPLETE && !player.HasAura(RewardAura),
        "The native follow-up must wait for actual shard loot and turn-in before the aura");

    Require(!source.ActivateToQuest(&visitor), "An inactive visitor must not see the quest interaction marker");
    auto const opened = OpenShard(visitor, source);
    if (opened)
    {
        ReleaseShard(visitor, source);
        Require(baseline, "An unrelated player must not consume the original shrine source");
        RespawnShard(source);
    }
    Require(!visitor.GetItemCount(Shard), "A visitor without the quest cannot receive the shard");
    GatherShard(player, source);
    Abandon(player, Keystone);
    std::cout << "POINT keystone opened by visitor=" << opened << " count after abandonment=" << player.GetItemCount(Shard) << std::endl;
    if (baseline)
    {
        Require(opened && player.GetItemCount(Shard) == 1, "The baseline must show both source access and stale item defects");
        std::cout << "EXPECTED COUNTERFACTUAL original keystone source can be opened beside the quest, and the shard survives abandonment" << std::endl;
        return;
    }
    Require(!player.GetItemCount(Shard) && !player.HasAura(RewardAura), "Abandonment must remove the shard and grant no aura");
    VisitMulgore(player, powerStone);
    Accept(player, powerStone, Keystone);
    Require(player.GetQuestStatus(Keystone) == QUEST_STATUS_INCOMPLETE, "The actual shrine must allow a clean retry");
    RespawnShard(source);
    GatherShard(player, source);
    VisitMulgore(player, powerStone);
    Reward(player, powerStone, Keystone);
    auto const* effect = player.GetAuraEffect(RewardAura, EFFECT_0);
    Require(player.GetQuestRewardStatus(Keystone) && !player.GetItemCount(Shard) && effect && effect->GetBase()->GetMaxDuration() == 900000 &&
        effect->GetAuraType() == SPELL_AURA_MOD_RESISTANCE && effect->GetMiscValue() == SPELL_SCHOOL_MASK_ALL,
        "The original shrine must consume the shard and grant the 15-minute native aura");
    RespawnShard(source);
    Require(!OpenShard(player, source), "A player who turned in the shard cannot open its source again");
    VisitMulgore(player, powerStone);
    Accept(player, powerStone, Report);
    Require(player.GetQuestStatus(Report) == QUEST_STATUS_COMPLETE, "The shrine must offer the original report back to Torg");
    VisitMulgore(player, torg);
    Reward(player, torg, Report);
    Require(player.GetQuestRewardStatus(Report), "Torg must accept the real report");
    Accept(player, torg, Sisters);
    Require(player.GetQuestStatus(Sisters) == QUEST_STATUS_INCOMPLETE, "Torg must offer the real Sisters of the Sea follow-up");
    std::cout << "PASS Sea Shrine investigation, native keystone retry, reward aura, report, and Sisters offer" << std::endl;
    CheckSisters(map, player, visitor, torg);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSeaShrine, false); }
