# Zooti’s earlier Draenor rings

The original Zangarra vendor `86949` had the restored level 735 rings and Crystallized Fel. Even after all four earlier reward quests, the counterfactual stock contained none of their rings. The migration restores twenty offers using the original 26972 item records and quest packages. Each offer requires the character’s rewarded Khadgar quest for that stage, so earlier variants stay available after later upgrades. [Zooti’s documented stock](https://warcraft.wiki.gg/wiki/Zooti_Fizzlefury) [Draenor quest and ring guide](https://www.wowhead.com/guide/raiding/warlords-of-draenor-legendary-ring-guide) [Runic ring purchase after The Unbroken Circle](https://www.wowhead.com/item=118308/spellbound-runic-band-of-elemental-invincibility)

| Quest | Package | Items | Item level | Base price per ring |
| --- | --- | --- | ---: | ---: |
| Khadgar’s Task `35989` | `607` | `118290–118294` | 640 | 500 gold |
| Power Unleashed `36004` | `606` | `118295–118299` | 680 | 1,000 gold |
| Touch of the Kirin-Tor `36007` | `605` | `118300–118304` | 690 | 1,500 gold |
| The Unbroken Circle `36016` | `604` | `118305–118309` | 715 | 2,000 gold |

Both faction tests confirmed all four original five-choice packages and matched their 26972 item levels and prices. The fixture supplied each completed and rewarded quest state to exercise the original gossip, vendor inventory packet and buy handler. A completed quest awaiting turn-in exposed no new stock. Each reward unlocked its five variants for purchase, keeping earlier offers. Both characters bought all twenty soulbound rings, and the private inventory readback confirmed one of each per buyer. Insufficient gold, a full backpack and a remote interaction left the balance unchanged. Both characters bought a replacement for a discarded level 640 ring after earning their final ceremony.

The native vendor list showed all 26 offers after that ceremony, including the five level 735 rings and the existing 1,250 Valor crystal. The retained level 735 purchase and replacement probe also passed with the new stock loaded. Its first fixture run had omitted the four earlier quest templates required by the condition loader. The verified run loaded all four. The passing baseline, repaired probes, private readback and graceful shutdown added no crash reports, server warnings, errors, assertions or `DBErrors.log` entries. The game client’s vendor display and specialization filters remain to be checked. [Native earlier-ring regression](../../tools/tests/NativeZootiEarlierRings.cpp) [Level 735 audit](draenor-ring-zooti-replacements-2026-12-28.md)

The canonical updater applied `2026_12_28_06_zooti_earlier_rings.sql` as `RELEASED` with SHA-1 `E9CA14EA796F7F2A9EBA900FFF65A197682E5FF9`. Live readback verified all 26 offers, 44 conditions and five original Zooti quest relations. Canonical `worldserver.exe` SHA-256 is `2C0B50B4850BA859DD98B8197A7A23B7B01CAABAAB35DB7C850F85A2801966A2`. It reached readiness and shut down gracefully with exit 0. No new runtime diagnostics appeared.

The local `build-extractors/bin/Release/fixed/2026-12-28-zooti-earlier-rings/` archive contains 124 hash-verified files. Its diagnostic manifest SHA-256 is `26CA822259C9A1D383A2C0C2E6657B4F4F370ED556C74FE38238A900A0E39A57`. Removing the probe executable, link map and object reclaimed 67,408,456 bytes. The deletion manifest SHA-256 is `1DB002AA4853C64970D15052526D8D4837B5B9C17EF62BD37BC727173D20146D`. The canonical runtime, active link inputs, existing mixed error log and two recent rollback pairs passed post-cleanup hash checks.
