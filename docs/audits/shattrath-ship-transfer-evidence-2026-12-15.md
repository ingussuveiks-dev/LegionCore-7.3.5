# Khadgara pārcelšanās uz Shattrath kuģiem

*The Battle for Shattrath* 33731 un 34099 pašlaik pārceļ spēlētāju uz katru klāju pēc atbilstošās Khadgara sarunas. Ierašanos serveris ieskaita pēc tuvās pārcelšanas apstiprinājuma un galamērķa pārbaudes. Iepriekšējās zondes pārbaudīja abus ierašanās posmus un atlīdzību abām frakcijām. Violetā burbuļa lidojuma atjaunošana un pilnā klienta izspēle paliek atvērtas. [Scenārija pārbaudes](draenor-open-six-2026-12-11.md#the-battle-for-shattrath-33731-un-34099)

## Spēles ieraksts

2015. gada Alliance ierakstā apskatīti abi pārcelšanās posmi bez skaņas. Ap 3:39 Khadgars aicina runāt par braucienu. Ap 3:43 spēlētājs vēl ir piestātnē, bet ap 3:55–4:00 pārvietojas violetā burbulī pie ārējā karakuģa un pēc nolaišanās atgūst vadību. Pie otrās pārcelšanās ap 4:51–5:01 atkal redzams burbulis lidojumā gar kuģa torni un nolaišanās uz flagmaņa. Abos lidojumos portrets rāda mazu violetu burbuli. Apskatītas šo posmu daļas, tāpēc precīzie izlidošanas kadri, lidojumu ilgums un skaņa nav apstiprināti. [Pirmā pārcelšanās](https://www.youtube.com/watch?v=kM7jsK2K6NM&t=223s) · [Otrā pārcelšanās](https://www.youtube.com/watch?v=kM7jsK2K6NM&t=291s) · [Scenārija secība](https://warcraft.wiki.gg/wiki/The_Battle_for_Shattrath)

## 7.3.5 dati un WoD salīdzinājums

26972 `TaxiPathNode` kartē 1207 satur četrus ceļus. Katram `TaxiPath` sākuma un beigu taksometra mezgli ir 0, un cena ir 0. Attālumi ir no darba scenārija piestātnes līdz ceļa pirmajam punktam un no pēdējā punkta līdz klājiem.

| Ceļš | Punkti | Augstums | Piestātne līdz sākumam | Beigas līdz ārējam klājam | Beigas līdz flagmanim |
|---|---:|---|---:|---:|---:|
| 4112 | 8 | 0 | 72,4 | 259,8 | 87,0 |
| 4113 | 10 | 0 | 88,7 | 349,0 | 184,3 |
| 4114 | 8 | 11,831 | 81,3 | 214,8 | 174,9 |
| 4202 | 7 | 1,949–25,580 | 181,1 | 12,5 | 296,7 |

4202 sākas punktā `3591.970, 2877.753, 1.949` un beidzas punktā `3909.108, 2870.151, 18.162`. Khadgara piestātne ir `3598.400, 3058.710, 1.949`, un klāju ģeometrijas zondēs pārbaudītie ierašanās punkti ir `3912.000, 2858.000, 19.052` un `3696.300, 3076.920, 18.065`. 4202 var kalpot kā norāde uz lidojuma datiem pie ārējā kuģa. Vēl jāpierāda tā izmantošana un saikne ar Khadgara sarunu.

No 26972 kataloga nolasīti visi 205 `SEND_TAXI` efekti, no 19116 un 21742 attiecīgi 135 un 146. Kontroles pārbaude katrā atrada zināmo 4442 Talon Watch maršrutu. Neviens efekts neatsaucas uz četriem tabulā uzskaitītajiem ceļiem. [WoD 19116 efektu dati](https://wago.tools/api/casc/801787?download&version=6.0.3.19116) · [WoD 21742 efektu dati](https://wago.tools/api/casc/801787?download&version=6.2.4.21742)

TDB 735.00 *Flight Bubble* veidnēm 89738, 89739, 89740 un 89743 ir 46710 attēlojums, kas 26972 norāda uz neredzamu modeli (`invisiblestalker.m2`). Darba veidnēm transportlīdzekļa ID ir 0. Pārbaudītajos 26972, 19116 un 21742 burvestību datos nav izsaukšanas efekta ar šiem četriem aktieriem. Burbuļa nosaukums ir meklēšanas pavediens. Lai noteiktu lidojuma aktieri, vajadzīga piesaiste violetajam vizuālajam efektam vai pārvietošanās datiem.

Reforged atsaucē ir 1200 ms aizkave, teleportācijas vizuālais efekts un tūlītēja pozīcijas maiņa uz klāju. Vietējais pārbaudītais 69 kadru 26972 pakešu fragments neaptver šo sarunu, kustību vai ierašanos. Abu lidojumu atjaunošanai vajag attiecīgo pārcelšanās pakešu ierakstu vai maršruta un dalībnieka sasaisti ar oriģinālo ainu vai servera datiem. Šajā izpētē pārbaudīti dati un video. Darba servera būve un datubāze netika mainītas.

26972 `TaxiPath`, `TaxiPathNode` un `SpellEffect` datu SHA-256 ir attiecīgi `9ff4bb57661020abd6566e2db75e071a124bad4937f49178298c9f5b231d9e3b`, `1c03eb540d9472f076cb5043a5dbf84cbf05d46add56725b0d45beed917a0425` un `dfcb7076421e3b99fb23e769acddb9215d051069fe5e7488fc33b67770c194db`.

## Burbuļa vizuālie dati

26972 burvestību attēlojumi izsekoti no `SpellXSpellVisual` caur `SpellVisualEvent` un `SpellVisualKitModelAttach` līdz `SpellVisualEffectName.ModelFileDataID`. Modeļu nosaukumi salīdzināti ar klienta failu sarakstu. Trīs atrastie piemēri parāda, kāpēc vizuālais modelis vien neidentificē lidojuma burvestību.

| Burvestība | Klienta modelis | Spēles efekts |
|---|---|---|
| 172702 *Bubble* | Attēlojums 43221, komplekts 49631, `spells/bubble_spell.m2` | Vienīgais efekts 245515 ir kosmētiska aura. Tās krāsa un izmērs lidojumā jāsalīdzina klientā. |
| 168831 *Bubbly* | Attēlojums 41941, tas pats `spells/bubble_spell.m2` | Aura 239127 piešķir skolas imunitāti. |
| 170665 *Barrier* | Attēlojums 42536, komplekts 48617, `spells/arcaneforceshield_purple.m2` | Periodiski izsauc 170664 un izveido laukuma sprūdu 3055. Violetais modelis ir kandidāts atsevišķam attēlojumam. |

26972 `SpellEffect` sasaista Shattrath *Time Stop* 167264 ar notikumu 41623. Šī ir pārbaudāma saite ar scenārija notikumu. Pārbaudītajos efektos tāda saite ar iekāpšanu vai ierašanos uz otra kuģa netika atrasta. Šo modeļu pārbaude precizē attēlojuma iespējas, savukārt abu lidojumu kustības un ierašanās posmiem joprojām vajadzīgs atbilstošs maršruts. Šajā solī pārbaudīti dati. Klienta izspēle un izmaiņas darba serverī netika veiktas.

## Kuģu ģeometrija un lidojuma attēlojums

Papildu klusinātajos kadros pirmais burbulis ir redzams pie piestātnes ap 3:54, pie kuģa virsbūves vēl ap 4:09, un ap 4:14 spēlētājs ir uz klāja. Otro burbuli rāda uz ārējā klāja ap 4:51, lidojumā gar kuģa malu ap 4:56, un ap 5:01 spēlētājs ir uz flagmaņa. Spēlētāja portrets lidojuma laikā rāda violetu lodi. Šie pārbaudītie kadri sašaurina ierašanās laiku. Precīzu starta kadru, kontroles atdošanas brīdi un skaņu tie neapstiprina. [Pirmā nolaišanās](https://www.youtube.com/watch?v=kM7jsK2K6NM&t=249s) · [Otrā pārcelšanās](https://www.youtube.com/watch?v=kM7jsK2K6NM&t=291s)

7.3.5 `VMapManager2` ielādēja visus 22 kartes 1207 statiskās kolīzijas failus. Vertikālā kontroles zonde trāpīja ārējā kuģa klājam augstumā 19,052. Flagmanim izmērīts 18,066. Taisnais ceļš no piestātnes uz ārējo kuģi ietriecas modelī pie `3641,8, 3031,0`. Taisnais ceļš no ārējā kuģa trāpa zemā šķērslī pie `3888,8, 2958,9`. Pirmie pieci 4202 ceļa posmi izturēja sešus statiskās kolīzijas starus katrā posmā. Pēdējais posms trāpa klājam pie `3907,6, 2868,3, 19,218`, un pēdējais 4202 punkts atrodas zem tur izmērītās 19,515 virsmas. Arī pievienots taisns savienojums no tā punkta līdz pārbaudītajai ierašanās vietai trāpa klājam. No tā izriet pārbaudāma prasība abām nolaišanām saglabāt atstarpi līdz klājam līdz pēdējam posmam.

26972 `Temporal Displacement` 167541 un 167582 ilgst 30 sekundes. Abām ir lidošanas, transformācijas un darbību ierobežošanas auras, kā arī `inv_arcane_orb` ikona. Tās izmanto vizuālo ierakstu 41563 un pārveido spēlētāja modeli par 83693 neredzamo *Temporal Anomaly*. Vēlākie 178802 un 178803 piespiedu metieni atsaucas uz šīm divām burvestībām. Darba datos un pārbaudītajos WoD aktieru izvietojumos trūkst saites no Khadgara sarunas uz šo pāri. Tas ir spēcīgāks lidojuma kandidāts par 172702 vienkāršo auru. Vēl jāpārbauda, vai 41563 rada ierakstā redzamo violeto formu, un jānoskaidro, kurš variants pieder katram lidojumam. Blizzard 2015. gada 16. jūlija piezīme attiecina caurlidošanu reljefam uz brīdi pēc kvesta pabeigšanas. 2015. gada izspēles aprakstā pēc filmas seko klikšķis uz Talador portāla un atlīdzība pie Yrel. Abu klāju lidojumus pirms uzvaras pamato ieraksts un tālaika gājiena apraksts. [Burvestības atsauce](https://www.wowhead.com/spell=167541/temporal-displacement) · [Blizzard labojuma pieraksts](https://www.bluetracker.gg/wow/topic/us-en/19820045-patch-62-hotfixes-july-13-july-16/) · [2015. gada gājiens](https://www.wowhead.com/quest=34963/khadgars-plan)

Statiskās ģeometrijas zonde beidzās ar kodu 0 un tukšu `stderr`. Pēc tās nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Zonde nepārbaudīja klienta lidojuma kustību, reljefa augstumu ārpus VMap modeļiem vai dinamiskus objektus. Darba instance vēl lieto esošās pārcelšanās.

## Pārbaudītā lidojuma būve

Abiem lidojumiem starppunkti rekonstruēti pēc ierakstā redzamās pieejas. Seši statiskās kolīzijas stari katrā no 15 posmiem izturēja pārbaudi 1207 kartē. Khadgars izmanto 167541 ceļā no piestātnes uz ārējo kuģi un 167582 no ārējā kuģa uz flagmani. Abu auru piesaiste konkrētajam lidojumam ir rekonstrukcija, balstīta burvestību datos un vēsturiskajos kadros. Saglabāti pārbaudītie klāju galapunkti. Servera splains aizved tēlu līdz klājam, un ieskaite tiek piešķirta pēc viņa paša ierašanās apstiprinājuma. Izlogošanās un atcelšanas apstrāde atbrīvo šī lidojuma vadību un auru.

Privātā instancē abu frakciju solo tēli un abu frakciju divu spēlētāju grupas izmantoja īstās Khadgara sarunas, izlidoja 18 797 ms un 10 257 ms maršrutus, un katrs saņēma savu atlīdzību. Zonde pārbaudīja fizisku pozīcijas maiņu lidojuma vidū, priekšlaicīgu kustības un ierašanās paziņojumu, sveša tēla ierašanās apstiprinājumu un vadības atdošanu pēc faktiskās ierašanās. Iepriekšējās būves pretpārbaude pie pirmās pārcelšanas saņēma tūlītēju teleportu un beidzās ar paredzēto koda 1 rezultātu. Abas kandidāta zondes un privātā MariaDB beidza darbu ar kodu 0. Nebija jaunu avāriju vai papildinājumu `DBErrors.log`.

Apvienotajā gala saitē ir jaunie `zone_talador.obj` un `MovementHandler.obj`, kā arī Boost un Dreadblades labojumi. Kanoniskās EXE būves SHA-256 ir `6CE8D635926D11023C842C3043B640788CA600B4D2822C6691AA341D457D9326`. Joprojām vajadzīgs pārbaudīt klientā burbuļa izskatu, skaņu, kameru, atvienošanos lidojuma gaitā un atkārtotu pārcelšanos.

Zonžu faili ar pārbaudītām kontrolsummām saglabāti `build-extractors/bin/Release/fixed/2026-12-15-shattrath-ship-flight/`. Saraksta SHA-256 ir `5D52DDCFA3B077F69C9D3587D50BBC0A50D29D62EC211ACE601E056C7097C8F0`. Dzēsti četri aizstāti starpfaili, kopā 776 994 690 baiti. Dzēsto failu saraksta SHA-256 ir `58D2CA06A5CF6E0D9FE1D5D3C3A493A19B5CCFD3C2AE9272495C7B09E3DFBCF8`.

## Pārtrauktie lidojumi un darba palaišana

Abu frakciju divu spēlētāju grupas zondē izlogošanās āķis lidojumā atgrieza tēlu pie Khadgara pirms saglabāšanas. Otra spēlētāja īstā kvesta atmešanas pakete noņēma lidojumu un ieskaiti. Zonde nākamajam mēģinājumam no jauna piešķīra sākotnēji pieņemto kvestu un izmantoja parasto Khadgara sarunu. Flagmanim bez klāja apstiprinājuma pēc astoņām sekundēm pārbaudīta atgriešanās pie Khadgara un veiksmīgs atkārtots lidojums. Abi dalībnieki pēc tam pabeidza scenāriju un saņēma pa vienai atlīdzībai. Tie ir servera āķu un pakešu testi. Pilna klienta atvienošanās un savienošanās vēl jāpārbauda.

Ar apturētiem lietotāja procesiem izvietoti pārbaudītie EXE un MAP faili. Abas darba programmas sasniedza gatavību un tika korekti izslēgtas ar kodu 0. Pēc palaišanas un pārtraukumu zondes nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai papildinājumu `DBErrors.log`. Privātā datubāze beidza darbu ar kodu 0. Diagnostikas arhīva `build-extractors/bin/Release/fixed/2026-12-15-shattrath-flight-deployment/` manifesta SHA-256 ir `6C8B7D44FC61035010FEC798217F380F51AB822AAEB74D6C4BFD38AB661C8DD8`. Noņemti desmit aizstāti testa faili, kopā 824 871 950 baiti. Dzēsto failu saraksta SHA-256 ir `231BD653E32C1B3537C4532807D528ED907A9B9882D882F60B087C90CC748EF5`.

## Pacelšanās no piestātnes malas

Sākotnējā statiskās sadursmes zondē daži taisni pacelšanās ceļi no piestātnes malas šķērsoja modeli. Lai noskaidrotu, vai spēlētājs šajās vietās var sākt pārcelšanos, instances zonde izmantoja esošo Khadgara radījumu, spēles zemes augstumu, sarunas attālumu un parasto redzamības pārbaudi. Katrā frakcijā no 563 pārbaudītām pozīcijām 441 redzēja Khadgaru. Visās 116 pozīcijās, kur pirmais lidojuma posms no pēdu zonas bija aizšķērsots, Khadgars atradās aiz šķēršļa. Zonde no vienas šādas pozīcijas nosūtīja arī parasto sarunas pakotni. Lidojuma izvēle neparādījās, un lidojuma aura netika piešķirta. Spēlētājs no piestātnes kontrolpunkta pēc tam izmantoja parasto sarunu. Šī ir izlases pārbaude ar pusjarda soli servera ģeometrijā. Klientā vēl jāapstiprina burbulis un kameras kustība.

Solo gājienā abas frakcijas sasniedza atlīdzību no ieejas pie Sha’tar arkas. Grupas regresijā abi lidojumi, filma un Talador portāls aizveda katru dalībnieku līdz vienai savas frakcijas atlīdzībai. Pirmajā zondes palaidienā privātajām tabulām trūka piecu B’randt burvestību sasaistes rindu. Ar pilno pārbaudīto B’randt datu kopu solo un grupas palaidienos nebija jaunu servera brīdinājumu, kļūdu, avāriju vai papildinājumu `DBErrors.log`. Privātā MariaDB beidza darbu ar kodu 0. Testa priekšmetu un atlīdzību atlikums ir 0.

49 diagnostikas faili saglabāti `build-extractors/bin/Release/fixed/2026-12-15-shattrath-departure-geometry/`. Manifesta SHA-256 ir `A0FA4DA3B606A5691288BF89F0C2518CC45FA5A0D6067A38FD78D50A1885E6F4`. Četri atjaunojami zondes faili ar 194 692 794 baitiem noņemti. Dzēšanas manifesta SHA-256 ir `92A235BC4CCC5540F36A29A9E56A8A47C837DB912BD97DAFA11FF5C5C67A7CC3`.
## Jauns mēģinājums pēc instances slēgšanas

Abās frakcijās pārbaudes tēls pieņēma kvestu pie Khadgara un iekļuva instancē pa Sha’tar arku. Katrā sākotnējā mēģinājumā spēlētājs pie stūres aizbrauca līdz ostai pa 26972 navigācijas ceļu. Serveris saņēma 487 kustības atjauninājumus un īsto nolaišanās apstiprinājumu. Solo pārbaudē spēlētājs atmeta kvestu ar parasto klienta pakotni un pārcēlās uz āra Taladoru. Grupā serveris saglabāja instanci, kad atiestatīšanu pieprasīja grupas biedrs ārpus tās vai vadītājs, kamēr instance bija aizņemta. Pēc iziešanas vadītāja parastā atiestatīšanas pakotne atbrīvoja grupas piesaisti.

Pārbaude palaida instances kartes parasto atjauninājumu ar pietiekamu pagājušo laiku tukšas kartes slēgšanai. Serveris izņēma gan veco karti, gan scenārija ierakstu. Solo tēls no jauna pieņēma kvestu pie Khadgara, un grupas vadītājs saglabāja aktīvo kvestu. Abi gājieni atkal izmantoja Sha’tar arku un sāka jaunu instanci *Preparations* posmā. Pēc jaunā mēģinājuma abi solo tēli un katras frakcijas divi grupas dalībnieki pabeidza scenāriju, izmantoja izejas portālu un saņēma pa vienai atlīdzībai. WoD spēlētāju ziņojums apraksta kvesta atmešanu un iziešanu kā atkārtošanas ceļu. Servera zonde pārbauda šo secību un grupas atiestatīšanas apstrādi. Spēlētāja redzamie brīdinājumi, klienta pārsūtīšanas skats un filmu atskaņošana vēl jāpārbauda. [Alliance kvesta gaita un tālaika ziņojumi](https://www.wowhead.com/quest%3D34099/the-battle-for-shattrath)

Pārbaudes kods ir `tools/tests/DraenorShattrathRestart.inc`. Vietējais pārbaudes vadītājs izsauc `CheckShattrathRestart` pēc pirmās `EnterThroughTalador` pārejas un pilno gājienu turpina ar tās atgriezto instanci. Gan abas galīgās zondes, gan izolētā MariaDB beidzās ar kodu 0. Nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai papildinājumu `DBErrors.log`. Pēc tīrīšanas privātajā testa apgabalā nepalika testa priekšmeti vai atlīdzības. Pirmā palaidiena saite izmantoja iepriekšējās zondes objektu, un tā rezultāts izmantots tikai kā esošā gājiena kontrole.

53 diagnostikas faili saglabāti `build-extractors/bin/Release/fixed/2026-12-15-shattrath-instance-restart/`. Manifesta SHA-256 ir `58257E9B9BC49DD3713E92F33608D7FF9A5944378A6FFCB41B54645B510BC3D6`. Noņemti četri atjaunojami zondes faili ar 195 208 656 baitiem. Dzēšanas manifesta SHA-256 ir `2CCA367B4F7955BC5B8F80AAA0DF5FB1B5BD3622E93E0843C3015CDC639F2C47`. Šīs kārtas izmaiņas attiecas uz pārbaudes kodu.
