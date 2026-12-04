#include "GameObject.h"
#include "GameObjectAI.h"
#include "ScriptMgr.h"

namespace
{
struct go_vashjir_samir_lit_bonfire : GameObjectAI
{
    explicit go_vashjir_samir_lit_bonfire(GameObject* fire) : GameObjectAI(fire)
    {
        // The native Player See Lit Bonfire aura grants detection for this type.
        fire->m_invisibility.AddFlag(INVISIBILITY_UNK5);
        fire->m_invisibility.AddValue(INVISIBILITY_UNK5, 1);
    }
};
}

void AddSC_vashjir_gunpowder()
{
    RegisterGameObjectAI(go_vashjir_samir_lit_bonfire);
}
