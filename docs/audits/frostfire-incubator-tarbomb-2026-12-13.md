# Burn Them Down 34073 — Sticky Tarbomb ieskaite

Horde tēls pēc 34072 atlīdzības pie Scout Ruk’Gan 77210/333405 pieņēma 34073 un saņēma Sticky Tarbomb 109164. Pirms labojuma īsta `CMSG_USE_ITEM` pakete raidīja 156101 būra virzienā, bet kvesta skaitītājs palika 0/1. [Sākotnējā diagnostika](frostfire-burn-them-down-2026-12-11.md) · [Vēsturiskā kvesta gaita](https://warcraft.wiki.gg/wiki/Burn_Them_Down)

Migrācija `2026_12_13_10_incubator_tarbomb_impact.sql` piesaista 156101 piecu jardu trāpījumu trim sākotnējiem būru aktieriem. Katra aktiera SmartAI pēc trāpījuma izpilda savu 26972 ieskaites burvestību tikai spēlētājam ar aktīvu 34073 un izsniegto 109164. Sākotnējo būru objekti un 157004 saites saglabāti.

| Būris | Aktieris / GUID | Ieskaites burvestība |
| --- | --- | --- |
| North | 77539 / 333422 | 156372 |
| West | 77702 / 333431 | 156711 |
| South | 77703 / 333441 | 156712 |

`incubator-hit-baseline` atkārtoja sākotnējo kļūmi izolētajos datos. `incubator-impact-candidate` un `incubator-authoritative-live` ar darba World datiem apstiprināja visus trīs mērķus un vienreizēju atlīdzību. Metiens astoņus jardus no ziemeļu būra ieskaiti nedeva, un atkārtots trāpījums ieskaiti neatkārtoja. `canonical-incubators` laikā darba `bnetserver` un `worldserver` ieslēdzās un korekti beidza darbu ar kodu 0. Pēc sekmīgajām pārbaudēm nebija jaunu vai mainītu avāriju ziņojumu, papildu `DBErrors` ierakstu vai jaunu brīdinājumu.

Vēl jāpārbauda būru uguns efekts un iznīcināšanas attēlojums klientā. Atrastajos 7.3.5 datos nav pierādīta sākotnējā vizuālā saite no trāpījuma līdz būra iznīcināšanas stāvoklim.
