#define LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "NativeVashjirRescueSupplies.cpp"
#undef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "ConditionMgr.h"
#include "GroupMgr.h"
#include "Vehicle.h"

void AddSC_vashjir_torrent();

namespace
{
constexpr uint32 Extermination = 26154;
constexpr uint32 Hallazeal = 26143;
constexpr uint32 Rune = 57172;
constexpr uint32 Bind = 79045;
constexpr uint32 PossessedTorrent = 42325;
constexpr uint32 WateryDoom = 78968;
constexpr uint32 Devotee = 42280;
constexpr uint32 Overseer = 42285;

void LoadTorrent(char const* migration)
{
    std::string const quests = "(26141,26142,26154,26143)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(159706,159230) OR (map=0 AND zoneId=5145 AND areaId=4971 AND id IN(47969,41658,42280,42285))");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=19 AND SourceEntry=26154) OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(78968,78972,79224))");
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE conditions");
    Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0, "The L'ghorek safety gates need a connection-local table");
    ApplyRescueMigration(std::getenv("LEGION_VASHJIR_LGHOREK_MIGRATION"));
    if (migration || std::getenv("LEGION_VASHJIR_TRIAL_SEAT"))
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        auto vehicle = WorldDatabase.Query("SHOW CREATE TABLE creature_template");
        Require(vehicle && vehicle->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0, "The vehicle trial needs a private fixture table");
        if (migration)
        {
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=79045");
            auto names = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
            Require(names && names->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0, "The runestone script binding needs a private fixture table");
            ApplyRescueMigration(migration);
        }
        else
            WorldDatabase.DirectExecute("UPDATE creature_template SET VehicleId=224 WHERE entry=42325 AND VehicleId=0");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 4);
    for (uint32 id : {Extermination, Hallazeal})
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        auto provided = WorldDatabase.PQuery("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=%u", id);
        Require(provided && quest->SourceItemId == Rune, "A real L'ghorek vehicle quest lacks the attuned rune");
        quest->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    }
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    if (migration)
        sScriptDataStore->LoadSpellScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_vashjir_torrent();
        sScriptMgr->SwapScriptContext(true);
    }
}

void BindTorrent(LootPlayer& player, Creature& target)
{
    auto* item = player.GetItemByEntry(Rune);
    Require(item && item->IsInWorld(), "The attuned rune was not actually received");
    auto position = target.GetPosition();
    position.m_positionZ += 2.f;
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.SetSelection(target.GetGUID());
    player.RemoveSpellCooldown(Bind);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Bind));
    ObjectGuid const source = target.GetGUID();
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Bind;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 elapsed = 0; elapsed < 6000; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* current = player.GetMap()->GetCreature(source))
            current->Update(100);
        auto const summons = *player.GetSummonList(PossessedTorrent);
        for (auto const& guid : summons)
            if (auto* summon = player.GetMap()->GetCreature(guid))
                summon->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
    auto* mover = player.GetVehicleCreatureBase();
    auto* current = player.GetMap()->GetCreature(source);
    std::cout << "POINT rune area=" << area << " aura=" << player.HasAura(Bind)
        << " owned=" << player.GetSummonList(PossessedTorrent)->size() << " target alive=" << (current && current->IsAlive())
        << " controlled=" << (mover ? mover->GetEntry() : 0) << " credited=" << player.GetQuestObjectiveData(Extermination, 42343) << '\n';
}

void CastVehicleSpell(LootPlayer& player, Creature& mover, uint32 spell)
{
    Require(mover.HasSpell(spell) && player.GetUnitBeingMoved() == &mover,
        "The controlling seat did not publish the real vehicle action");
    mover.RemoveCreatureSpellCooldown(spell);
    mover.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleCastSpellOpcode(packet);
    for (uint32 elapsed = 0; elapsed < 600; elapsed += 100)
    {
        player.Unit::Update(100);
        mover.Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
    }
}

void CheckExtermination(LootPlayer& player, Creature& mover, Creature& lghorek)
{
    auto& map = *player.GetMap();
    Require(mover.HasSpell(78972) && mover.HasSpell(90677) && mover.HasSpell(79224), "The Torrent is missing its Vortex, shield, or Consume Essence slot");
    CastVehicleSpell(player, mover, 90677);
    Require(mover.HasAura(90677), "The vehicle's native Aquatic Shield did not apply");
    auto& zealot = Actor(map, 41658, 159223);
    auto const feedingPosition = zealot.GetPosition();
    map.CreatureRelocation(&mover, feedingPosition.GetPositionX(), feedingPosition.GetPositionY(), feedingPosition.GetPositionZ() + 1.f, feedingPosition.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    mover.SetHealth(mover.GetMaxHealth() / 4);
    uint64 const damagedHealth = mover.GetHealth();
    CastVehicleSpell(player, mover, 79224);
    for (uint32 time = 0; time != 4000; time += 200)
    {
        zealot.Update(200);
        mover.Update(200);
        player.Unit::Update(200);
    }
    Require(mover.GetHealth() > damagedHealth, "Consume Essence did not transfer health from a real Ascendant");

    auto& witness = Actor(map, Devotee, 162723);
    auto const pullPosition = witness.GetPosition();
    map.CreatureRelocation(&mover, pullPosition.GetPositionX() + 8.f, pullPosition.GetPositionY(), pullPosition.GetPositionZ(), pullPosition.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    float const distance = mover.GetExactDist(&witness);
    CastVehicleSpell(player, mover, 78972);
    for (uint32 time = 0; time != 3000; time += 100)
    {
        witness.Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Require(mover.GetExactDist(&witness) < distance - 1.f, "Vortex did not pull a real Twilight Devotee");

    LootPlayer member(KeepSession(map, "Vashj'ir Torrent group member"), map, 6601997, lghorek.GetPosition());
    PrepareVisitor(member, player.getRace());
    member.SetLevel(82);
    member.SetRewardedQuest(26141);
    member.SetRewardedQuest(26142);
    Accept(member, lghorek, Extermination);
    Require(member.IsActiveQuest(Extermination), "A native group member could not accept Extermination");
    auto removeGroup = [&player, &member](Group* group)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Extermination, 0);
    for (auto* recipient : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = recipient->GetGUID();
        slot.Class = recipient->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        recipient->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());
    Move(member, witness.GetPosition());
    for (uint32 attempt = 0; attempt < 8 && witness.IsAlive(); ++attempt)
        CastVehicleSpell(player, mover, WateryDoom);
    member.Unit::Update(200);
    Require(!witness.IsAlive() && member.GetQuestObjectiveData(Extermination, Devotee) > 0 &&
        !member.GetQuestObjectiveData(Extermination, 42343), "Native group death credit was lost or granted an unearned possession");
    group.reset();
    member.GetSession()->SetPlayer(nullptr);

    auto enemies = WorldDatabase.Query("SELECT guid,id FROM creature WHERE map=0 AND areaId=4971 AND id IN(42280,42285) ORDER BY id,guid");
    Require(enemies && enemies->GetRowCount() >= 53, "The temple lacks the original Devotee and Overseer populations");
    do
    {
        Field* row = enemies->Fetch();
        uint32 const entry = row[1].GetUInt32();
        int32 const need = entry == Devotee ? 50 : 3;
        if (int32 const before = player.GetQuestObjectiveData(Extermination, entry); before < need)
        {
            auto& target = Actor(map, entry, row[0].GetUInt64());
            if (!target.IsAlive())
                continue;
            auto const pos = target.GetPosition();
            map.CreatureRelocation(&mover, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 1.f, pos.GetOrientation());
            map.MoveAllCreaturesInMoveList();
            for (uint32 attempt = 0; attempt < 8 && target.IsAlive(); ++attempt)
                CastVehicleSpell(player, mover, WateryDoom);
            Require(!target.IsAlive() && player.GetQuestObjectiveData(Extermination, entry) > before,
                "A real Watery Doom death did not give its owner native quest credit");
        }
    } while (enemies->NextRow() && player.GetQuestStatus(Extermination) == QUEST_STATUS_INCOMPLETE);
    Require(player.GetQuestStatus(Extermination) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(Extermination, Devotee) == 50 && player.GetQuestObjectiveData(Extermination, Overseer) == 3,
        "Watery Doom did not complete the exact native kill objectives");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Extermination;
    reward.QuestGiverGUID = player.GetGUID();
    ObjectGuid const vehicleGuid = mover.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Extermination), "The native remote reward did not accept actual Extermination completion");
    for (uint32 i = 0; i != 4; ++i)
    {
        player.Unit::Update(100);
        if (auto* departing = map.GetCreature(vehicleGuid))
            departing->Update(100);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(!player.GetVehicle(), "The rewarded attempt left a controlled Torrent attached");
    Move(player, lghorek.GetPosition());
    if (!player.IsActiveQuest(Hallazeal))
        Accept(player, lghorek, Hallazeal);
    Require(player.IsActiveQuest(Hallazeal) && player.HasItemCount(Rune), "The native reward did not permit All that Rises and its genuine rune");
    std::cout << "PASS controlled Watery Doom, 50 Devotees and three Overseers, actual remote reward, exit and Hallazeal offer\n";
}

void CheckCancelledAttempt(LootPlayer& player, Creature& mover, Creature& lghorek)
{
    auto& map = *player.GetMap();
    ObjectGuid const vehicleGuid = mover.GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = uint8(player.FindQuestSlot(Extermination));
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    for (uint32 tick = 0; tick != 8; ++tick)
    {
        player.Unit::Update(100);
        if (auto* departing = map.GetCreature(vehicleGuid))
            departing->Update(100);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(!player.IsActiveQuest(Extermination) && !player.GetVehicle() && !map.GetCreature(vehicleGuid) &&
        player.GetUnitBeingMoved() == &player, "Abandoning left an old Torrent or a stale active mover");
    Move(player, lghorek.GetPosition());
    Accept(player, lghorek, Extermination);
    Require(player.IsActiveQuest(Extermination) && player.HasItemCount(Rune) &&
        !player.GetQuestObjectiveData(Extermination, 42343), "Reacceptance reused an abandoned possession receipt");
}

void CheckTorrent()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_TORRENT_MIGRATION");
    LoadTorrent(migration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& lghorek = Actor(map, 42197, 159706);
    LootPlayer player(KeepSession(map, "Vashj'ir Bound Torrent visitor"), map, 6601996, lghorek.GetPosition());
    PrepareVisitor(player, std::getenv("LEGION_NESPIRAH_HORDE") ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetRewardedQuest(26141);
    player.SetRewardedQuest(26142);
    Accept(player, lghorek, Extermination);
    Require(player.GetQuestStatus(Extermination) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Rune), "L'ghorek did not give the true Extermination offer and rune");
    if (migration)
    {
        auto& incorrect = Actor(map, 41658, 159221);
        BindTorrent(player, incorrect);
        Require(player.GetSummonList(PossessedTorrent)->empty() && !player.GetQuestObjectiveData(Extermination, 42343),
            "The Extermination rune accepted the wrong target");
    }
    auto& torrent = Actor(map, 47969, 160033);
    BindTorrent(player, torrent);
    auto const* nativeSummon = sSummonPropertiesStore.LookupEntry(3021);
    Require(nativeSummon, "The native vehicle summon properties are absent");
    std::cout << "POINT native properties control=" << nativeSummon->Control << " title=" << nativeSummon->Title
        << " possession vehicle=" << sObjectMgr->GetCreatureTemplate(PossessedTorrent)->VehicleId << '\n';
    auto* mover = player.GetVehicleCreatureBase();
    if (!migration && !std::getenv("LEGION_VASHJIR_TRIAL_SEAT"))
    {
        Require(player.GetSummonList(PossessedTorrent)->size() == 1 && !mover && !player.GetQuestObjectiveData(Extermination, 42343),
            "The original missing Torrent seat did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the genuine rune publishes the normal Torrent entry without any usable vehicle seat\n";
    }
    else
    {
        bool const boarded = mover && mover->GetEntry() == PossessedTorrent && mover->GetVehicleKit()->GetPassenger(0) == &player;
        bool const credited = player.GetQuestObjectiveData(Extermination, 42343) == 1;
        Require(boarded, "A verified controlling seat did not make native possession board its owner");
        Require(credited, "The actual Torrent seat did not grant exactly one native possession credit");
        if (migration && std::getenv("LEGION_VASHJIR_TORRENT_COMBAT"))
        {
            CheckCancelledAttempt(player, *mover, lghorek);
            auto& second = Actor(map, 47969, 160034);
            BindTorrent(player, second);
            auto* next = player.GetVehicleCreatureBase();
            Require(next && next->GetEntry() == PossessedTorrent && player.GetQuestObjectiveData(Extermination, 42343) == 1,
                "A fresh quest attempt did not possess a different original Bound Torrent");
            CheckExtermination(player, *next, lghorek);
        }
        else
            player.ExitVehicle();
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTorrent, false); }
