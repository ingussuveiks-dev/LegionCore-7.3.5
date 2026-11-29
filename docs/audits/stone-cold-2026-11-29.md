# Stone Cold (14165)

## Cēlonis

Horzak Zignibble `35091` ik pēc trim sekundēm sūtīja `DATA(0,1)` tuvumā esošam Mountainfoot Miner `35257`. Vecā miner secība `6→7→8` nosūtīja kvesta pabeigšanu un noņēma nešanas auru visiem piecu jardu attālumā no miner, tad noņēma pašu tēlu. Nosacījums bija tuvums. Vecā kvesta pabeigšana rakstīja `COMPLETE` ar novecojušo `AreaExploredOrEventHappens`, atstājot piegādes mērķa vērtību 0. Klikšķa darbība varēja sākt iekāpšanu arī tad, ja klikšķa burvestības pārbaude atteica izpildi.

## Labojums

- Saglabāts esošais klikšķis `67032`, kas ar Legion `26972` efektu `296` izveido spēlētāja transportlīdzekli `464`. No pabeigtās burvestības pārbauda oriģinālā izvēlētā miner identitāti un faktiski uzlikto nešanas auru. `46598` turpina izmantot servera iekāpšanu. Tikai pēc tam, kad tieši šis miner ir spēlētāja sēdvietā `0`, noņem akmens auru `67023`.
- Horzak pārbaude joprojām meklē miner sešu jardu attālumā. Piegādei vajag dzīvu spēlētāju ar pieņemtu uzdevumu, paša miner fizisku piesaisti šim transportlīdzeklim un spēlētāja tuvumu vienam no īstajiem Horzak novietojumiem `201881` un `250493`. Tikai nesējam tiek saglabāta piegāde mērķī `267630`, pabeigts kvests un noņemta attiecīgā aura.
- Neizdevusies iekāpšana atbrīvo nešanas auru divu sekunžu laikā. Kvesta atmešana, izkāpšana bez piegādes un iziešana no spēles atbrīvo konkrēto nesēju un ļauj miner atgriezties sākuma vietā. Iepriekš saglabātu nenodotu `COMPLETE` bez piegādes atzīmes pieslēgšanās laikā atver atkārtotai piegādei. Atlīdzības pārbaude prasa šo atzīmi arī pirms atkārtotas pieslēgšanās.
- `14194` joprojām lieto tā paša tēla `67362` iedarbību uz akmenī palikušu miner un ieskaita `35375`. Pārbaudītajā atzarā tika veikta viena Refleshification darbība.

## Pārbaude

- Native pārbaude ar vecajiem datiem pabeidza kvestu diviem klātesošiem spēlētājiem bez nešanas un noņēma miner. Tika ierakstīti abi sagaidītie novecojušās pabeigšanas izsaukumi. Ar laboto secību izmantotas īstās klikšķa paketes, Azshara apgabala nosacījums `4744`, īstā sēdvieta, abi Horzak novietojumi un vairāku spēlētāju atsevišķās ieskaites.
- Ar `Test-QuestObjectLootNative.ps1 -StoneCold` pārbaudīti arī spēlētājs bez kvesta, neveiksmīga iekāpšana un atkārtots klikšķis, piegādes signāls ārpus nometnes, atkārtots signāls pēc piegādes, veca nepārbaudīta pabeigšana, vecās nešanas auras noņemšana, kā arī kvesta atmešana, jauna pieņemšana un atvienošanās ar miner sēdvietā. Atdzimšanas pārbaudē izpildītas servera aizkavētās akmens auras darbības. Apskatīts arī piegādes mērķa saglabāšanas un ielādes kods.
- Pārbaudes sākotnējā sagatave modeļa ielādē bija divreiz pielādējusi vienu novietojumu un kļūdas apstrādē mēģināja notīrīt vēl neizveidotu tēlu. Sakārtota novietojumu ielādes secība un avārijas radītā kļūdas apstrāde. Pievienoti tie paši atvasinātie uzdevuma karogi un spēlētāja apgabala atjauninājums, ko parasti izpilda serveris. Tas ļāva veco kļūdu atkārtot bez testa vides avārijas un izmantot īsto `CheckLocation` klikšķa ceļu labojuma pārbaudē.
- Klientā vēl jāpārbauda miner poza nešanas laikā, pārvietošanās pa visu ceļu uz Rocketway Exchange un faktiskā kvesta nodošana Horzak.

## Uzlikšana un tīrīšana

- Migrācija divreiz sekmīgi palaista izolētajā MariaDB. Labotās native pārbaudes izejas kods bija 0 ar tukšu `stderr`, tukšu `DBErrors.log` un bez jauna avārijas faila. Privātās MariaDB astoņi pārtraukto savienojumu brīdinājumi sakrita ar pirmās testa sagataves avāriju, un datubāze vēlāk izslēdzās ar parasto izslēgšanu.
- Gala saistīšanā apstiprināti aktuālie `scripts.lib` un `game.lib`, miner skripts, nešanas burvestības apstrāde un `CanRewardQuest` simbols. Uzliktā `worldserver.exe` SHA-256 ir `4A041C048474EC8D87A40BBDEE58A2C29FB780919092426FF2AD244F4B6F9010`.
- Kanoniskais serveris ielādēja migrāciju, sasniedza `ready` un pēc `server shutdown 0` beidzās ar kodu 0. Dzīvā MariaDB apstiprināja `2026_11_29_01_stone_cold.sql` kā `RELEASED` ar SHA-1 `3F3C59AEA1BB27DBD7E92E87EEE8FA5FB7F2B395`. Pārbaudīta miner un burvestības piesaiste, Horzak darbība, Refleshification saites un abi kvestu mērķi. Kanoniskajā startā nebija jaunu brīdinājumu, avāriju vai `DBErrors.log` ierakstu.
- Vietējā `build-extractors/bin/Release/fixed/2026-11-29-stone-cold` arhīvā ar SHA-256 pārbaudīti 173 diagnostikas faili. Dzēsti 24 testa būvējuma un pagaidu konfigurācijas faili, kopā 909 746 340 baiti. Saglabāta atcelšanas kopija `.codex/stone-cold-20261129/worldserver.previous.exe`. Pēc tīrīšanas kanonisko izpildfailu un konfigurācijas kontrolsummas sakrita.
