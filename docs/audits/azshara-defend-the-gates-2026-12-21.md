# Defend the Gates! 14146

Grabbit 35086 izvietojumā 96918 piedāvā *Defend the Gates!* pēc *Up a Tree* 14135. Iepriekš viena spēlētāja pieņemšana noņēma neredzamību visiem tuvumā esošajiem Talrendis Raider 35177 un Orgrimmar Gatekeeper 35190, savukārt nodošana to atjaunoja arī citu aktīvo aizstāvju priekšā. Divu spēlētāju kontrolpārbaude atkārtoja abas sekas.

Migrācija saglabā pretinieku sākotnējo 65050 neredzamību un izmanto atbilstošo 26972 uztveršanas burvestību 65051. Spēlētājs to saņem tikai Rear Gate apgabalā 4745, kamēr 14146 ir aktīvs, arī pēc pēdējās ieskaites līdz nodošanai. Abi kaujas NPC veidi saņem uztveršanu, lai turpinātu redzēt cits citu. Lasījums no darba datubāzes apstiprināja abu shredderu sagatavošanas darbības pie Grabbit un esošo 65051 ierakstu citā apgabalā.

## Servera pārbaudes

`NativeAzsharaDefendTheGates.cpp` izmanto īstos pieņemšanas, atmešanas un atlīdzības ceļus. Kontrolpārbaudē ar iepriekšējiem datiem tika atkārtota kopīgā redzamības kļūda. Privātajā labojuma pārbaudē `LEGION_AZSHARA_DEFENSE_MIGRATION` norādīja uz migrācijas failu, kuru zonde divreiz izpildīja pagaidu tabulās. Divi spēlētāji pieņēma 14146, un zonde apstiprināja 20 īstas uzbrucēju nāves, pa vienai ieskaitei no spēlētāja, mājdzīvnieka un izsaukta aizbildņa pēdējā sitiena, kā arī vienu ieskaiti tuvumā esošam tiesīgam grupas biedram. Otram spēlētājam kauja turpinājās pēc pirmā nodošanas. Redzamība sekoja iziešanai un atgriešanās brīdim, atmešanai un atkārtotai pieņemšanai. Pēc nodošanas Grabbit piedāvāja *Arborcide* 14155.

Darba serveris ielādēja migrāciju ar statusu `RELEASED` un SHA-1 `298A8862E2A1C6A3CBE87FE8F0AF27AAB77E812E`. Pārbaudītā `worldserver.exe` SHA-256 ir `F064DFB550BD0A11F71DD2ACD6B68EF4B0482C20704346BBE7DB2EADB5852A76`. Serveris sasniedza gatavību un pabeidza darbu ar kodu 0. Zondē un darba palaišanā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Privātā datubāze pabeidza darbu ar kodu 0, un testa tēlu ieraksti izņemti. Atjaunotajam 1.–100. līmeņa katalogam izgāja 54 pārbaudes. Katalogā paliek atsevišķais izvietojuma jautājums par Grabbit 35195, kam darba datos ir piedāvājums bez atrasta izvietojuma.

178 diagnostikas datnes glabājas `build-extractors/bin/Release/fixed/2026-12-21-azshara-rear-gate/`. Manifesta SHA-256 ir `73B8CBC7DFD4F4C37177AB880BE4666C03FA18FAE1EB54C62E14ACA8974F5DDE`. Dzēstas trīs atjaunojamas testa būves datnes, kopā 66 531 437 baiti. Dzēsto failu manifesta SHA-256 ir `E9B2DC26CF672372B69356A4B8B966087DDB451A036140B6C28E5EC710753B49`.

## Klienta pārbaudes

Atvērta faktiskā divu klientu redzamības, kaujas attēlojuma, nodošanas loga un ieiešanas apgabalā pārbaude. 14155 pilnajā maršrutā atsevišķi jāpārbauda rezerves shreddera pieejamība un Ancient mērķis.
