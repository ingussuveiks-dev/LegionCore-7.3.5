# To the Deeps pārcelšana un nodošana

`Bubble to Vashj’ir` NPC 111309 veidnei bija 4910 transportlīdzekļa ieraksts un 223353 klikšķa burvestība, taču trūka izvietojuma un burvestības darbības. Kvesta 43644 nodošanas saite norādīja uz Erunaku 96530, kurš darba datos atradās tikai Maelstromā. Burvestības 221694 galamērķis kartē 0 bija saglabājies pie kvesta nodošanas punkta. [Kvesta ieraksts](https://www.wowhead.com/quest=43644/to-the-deeps) · [Burbuļa ieraksts](https://www.wowhead.com/npc=111309/bubble-to-vashjir)

Burbulis 460043644 izvietots blakus esošajam Erunakam kartē 1469 pie `831.36, 1041.95, 48.4184`. Erunaks 460143644 izvietots pie `-6801, 4567, -604.92`, izmantojot esošo nodošanas marķieri un 221694 ierašanās dziļumu. Abu NPC izvietojumi rekonstruēti pēc vietējiem datiem. Maelstromas kvesta marķieris pārvietots uz `831, 1042`, saglabājot 1229055 piesaisti. Angļu norādē pievienots burbuļa nosaukums un norāde pēc ierašanās runāt ar Erunaku. Dalaranas portāla punkts un Vashj’ir nodošanas punkts saglabā esošās koordinātas.

Burbuļa klikšķim vajadzīgs dzīvs šamanis ar aktīvu 43644. Serveris pārbauda NPC izvietojumu, attālumu un redzamību. Pēc sekmīgas kartes maiņas un ierašanās apstiprinājuma ieskaita tieši 285594 mērķi. Scenārija kvesta 40341 mērķis izmanto to pašu radījuma kredīta numuru 105805 un jāsaņem savā scenārijā. `Wavespeaker’s Trail` norāžu posms ir atsevišķa pārbaude.

MSVC v143 sakompilēja abas mainītās vienības. Linkera karte apstiprināja `HandleWorldPortAck`, `EffectTeleportUnits` un `EffectScriptEffect` no jaunajiem objektfailiem. Kanoniskās `worldserver.exe` SHA-256 ir `F036CCDD21BDBB14BFAB46BFB52DAD9DCAF7A21406E09615FEEB1FDC93AD9867`. Darba MySQL pārbaudīti abi NPC, četri klikšķa nosacījumi, burvestības galamērķis un kvesta saites. Marķiera migrācija pirmajā reizē mainīja trīs rindas un atkārtotā reizē nulle. Pēc izpildes pārbaudīti visi trīs kvesta marķieri un abi angļu teksta ieraksti.

Izvietošanas un datubāzes pārbaudes laikā `Crashes` bija tukša. `Server.log`, `DBErrors.log` un `Bnet.log` saglabāja attiecīgi 110605465, 16058 un 3907 baitus. Aktīvās spēles laikā atsevišķs serveris un automātiskie testi netika palaisti. Klientā vēl jāapstiprina atzīmes, burbuļa redzamība, ierašanās un nodošana. Pēc kanoniskās kopijas pārbaudes dzēsti identiskie pagaidu EXE un MAP faili (177888820 baiti). Vietējā `.codex/to-the-deeps-vashjir-2026-12-18` mapē saglabāti atcelšanas faili, būves ievaddati un `stage-cleanup.json`.

## Maelstromas mērķa atzīme

Pēc servera palaišanas spēlētājs redzēja burbuli pie Erunaka, bet lielajā kartē un minikartē neredzēja tā atzīmi. Pārvietotais punkts joprojām bija pārejas ieraksts ar `ObjectiveIndex=32`, bez 285594 mērķa piesaistes. Servera POI atbilde šos laukus klientam nosūta tieši no datiem.

Migrācija 46 Maelstromas punktam `831, 1042` iestata `ObjectiveIndex=0`, `QuestObjectiveID=285594`, `QuestObjectID=105805`, `Flags=2` un `SpawnTrackingID=0`. Šāds koordinātu punkts bez objekta izsekošanas piesaistes izmantots arī tās pašas kartes kvestam 40225. Darba MySQL pirmā izpilde mainīja vienu rindu un otrā nulle. Pēc izpildes nolasīti visi trīs punkti. Serveris ar `reload quest_poi` ielādēja 89 336 POI ierakstus. `DBErrors.log` palika 16 058 baiti, `Crashes` bija tukša, un pārlādes žurnālā nebija kļūdu vai brīdinājumu.

Klienta ekrānattēls apstiprināja burbuļa redzamību. Pēc spēlētāja gājiena darba datos 43644 bija reģistrēts kā nodots un 43645 joprojām aktīvs. Aktīvā mērķa atzīme pēc pārlādes vēl jāapskata klientā ar nenodotu 43644.
