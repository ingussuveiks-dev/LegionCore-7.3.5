# Halfhill apmācība un ikdienas maiņas

| Kvests | Vietējais 26972 scenārijs | Ieskaites avots |
| --- | --- | --- |
| *The Secret Ingredient Is…* 33027 | 269, LFG 745, parastā grūtība 12 | 73365 pēc ierašanās, 72984 pēc apmācības beigām |
| *Noodle Time* 33146 | 278, LFG 749, varonīgā grūtība 11 | 73416 pēc ierašanās, 73417 pēc maiņas |
| *Noodle Time: Bonus* 33358 | 278, LFG 749, varonīgā grūtība 11 | 73416 pēc ierašanās, 74052 pēc 30 000 punktu kritērija |

Āra Sungshin Ironpaw 64231 piedāvā vienatnē pieteikties tikai aktīvā kvesta scenārijam. Abām ikdienas maiņām vajag saņemtu apmācības atlīdzību. Iekštelpu Sungshin 73316 izvietojumam pazīme 0 liedza ielādi abās grūtībās. Migrācija atjauno tā paša izvietojuma ielādi kartē 1157. Varonīgā grūtība iepriekš prasīja grupu arī tad, kad sākotnējā LFG veidne atļāva tikai vienu spēlētāju. Vientuļš spēlētājs tagad var pieteikties šādai veidnei caur parasto LFG rindu. [Apmācības apraksts no 5.4](https://ptr.wowdb.com/quests/33027-the-secret-ingredient-is) · [Ikdienas maiņas no 5.4.8](https://www.wowhead.com/pt/guide/noodle-time-and-noodle-time-bonus-scenario-guide-2371)

Scenārija izveide patērē spēlētāja pagaidu scenārija ID. Vadība tagad piesaistās faktiski ielādētajam scenārijam un pirmajam atbilstošajam spēlētājam. Ieskaiti piešķir pēc ierašanās un pēc attiecīgā kritērija pabeigšanas. Apmācības sākums izmanto kritēriju 23871, maiņas beigas izmanto notikumu 37569 un bonusam vajag kritēriju 23873 un tā sākotnējo 300 sekunžu taimeri. Esošā 3002 transporta pārņemšana sāk bonusam paredzēto 146403 taimera notikumu. 146519 noņem izvēli, saglabājot gaidošo klientu rindā. Izejot no nepabeigtas maiņas, spēlētājs atbrīvo transportu un pēc atgriešanās var mēģināt vēlreiz.

## Pārbaudes bez izspēles

- Sākotnējā datu un iepriekšējās LFG būves pārbaude konstatēja trūkstošo uzrunu, nederīgo iekštelpu izvietojumu un noraidīto solo varonīgo rindu. Gala pārbaude ar 26972 datiem apstiprināja apmācības un tikai bonusam paredzēta kvesta rindu. Abas ieskaiti saņēma pēc ierašanās.
- Pārbaudīti NPC uzrunāšanas un mijiedarbības ceļi, transporta vadība, četras sēdvietas, īstās trīs gatavošanas burvestības un piecu klientu apkalpošana. Cits spēlētājs nevarēja pārņemt transportu vai saņemt ierašanās ieskaiti. Atgriešanās ieskaiti nedublēja.
- Vienā pilnā piecu minūšu maiņā 24 000 punktu ieskaitīja tikai parasto kvestu. Otrā maiņā 30 150 punktu ieskaitīja abus kvestus un nākamā darbība transportu neatjaunoja. Izolēto migrāciju piemēroja divreiz. Gala pārbaudēs nebija avāriju, kļūdu, brīdinājumu vai jaunu DBErrors ierakstu. Agrīnā testa tukšās pagaidu tabulas un pirms migrācijas reģistrētā dialoga kļūdas palikušas arhīvā kopā ar labotajiem atkārtojumiem.
- MySQL migrācija 28 reģistrēta kā `RELEASED` ar SHA-1 `6C45EFE4D04DDAB4AD5982C7AD49407F22FA41E0`. Izvietotā `worldserver.exe` SHA-256 ir `30F11E6B7CC52BF050CC525B533F101C74B7C0B22A3C0A0B7C4108492BF42F63`. Pārbaudītas arī Ravencrest, Ashran, PvP komplektu un Obsidian Deathwarder izsaukumu saites. Abi spēles serveri palika izslēgti.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-halfhill-noodles/` saglabāti 176 diagnostikas faili. Manifesta SHA-256 ir `45E4C1E7A67C5495267AE41535F67BED2FC5E57D9548A05152A8B0E09EC365C6`. Dzēstie pārģenerējamie faili atbrīvoja 1 507 577 970 baitus. Esošais jauktais 6 256 baitu žurnāls saglabāts.

Klienta pārbaudei paliek faktiskā LFG pāreja un iziešana, josla ar transporta pogām, klientu kustība, balvas dialogi un apmācības izrunātais teksts. Esošais punktu aprēķins izmanto ēdiena un klienta atbilstību. Vēsturiskajā pamācībā aprakstīto kombināciju punktu aprēķins vēl nav apstiprināts. Iepriekšējie Halfhill ķēdes kvesti pārbaudāmi atsevišķi.
