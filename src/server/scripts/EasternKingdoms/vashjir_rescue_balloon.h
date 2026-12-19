namespace BielaranRescue
{
constexpr uint32 Balloon = 42627;
constexpr uint32 BalloonProperties = 942;
constexpr uint32 FlotationAura = 77706;

struct Landing
{
    uint32 Quest;
    uint32 Trigger;
    uint32 Scout;
    uint64 ScoutSpawn;
    Position BalloonSite;
};

// Position the native balloon beside the original scout and flare crate.
Landing const Alliance{25898, 5985, 40645, 161004, {-7348.38f, 3935.30f, -0.5f, 0.f}};
Landing const HordeLanding{25972, 5984, 40921, 161184, {-7310.49f, 4236.00f, -0.5f, 0.f}};

Landing const& For(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeLanding : Alliance;
}

void ShowBalloon(Player& player, Landing const& landing)
{
    auto receipt = player.GetQuestCancellationReceipt(landing.Quest);
    if (!receipt || receipt->load(std::memory_order_acquire))
        return;

    Map* map = player.GetMap();
    for (ObjectGuid const& guid : *player.GetSummonList(Balloon))
        if (Creature const* existing = map->GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn())
            if (auto scope = existing->GetQuestObjectScope().lock(); scope && scope->CancellationReceipt() == receipt)
                return;

    auto const* properties = sSummonPropertiesStore.LookupEntry(BalloonProperties);
    if (!properties)
        return;

    auto balloon = std::make_unique<TempSummon>(properties, &player, false);
    Position const& site = landing.BalloonSite;
    if (!balloon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            Balloon, 0, player.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()))
        return;

    player.BindQuestObject(landing.Quest, balloon.get());
    if (!balloon->HasQuestObjectScope())
        return;

    balloon->SetPhaseId(player.GetPhases(), false);
    balloon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    balloon->SetReactState(REACT_PASSIVE);
    balloon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
    balloon->SetHomePosition(site);
    balloon->SetDisableGravity(true);
    balloon->InitStats(0);
    if (!map->AddToMap(static_cast<Creature*>(balloon.get())))
    {
        player.GetSummonList(Balloon)->remove(balloon->GetGUID());
        return;
    }

    TempSummon* published = balloon.release();
    published->InitSummon();
    published->CastSpell(published, FlotationAura, true);
}
}

struct npc_vashjir_rescue_balloon : ScriptedAI
{
    explicit npc_vashjir_rescue_balloon(Creature* creature) : ScriptedAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (!scope || me->IsDespawn())
            return;

        TempSummon const* summon = me->ToTempSummon();
        Unit* owner = summon ? summon->GetSummoner() : nullptr;
        Player* player = owner ? owner->ToPlayer() : nullptr;
        if (!player || !player->IsAlive() || !player->IsActiveQuest(BielaranRescue::For(*player).Quest) ||
            !me->IsWithinDistInMap(player, 55.f))
            me->DespawnOrUnsummon();
    }
};

class at_vashjir_rescue_balloon : public AreaTriggerScript
{
public:
    at_vashjir_rescue_balloon() : AreaTriggerScript("at_vashjir_rescue_balloon") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool entered) override
    {
        auto const& landing = BielaranRescue::For(*player);
        if (!entered || trigger->ID != landing.Trigger || !player->IsAlive() || !player->IsActiveQuest(landing.Quest) ||
            !player->IsInAreaTriggerRadius(trigger))
            return false;

        auto const scoutGuid = ObjectGuid::Create<HighGuid::Creature>(trigger->ContinentID, landing.Scout, landing.ScoutSpawn);
        Creature* scout = ObjectAccessor::GetCreature(*player, scoutGuid);
        if (!scout || !scout->IsAlive() || !scout->InSamePhase(player) || !scout->IsWithinLOSInMap(player))
            return false;

        BielaranRescue::ShowBalloon(*player, landing);
        if (player->GetQuestStatus(landing.Quest) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(landing.Quest, landing.Scout))
        {
            // The authored SmartTrigger row remains the source of the arrival credit.
            SmartScript script;
            script.OnInitialize(nullptr, trigger);
            script.ProcessEventsFor(SMART_EVENT_AREATRIGGER_ONTRIGGER, player, trigger->ID);
            if (player->GetQuestObjectiveData(landing.Quest, landing.Scout))
                sCreatureTextMgr->SendChat(scout, 0, player->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }
        return true;
    }
};
