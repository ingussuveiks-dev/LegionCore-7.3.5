#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "Mail.h"
#include "MailPackets.h"

struct MulgoreMailId { using Type = uint32 ObjectMgr::*; friend Type Access(MulgoreMailId); };
template struct FixtureAccess<MulgoreMailId, &ObjectMgr::_mailId>;

namespace
{
constexpr uint32 RidingQuest = 14087, Pamphlet = 46884, Kar = 3690, RidingMail = 229;
constexpr uint32 FirstFixtureMail = 860200000;

void CheckRidingMail()
{
    auto collision = CharacterDatabase.Query("SELECT COUNT(*) FROM mail WHERE id BETWEEN 860200000 AND 860200001 OR receiver=361412");
    Require(collision && collision->Fetch()[0].GetUInt64() == 0, "Riding mail probe requires an unused private character and mail range");
    sObjectMgr->*Access(MulgoreMailId{}) = FirstFixtureMail;

    std::string const quests = "(14087,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=93457");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32624");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=143984");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId IN(6,19) AND SourceEntry IN(46884,14087))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=2940");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mail_level_reward SELECT * FROM legion_world.mail_level_reward WHERE mailTemplateId=229");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mail_loot_template SELECT * FROM legion_world.mail_loot_template WHERE Entry=229");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 6);
    LoadMulgoreActors();
    sObjectMgr->LoadMailLevelRewards();
    LootIdSet mailLoot;
    LootTemplates_Mail.LoadAndCollectLootIds(mailLoot);
    Require(mailLoot.contains(RidingMail), "The original mail attachment loot must be loaded");

    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* kar = Spawn(map, Kar, 93457);
    auto const* placement = sObjectMgr->GetGOData(32624);
    Require(placement && placement->id == 143984, "The original Bloodhoof mailbox must be present");
    map.LoadGrid(placement->posX, placement->posY);
    auto* mailbox = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), placement->id, 32624));
    Require(mailbox && mailbox->GetGoType() == GAMEOBJECT_TYPE_MAILBOX, "The placed Bloodhoof mailbox must load");

    LootPlayer player(KeepSession(map, "Mulgore riding pamphlet"), map, 361412, mailbox->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(18);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *mailbox);
    WorldPackets::Mail::MailGetList list{WorldPacket(CMSG_MAIL_GET_LIST)};
    list.Mailbox = mailbox->GetGUID();
    player.GetSession()->HandleGetMailList(list);
    Require(player.IsMailsLoaded() && player.GetMailBegin() == player.GetMailEnd(), "The real mailbox must start empty");

    player.GiveLevel(19);
    Require(player.GetMailBegin() == player.GetMailEnd(), "The original riding letter must wait for level 20");
    player.GiveLevel(20);
    auto* mail = player.GetMail(FirstFixtureMail);
    Require(mail && mail->sender == Kar && mail->mailTemplateId == RidingMail && mail->items.size() == 1
        && mail->items.front().item_template == Pamphlet, "Level 20 must generate Kar's real pamphlet attachment");

    WorldPackets::Mail::MailTakeItem take{WorldPacket(CMSG_MAIL_TAKE_ITEM)};
    take.Mailbox = mailbox->GetGUID();
    take.MailID = mail->messageID;
    take.AttachID = uint32(mail->items.front().item_guid);
    player.GetSession()->HandleMailTakeItem(take);
    auto* item = player.GetItemByEntry(Pamphlet);
    Require(item && player.GetItemCount(Pamphlet) == 1 && mail->items.empty(), "The mailbox must move the original pamphlet into bags once");
    bool const fixed = std::getenv("LEGION_MULGORE_RIDING_MAIL_FIXED") != nullptr;
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = item->GetGUID();
    accept.QuestID = RidingQuest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(RidingQuest) == QUEST_STATUS_COMPLETE, "The mailed pamphlet must start the original delivery quest");
    auto* accepted = player.GetItemByEntry(Pamphlet);
    Require(accepted && player.GetItemCount(Pamphlet) == 1 && (accepted->GetGUID() == accept.QuestGiverGUID) == fixed,
        "Check whether accepting replaces the actual mailed item");
    auto const acceptedGuid = accepted->GetGUID();
    Abandon(player, RidingQuest);
    auto* retained = player.GetItemByEntry(Pamphlet);
    Require(retained && player.GetItemCount(Pamphlet) == 1 && retained->GetGUID() == acceptedGuid,
        "Abandonment must retain the carried pamphlet");
    accept.QuestGiverGUID = retained->GetGUID();
    FillCoinBags(player);
    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, Pamphlet, 1) == EQUIP_ERR_INV_FULL,
        "The already carried pamphlet must be tested with no space for a replacement");
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require((player.GetQuestStatus(RidingQuest) == QUEST_STATUS_COMPLETE) == fixed,
        "A carried pamphlet must admit a second acceptance without needing another slot");
    if (!fixed)
    {
        std::cout << "EXPECTED COUNTERFACTUAL original pamphlet replaced and acceptance blocked by full bags" << std::endl;
        return;
    }

    Require(player.GetItemByGuid(accept.QuestGiverGUID) == retained && player.GetItemCount(Pamphlet) == 1,
        "The original mail item must survive reacceptance in full bags");
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    VisitMulgore(player, *kar);
    Reward(player, *kar, RidingQuest);
    Require(player.GetQuestRewardStatus(RidingQuest) && !player.GetItemCount(Pamphlet), "Kar must exchange the actual delivered pamphlet once");
    std::cout << "PASS original Tauren level-20 mail, same pamphlet across abandon and full bags, and Kar's reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRidingMail, false); }
