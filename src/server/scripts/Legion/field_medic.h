#ifndef LEGION_FIELD_MEDIC_H
#define LEGION_FIELD_MEDIC_H

#include "GossipDef.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace FieldMedic
{
constexpr uint32 MapId = 1220;
constexpr uint32 TreatAction = GOSSIP_ACTION_INFO_DEF + 1;

struct Treatment
{
    uint32 Recipe;
    uint32 Cast;
    char const* Option;
};

constexpr Treatment Fever{211353, 209215, "Treat the fever."};
constexpr Treatment BrokenBone{211926, 210849, "Set the broken bone."};
constexpr Treatment Burn{212067, 212068, "Treat the burns."};
constexpr Treatment Bleeding{211696, 211155, "Stabilize the patient."};

struct Patient
{
    uint32 Entry;
    uint32 Quest;
    uint32 Credit;
    Treatment const& Care;
};

constexpr Patient Patients[]{
    {105593, 41985, 105593, Fever},        {106508, 42058, 106508, BrokenBone},
    {106853, 42215, 106853, Burn},         {106987, 42245, 106987, Burn},
    {111401, 42250, 107008, Fever},        {107013, 42255, 107013, Bleeding},
    {111541, 42303, 111541, Fever},        {111561, 42308, 111561, Bleeding},
    {107012, 42309, 107012, Bleeding},     {111578, 42323, 111578, Fever},
    {107033, 42333, 107033, BrokenBone},   {107043, 42334, 107042, BrokenBone},
    {111834, 42334, 107042, BrokenBone},   {111835, 42334, 107042, BrokenBone},
    {111836, 42334, 107042, BrokenBone},   {111837, 42334, 107042, BrokenBone}};

inline Patient const* Find(uint32 entry)
{
    for (auto const& patient : Patients)
        if (patient.Entry == entry)
            return &patient;
    return nullptr;
}

inline bool CanTreat(Player* player, Creature* creature, Patient const& patient)
{
    if (!player || !player->IsAlive() || !creature->IsAlive() || creature->GetMapId() != MapId ||
        !creature->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !creature->IsWithinLOSInMap(player) ||
        player->GetQuestStatus(patient.Quest) != QUEST_STATUS_INCOMPLETE || !player->HasSpell(patient.Care.Recipe) ||
        (patient.Quest == 42334 && player->GetQuestObjectiveData(patient.Quest, patient.Entry) > 0) ||
        !player->HasSkill(SKILL_FIRST_AID))
        return false;

    auto const* recipe = sSpellMgr->GetSpellInfo(patient.Care.Recipe);
    if (!recipe)
        return false;
    for (std::size_t i = 0; i < MAX_SPELL_REAGENTS; ++i)
        if (recipe->Reagents.Reagent[i] > 0 && !player->HasItemCount(recipe->Reagents.Reagent[i], recipe->Reagents.ReagentCount[i]))
            return false;
    return true;
}

struct TreatmentAI : ScriptedAI
{
    TreatmentAI(Creature* creature, Patient const& patient) : ScriptedAI(creature), _patient(patient)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Start(Player* player)
    {
        if (_remaining || _treated || !CanTreat(player, me, _patient))
            return;
        _receipt = player->GetQuestCancellationReceipt(_patient.Quest);
        if (!_receipt)
            return;
        _medic = player->GetGUID();
        _remaining = 5000;
        if (player->CastSpell(me, _patient.Care.Cast, false) != SPELL_CAST_OK)
            ClearTreatment();
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (_treated || !_remaining || spell->Id != _patient.Care.Cast || caster->GetGUID() != _medic)
            return;
        auto* player = caster->ToPlayer();
        bool const accepted = player && _receipt == player->GetQuestCancellationReceipt(_patient.Quest) &&
            !_receipt->load(std::memory_order_acquire) && CanTreat(player, me, _patient);
        ClearTreatment();
        if (!accepted)
            return;

        // Fevered Plea already takes its three Field Packs through normal quest turn-in.
        if (_patient.Quest != 42250)
        {
            auto const* recipe = sSpellMgr->GetSpellInfo(_patient.Care.Recipe);
            for (std::size_t i = 0; i < MAX_SPELL_REAGENTS; ++i)
                if (recipe->Reagents.Reagent[i] > 0)
                    player->DestroyItemCount(recipe->Reagents.Reagent[i], recipe->Reagents.ReagentCount[i], true);
        }
        if (_patient.Quest == 42334)
            player->KilledMonsterCredit(_patient.Entry, me->GetGUID());
        // The native helper uses a resolved GUID's entry in place of its first argument.
        // Fevered Plea and the five Crumpled Note patients share a separate credit entry.
        player->KilledMonsterCredit(_patient.Credit, _patient.Credit == me->GetEntry() ? me->GetGUID() : ObjectGuid::Empty);
        _treated = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->DespawnOrUnsummon(2000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_remaining > diff)
            _remaining -= diff;
        else if (_remaining)
            ClearTreatment();
    }

    void Reset() override
    {
        ClearTreatment();
        _treated = false;
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

private:
    void ClearTreatment()
    {
        _remaining = 0;
        _medic.Clear();
        _receipt.reset();
    }

    Patient const& _patient;
    ObjectGuid _medic;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
    uint32 _remaining = 0;
    bool _treated = false;
};

class PatientScript : public CreatureScript
{
public:
    PatientScript() : CreatureScript("npc_field_medic_patient") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        auto const* patient = Find(creature->GetEntry());
        return patient && creature->GetMapId() == MapId ? new TreatmentAI(creature, *patient) : nullptr;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        auto const* patient = Find(creature->GetEntry());
        player->PlayerTalkClass->ClearMenus();
        if (patient && CanTreat(player, creature, *patient))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, patient->Care.Option, GOSSIP_SENDER_MAIN, TreatAction);
        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        player->CLOSE_GOSSIP_MENU();
        if (sender == GOSSIP_SENDER_MAIN && action == TreatAction)
            if (auto* patient = dynamic_cast<TreatmentAI*>(creature->AI()))
                patient->Start(player);
        return true;
    }
};

inline void Register()
{
    new PatientScript();
}
}
#endif
