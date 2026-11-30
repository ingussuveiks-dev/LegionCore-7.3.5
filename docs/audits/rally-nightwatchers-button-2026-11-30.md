# Rally the Nightwatchers action bar

The player saw the extra action in Drowned Gardens during an inactive rotation of world quest 42108. The live rotation query found no record for 42108. The quest's ten rallies use creature credit 106273, and the other objectives require Valiyaka 89650 and Zarrin 88090. The real Rally 210543 selects ordinary Nar'thalas Nightwatchers 88782 in area 7357. Nightwatcher Idri has separate entries and is outside this target condition.

EventObject 256 had an unconditional source-13 action granting the native extra bar aura 210554. Its quest condition was keyed to source 10. World28 binds the same aura to the active quest and its Drowned Gardens subzone through the ordinary spell-area lifecycle. The native area and quest-status changes apply and remove the aura. The obsolete EventObject action and its unreachable condition are retired. The actual Rally spell, companion reactions, drop and credit rules, and normal world quest rotation remain in place.

The actual schema and read-only guard were checked before the updater ran. Button appearance during an active quest and removal on leaving or completing it remain client checks.
