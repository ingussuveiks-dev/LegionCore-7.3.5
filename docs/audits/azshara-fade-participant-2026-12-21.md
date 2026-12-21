# Fade to Black ieskaite Kalecgos cīņas noslēgumā (24467)

Malicion nāves SmartAI darbība piešķīra ieskaiti tuvumā esošiem spēlētājiem arī bez dalības cīņā. Kontrolpārbaudē diviem savstarpēji nesaistītiem spēlētājiem bija aktīvs uzdevums. Viens sakāva Katrana un saņēma ieskaiti par abiem mērķiem. Otrs tikai stāvēja tuvumā un saņēma Malicion ieskaiti. Saglabāta Katrana nāves pāreja, Malicion replika, Kalecgos izsaukšana un burvestības `69841` izraisītā Malicion nāve. [Vēsturiskais cīņas apraksts](https://warcraft.wiki.gg/wiki/Fade_to_Black)

Katrana `36638/99556` nāve sasaista Malicion `36649/99550` ar īsto spēlētāju un viņa aktīvo kvesta mēģinājumu. Mājdzīvnieka vai aizbildņa pēdējais sitiens izmanto īpašnieku. Kad paša Malicion izsauktais Kalecgos trāpa ar `69841` un Malicion nomirst, spēlētājam joprojām jābūt tuvumā ar to pašu kvesta mēģinājumu. Ieskaiti saņem arī tiesīgie grupas biedri. Ja Malicion ir parasts spēlētāja kaujas ieskaites saņēmējs, parastais nāves ceļš piešķir ieskaiti vienu reizi. Nāves darbība, kas pabeidz Kalecgos pēcapstrādi, paliek spēkā.

## Servera pārbaudes

- `NativeAzsharaFadeToBlack.cpp` izmantoja izvietotos Katrana, Malicion un Kalec, darba hotfix datus un privātas tēlu shēmas. Sākotnējā zonde bija palaista bez finisher mērķa nosacījuma, tādēļ secība apstājās. Zondē ar pilno darba nosacījumu izlasi Kalecgos pabeidza cīņu, un kļūdainā Malicion ieskaite atšķīrās no labotās tieši nepiederošajam lieciniekam.
- Gala zonde izpildīja kalna cīņu ar spēlētāja sitienu un ar mājdzīvnieka pēdējo sitienu. Mājdzīvnieka variantā abas ieskaites saņēma arī tuvumā esošais grupas biedrs. Atmetot un atkārtoti pieņemot uzdevumu, iepriekšējā mēģinājuma Kalecgos trieciens pabeidza sākušos cīņu, un jaunā uzdevuma skaitītāji palika nullē. Atsevišķā variantā spēlētājs ar savu sitienu nogalināja Malicion un saņēma parasto ieskaiti. Pabeigtajos variantos zonde izmantoja īsto Kalec atlīdzības pieprasījumu. Zondes un privātās testa datubāzes pabeidzās ar kodu `0` bez jaunām avārijām, kļūdām vai brīdinājumiem.
- Darba `worldserver.exe` SHA-256 ir `01427DF44D00F0F9DC0124452B2FB5097A28CE067346B0A9B89323E9CFE80E41`. Gala saites karte apstiprina abu laboto AI metožu izcelsmi no tā paša `zone_azshara.obj`, ko izmantoja zonde. Darba serveris ielādēja migrāciju ar statusu `RELEASED` un SHA-1 `30D3A29CF960EA741278B324FEDE6AF9DA921AC5`, sasniedza gatavību un izslēdzās ar kodu `0`. Visas četras gala pārbaudes izgāja arī ar jau ielādēto darba migrāciju. Neradās jaunu avāriju, kļūdu vai brīdinājumu.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-21-azshara-fade/` pārbaudītas 165 diagnostikas kopijas. Manifesta SHA-256 ir `C8207E1FFB4CCBDC82FA66842FBB258E79911303B89999C15C47668159A614DA`. Noņemti septiņi aizstāti būves faili ar kopā 426 851 881 baitu. Saglabātas atkopšanas kopijas pirms Fade un Mortar labojumiem.

## Spēles klients

Klientā vēl jāpārbauda Malicion animācija un audio, Kalecgos ierašanās, atlīdzības logs un turpinājums pie Azuregos. Šīs pārbaudes aptver servera ieskaiti un atlīdzību pie Kalec sākotnējā novietojumā.
