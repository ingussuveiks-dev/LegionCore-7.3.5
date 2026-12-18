#define NESPIRAH_CONTACT_NATIVE_SUPPORT_ONLY
#include "NativeNespirahContact.cpp"

namespace
{
constexpr uint32 AllianceCapture = 25909;
constexpr uint32 HordeCapture = 25989;
constexpr uint32 Sentinel = 41466;
constexpr uint32 Enchantress = 41467;
constexpr uint32 Net = 56184;

void KillNaga(LootPlayer& player, Creature& naga, Unit& killer)
{
    uint32 const damage = uint32(std::ceil(double(naga.GetHealth(&killer)) * naga.GetHealthMultiplierForTarget(&killer))) + 1;
    killer.DealDamage(&naga, damage);
    player.Unit::Update(200);
    Require(!naga.IsAlive(), "A Nespirah combat target survived a lethal, scaled native hit");
}

void CheckQuarryCombat(LootPlayer& player, Creature& duarn, bool fixed, bool horde)
{
    auto& map = *player.GetMap();
    auto const capture = horde ? HordeCapture : AllianceCapture;
    Accept(player, duarn, StickItToThem);
    Require(player.IsActiveQuest(StickItToThem), "The genuine quarry guardian quest was unavailable at Duarn");
    player.SetRewardedQuest(SlaveLabor);
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(capture), false) == (horde || !fixed),
        "Capture the Crab admission disregarded its own faction's prerequisite rules");

    for (uint32 entry : {Sentinel, Enchantress})
    {
        auto placements = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND areaId=4962 AND id=%u ORDER BY guid", entry);
        Require(placements && placements->GetRowCount() == (entry == Enchantress ? (fixed ? 9 : 5) : 16),
            "The expected native naga population could not be loaded");
        uint32 kills = 0;
        do
        {
            auto& target = Actor(map, entry, placements->Fetch()[0].GetUInt64());
            if (entry == Enchantress && target.GetDBTableGUIDLow() >= 299146)
            {
                auto const& pos = target.GetPosition();
                uint32 const area = map.GetAreaId(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
                std::cout << "POINT restored enchantress " << target.GetDBTableGUIDLow() << " area=" << area << '\n';
                Require(area == 4962, "A restored enchantress did not publish inside Nespirah");
            }
            if (kills == 7)
                continue;

            Move(player, target.GetPosition());
            RefreshZone(player);
            if (kills % 2)
            {
                ClutchPet pet(player, map);
                KillNaga(player, target, pet);
            }
            else
                KillNaga(player, target, player);
            Require(player.GetQuestObjectiveData(StickItToThem, entry) == ++kills,
                "A distinct naga death did not award native player or pet kill credit");
        } while (placements->NextRow());
    }

    if (!fixed)
    {
        Require(player.GetQuestStatus(StickItToThem) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(StickItToThem, Enchantress) == 5,
            "The old placements should reproduce two missing distinct enchantresses before respawn");
        std::cout << "EXPECTED COUNTERFACTUAL the native kill dispatch works, but five distinct enchantresses cannot finish the seven-kill objective before respawn\n";
        return;
    }

    Move(player, duarn.GetPosition());
    RefreshZone(player);
    Reward(player, duarn, StickItToThem);
    Require(player.GetQuestRewardStatus(StickItToThem), "The full quarry hunt did not reward at Duarn");
    player.RemoveRewardedQuest(SlaveLabor);
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(capture), false) == horde,
        "The alternate reward did not preserve the Horde option and the two prerequisites for Alliance");
    player.SetRewardedQuest(SlaveLabor);
    Accept(player, duarn, capture);
    Require(player.IsActiveQuest(capture) && player.HasItemCount(Net), "Duarn did not present the original capture net after the quarry work");
    std::cout << "PASS restored Nespirah spawns, seven player and pet kills of each type, true Stick it to Them reward and faction follow-up admission\n";
}

void CheckCombat()
{
    char const* prior = std::getenv("LEGION_NESPIRAH_CONTACT_MIGRATION");
    char const* migration = std::getenv("LEGION_NESPIRAH_QUARRY_MIGRATION");
    bool const fixed = migration && *migration;
    Require(prior && *prior, "The quarry probe requires the previously deployed Making Contact data");
    LoadContact(prior, true, fixed ? migration : nullptr);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& duarn = Actor(map, Duarn, 160680);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LootPlayer player(KeepSession(map, "Nespirah quarry"), map, 6601996, duarn.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(QuestId);
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(horde ? HordeCapture : AllianceCapture), false) == (!horde && !fixed),
        "Capture the Crab admission before any quarry rewards differs from the native baseline or corrected path");
    CheckQuarryCombat(player, duarn, fixed, horde);
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCombat, false); }
