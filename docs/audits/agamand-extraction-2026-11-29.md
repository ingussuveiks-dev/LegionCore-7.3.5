# The Grasp Weakens (25006)

Shadow Priestess Malia `39117` sāka gājienu pēc sarunas izvēles, taču ne saglabāja dalībnieku, ne nodeva viņa uzdevuma mēģinājumu izsauktajiem NPC. Fināla ēna `38981` atiestatīšanas notikumā uzbruka tuvākajam spēlētājam piecu jardu attālumā. Pārbaudē ar sākotnējiem datiem Malia izgāja savu maršrutu un ēna uzbruka blakus esošajam spēlētājam, lai gan izvēli izdarīja cits spēlētājs. Sarunas nosacījums slēpa izvēli bez aktīva uzdevuma, bet pati izvēles apstrāde to nepārbaudīja.

Pārbaudīti Legion 7.3.5 pasaules dati, ceļa un dialogu rindas, vietējais TrinityCore 4.3.4 katalogs un 2:09 garš spēles ieraksts. Kadri ik pēc septiņām sekundēm aptver ceļu no sarunas ar Malia līdz garam, ēnas parādīšanās brīdim un kaujai. Ieraksts izmantots secības pārbaudei. [Spēles ieraksts](https://www.youtube.com/watch?v=xZGR2QLMvQM)

## Labojums

- Malia pieņem faktiski atvērto izvēli `11156/0` no dzīva spēlētāja ar aktīvu uzdevumu un saglabā konkrētā uzdevuma mēģinājumu. Turpina oriģinālo četru punktu ceļu `39117` un dialogu ķēdi.
- Gars `38980` pirms pievienošanas kartei saņem šā mēģinājuma īpašnieku. Ēna `38981` mantoto saikni saņem no šā gara. Abus izsauktos tēlus redz dalībnieks un tuvumā esošie tiesīgie grupas biedri. Ēna sāk kauju ar dalībnieku, un kaitējumu var nodarīt tiesīgs spēlētājs vai viņa kontrolētā vienība.
- Pēc īstas ēnas nāves serveris pārbauda kaujas dalībniekus un saglabā esošo 50 ms atlikto nāves ieskaiti ar saņēmēja aktīvā mēģinājuma pārbaudi. Mērķis `263003` joprojām prasa vienu `38981`. Nodošanas NPC ir Magistrate Sevren `1499`.
- Atmetot uzdevumu, Malia atceļ ieplānotās dialoga darbības, pārtrauc veco ceļu un atver sarunu pēc atgriešanās sākumpunktā. Izsauktie NPC beidz darbu, kad īpašnieks vairs nevar turpināt. Gars un ēna saņem attiecīgi 45 un 120 sekunžu izsaukuma ierobežojumu. Saglabāta Malia oriģinālā aiziešana pēc gara izsaukšanas.

## Pārbaude un uzlikšana

- `Test-QuestObjectLootNative.ps1 -AgamandExtraction` pārbaudīja sākotnējo publisko ēnu un pēc labojuma izpildīja īstu Malia sarunas izvēli, atmešanu un atkārtotu pieņemšanu, atgriešanos sākumpunktā, gājienu, abus izsaukumus un redzamības ierobežojumu. Blakus esošs spēlētājs ar to pašu kvestu nevarēja ēnu ievainot vai iegūt pirmā uzbrucēja piesaisti. Grupas biedra reģistrēta mājdzīvnieka viens nāvējošs sitiens pēc servera atliktās ieskaites deva `1/1` abiem dalībniekiem un `0/1` blakus esošajam spēlētājam.
- Privātajā MariaDB migrācija izpildīta divreiz. Pamatdatubāzē tā ir `RELEASED` ar atjauninātāja teksta SHA-1 `A0F7AA4CF94413315D24495C14D1FB308EFE791C`. Release tika sasaistē lietoti pārbūvētie `game.lib` un `scripts.lib`. Uzliktā `worldserver.exe` SHA-256 ir `5C82835C74B6DA375773AA36CCD76FAB008830BEDC6970B1891BEA20C63280F1`.
- Gala pārbaudē un pamatservera startā nebija jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu. Pamatserveris un privātā MariaDB izslēgti ar to pārvaldības komandām. Agrākie nesaistītie ieraksti saglabāti.
- Arhīvā `build-extractors/bin/Release/fixed/2026-11-29-agamand-extraction` saglabāti 158 diagnostikas faili ar pārbaudītām kontrolsummām. Dzēsti 19 pagaidu faili, atbrīvojot 909 448 429 baitus. Saglabāts pēdējais atkāpšanās būvējums `.codex/agamand-extraction-20261129/worldserver.previous.exe`.
- 7.3.5 klientā vēl jāpārbauda izsaukuma un kaujas animācijas, divu klientu redzamība, kā arī nodošana pie Magistrate Sevren.
