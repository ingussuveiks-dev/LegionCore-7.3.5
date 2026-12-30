# Draenor gredzena svētību atkārtota pārbaude — 2026-12-30

Pārbaudīti *Light Be With You* (Alliance, 37839) un *Draenor’s Blessing* (Horde, 37840) pēc *Cooking the Books*. Iepriekšējais [ieviešanas audits](draenor-ring-blessings-2026-12-20.md) apraksta abu ceremoniju izcelsmi un izvietojumu.

## Servera dati un secība

- Aktīvā pasaules datubāze pārbaudīta lasīšanas režīmā. Abu kvesta piedāvājumu nosacījumos ir attiecīgā frakcija un abu kvestu atlīdzības — *Master vs. Commander* (39697) un *Cooking the Books* (39003). Khadgara doku aktieri ir 25394107 (Alliance, karte 1473) un 25394108 (Horde, karte 1474). Abiem kvestiem mērķis 94087 jāieskaita vienu reizi.
- Alliance ceremoniju Karaborā vada Yrel 91913 (25394251), kas arī pieņem kvestu. Aina 1004 izmanto pakotni 1409, bet kvesta atlīdzības — pakotni 17891. Horde ceremoniju pie Throne of Elements vada Drek’Thar 82070 (25394252), kvestu pieņem Khadgars 92213 (25394253). Aina 1007 izmanto pakotni 1413, bet kvesta atlīdzības — pakotni 17892.
- Izolētajam testam izmantoti tieši repozitorija trīs ceļa SQL faili. To SHA-1 sakrita ar aktīvās datubāzes ierakstiem `RELEASED` — `2026_12_20_04_the_final_assault.sql` (561EC84546ED8192B7F32037D50352D5F4BC8C49), `2026_12_20_29_darkness_incarnate.sql` (2EC24BB4E86CD8C1ABA892F25BE963E77B10F1AB) un `2026_12_20_30_draenor_ring_blessings.sql` (0CEFF391A565A04BEBE96CE11383151972F2DCFB).

## Izolētā servera pārbaude

- Paplašinātais `NativeDraenorRingBlessing.cpp` pārbaudīja Khadgara izvēlni un kvesta pieņemšanu pēc viena un pēc abiem priekšnoteikumiem. Alliance testā pirmais bija *Cooking the Books*, Horde testā — *Master vs. Commander*. Pēc abiem priekšnoteikumiem izvēlnē parādījās tikai atbilstošās frakcijas kvests.
- Atcelšana, pāreja no ceremonijas uz dokiem un kvesta pamešana izbeidza ainu bez ieskaites. Atkārtots mēģinājums saņēma jaunu ainas instanci. Testā ainas sākuma laiks tika pārbīdīts, lai pārbaudītu robežu — pabeigšanas pakete pēc 29 sekundēm nedeva ieskaiti, bet derīgā pašreizējās ainas pakete pēc 30 sekundēm deva tieši vienu ieskaiti, piešķīra svētību un noņēma rituāla efektus. Vecās ainas pakete un derīgās paketes atkārtojums nedeva papildu ieskaiti. Tika pārbaudīts arī iepriekš saglabāts pabeigšanas statuss bez derīga rituāla apstiprinājuma.
- Katram kvestam pārbaude atrada piecas sākotnējās atlīdzības pakotnes izvēles un saņēmēja izvēlnē pabeigto kvestu. Ar pilnām somām atlīdzība netika izņemta. Pēc vietas atbrīvošanas atkārtota atlīdzības pieprasīšana deva vienu izvēlēto gredzenu (124634 Alliance un 124637 Horde). Datubāzē bija tieši viens attiecīgā kvesta atlīdzības ieraksts katram sintētiskajam tēlam. Pēc atlīdzības abi tēli pie atbilstošā Khadgara varēja pieņemt `39004` *Darkness Incarnate*.
- Instalētā izpildfaila un kartes pārbaude izturēta pēc tam, kad pārbaudes rīkā tika iekļauta pašreizējā izsaukumu ķēde `Player::RewardQuest` → `Player::RewardQuestInternal`. Pirmais rezultāts ar novecojušo rīku ir saglabāts diagnostikas arhīvā. Produkcijas kodam un datiem labojums nebija vajadzīgs.

## Diagnostika un klienta pārbaude

Izolētais tests, tā datubāze un uzstādītais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`. No izolētās datubāzes izņemti desmit testa atlīdzību ieraksti.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-blessing-recheck` pārbaudīta 91 datne. Saraksta `diagnostics-manifest.csv` SHA-256 ir `9F597F225A3489DBBCD2C313124924DEA12C94F9600EEE990B91C8B7D7777EBF`. Izdzēsti trīs testa būves faili, kopā 65 872 400 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `EB7D4C47777AA0951B964C375FE3C7EB08AFBCCD21675EF654F932FB71118709`. Saglabātas abas nesenās atjaunošanas kopijas, un darbības un būves failu kontrolsummas sakrita pirms un pēc tīrīšanas.

Klientā vēl jāpārbauda abu ainu attēlošana, balss, kamera, redzamība un atkārtota pieslēgšanās rituāla laikā. Pārbaudīts *Darkness Incarnate* piedāvājums pēc svētības. Reida cīņa un atlīdzība šajā auditā netika pārbaudīta.
