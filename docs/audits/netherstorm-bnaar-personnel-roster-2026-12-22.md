# Manaforge B’naar (10189)

Spymaster Thalodien 19468 pēc *Report to Spymaster Thalodien* 11039 un atbilstošas Scryers reputācijas uzdod paņemt *B’naar Personnel Roster* 28376 tieši no Captain Arathyn 19635. Vietējā TDB 735.00 world arhīvā Arathyn ir vienīgais avots un dod vienu sarakstu atbilstoša kvesta spēlētājam katrā sekmīgā laupījumā. Darba datos Arathyn iespēja bija 40,6489%, un sarakstu ar 0,0599% iespēju varēja dot arī Sunfury Bloodwarder 18853.

`2026_12_22_13_netherstorm_bnaar_personnel_roster.sql` atjauno vienu garantētu sarakstu no Arathyn, izņem nejaušā avota rindu un piesaista saraksta izņemšanu, atmetot kvestu. MySQL pagaidu tabulās migrācija izpildīta divreiz un pārējās laupījuma rindas saglabātas.

## Serveris

Sākotnējo datu zonde atkārtoja saraksta palikšanu somā pēc kvesta atmešanas. Labotajos datos pārbaudīts priekškvests, Scryers reputācijas nosacījums, īstais Arathyn izvietojums, nepiederoša spēlētāja liegums, mājdzīvnieka pēdējais sitiens, līķa laupījums, atmešana un atkārtota pieņemšana. Pēc atkārtotas pieņemšanas un spēlētāja pēdējā sitiena spēlētājs paņēma jaunu sarakstu, nodeva to Thalodien un saņēma *High Value Targets* 10193 piedāvājumu.

Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunas diagnostikas. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Abas sākotnējās laupījuma rindas ir `build-extractors/bin/Release/fixed/2026-12-22-tiara-bnaar-roster/tiara-roster-predeployment-world-rows/bnaar-roster-loot.sql`.

Atkārtoti izturētas Markaru, Doomclaw un *Wanted: Annihilator Servo!* servera pārbaudes. Svaigā 23 748 kvestu kataloga salīdzinājumā mainījās tikai 10189 un 543. No 2 866 uz 2 864 samazinājās aktīvo kvestu skaits ar neizskatītu kvesta laupījuma izņemšanu. [Perenolde Tiara audits](perenolde-tiara-2026-12-22.md)

## Klients

Atvērta Arathyn kaujas attēlojuma, līķa paņemšanas un nākamā piedāvājuma pārbaude spēles klientā.
