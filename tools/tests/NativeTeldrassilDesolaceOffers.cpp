#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "LootPackets.h"
#include <fstream>

namespace
{
constexpr uint32 Tears = 2518;
constexpr uint32 Spinnerets = 8344;
constexpr uint32 ShellfishTrade = 5421;
constexpr uint32 Shellfish = 13545;
constexpr uint32 BloodbellyFish = 13546;
constexpr uint32 Trap = 176582;

void LoadOffers(bool baseline)
{
    std::string const ids = "(2518,2519,2520,5386,5421)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + ids).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry IN(2519,5386)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(79067,79088,173309)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(2518,5421)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(2518,5421)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=7319 AND Item=8344");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=176582");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=176582 AND map=1 AND zoneId=405");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=176582");
    if (!baseline)
    {
        auto migration = std::getenv("LEGION_TELDRASSIL_DESOLACE_MIGRATION");
        Require(migration, "A staged Teldrassil or Desolace migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the Teldrassil or Desolace migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + ids);
    LoadBarrensQuests(query.c_str(), 5);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(addons && addons->GetRowCount() == 5, "The active offers and retired introduction rows are required");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        uint32 const objectiveFlags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(objectiveFlags);
        if (quest->NextQuestID)
            if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
                next->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->Id) : int32(quest->Id));
    } while (addons->NextRow());

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 174000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 174000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(7319), "The original Silvery Spinnerets loot row did not load");
    loaded.clear();
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Trap), "The original shellfish trap loot did not load");
}

void TakeLoot(LootPlayer& player, Loot& loot, uint32 entry)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == entry)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(loot.GetGUID(), item.LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    if (player.GetLootGUID())
        player.GetSession()->DoLootRelease(player.GetLootGUID());
}

struct SathrahPet : LootPet
{
    SathrahPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

void CheckTears(Map& map, bool baseline, bool pet)
{
    auto* aMoora = Spawn(map, 7313, 79067);
    auto* sathrah = Spawn(map, 7319, 79088);
    LootPlayer player(KeepSession(map, "Tears of the Moon"), map, pet ? 6601701 : 6601700, aMoora->GetPosition());
    PrepareVisitor(player, RACE_NIGHTELF);
    player.SetLevel(14);
    Accept(player, *aMoora, Tears);
    if (baseline)
    {
        Require(!player.IsActiveQuest(Tears), "The retired Temple of the Moon prerequisite did not block the original quest");
        std::cout << "EXPECTED COUNTERFACTUAL A'moora does not offer Tears of the Moon\n";
    }
    else
    {
        Require(player.GetQuestStatus(Tears) == QUEST_STATUS_INCOMPLETE, "The released offer did not accept without the retired introduction");
        Move(player, sathrah->GetPosition());
        for (int attempt = 0; attempt < 5 && !player.HasItemCount(Spinnerets); ++attempt)
        {
            if (!sathrah->IsAlive())
                sathrah->Respawn(true);
            auto defeat = [sathrah](Unit& hitter)
            {
                double const damage = std::ceil(double(sathrah->GetHealth(&hitter)) * sathrah->GetHealthMultiplierForTarget(&hitter)) + 1;
                Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid scaled Lady Sathrah damage");
                hitter.DealDamage(sathrah, uint32(damage));
            };
            if (pet)
            {
                SathrahPet guardian(player, map);
                defeat(guardian);
            }
            else
                defeat(player);
            Tick(player, 200);
            Require(!sathrah->IsAlive(), "Lady Sathrah survived the scaled final blow");
            WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
            open.Unit = sathrah->GetGUID();
            player.GetSession()->HandleLootUnit(open);
            TakeLoot(player, sathrah->loot, Spinnerets);
        }
        Require(player.GetItemCount(Spinnerets) == 1 && player.GetQuestStatus(Tears) == QUEST_STATUS_COMPLETE,
            "Lady Sathrah did not provide the original quest-only loot");
        Move(player, aMoora->GetPosition());
        Reward(player, *aMoora, Tears);
        Require(player.GetQuestRewardStatus(Tears) && !player.HasItemCount(Spinnerets), "A'moora did not consume the spinnerets and reward the quest");
        std::cout << "PASS Tears of the Moon through native loot and reward, pet=" << pet << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckFish(Map& map, bool baseline)
{
    auto* jinar = Spawn(map, 11317, 173309);
    LootPlayer player(KeepSession(map, "Fish in a Bucket"), map, 6601702, jinar->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(38);
    Accept(player, *jinar, ShellfishTrade);
    if (baseline)
    {
        Require(!player.IsActiveQuest(ShellfishTrade), "The retired Catch of the Day quest did not block the exchange");
        std::cout << "EXPECTED COUNTERFACTUAL Jinar'Zillen does not offer Fish in a Bucket\n";
    }
    else
    {
        Require(player.GetQuestStatus(ShellfishTrade) == QUEST_STATUS_INCOMPLETE, "The released shellfish exchange did not accept");
        auto const* quest = sQuestDataStore->GetQuestTemplate(ShellfishTrade);
        Require(quest->IsRepeatable(), "The original Legion shellfish exchange must remain repeatable");
        auto placements = WorldDatabase.Query("SELECT guid FROM gameobject ORDER BY guid");
        Require(placements && placements->GetRowCount() >= 10, "The original shellfish trap locations are required");
        auto lock = sLockStore.LookupEntry(43);
        Require(lock, "The original shellfish trap lock is missing");
        uint32 openSpell = 0;
        for (uint32 candidate : {3365, 6247, 6478, 8386})
            if (auto const* spell = sSpellMgr->GetSpellInfo(candidate))
                if (auto const* effect = spell->GetEffect(EFFECT_0); effect && effect->Effect == SPELL_EFFECT_OPEN_LOCK)
                    for (uint8 i = 0; i < 8; ++i)
                        if (lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == effect->MiscValue && !lock->Skill[i])
                            openSpell = candidate;
        Require(openSpell, "The native spell for opening the shellfish trap is missing");
        do
        {
            uint32 const guid = placements->Fetch()[0].GetUInt32();
            auto const* data = sObjectMgr->GetGOData(guid);
            Require(data, "The native trap placement did not load");
            map.LoadGrid(data->posX, data->posY);
            auto* trap = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Trap, guid));
            Require(trap && trap->GetGOInfo()->GetLockId() == 43, "The published trap lost its original lock");
            trap->Update(10000);
            Require(trap->getLootState() == GO_READY, "The newly loaded trap did not reach its normal ready state");
            Move(player, trap->GetPosition());
            Require(player.CastSpell(trap, openSpell, false) == SPELL_CAST_OK, "The original trap could not be opened");
            Tick(player, 6000);
            Require(player.GetLootGUID() == trap->GetGUID(), "The original trap did not open a loot window");
            auto* loot = trap->IsPersonal() ? player.GetPersonalLoot(trap->GetGUID()) : &trap->loot;
            Require(loot, "The trap loot window did not publish its loot container");
            TakeLoot(player, *loot, Shellfish);
        } while (player.GetItemCount(Shellfish) < 5 && placements->NextRow());
        uint32 const collected = player.GetItemCount(Shellfish);
        std::cout << "Shellfish collected=" << collected << ", objective=" << player.GetQuestObjectiveData(ShellfishTrade, Shellfish)
            << ", status=" << unsigned(player.GetQuestStatus(ShellfishTrade)) << ", loot eligibility=" << player.HasQuestForItem(Shellfish) << '\n';
        Require(collected >= 5 && player.GetQuestStatus(ShellfishTrade) == QUEST_STATUS_COMPLETE,
            "Five or more real shellfish must complete the original exchange");
        Move(player, jinar->GetPosition());
        Reward(player, *jinar, ShellfishTrade);
        Require(player.GetItemCount(Shellfish) == collected - 5 && player.GetItemCount(BloodbellyFish) == 1,
            "Jinar'Zillen did not trade five shellfish for one Bloodbelly Fish");
        Accept(player, *jinar, ShellfishTrade);
        Require(player.GetQuestStatus(ShellfishTrade) == QUEST_STATUS_INCOMPLETE, "A repeat offer did not open after the original exchange");
        std::cout << "PASS Fish in a Bucket through native trap loot, exchange and repeat acceptance\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckOffers()
{
    bool const baseline = std::getenv("LEGION_TELDRASSIL_DESOLACE_BASELINE") != nullptr;
    LoadOffers(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    if (std::getenv("LEGION_FISH_IN_A_BUCKET"))
        CheckFish(map, baseline);
    else
        CheckTears(map, baseline, std::getenv("LEGION_TELDRASSIL_PET") != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOffers, false); }
