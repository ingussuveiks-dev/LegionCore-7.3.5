#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 ShearWill = 14249;
constexpr uint32 Feather = 49068;

void LoadShearWill(char const* migration)
{
    std::string const quests = "(14249,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(99374,99318,99337)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=35085");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195587");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196 OR (Entry IN(6375,6377) AND Item=49068)");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Shear Will migration is required");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
}

class HippogryphHunterPet : public LootPet
{
public:
    HippogryphHunterPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        m_ControlledByPlayer = true;
    }
};

void HuntHippogryph(LootPlayer& player, Unit& finisher, Creature& hippogryph)
{
    VisitMulgore(player, hippogryph);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    Require(finisher.IsValidAttackTarget(&hippogryph), "The original hippogryph must be attackable");
    auto const damage = uint32(std::ceil(double(hippogryph.GetHealth(&finisher)) * std::max(1.0f, hippogryph.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&hippogryph, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!hippogryph.IsAlive(), "The real player or pet strike must kill the hippogryph");

    auto const prior = player.GetItemCount(Feather);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = hippogryph.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    for (auto* loot : {&hippogryph.loot, player.GetPersonalLoot(hippogryph.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [](auto const& item) { return item.Loot.ItemID == Feather; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                Require(player.GetItemCount(Feather) >= prior + 5 && player.GetItemCount(Feather) <= prior + 12,
                    "A genuine hippogryph loot slot must deliver five to twelve feathers");
                break;
            }
        }
    player.GetSession()->DoLootRelease(hippogryph.GetGUID());
    hippogryph.RemoveCorpse(false);
    hippogryph.Respawn();
    hippogryph.Update(500);
    Require(hippogryph.IsAlive(), "The original hippogryph must respawn for the next kill");
}

uint32 ShearReward(LootPlayer& player)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(ShearWill);
    if (auto package = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto item : *package)
            if (player.CanSelectQuestPackageItem(item))
                return item->ItemID;
    if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
        return fallback->front()->ItemID;
    throw std::runtime_error("Will's original quest package must provide a reward choice");
}

void CheckShearWill()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_SHEAR_MIGRATION");
    LoadShearWill(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& will = *Spawn(map, 35648, 99374);
    auto& hippogryph = *Spawn(map, 6375, 99318);
    auto& windrider = *Spawn(map, 6377, 99337);
    LootPlayer player(KeepSession(map, "Nordressa feather collector"), map, 361447, will.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    HuntHippogryph(player, player, hippogryph);
    HuntHippogryph(player, player, windrider);
    Require(!player.GetItemCount(Feather), "Neither hippogryph can provide quest-only feathers before acceptance");
    VisitMulgore(player, will);
    Accept(player, will, ShearWill);
    Require(player.GetQuestStatus(ShearWill) == QUEST_STATUS_INCOMPLETE, "Will must offer the original quest");

    VisitMulgore(player, hippogryph);
    {
        HippogryphHunterPet pet(player, map);
        for (uint32 kill = 0; kill < 30 && !player.GetItemCount(Feather); ++kill)
            HuntHippogryph(player, pet, hippogryph);
    }
    auto const first = player.GetItemCount(Feather);
    Require(first >= 5 && first <= 12, "The hippogryph killed by the pet must provide regular loot to the eligible hunter");
    for (uint32 kill = 0; kill < 30 && player.GetItemCount(Feather) == first; ++kill)
        HuntHippogryph(player, player, windrider);
    auto const partial = player.GetItemCount(Feather);
    Require(partial >= first + 5 && partial <= first + 12, "The other hippogryph must provide its own native drop after a direct kill");
    Abandon(player, ShearWill);
    auto const remaining = player.GetItemCount(Feather);
    std::cout << "POINT Pristine Thunderhead Feathers after abandoning=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == partial, "Starting data must reproduce the abandoned stack");
        std::cout << "EXPECTED COUNTERFACTUAL Original Shear Will retains gathered feathers after abandonment\n";
        return;
    }
    Require(!remaining, "Abandoning Shear Will must remove the partial stack");
    bool overflowRemoved = false;
    for (uint8 attempt = 0; attempt < 8; ++attempt)
    {
        VisitMulgore(player, will);
        Accept(player, will, ShearWill);
        Require(player.GetQuestStatus(ShearWill) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Feather), "The new attempt must begin with no feathers");
        for (uint32 kill = 0; kill < 50 && player.GetQuestStatus(ShearWill) == QUEST_STATUS_INCOMPLETE; ++kill)
            HuntHippogryph(player, player, kill % 2 ? hippogryph : windrider);
        auto const total = player.GetItemCount(Feather);
        Require(player.GetQuestStatus(ShearWill) == QUEST_STATUS_COMPLETE && total >= 80 && total <= 91,
            "Native loot must satisfy the full eighty-feather objective and allow the last stack");
        HuntHippogryph(player, player, windrider);
        Require(player.GetItemCount(Feather) == total, "Completed attempts must stop generating new feathers");
        if (overflowRemoved)
            break;
        Abandon(player, ShearWill);
        Require(!player.GetItemCount(Feather), "Abandoning a completed attempt must remove its entire stack");
        overflowRemoved = total > 80;
        std::cout << "POINT Completed stack cleared on abandon=" << total << std::endl;
    }
    Require(overflowRemoved && player.GetQuestStatus(ShearWill) == QUEST_STATUS_COMPLETE,
        "The probe must observe at least one real surplus and complete a separate new attempt for turn-in");
    VisitMulgore(player, will);
    auto const reward = ShearReward(player);
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestGiverGUID = will.GetGUID();
    packet.QuestID = ShearWill;
    packet.ItemChoiceID = reward;
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetQuestRewardStatus(ShearWill) && !player.GetItemCount(Feather) && player.GetItemCount(reward) == 1,
        "Will must consume the entire stack and grant an original class-eligible reward");
    std::cout << "PASS Shear Will direct and pet kills, both species, partial and surplus abandonment, retry and Will reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShearWill, false); }
