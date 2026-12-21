# Fireliminator X-21 aizstāšana

*When Science Attacks* 14308 paredz, ka pazaudētu Fireliminator X-21 var saņemt pie Assistant Greely. Darba datos Greely 36077 sarunas izvēlnē 10797 piedāvāja tikai izmēra samazināšanu kvesta 14388 vajadzībām. Izolētajā servera zondē īstā pieņemšana pie Greely izsniedza vienu 49132 tēlam ar sagatavotu 14424 atlīdzības vēsturi. Pēc priekšmeta izņemšanas aizstāšanas izvēle neparādījās. [Kvesta publicētais apraksts](https://www.wowhead.com/quest=14308/when-science-attacks)

Greely izvēle izmanto saglabāto *BroadcastText* 50759 un attiecas uz aktīvu 14308 vai 14310. Abu kvestu vietējie mērķi prasa vienu un to pašu 49132. Izvēlnes rādīšana un faktiskā SmartAI darbība pārbauda dzīvu kvesta īpašnieku un priekšmeta neesamību somās un bankā. Izsniegšana izmanto parasto inventāra apstrādi, kas pārbauda brīvo vietu. Greely atbild ar *BroadcastText* 50760 pēc tam, kad priekšmets ir spēlētāja somā. Pēc sekmīgas izsniegšanas atkārtota atlase otru priekšmetu nedod. Esošā 14388 izvēle izmanto savu atsevišķo nosacījumu un darbību.

Ar Legion 26972 datiem pārbaudīta 68283 *Extinguish* mērķu atlase. Secret Lab ir deviņi izvietoti ugunsgrēka aktieri 36025 un astoņi praktikanti 36061. Priekšmeta lietošana, ugunsgrēku un praktikantu ieskaite un Squawkbox nodošana paliek oriģinālajās servera darbībās.

## Servera pārbaudes

- `NativeAzsharaSecretLab.cpp` pārbaudīja pieņemšanu pie Greely, aizstāšanas izvēli pēc priekšmeta pazaudēšanas, atteikumu garāmgājējam un atkārtota klikšķa ietekmi. Ar īstiem priekšmeta lietošanas pieprasījumiem pārbaudīti astoņi ugunsgrēki un seši praktikanti, atlīdzība pie Squawkbox un 14310 pieņemšana. 14310 laikā Greely aizstāja arī atkārtoti pazaudēto priekšmetu. Aizstāšana nedeva piegādes ieskaiti. Pēc atmešanas pārbaudīta priekšmeta izņemšana un atkārtotas atlases atteikums.
- Pirmajā zondē praktikanta lietošana trāpīja reālā laika burvestību atdzišanas intervālā. Pirmajā medību zondē ieskaiti nolasīja pirms atliktās nogalināšanas darbības. Gala zondē ievērots atdzišanas intervāls, nāves apstrāde un laboratorijas ģeometrija, dažiem ugunsgrēkiem pieejot no citas puses. Gala medību un laboratorijas zondēs nebija jaunu servera brīdinājumu, kļūdu, assertion, avāriju vai `DBErrors.log` ierakstu.
- Darba serveris ielādēja datu migrāciju `2026_12_21_82_azshara_fireliminator_replacement.sql`, sasniedza gatavību un aizvērās ar kodu 0 bez jaunas kļūdu diagnostikas. Darba datos nolasīti oriģinālie 14388 izvēlnes ieraksti, 50759 un 50760, jaunās SmartAI rindas un migrācijas `RELEASED` SHA-1 `C6405C2122852C1470F7F8CB21FC2B4467D4C3C0`. Diagnostika un izdzēsto testa būves failu kontrolsummas glabājas lokāli `build-extractors/bin/Release/fixed/2026-12-21-azshara-secret-lab/`.
- Šajā pārbaudē 14310 aptverts no pieņemšanas līdz priekšmeta aizstāšanai un kvesta atmešanai. Atsevišķais iepriekšējais audits aptver reaktora sviru, ratiņus, atkārtotu dzēšanu un ierašanos pie Greely. [Reaktora piegādes audits](azsharite-core-escort-2026-11-29.md)

## To Gut a Fish (14262)

Atsevišķā zondes režīmā Torg Twocrush piedāvāja kvestu un atteica priekšlaicīgu nodošanu. Seši īstie Spitelash Stormfury ar spēlētāja pēdējo sitienu un seši Spitelash Seacaller ar mājdzīvnieka pēdējo sitienu aizpildīja katrs savu skaitītāju. Tuvumā esošam spēlētājam ar to pašu kvestu ārpus grupas ieskaiti nepiešķīra. Torg pieņēma ieskaiti un izsniedza atlīdzību. Šajā pārbaudē izmaiņas nebija vajadzīgas. Dabiskā cīņa, pretinieku burvestības un nodošanas attēlojums klientā vēl nav pārbaudīts.

## Spēles klients

Jāpārbauda Greely izvēles un atbildes attēlojums, aizvietošana pēc priekšmeta pazaudēšanas, uguns dzēšanas un praktikantu vizuālās reakcijas, kā arī abas nodošanas spēles klientā.

## Kopīgās Greely izvēlnes regresija

Ar aktuālajiem MySQL pasaules datiem `AzshariteRatNative.cpp` pārbaudīja Greely abas darbības vienā un tajā pašā izvēlnē. Ar aktīvu `14388` vien parādījās samazināšana. Ar aktīvu `14308` vai `14310` un trūkstošu Fireliminator parādījās aizstāšana, kas izsniedza vienu priekšmetu un neuzlika samazināšanas auru. Spēlētājam ar abiem kvestiem parādījās abas izvēles. Atkārtoti izgāja arī īsts žurkas sēdvietas ceļš, Gormungan atteikums spēlētājam uz zemes, abu neatkarīgo braucēju darbības, atmešana, neveiksmīgā apdullināšana, grupas ieskaite un abas iepriekšējās Gormungan izvēles.

Sākotnējā zonde lasīja vecāku pasaules kopiju pirms žurkas labojuma. Pirmajā pārbaudē ar aktuālajiem datiem apstiprinājās žurkas darbības, bet zondē nebija ielādētas abas ugunsdzēsības kvestu veidnes, uz kurām atsaucas Greely nosacījumi. Gala zondē ielādēti visi pieci kvesti. Zonde un privātā datubāze pabeidza darbu ar kodu 0, bez jauniem brīdinājumiem, kļūdām, assertion, avāriju ziņojumiem vai papildinājumiem `DBErrors.log`. Pierādījumi glabājas lokāli `build-extractors/bin/Release/fixed/2026-12-21-azshara-greely-rat-retained/`. Klienta brauciens, samazināšanas un apdullināšanas attēlojums un abu ķēžu nodošanas logi vēl ir jāpārbauda. [Žurkas kvesta audits](azsharite-rat-2026-11-29.md)

Ar SHA-256 pārbaudīti 64 arhīva faili. Manifesta SHA-256 ir `93F96E2A3BACCE5925B3678724262D600970D04EFA10D81660FCD78F32D87B58`. Noņemti trīs pagaidu būves faili ar kopā 65 255 887 baitiem.
