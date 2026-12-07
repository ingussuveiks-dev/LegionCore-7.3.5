"""Verify the bound spells and creature AI came from the final Highmountain object."""

from pathlib import Path
import re
import runpy
import struct


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
binary = native['binary']
mapping = (native['args'].release / 'worldserver.map').read_text(errors='replace')
stamp = re.search(r'Timestamp is ([0-9A-Fa-f]+)', mapping)
assert stamp and int(stamp[1], 16) == struct.unpack_from('<I', binary, native['pe'] + 8)[0]
assert native['symbol']('?AddSC_highmountain@@') in native['calls']('?AddLegionScripts@@')
for name in ('npc_highmountain_leystone_rumbler', 'spell_highmountain_rumbler_crystal_shards',
             'spell_highmountain_rumbler_shard_eruption'):
    assert name.encode() + b'\x00' in binary, name
    assert re.search(fr'{name}\S*\s+[0-9A-Fa-f]{{16}}\s+f\s+(?:i\s+)?scripts:zone_highmountain\.obj', mapping), name
for method in ('JustSummoned@npc_highmountain_leystone_rumbler', 'Reset@npc_highmountain_leystone_rumbler',
               'SummonShard@spell_highmountain_rumbler_crystal_shards', 'SelectTargets@spell_highmountain_rumbler_shard_eruption'):
    assert native['symbol']('?' + method)
print('PASS linked Highmountain loader, phased shard hooks and reset implementation')
