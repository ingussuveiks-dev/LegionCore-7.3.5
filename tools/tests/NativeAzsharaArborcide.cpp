#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "RunawayShredder.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "UpdateData.h"
#include "Vehicle.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Defense = 14146;
constexpr uint32 Arborcide = 14155;
constexpr uint32 Grabbit = 35086;
constexpr uint32 Backup = 35196;
constexpr uint32 Ancient = 35198;
constexpr uint32 ReadySource = 98134;
constexpr uint32 FlingBlade = 66868;

void LoadArborcide(char const* migration)
{
    std::string const quests = "(14129,14135,14146,14155,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND (guid IN(96918,98125,98134) OR id=35196)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35086,35111,35198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35086,35111,35129,35196,35198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(35111,35129,35196)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(66811,66868,66893,66937)) OR (SourceTypeOrReferenceId=18 AND SourceGroup=35196) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14155) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35111,35129,35196,35198))");
    if (migration)
    {
        for (auto const* name : {"creature", "creature_template", "conditions"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Candidate SQL requires private fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY (guid)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        std::ifstream input(migration);
        Require(bool(input), "The staged backup placement migration must be readable");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    auto placementTable = WorldDatabase.Query("SHOW CREATE TABLE creature");
    Require(placementTable && placementTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "Only the isolated backup placement GUIDs may be remapped");
    WorldDatabase.DirectExecute("UPDATE creature SET guid=373011 WHERE guid=146769000 AND id=35196");
    WorldDatabase.DirectExecute("UPDATE creature SET guid=373012 WHERE guid=146769001 AND id=35196");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
}

void ClickShredder(LootPlayer& player, Creature& source)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 elapsed = 0; !player.GetVehicle() && elapsed < 7000; elapsed += 50)
        Tick(player, 50);
}

std::optional<uint32> PublishedClickFlags(Creature& source, Player& receiver)
{
    source.ClearUpdateMask(true);
    ByteBuffer update;
    source.BuildValuesUpdate(UPDATETYPE_VALUES, &update, &receiver);
    auto const blockCount = update.read<uint8>();
    std::vector<uint32> mask(blockCount);
    for (auto& block : mask)
        update >> block;
    for (uint32 field = 0; field <= UNIT_FIELD_NPC_FLAGS; ++field)
        if (field / 32 < mask.size() && (mask[field / 32] & (1u << (field % 32))))
        {
            auto const value = update.read<uint32>();
            if (field == UNIT_FIELD_NPC_FLAGS)
                return value;
        }
    return std::nullopt;
}

void CheckArborcide()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_ARBORCIDE_MIGRATION");
    bool const baseline = std::getenv("LEGION_AZSHARA_ARBORCIDE_BASELINE");
    LoadArborcide(migration);
    Map map(1, 393, 0, DIFFICULTY_NONE);
    auto& grabbit = *Spawn(map, Grabbit, 96918);
    auto& ancient = *Spawn(map, Ancient, 98125);
    LootPlayer defender(KeepSession(map, "Rear Gate shredder driver"), map, 361419, grabbit.GetPosition());
    LootPlayer visitor(KeepSession(map, "Rear Gate bystander"), map, 361420, grabbit.GetPosition());
    for (auto* player : {&defender, &visitor})
    {
        PrepareVisitor(*player, RACE_GOBLIN);
        player->SetLevel(12);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->GetSession()->SetServerControlledPlayer();
    }
    defender.SetRewardedQuest(Defense);
    VisitMulgore(defender, grabbit);
    Accept(defender, grabbit, Arborcide);
    Require(defender.GetQuestStatus(Arborcide) == QUEST_STATUS_INCOMPLETE, "Grabbit must offer Arborcide after the defense");

    auto placements = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1 AND id=35196 ORDER BY guid");
    Creature* driver = nullptr;
    Creature* remainingBackup = nullptr;
    if (baseline)
    {
        Require(!placements && !defender.GetVehicle(), "The previous data must lack the emergency backup route at the Rear Gate");
        auto& runway = *Spawn(map, RunawayShredder::Source, ReadySource);
        VisitMulgore(defender, runway);
        runway.AI()->AttackStart(&defender);
        runway.SetHealth(runway.CountPctFromMaxHealth(9));
        runway.Update(250);
        Require(RunawayShredder::CanReprogram(&defender, &runway), "The old ordinary capture route must still be usable");
        ClickShredder(defender, runway);
        driver = defender.GetVehicleBase() ? defender.GetVehicleBase()->ToCreature() : nullptr;
        if (!driver)
        {
            std::cout << "Capture waiting: source=" << runway.GetDBTableGUIDLow() << " reservation=" << runway.GetTargetGUID().GetGUIDLow()
                << " owned vehicles=" << defender.GetSummonList(RunawayShredder::Vehicle)->size() << std::endl;
            if (auto* pending = map.GetCreature(runway.GetTargetGUID()))
                std::cout << "Pending vehicle distance=" << defender.GetDistance(pending) << " seat="
                    << RunawayShredder::CanBoard(&defender, pending->ToTempSummon(), RunawayShredder::Driver) << std::endl;
        }
    }
    else
    {
        Require(placements && placements->GetRowCount() == 2, "Two actual Backup Shredders must load at the Rear Gate");
        auto& backup = *Spawn(map, Backup, placements->Fetch()[0].GetUInt32());
        Require(backup.GetAreaId() == 4745, "The advertised source must be in the actual Rear Gate area");
        VisitMulgore(visitor, backup);
        Require(!visitor.canSeeSpellClickOn(&backup), "The reserve spell-click must be absent for a bystander");
        ClickShredder(visitor, backup);
        Require(!visitor.GetVehicle() && visitor.GetSummonList(RunawayShredder::Vehicle)->empty(), "An unrelated player must not receive a backup");
        VisitMulgore(defender, backup);
        Require(defender.canSeeSpellClickOn(&backup), "An eligible player must see the real reserve spell-click");
        auto const flags = PublishedClickFlags(backup, defender);
        Require(flags && (*flags & UNIT_NPC_FLAG_SPELLCLICK), "Nearby clients must receive the enabled click flag after quest acceptance");
        ClickShredder(defender, backup);
        driver = defender.GetVehicleBase() ? defender.GetVehicleBase()->ToCreature() : nullptr;

        placements->NextRow();
        remainingBackup = Spawn(map, Backup, placements->Fetch()[0].GetUInt32());
        Require(remainingBackup->GetAreaId() == 4745, "Both backup locations must resolve to the actual Rear Gate area");
        visitor.SetRewardedQuest(Defense);
        VisitMulgore(visitor, grabbit);
        Accept(visitor, grabbit, Arborcide);
        VisitMulgore(visitor, *remainingBackup);
        Require(visitor.canSeeSpellClickOn(remainingBackup), "An independent participant must be able to use the second emergency source");
        Abandon(visitor, Arborcide);
        Require(!visitor.canSeeSpellClickOn(remainingBackup), "Abandoning Arborcide must remove access to the emergency source");
        auto const removed = PublishedClickFlags(*remainingBackup, visitor);
        Require(removed && !(*removed & UNIT_NPC_FLAG_SPELLCLICK), "Nearby clients must receive the disabled click flag on abandonment");
        ClickShredder(visitor, *remainingBackup);
        Require(!visitor.GetVehicle() && visitor.GetSummonList(RunawayShredder::Vehicle)->empty(), "An abandoned quest must not start a reserve summon");
    }
    Require(driver && RunawayShredder::IsReprogrammed(*driver) && driver->GetVehicleKit()->GetPassenger(RunawayShredder::Driver) == &defender,
        "The native spell click must board the real owner's seat");
    Require(!defender.GetQuestObjectiveData(Arborcide, Ancient), "Taking a shredder must not advance Arborcide");

    auto const* flingBlade = sSpellMgr->GetSpellInfo(FlingBlade);
    Require(flingBlade && driver->HasSpell(FlingBlade), "The authored vehicle must have its native Fling Blade ability");
    float const attackDistance = (flingBlade->GetMinRange() + flingBlade->GetMaxRange()) * 0.5f;
    driver->NearTeleportTo(ancient.GetNearPosition(attackDistance, 0.0f));
    map.MoveAllCreaturesInMoveList();
    Tick(defender, 250);
    Require(defender.GetVehicleBase() == driver && driver->IsValidAttackTarget(&ancient), "The real Ancient must be attackable from the owned shredder");
    Require(driver->IsWithinLOSInMap(&ancient) && driver->GetDistance(&ancient) < flingBlade->GetMaxRange(),
        "The queued map relocation must put the driver within spell reach of the actual Ancient");
    if (baseline)
        driver->DealDamage(&ancient, uint32(std::ceil(double(ancient.GetHealth(driver)) * std::max(1.0f, ancient.GetHealthMultiplierForTarget(driver)))) + 1,
            nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    else
    {
        driver->SetHealth(driver->CountPctFromMaxHealth(40));
        driver->CastSpell(driver, 66937, true);
        Require(driver->IsFullHealth(), "The real Recharge spell must heal the borrowed shredder");
        ancient.SetHealth(1);
        driver->SetOrientation(driver->GetAngle(&ancient));
        Require(defender.GetUnitBeingMoved() == driver, "The player must control the shredder when firing");
        WorldPackets::Spells::CastSpell shot{WorldPacket(CMSG_CAST_SPELL)};
        shot.Cast.SpellID = FlingBlade;
        shot.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, FlingBlade,
            sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
        shot.Cast.Target.Flags = TARGET_FLAG_UNIT | TARGET_FLAG_DEST_LOCATION;
        shot.Cast.Target.Unit = ancient.GetGUID();
        shot.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, ancient.GetPosition()};
        defender.GetSession()->HandleCastSpellOpcode(shot);
        for (uint32 elapsed = 0; ancient.IsAlive() && elapsed < 3000; elapsed += 50)
        {
            GameTime::UpdateGameTimers();
            driver->Update(50);
            Tick(defender, 50);
        }
        if (ancient.IsAlive())
            std::cout << "Fling Blade distance=" << driver->GetDistance(&ancient) << " range="
                << flingBlade->GetMinRange() << '-' << flingBlade->GetMaxRange() << std::endl;
    }
    Tick(defender, 250);
    Require(!ancient.IsAlive() && defender.GetQuestObjectiveData(Arborcide, Ancient) == 1 && defender.GetQuestStatus(Arborcide) == QUEST_STATUS_COMPLETE,
        "A real killing blow by the controlled shredder must credit its eligible player");
    defender.ExitVehicle();
    driver->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
    VisitMulgore(defender, grabbit);
    Reward(defender, grabbit, Arborcide);
    Require(defender.GetQuestRewardStatus(Arborcide), "Grabbit must accept the completed Arborcide reward");
    if (remainingBackup)
    {
        VisitMulgore(defender, *remainingBackup);
        Require(!defender.canSeeSpellClickOn(remainingBackup), "Turning in Arborcide must close access to the emergency source");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL missing Arborcide emergency source; ordinary recapture and Ancient death credit work"
                           : "PASS Arborcide emergency source, quest and seat admission, Recharge, Fling Blade, and Grabbit reward") << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckArborcide, false); }
