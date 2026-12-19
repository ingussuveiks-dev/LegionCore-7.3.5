#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "SmartScriptMgr.h"
#include "Spell.h"

namespace
{
constexpr uint32 FlameseersStaff = 25472;
constexpr uint32 Flamebreaker = 25323;
constexpr uint32 Staff = 53107;
constexpr uint32 StaffSpell = 75206;
constexpr uint32 FlameAscendant = 38896;
constexpr uint32 FlameSpirit = 40065;

struct FlamebreakerPet : LootPet
{
    FlamebreakerPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void LoadFlamebreaker()
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(25323,25472)");
    LoadBarrensQuests(query.c_str(), 2);
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=25323");
    Require(provided && provided->Fetch()[0].GetUInt32() == 1, "The original staff receipt is missing");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Flamebreaker))->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=147009 OR guid BETWEEN 147113 AND 147121");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=38896 AND source_type IN(0,9)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceEntry IN(75206,74723,38896,25323) AND SourceTypeOrReferenceId IN(13,17,19,20,22)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=25323");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=25323");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(38896,40065)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
}

void UseStaff(LootPlayer& player, Creature& ascendant)
{
    auto item = player.GetItemByEntry(Staff);
    Require(item && item->IsInWorld(), "The original staff is not in the player's bag");
    for (uint32 waited = 0; player.HasSpellCooldown(StaffSpell) && waited < 10500; waited += 50)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Advance(player, 50);
    }
    Require(!player.HasSpellCooldown(StaffSpell), "The original staff cooldown did not expire");
    auto info = sSpellMgr->GetSpellInfo(StaffSpell);
    Require(info && player.IsAlive(), "The defender did not survive to the next original Ascendant");
    std::cout << "POINT staff ready health=" << player.GetHealth() << '/' << player.GetMaxHealth()
        << " combat=" << player.isInCombat() << " usableInCombat=" << info->CanBeUsedInCombat()
        << " inUse=" << item->IsInUse() << " globalCooldown=" << player.GetGlobalCooldownMgr().HasGlobalCooldown(info) << '\n';
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = StaffSpell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, StaffSpell, ascendant.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = ascendant.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

std::vector<Creature*> FindWave(LootPlayer& player, Creature const& ascendant)
{
    std::list<Creature*> nearby;
    player.GetCreatureListWithEntryInGrid(nearby, FlameSpirit, 30.0f);
    std::vector<Creature*> wave;
    for (Creature* spirit : nearby)
        if (auto summon = spirit->ToTempSummon(); summon && summon->IsAlive() && summon->GetSummonerGUID() == ascendant.GetGUID())
            wave.push_back(spirit);
    return wave;
}

void CheckFlamebreaker()
{
    LoadFlamebreaker();
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto& giver = Actor(map, 39857, 147009);
    LootPlayer player(KeepSession(map, "Hyjal Flamebreaker"), map, 6601998, giver.GetPosition());
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(85);
    Accept(player, giver, Flamebreaker);
    Require(!player.IsActiveQuest(Flamebreaker), "Flamebreaker accepted before The Flameseer's Staff");
    player.SetRewardedQuest(FlameseersStaff);
    Accept(player, giver, Flamebreaker);
    Require(player.GetQuestStatus(Flamebreaker) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Staff),
        "The original questgiver did not start Flamebreaker and provide its staff");
    Reward(player, giver, Flamebreaker);
    Require(!player.GetQuestRewardStatus(Flamebreaker), "The quest rewarded before the required 30 spirit deaths");

    uint32 kills = 0;
    constexpr uint32 firstSpawn = 147113;
    constexpr uint32 spawnCount = 9;
    for (uint32 index = 0; index < spawnCount && kills < 30; ++index)
    {
        uint32 spawn = firstSpawn + (index + (horde ? 7 : 0)) % spawnCount;
        auto& ascendant = Actor(map, FlameAscendant, spawn);
        Position approach = ascendant.GetPosition();
        approach.m_positionX += 2.0f;
        approach.SetOrientation(3.14159265f);
        Move(player, approach);
        std::cout << "POINT Flame Ascendant " << spawn << " range=" << player.GetExactDist(&ascendant)
            << " LOS=" << player.IsWithinLOSInMap(&ascendant) << " phase=" << player.InSamePhase(&ascendant) << '\n';
        UseStaff(player, ascendant);
        std::vector<Creature*> wave;
        for (uint32 elapsed = 0; wave.size() < 4 && elapsed < 10000; elapsed += 100)
        {
            Advance(player, 100);
            ascendant.Update(100);
            map.MoveAllCreaturesInMoveList();
            map.RemoveAllObjectsInRemoveList();
            wave = FindWave(player, ascendant);
        }
        std::cout << "POINT Flame Ascendant " << spawn << " spirits=" << wave.size() << " alive=" << ascendant.IsAlive()
            << " casterAura=" << player.HasAura(StaffSpell) << " targetAura=" << ascendant.HasAura(StaffSpell) << '\n';
        Require(!ascendant.IsAlive() && wave.size() == 4, "A genuine Flameseer's Staff use did not produce the four authored Flame Spirits");
        for (Creature* spirit : wave)
        {
            if (kills == 30)
                break;
            Move(player, spirit->GetPosition());
            auto strike = [spirit](Unit& killer)
            {
                double damage = std::ceil(double(spirit->GetHealth(&killer)) * spirit->GetHealthMultiplierForTarget(&killer)) + 1.0;
                Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A summoned Flame Spirit has invalid health scaling");
                killer.DealDamage(spirit, uint32(damage));
            };
            if (horde)
            {
                FlamebreakerPet pet(player, map);
                pet.Relocate(spirit->GetPosition());
                strike(pet);
            }
            else
                strike(player);
            Advance(player, 200);
            ++kills;
            std::cout << "POINT Flame Spirit guid=" << spirit->GetGUIDLow()
                << " alive=" << spirit->IsAlive() << " health=" << spirit->GetHealth(&player)
                << " rewardAllowed=" << spirit->IsDamageEnoughForLootingAndReward()
                << " progress=" << player.GetQuestObjectiveData(Flamebreaker, FlameSpirit)
                << " flags=" << spirit->GetUInt32Value(UNIT_FIELD_FLAGS) << '\n';
            Require(!spirit->IsAlive() && player.GetQuestObjectiveData(Flamebreaker, FlameSpirit) == int32(kills),
                "A genuine Flame Spirit death did not give one quest credit to its eligible player");
        }
    }

    Require(kills == 30 && player.GetQuestStatus(Flamebreaker) == QUEST_STATUS_COMPLETE,
        "Thirty actual Flame Spirit deaths did not complete the quest");
    Move(player, giver.GetPosition());
    Reward(player, giver, Flamebreaker);
    Require(player.GetQuestRewardStatus(Flamebreaker) && !player.HasItemCount(Staff), "The original Flamebreaker reward or staff cleanup failed");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Flamebreaker, real staff, authored Spirit summons, thirty native deaths and reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFlamebreaker, false); }
