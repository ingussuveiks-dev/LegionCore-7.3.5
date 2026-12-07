"""Pin native loot damage, attribution, and reward boundaries."""

from pathlib import Path
import subprocess


root = Path(__file__).resolve().parents[2]
before_tap_repair = '04e33d3ae'


def previous(path):
    return subprocess.check_output(['git', 'show', f'{before_tap_repair}:{path}'], cwd=root, text=True, encoding='utf8')


def body(source, signature):
    start = source.index(signature)
    end = source.index('{', start) + 1
    depth = 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


header = (root / 'src/server/game/Entities/Creature/Creature.h').read_text(encoding='utf8')
damage_counter = body(header, 'void LowerPlayerDamageReq(uint64 unDamage)')
assert 'std::numeric_limits<uint32>::max() - m_PlayerDamageReq' in damage_counter
assert 'm_PlayerDamageReq += uint32(std::min(unDamage, remaining));' in damage_counter
assert 'return m_PlayerDamageReq > 0;' in body(header, 'bool IsDamageEnoughForLootingAndReward() const')
assert 'm_PlayerDamageReq = 0;' in body(header, 'void ResetPlayerDamageReq()')

path = 'src/server/game/Entities/Creature/Creature.cpp'
original = body(previous(path), 'void Creature::SetLootRecipient(Unit* unit)')
updated = original.replace('!unit->IsPlayer() && !unit->IsVehicle()',
                           '!unit->IsPlayer() && !unit->IsVehicle() && !unit->IsControlledByPlayer()')
assert original != updated and body((root / path).read_text(encoding='utf8'), 'void Creature::SetLootRecipient(Unit* unit)') == updated

dispatch = {
    'src/server/game/Entities/Unit/Unit.cpp': ('uint32 Unit::DealDamage(', 'void Unit::Kill('),
    'src/server/game/Entities/Player/Player.cpp': ('void Player::SendLoot(',),
    'src/server/game/Spells/SpellEffects.cpp': ('void Spell::EffectSkinning(',),
}
for path, signatures in dispatch.items():
    old, current = previous(path), (root / path).read_text(encoding='utf8')
    for signature in signatures:
        assert body(old, signature) == body(current, signature), signature

print('PASS full-width loot damage counter, controlled attacker tapping, and preserved death, group reward and corpse loot dispatch.')
