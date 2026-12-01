#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartScriptMgr.h"
#include <chrono>
#include <thread>

void AddSC_feralas();

namespace
{
constexpr uint32 ZappedGiants = 25465;
constexpr uint32 Shrinker = 18904;
constexpr uint32 ShrinkSpell = 23359;
constexpr uint32 Residue = 18956;
constexpr uint32 Strider = 5359;
constexpr uint32 Miniature = 14603;

void LoadZorbin()
{
    LoadBarrensQuests(
#include "NativeZorbinShrinker.inc"
        , 1);
    auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(ZappedGiants));
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=25465");
    Require(addon && quest->SourceItemId == Shrinker, "The original provided shrinker is missing");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=167388 OR id=5359 AND map=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=25465");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=25465");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(5359,14603)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=23359");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    HashMapHolder<Pet>::SetSize(1000);
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN (5359,14603)";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(LootTemplates_Creature.HaveLootFor(Strider) && LootTemplates_Creature.HaveLootFor(Miniature),
        "The original unshrunk and miniature giant loot must be loaded");
}

void UseShrinker(LootPlayer& player, Creature const& target)
{
    auto item = player.GetItemByEntry(Shrinker);
    Require(item, "The normal quest item is not in the player's bag");
    auto spell = sSpellMgr->GetSpellInfo(ShrinkSpell);
    Require(spell, "The original shrinker spell is missing");
    for (uint8 tick = 0; tick < 50 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) || player.HasSpellCooldown(ShrinkSpell)); ++tick)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Advance(player, 100);
    }
    Require(!player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) && !player.HasSpellCooldown(ShrinkSpell),
        "The natural item cooldown did not elapse");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ShrinkSpell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, ShrinkSpell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 2500);
}

void KillStrider(LootPlayer& player, Creature& giant, bool petKill)
{
    auto kill = [&giant](Unit& attacker)
    {
        uint64 const health = std::max(giant.GetHealth(&attacker), giant.GetHealth());
        float const scale = std::max(1.0f, giant.GetHealthMultiplierForTarget(&attacker));
        attacker.DealDamage(&giant, uint32(std::ceil(double(health) * scale)) + 1, nullptr, DIRECT_DAMAGE,
            SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (petKill)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.SetOwnerGUID(player.GetGUID());
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The pet was not registered to its actual owner");
        kill(pet);
        player.SetMinion(&pet, false);
    }
    else
        kill(player);
    Advance(player, 1000);
    Require(!giant.IsAlive(), "The real giant survived the lethal hit");
}

void LootResidue(LootPlayer& player, Creature& giant)
{
    auto session = player.GetSession();
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = giant.GetGUID();
    session->HandleLootUnit(open);
    std::cout << "Zorbin loot entry=" << giant.GetEntry() << " templateLoot=" << giant.GetCreatureTemplate()->lootid <<
        " recipient=" << (giant.GetLootRecipient() == &player) << " sameLootTarget=" << (player.GetLootGUID() == giant.GetGUID()) << '\n';
    for (Loot* loot : {&giant.loot, player.GetPersonalLoot(giant.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            std::cout << "Zorbin loot response items=" << response.Items.size() << " registered=" << bool(loot->GetGUID()) << '\n';
            for (auto const& item : response.Items)
                if (item.Loot.ItemID == Residue)
                {
                    std::cout << "Zorbin native residue slot=" << unsigned(item.LootListID) << '\n';
                    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                    take.Loot.push_back({loot->GetGUID(), item.LootListID});
                    session->HandleAutostoreLootItemOpcode(take);
                }
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = giant.GetGUID();
    session->HandleLootRelease(close);
}

void CheckZorbinFaction(uint8 race)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto giver = Spawn(map, 14637, 167388);
    LootPlayer player(KeepSession(map, "Zorbin's actual quest item"), map, 2546500 + race, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
    Accept(player, *giver, ZappedGiants);
    Require(player.GetQuestStatus(ZappedGiants) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Shrinker, 1, false),
        "Accepting the genuine quest did not provide the item");
    UseShrinker(player, *giver);
    Require(giver->GetEntry() == 14637 && !player.HasItemCount(Residue, 1, false), "The item affected an unrelated target");

    auto unshrunk = Spawn(map, Strider, 202147);
    Move(player, unshrunk->GetPosition());
    KillStrider(player, *unshrunk, false);
    LootResidue(player, *unshrunk);
    Require(!player.HasItemCount(Residue, 1, false), "An unshrunk shore strider gave miniaturization residue");
    auto tapped = Spawn(map, Strider, 202154);
    LootPlayer other(KeepSession(map, "Zorbin existing loot recipient"), map, 2546550 + race, tapped->GetPosition());
    PrepareVisitor(other, race);
    other.SetLevel(40);
    other.DealDamage(tapped, 10, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(tapped->GetLootRecipient() == &other, "The original strider did not obtain its normal existing tap");
    Move(player, tapped->GetPosition());
    UseShrinker(player, *tapped);
    Require(tapped->GetLootRecipient() == &other &&
        tapped->HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_TAPPED), "The item stole or hid an existing tap");
    if (tapped->GetEntry() == Strider)
        tapped->AI()->SpellHit(&player, sSpellMgr->GetSpellInfo(ShrinkSpell));
    Require(tapped->GetEntry() == Miniature && tapped->GetLootRecipient() == &other &&
        tapped->HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_TAPPED), "A completed native shrink hit lost the existing tap");
    uint32 count = 0;
    for (uint64 guid : {202148,202149,202150,202151,202152,202153})
    {
        auto giant = Spawn(map, Strider, guid);
        Move(player, giant->GetPosition());
        auto original = giant->GetGUID();
        auto level = giant->getLevel();
        auto maxHealth = giant->GetMaxHealth();
        UseShrinker(player, *giant);
        Require(giant->GetEntry() == Miniature && giant->GetGUID() == original && giant->IsAlive(),
            "The real item did not shrink the original actor before death");
        Require(giant->getLevel() <= level && giant->GetMaxHealth() > 0 && giant->GetMaxHealth() < maxHealth,
            "The actual miniature became stronger or had no valid health");
        Require(player.GetItemCount(Residue, false) == count, "Shrinking alone granted residue");
        KillStrider(player, *giant, !count);
        LootResidue(player, *giant);
        Require(player.GetItemCount(Residue, false) == ++count, "The original miniature's corpse did not yield one actual residue");
    }
    Require(player.GetQuestStatus(ZappedGiants) == QUEST_STATUS_COMPLETE, "The six looted residues did not finish the quest");
    Move(player, giver->GetPosition());
    Reward(player, *giver, ZappedGiants);
    Require(player.GetQuestRewardStatus(ZappedGiants) && !player.HasItemCount(Residue, 1, false), "Zorbin did not reward the actual residues");
    std::cout << "PASS Zorbin race=" << unsigned(race) << " actual item, six transformed deaths, pet ownership and loot reward\n";
}

void CheckZorbin()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_feralas();
    sScriptMgr->SwapScriptContext(true);
    LoadZorbin();
    CheckZorbinFaction(RACE_HUMAN);
    CheckZorbinFaction(RACE_ORC);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckZorbin);
}
