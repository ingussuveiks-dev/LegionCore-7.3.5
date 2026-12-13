# Draenor darba servera pārbaude un deviņi atvērtie kvesti

[Vēlākie labojumi un atlikušo septiņu kvestu šķēršļi](draenor-nine-repairs-2026-12-13.md)

2026. gada 13. decembrī pārbaudīta `origin/main` versija `1b07319b8` ar klienta datiem 26972 un darba MySQL 8.4.13. Wamp pakalpojums `wampmysqld64` klausījās uz `127.0.0.1:3306`. Servera zondes izmantoja darba pasaules un hotfix datus kopā ar izolētām autentifikācijas un varoņu shēmām. [Iepriekšējais audits](draenor-open15-followup-2026-12-12.md)

## Palaišana un atlīdzības

Pirmajā palaišanā `worldserver` ielādēja četras gaidošās migrācijas `2026_12_12_17`–`2026_12_12_20`. Serveris pabeidza inicializāciju, kamēr pēc 120 sekunžu termiņa testa rīks jau sāka izslēgšanu. Otrajā pārbaudē ar garāku termiņu abi kanoniskie serveri sasniedza gatavību pirms izslēgšanas. Abi izslēdzās korekti ar kodu 0. `worldserver.exe` SHA‑256 `8B9629EF3FBE97A7A5F354439407307AB59990611337455736BA1733C07990D8`. `bnetserver.exe` SHA‑256 `A42FA8AE625EF1869CC823B8B2B9DE21A21A3AFBBBDDA61197997C9AF825546E`.

Darba datubāzē visas četras migrācijas ir `RELEASED`. Pārbaudīta faktiskā `162272 → 162725` saite, Yaval izvietojums `25991518`, Birchus un Dionor skriptu piesaiste, Gordal burvestības `162332` piesaiste un Durotan ainas `578/771` reģistrācija.

| Labojums | Rezultāts ar darba pasaules datiem |
|---|---|
| `2367770c0` · 33533 | Dungar atvēra 4496 lidojumu Lunarfall kartēs 1158, 1159 un 1331. Pēc kartes pārejas apstiprinājuma lidojums turpinājās līdz Wildwood Wash, un Yrel izsniedza atlīdzību visos trīs līmeņos. |
| `c919a3f85` · 36632 | Yaval palaida 4594. Zonde pārbaudīja vienu ieskaiti pēc lidojuma un atlīdzību pie Yrel. |
| `b0bd85b1a` · 33815 | Drek’Thar palaida ainu `578/771`. Pēc ierašanās Durotan fāzē saņemta viena ieskaite un atlīdzība. |
| `678edf6b0` · 36443 un 33706 | Abām frakcijām Birchus palaida rituālu, izsauca Dionor un ieskaitīja rituāla noslēgumu vienreiz. Pārbaudīta atlīdzība. |
| `21a4b9324` · 34840 un 34976 | Abām frakcijām katrs no trim mērķiem un āķis ieskaitījās vienreiz. Pārbaudīta atlīdzība. |
| `7d3dae01b` · 34957 un 34868 | Abām frakcijām pārbaudīta oriģinālā kaujas ieskaite un atlīdzība. |

## Atvērtie gadījumi

| ID | Jaunie pierādījumi un konkrētais šķērslis |
|---|---|
| 34583 · For the Alliance! | Darba datos karoga `230280/131831` lietošana deva 84778, bet 79433 palika 0. WoD video pārbaudīta secība no pieņemšanas un karoga lietošanas līdz Khadgar portālam, Baros runai un atlīdzībai. Pēc karoga uzlikšanas spēlētājs sagaida Baros un nodod kvestu pie viņa. `160405` 17 efektos izsauc Khadgar `82125`, portāla aktieri `79429`, Baros `79436` un pavadoņus. `178563` ir šī kvesta palīga aura, `178588` ir mērķa ieskaites burvestība, `165289` ir rezerves ieskaite. `169458/2972` atrasts arī pie Gorgrond Air Defense Crystal `84752`, tāpēc tas viens pats nepierāda Lunarfall portāla aktivizēšanu. Darba datos un abos TDB arhīvos nav atrasta pareizā `160405` mērķu piesaiste, aktieru soļi un notikums, kurā `178588` jāiedarbojas. [WoD izspēle](https://www.youtube.com/watch?v=T6ZjEA6haeQ) |
| 33059 · The Fate of Karabor | WoD video izlasē redzama `111591` lietošana pie kristāla, automātiska ieeja, sekošana Velen, Krull posma noslēgums, Velen izvēle uz kāpnēm un atgriešanās pie tā paša kristāla ar 79803 ieskaiti. Video reģistrēta ieeja un noslēguma posmi, kaujas vidusdaļa skatīta atsevišķos fragmentos. 26972 `LFGDungeons` atšķir `818/449` un `819/450`, abiem karte 1277 un režīms 12. Darba `scenario_data` abām rindām ir `LfgDungeonID=0`; Velen 79522 nav piesaistīta sarunas izvēle. Atsauces projekta skripts apstrādā 33256 ceļu ar scenāriju 449. Jānosaka `162129` īstā uzņemšana 450. scenārijā, aizsardzības ieskaites notikumi un atgriešanās pēc `161144`. [WoD izspēle](https://www.youtube.com/watch?v=eKm-q51smDg) [Atsauces Karabor LFG dati](https://github.com/Titans-Project/LegionCore-Reforged/blob/fab338ee9bb5327be58dc80980c6a1b5793a4575/sql/updates/world/2026_10_23_21_defense_of_karabor_lfg_offer.sql) |
| 33663 · Shredder vs. Saberon | Apstiprināts darba objekts `235381/117663` pie `(6937.3,793.913,149.373)`. `170688` ir tieši kvesta šķēršļa pārbaude, bet `170329 → 170334` katalogā pieder atsevišķajai kokzāģētavas dārgumu virknei. `170026` liek transportlīdzeklim izpildīt `170025`, kam ir 82369 ieskaite. Darba objekts izsauc koplietoto `170329`. Trūkst iekāpšanas un aktīvās 235381 barjeras mērķēšanas saites, kas ļautu to atvērt konkrētajam spēlētājam un pārbaudīt nokļūšanu pie Rakthoth. [WoD maršruts](https://warcraft.wiki.gg/wiki/Quest:Shredder_vs._Saberon) |
| 34379 · Den of Wolves | Darba datos Drek’Thar piedāvāja kvestu, un Frostwall Rylak `344877` bija redzams. Pēc `CMSG_SPELL_CLICK` 78320 palika 0 un kartes pāreja nebija ierosināta. `npc_spellclick_spells` ierakstam `78320/158062` ir `cast_flags=0`, tādēļ esošais apstrādātājs liek Rylak burvestību vērst uz sevi. `158062` paredz pašmērķa kvestu ieskaiti, `78322` izsaukumu, 607/793 ainu un lidojuma punkta 1432 atklāšanu. Jānosaka spēlētāja iekāpšana un maršruta 4018 palaišana no Frostwall kartes, lai atjaunotu īsto pāreju un pārbaudītu Wor’gol noslēgumu. |
| 35169 · And Justice for Thrall | Darba dati apliecina Yrel 81412 kā nodošanas aktieri. 26972 `169922` palaiž Alliance ievada sarunu, un `169907` ir Alliance barjeras burvestība. Darba pasaulē nav Yrel 81404 izvietojuma un joprojām trūkst uzrunas pārejas uz dueli un kaujas beigu signāla. |
| 35171 · And Justice for Thrall | Darba dati apliecina Durotan 81415 kā nodošanas aktieri. 26972 Horde ievada `169660` un barjeras `168692` nāk pirms `169333` Garrosh sakāves. Nav atrasta dzīva Durotan 81414 publikācija, korekta dueļa aktivizēšana un signāls no Garrosh sakāves uz `177101 → 164204`. |
| 35895 · Terokk’s Fall | Eye of Anzu `233382/25147045` ir darba fāzē 3841 pie `(-445.451,624.094,56.1726)`. 26972 `167548` izsauc 83698 un `167574` izsauc 83716. TDB apstiprina 83557 kā atsevišķu stāstītāja veidni. Darba datos tai ir AI, bet nav atrasts izsaukums vai izvietojums, kas saņemtu 83599 nosūtīto `DATA 1/1` un vadītu turpinājumu pēc `167522`. |
| 35896 · The Avatar of Terokk | Darba fāzē 3888 ir Kargath 84053 un viņa `DATA 1/1`, veselības sliekšņa un noslēguma reakcijas. 26972 `168287` ir Kargath sakāves `DUMMY`. TDB 84120 nosauc par *Shattered Hand Orc Kill Credit*. Trūkst uzticamas atbilstības starp 25 sakaujamajiem pretiniekiem un 84120 mērķi, kā arī notikuma, kas noslēdz Kargath kauju un atgriež spēlētāju pie 81770. |
| 36576 · Strike While the Iron is Hot | Darba 1402 kartē reģistrēts 723. scenārijs. 26972 `171589` un `171593` iedarbina `171598` sagatavošanu. Rajess `16707/1` izsauc `166454` citam kvestam. Trūkst 36576 izlidošanas izvēles un pierādāmas sasaistes starp īstajiem scenārija pretiniekiem vai darbībām un notikumiem 42413–42416. |

## Diagnostika

Palaišanā un trijās atlīdzību pārbaudes grupās nav jaunu avāriju, papildinātu `DBErrors.log` kļūdu vai neizskaidrotu servera brīdinājumu. Abas atvērto kvestu negatīvās pārbaudes beidzās ar kodu 1 paredzētajā ieskaites pārbaudē. Tās neradīja servera kļūdas vai avārijas. Privātais MariaDB korekti izslēdzās ar kodu 0, un tā shēmās pēc tīrīšanas nebija testa priekšmetu vai atlīdzību. Wamp MySQL palika darbībā.

122 diagnostikas faili saglabāti ar pārbaudītām SHA‑256 summām mapē `build-extractors/bin/Release/fixed/2026-12-13-draenor-open9`. Seši vairs nevajadzīgi zondes būves faili dzēsti, atbrīvojot 201 419 839 baitus. Paturēti zondes avoti, atsauces dati un iepriekšējās atgriešanas kopijas. Kanoniskās būves kontrolsummas un avāriju mape pēc tīrīšanas nemainījās. Deviņi kvesti joprojām ir atvērti. Iepriekšējo labojumu faktiskā izspēle 7.3.5 klientā paliek atsevišķa pārbaude.
