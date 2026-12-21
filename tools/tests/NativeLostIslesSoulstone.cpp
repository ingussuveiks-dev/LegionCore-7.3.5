#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

namespace
{
constexpr uint32 SoulstoneQuest = 25123, Blastshadow = 39194, SoulstoneCredit = 39276;
constexpr uint32 SoulstoneChest = 202574, SoulstoneItem = 52481, DestroySoulstone = 73702;

class SoulstonePet : public LootPet
{
public:
    SoulstonePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

Creature& FindGreely(LootPlayer& player, Map& map)
{
    auto& assistant = *Spawn(map, 38124, 242591);
    player.SetRewardedQuest(24958);
    player.SetRewardedQuest(GallywixLaborMine);
    VisitMulgore(player, assistant);
    Accept(player, assistant, Ideas);
    Require(player.IsActiveQuest(Ideas), "The original Assistant Greely must offer Kaja'Cola Gives You IDEAS!");
    LootMaterial(player, map, Overseer, 1);
    VisitMulgore(player, assistant);
    Reward(player, assistant, Ideas);
    Require(player.GetQuestRewardStatus(Ideas), "The original Greely must accept the actual cola");
    Advance(player, 1500);
    std::list<Creature*> followers;
    player.GetCreatureListWithEntryInGrid(followers, Greely, 30.f);
    followers.remove_if([&player](Creature* actor)
    {
        return !actor->ToTempSummon() || actor->ToTempSummon()->GetSummonerGUID() != player.GetGUID();
    });
    Require(followers.size() == 1, "The real Ideas reward must summon the player's own Greely");
    return *followers.front();
}

void TakeSoulstone(LootPlayer& player, Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == SoulstoneChest, "The original soulstone chest must have a placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, SoulstoneChest, spawn));
    Require(chest && chest->IsInWorld(), "The real soulstone chest must load into the original mine");
    VisitMulgore(player, *chest);
    chest->Update(10000);
    Require(chest->InSamePhase(&player) && chest->getLootState() == GO_READY, "The soulstone chest must be ready in the original phase");
    Require(chest->GetGOInfo()->GetLockId() == 1690 && player.CastSpell(chest, 3365, false) == SPELL_CAST_OK,
        "The original soulstone chest lock must open through the standard spell");
    Advance(player, 5000);
    Require(player.GetLootGUID() == chest->GetGUID(), "The original chest must present loot");
    Loot* loot = chest->IsPersonal() ? player.GetPersonalLoot(chest->GetGUID()) : &chest->loot;
    Require(loot, "The opened soulstone chest must have its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto row = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& entry) { return entry.Loot.ItemID == SoulstoneItem; });
    Require(row != response.Items.end(), "An eligible player must see the real Blastshadow's Soulstone");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), row->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(SoulstoneItem) == 1, "The real loot packet must store one soulstone");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = chest->GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CastSoulstone(LootPlayer& player, Creature& boss)
{
    auto const* item = player.GetItemByEntry(SoulstoneItem);
    Require(item, "The quest player must carry the actual Blastshadow's Soulstone");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = DestroySoulstone;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(LostIsles, DestroySoulstone, boss.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = boss.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

void UseSoulstone(LootPlayer& player, Creature& boss)
{
    CastSoulstone(player, boss);
    Advance(player, 4000);
    std::cout << "POINT Soulstone target alive=" << boss.IsAlive() << " item=" << player.GetItemCount(SoulstoneItem)
        << " credit=" << player.GetQuestObjectiveData(SoulstoneQuest, SoulstoneCredit) << std::endl;
}

void KillBlastshadow(LootPlayer& player, Creature& boss, Unit& finisher)
{
    if (&finisher != &player)
    {
        Require(finisher.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final blow must originate from the quest player's pet");
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    Require(player.IsValidAttackTarget(&boss), "Blastshadow must be an attackable original creature");
    uint32 const damage = uint32(std::ceil(double(boss.GetHealth(&finisher)) * std::max(1.0f, boss.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&boss, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Advance(player, 200);
    Require(!boss.IsAlive() && boss.GetLootRecipient() == &player, "The genuine death must belong to the quest player");
    Require(!player.GetQuestObjectiveData(SoulstoneQuest, SoulstoneCredit), "Blastshadow's death alone must not destroy the soulstone");
}

void CheckOtherCorpse(LootPlayer& player, LootPlayer& stranger, Creature& boss)
{
    PrepareQuestVisitor(stranger);
    auto& greely = FindGreely(stranger, *stranger.GetMap());
    VisitMulgore(stranger, greely);
    Accept(stranger, greely, SoulstoneQuest);
    Require(stranger.IsActiveQuest(SoulstoneQuest), "The unrelated killer must also have this quest active");
    VisitMulgore(stranger, boss);
    KillBlastshadow(stranger, boss, stranger);
    VisitMulgore(player, boss);
    UseSoulstone(player, boss);
    Require(player.GetItemCount(SoulstoneItem) == 1 && player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE &&
        stranger.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE,
        "Using a soulstone on another player's corpse must preserve the stone and give neither player credit");
}

void CheckGroupUse(LootPlayer& player, LootPlayer& member, Creature& boss)
{
    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(SoulstoneQuest, 0);
    sGroupMgr->AddGroup(&group);
    auto unlink = [&](Group* party)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(party);
    };
    auto party = std::unique_ptr<Group, decltype(unlink)>(&group, unlink);
    for (auto* actor : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = actor->GetGUID();
        slot.Class = actor->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        actor->SetGroup(&group, 0);
        VisitMulgore(*actor, boss);
    }

    KillBlastshadow(member, boss, member);
    Require(boss.GetLootRecipientGroup() == &group, "The original death must be recorded for the native party");
    UseSoulstone(player, boss);
    Require(member.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_COMPLETE,
        "The nearby eligible party member must receive the original group credit");
    std::cout << "PASS party member's death, original group tap and shared soulstone credit" << std::endl;
}

void CheckDelayedImpact(LootPlayer& player, Creature& boss)
{
    // The native missile uses a minimum five-yard flight even at melee range.
    VisitMulgore(player, boss);
    CastSoulstone(player, boss);
    Advance(player, 100);
    auto const* cast = player.FindCurrentSpellBySpellId(DestroySoulstone);
    Require(cast && cast->getState() == SPELL_STATE_DELAYED, "The native spell must be in flight before its target changes");
    Require(player.GetItemCount(SoulstoneItem) == 1 && player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE,
        "The item must remain in the bag while the spell travels");
    boss.Respawn(true, 0);
    Require(boss.getDeathState() != CORPSE, "The original creature must lose its corpse before the impact");
    Advance(player, 4000);
    Require(player.GetItemCount(SoulstoneItem) == 1 && player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE,
        "A cast that loses its corpse in flight must preserve the item for another attempt");
}

void CheckSoulstone()
{
    LoadKeysAndCola(LostIslesFixture::Soulstone);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& assistant = *Spawn(map, 38124, 242591);
    LootPlayer player(KeepSession(map, "Lost Isles soulstone visitor"), map, 361410, assistant.GetPosition());
    PrepareQuestVisitor(player);
    auto& greely = FindGreely(player, map);
    VisitMulgore(player, greely);
    Accept(player, greely, SoulstoneQuest);
    Require(player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE, "The player's own Greely must offer Throw It On the Ground!");
    TakeSoulstone(player, map, 101762);
    auto& boss = *Spawn(map, Blastshadow, 242607);
    VisitMulgore(player, boss);
    bool const corpse = std::getenv("LEGION_LOST_ISLES_SOULSTONE_CORPSE");
    if (!corpse)
    {
        UseSoulstone(player, boss);
        if (std::getenv("LEGION_LOST_ISLES_SOULSTONE_BASELINE"))
        {
            Require(boss.IsAlive() && player.GetQuestObjectiveData(SoulstoneQuest, SoulstoneCredit) == 1 && !player.GetItemCount(SoulstoneItem),
                "The old use must consume the soulstone and give credit on a living Blastshadow");
            std::cout << "EXPECTED COUNTERFACTUAL the original soulstone credits a living Blastshadow" << std::endl;
            return;
        }
        Require(boss.IsAlive() && !player.GetQuestObjectiveData(SoulstoneQuest, SoulstoneCredit) && player.GetItemCount(SoulstoneItem) == 1,
            "The live target rejection must keep the genuine item for retry");
    }
    SoulstonePet pet(player, map);
    if (corpse)
    {
        KillBlastshadow(player, boss, pet);
        UseSoulstone(player, boss);
    }
    else
    {
        auto& other = *Spawn(map, Blastshadow, 242657);
        LootPlayer stranger(KeepSession(map, "Lost Isles separate quest visitor"), map, 361411, other.GetPosition());
        CheckOtherCorpse(player, stranger, other);
        VisitMulgore(player, boss);
        KillBlastshadow(player, boss, pet);
        CheckDelayedImpact(player, boss);
        other.Respawn(false, 0);
        other.Respawn(false, 0);
        Require(other.IsAlive(), "The other original Blastshadow must respawn for the retry");
        if (std::getenv("LEGION_LOST_ISLES_SOULSTONE_PARTY"))
            CheckGroupUse(player, stranger, other);
        else
        {
            VisitMulgore(player, other);
            KillBlastshadow(player, other, pet);
            UseSoulstone(player, other);
        }
    }
    Require(player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_COMPLETE && !player.GetItemCount(SoulstoneItem),
        "Using the real soulstone on Blastshadow's corpse must consume it and complete the quest");
    VisitMulgore(player, greely);
    Reward(player, greely, SoulstoneQuest);
    Require(player.GetQuestRewardStatus(SoulstoneQuest), "The original personal Greely must accept the completed soulstone quest");
    std::cout << "PASS original soulstone loot, pet final blow, corpse use and Greely reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSoulstone, false); }
