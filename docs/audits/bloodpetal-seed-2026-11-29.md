# Carried on the Waves (24686)

Garl’s Net `50441` lietošanas burvestība `71349` atlasa Bloodpetal Seed `38202`. Vecais SmartAI pēc trāpījuma izsauca `71353`, kuras native efekts 24 ievieto sēklu `50253` spēlētāja somā. Saistītā pazušana sākās jau pēc burvestības izsaukuma. Ar pilnu somu native priekšmeta ievietošana atteica, bet sēklas avots pazuda.

Īstā tīkla trāpījuma apstrāde tagad pārbauda lietoto priekšmetu, konkrēto sēklas izvietojumu, spēlētāja fāzi, aktīvo uzdevumu un vajadzību pēc sēklas. Ja nav vietas, spēlētājs saņem standarta inventāra paziņojumu un var mēģināt vēlreiz. Sēklas avotu noņem tikai pēc faktiskā somā esošā skaita pieauguma. Native aptveres atlase, divu sekunžu tīkla aura un `71353` priekšmeta izveide darbojas esošajā ceļā. Četru sēklu mērķis `267217` ļauj nodot uzdevumu pie Garl Stormclaw `38274`.

Salīdzināti Legion 26972 DB2 un hotfix dati, MariaDB ieraksti, vecākais vietējais TrinityCore katalogs un 1:29 garš spēles ieraksts. Ik pēc septiņām sekundēm apskatītie kadri aptver tīkla lietošanu upē līdz atgriešanās brīdim pie Garl. [Spēles ieraksts](https://www.youtube.com/watch?v=byQEmEiZ0pc)

## Pārbaude un uzlikšana

- `Test-QuestObjectLootNative.ps1 -BloodpetalSeed` ar īstu `CMSG_USE_ITEM` privātajā MariaDB reproducēja sēklas pazušanu, kad pilna soma atteica ievietošanu. Labotajā izpildē tā pati sēkla palika pieejama un pēc vietas atbrīvošanas nonāca tieši tīkla lietotāja somā. Pārbaudīta cita fāze, lietotājs bez aktīva uzdevuma, atkārtota mēģināšana pēc savākšanas un divu tuvu avotu atlase pie 3/4. Ceturtā sēkla atļāva saņemt native atlīdzību. Otru avotu savāca cits tiesīgs spēlētājs.
- Privātajā MariaDB migrācija izpildīta divreiz. Pamatdatubāzē tā ir `RELEASED` ar atjauninātāja teksta SHA-1 `0CCF0CA631E0B86259C73C56A055E8B68552FF62`. Nolasījumā apstiprināti 34 izvietojumi divos apgabalos ar 300 sekunžu atdzimšanu, oriģinālā mērķa atlase un `spell_garls_net` piesaiste. Gala sasaistē lietoti aktuālie `scripts.lib` un `game.lib`. Uzliktā `worldserver.exe` SHA-256 ir `9AEC683A409BFCA985A70B05E2A0D97711710395B2FFB01E5FB45344ACC3CD17`.
- Gala pārbaudē un pamatservera startā nebija jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu. Pamatserveris un privātā MariaDB pārstāja darboties ar kodu 0. Agrākie nesaistītie ieraksti saglabāti.
- Arhīvā `build-extractors/bin/Release/fixed/2026-11-29-bloodpetal-seed` saglabāti 80 diagnostikas faili ar pārbaudītām kontrolsummām. Dzēsti 14 pagaidu faili, atbrīvojot 880 537 342 baitus. Saglabāts pēdējais atkāpšanās būvējums `.codex/bloodpetal-seed-20261129/worldserver.previous.exe`.
- 7.3.5 klientā vēl jāpārbauda tīkla animācija, sēklu redzamība un nodošana pie Garl Stormclaw.
