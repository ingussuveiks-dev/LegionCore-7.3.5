#define NESPIRAH_CONTACT_NATIVE_SUPPORT_ONLY
#include "NativeNespirahContact.cpp"

namespace
{
constexpr uint32 MinerCredit = 41555;
constexpr uint32 Rope = 56178;
constexpr uint32 ThrowRope = 77664;

void ThrowRescueRope(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Rope);
    Require(item, "The provided Nespirah quest item is missing from the player's bags");
    auto const* info = sSpellMgr->GetSpellInfo(ThrowRope);
    player.RemoveSpellCooldown(ThrowRope);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = ThrowRope;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, ThrowRope, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 elapsed = 0; elapsed < 2100; elapsed += 100)
        player.Unit::Update(100);
}

void CheckMiners()
{
    char const* prior = std::getenv("LEGION_NESPIRAH_CONTACT_MIGRATION");
    Require(prior && *prior, "The miner probe requires the previously deployed Making Contact data");
    LoadContact(prior, true, std::getenv("LEGION_NESPIRAH_QUARRY_MIGRATION"), std::getenv("LEGION_NESPIRAH_CAPTURE_MIGRATION"));
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& duarn = Actor(map, Duarn, 160680);
    LootPlayer player(KeepSession(map, "Nespirah miner"), map, 6601996, duarn.GetPosition());
    PrepareVisitor(player, std::getenv("LEGION_NESPIRAH_HORDE") ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(QuestId);
    Accept(player, duarn, SlaveLabor);
    Require(player.IsActiveQuest(SlaveLabor) && player.HasItemCount(Rope), "Duarn did not provide the native rope");
    player.SetInWater(true);
    player.SetSwim(true);
    uint32 rescued = 0;
    for (uint32 entry : {41494u, 41495u})
    {
        auto miners = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND areaId=4962 AND id=%u ORDER BY guid LIMIT 4", entry);
        Require(miners && miners->GetRowCount() == 4, "The original Nespirah miner spawns are missing");
        do
        {
            auto& miner = Actor(map, entry, miners->Fetch()[0].GetUInt64());
            Position approach = miner.GetPosition();
            if (rescued)
            {
                approach.m_positionX += 1.f;
                approach.m_positionZ += 1.f;
            }
            Move(player, approach);
            RefreshZone(player);
            ThrowRescueRope(player);
            auto const count = player.GetQuestObjectiveData(SlaveLabor, MinerCredit);
            std::cout << "POINT miner " << miner.GetDBTableGUIDLow() << " count=" << count
                << " aura=" << miner.HasAura(ThrowRope, player.GetGUID()) << " distance=" << miner.GetExactDist(&player) << '\n';
            Require(count == ++rescued && miner.HasAura(ThrowRope, player.GetGUID()), "The untargeted rope did not rescue this original miner");
            for (uint32 elapsed = 0; elapsed < 3000; elapsed += 100)
            {
                miner.Update(100);
                map.MoveAllCreaturesInMoveList();
            }
            map.RemoveAllObjectsInRemoveList();
        } while (miners->NextRow());
    }
    Move(player, duarn.GetPosition());
    RefreshZone(player);
    Reward(player, duarn, SlaveLabor);
    Require(player.GetQuestRewardStatus(SlaveLabor) && !player.HasItemCount(Rope), "Duarn did not reward eight actual rescues and collect the rope");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS eight distinct native rope rescues across both miner types and the actual Duarn reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMiners, false); }
