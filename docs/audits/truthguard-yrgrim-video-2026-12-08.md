# Yrgrim un Runeshaper Griselda

Lietotājs tika līdz Truthguard piedāvājumam bez pamanāmas Runeshaper Griselda iesaistes. Uzņemtajā 8:28 video pārskatīju cīņas posmu, sākot ap 6:07. Kadros redzama Yrgrim saruna, Penta-Strike un Bladestorm, Griselda iesaldē Yrgrim un izmanto Frostbolt un Razor Ice, pēc tam iesaldē pati sevi un Yrgrim turpina cīņu. Yrgrim padodas, kamēr Griselda vēl ir ledū. Video parāda vienu parastu cīņu un neatbild, vai tā laika klients garantēja ledus posmu pēc ļoti liela pirmā sitiena. [Spēlētāja norādītais video](https://www.youtube.com/watch?v=y2_QRpKitO4&t=367s)

Darba kods izsauc Griselda ar NPC 106172. Cīņas sākumā viņa saņem komandu, kas ieplāno iesaistīšanos pēc 13 sekundēm. Pēc pārvietošanās viņa sāk mainīt 211011 ledus aizsardzības mērķi starp Yrgrim un sevi, kā arī lieto 209851, 211067 un 209846. Yrgrim padošanās apstrāde darbojas uzreiz, kad tiek sasniegts tās dzīvības nosacījums. Padošanās un ieroča atvēršanas ceļš neprasa, lai būtu notikusi Griselda iesaistīšanās. Tādēļ ātra uzvara var izlaist redzamo ledus fāzi. Esošā scenārija ieskaite ir par Yrgrim sakaušanu.

Nākamajā izspēlē spēlētājs ar Orik un Cato atkal ātri sasniedza fināla posmu. Ekrānattēlā redzams, ka vairogs kļuva pieejams. Kods paredz pirmo `Razor Ice` mēģinājumu septiņas sekundes pēc Griselda iesaistes kaujā un meklē spēlētāju 40 jardu attālumā. Lai redzētu šo posmu izspēlē, Yrgrim jāsaglabā pie samaņas pietiekami ilgi, lai beigtos 13 sekunžu gaidīšana, pārvietošanās un ledus taimeris. Šajā izspēlē redzamie ledus veidojumi un to iedarbība vēl netika pārbaudīti.

## Saglabātās izpildfaila pārbaudes

Pārbaudes pielāgotas kompilatora atkārtotās būves vadības plūsmai. Tās joprojām pārbauda abus kaujas bojājumu apstrādātāja izsaukumus, objekta sākotnējo izmantošanas ceļu un abus precīzos ieroča slotus. Šīs pārbaudes kopā ar 210133 izsaukuma pārbaudi izdevās izpildfailam ar SHA-256 `4FE45E3B9972D0EF4F118CC933AFF0B68DA499F89DC370D3B3E09F70D2F4345C`. Plašākā ceļošanas izpildfaila pārbaude apstājās, jo tās SmartAI slotu pārbaudītājs nesaņem sagaidīto simbolu risinātāju. Kļūdas izvade saglabāta `truthguard-followup/retained-travel-native-flags/check-output.log` vietējā darba mapē. Hipogrifa lidojuma pārbaude paliek atvērta.

## Yrgrim dzīvība un pavadoņu bojājumi

Pārbaudīju dzīvos `creature_template` un `creature_template_scaling` ierakstus un cīņu izolētā 1495 kartes instancē ar darba būves bibliotēkām. 104. līmeņa Paladinam Yrgrim maksimālā dzīvība ir 2 849 565. Orik un Cato abi ir 104. līmenī, un viņu pamata sitienu intervāls ir 2 sekundes. Testā oriģinālie pavadoņi tika izsaukti ar 209945 un 209953. Spēlētājs turēja Yrgrim uzmanību ar testa draudu un dzīvības iestatījumu, un nenodarīja bojājumus. Tādējādi mērījumi parāda pavadoņu ietekmi vienmērīgā cīņā ar aktīvu spēlētāju. Tie neaptver spēlētāja ekipējumu, īsto cīņas tempu klientā vai situāciju, kurā spēlētājs ar Yrgrim neiesaistās.

| Novērojums | 1. mēģinājums | 2. mēģinājums |
| --- | ---: | ---: |
| Yrgrim dzīvība pēc 10 sekundēm | 1 898 941 | 1 932 861 |
| Yrgrim mērķēšanas aura 211014 | 18,3 s | 18,3 s |
| Pirmais Razor Ice 106527 | 22,3 s | 22,3 s |
| Yrgrim padodas | 56,7 s | 56,0 s |

Orik veidoja apmēram 80–81% no abu pavadoņu izmērītā bojājuma. Abos mēģinājumos, kad spēlētājs palika Yrgrim mērķis, ledus posms sākās pirms padošanās. Papildpārbaudē ar testa spēlētāja 0,75 uzbrukuma intervāla reizinātāju Yrgrim padodas pēc 49,6 sekundēm. Pirmie Razor Ice parādījās pēc 22,3 sekundēm arī šajā mēģinājumā.

Atsevišķā mērījumā apstiprināju pašu iesaldēšanas auru 211011 uz Yrgrim no 18,3 līdz 43,4 sekundēm. Parādījās 17 Razor Ice veidojumi, un Griselda iesaldēja sevi pēc 47,3 sekundēm. Yrgrim padevās pēc 56,7 sekundēm. Šī secība bija tāda pati kā pārskatītajā video.

Testa sākotnējais rezultāts 2,3 sekundes radās, jo mākslīgi izveidotajam spēlētājam nebija iestatīts `UNIT_FIELD_MOD_HASTE`. Pavadoņi mantoja nulli un sita katrā testa atjauninājumā. Parasts `Player` inicializācijas ceļš iestata šo lauku uz 1,0 pirms ekipējuma un auru aprēķiniem. Koriģētajā testā katrs NPC saņēma no servera iestatīto 2000 ms pamata intervālu. Mēģinājumi, kuros Yrgrim cīnījās tikai pret pavadoņiem un spēlētājs nebija viņa mērķis, beidzās ar cīņas atiestatīšanu ap 11. sekundi.

Pabeigtie mēģinājumi noslēdzās ar kodu 0 bez jaunām avārijām, `DBErrors.log` ierakstiem, `assert` kļūdām vai servera brīdinājumiem. Neapstrādātie rezultāti un testa avots saglabāti vietējā `.codex/level-90-100-continuous-2026-12-07/yrgrim-companion-balance/`. Faktiskā ledus atveide un iedarbība klientā vēl jāpārbauda.
