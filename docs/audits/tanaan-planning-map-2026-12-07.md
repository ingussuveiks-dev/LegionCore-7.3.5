# Tanaan Planning Map ikdienas kvesti

Alliance karte 239902 un Horde karte 241725 ir izvietotas Tanaan kartē 1464. Abu veidņu 26972 burvestībām 179687 un 179903 ir viens uz sevi vērsts `DUMMY` efekts. Darba datos tām trūkst servera skripta, kas atvērtu izvēlni. Nevienam no 14 naftas kvestiem nav atrasts sākšanas ieraksts. Alliance nodošanas aktieris ir 90309, Horde aktieris ir 90481, un visi 14 kvesti prasa 98104. [Plānošanas kartes secība un naftas atlīdzības](https://www.icy-veins.com/wow/tanaan-jungle-daily-quests-guide)

Darba dati saglabā trīs `Battle Plan of Tanaan` izvēlnes. Izvēlnē 192 pieejams Ironhold Harbor vai Fel Forge. Izvēlnē 202 pieejams Temple of Sha’naar vai Throne of Kil’jaeden. Izvēlnē 204 pieejams Zeth’Gol vai Fel Forge. Šie ieraksti saglabā mākslas un atlīdzības laukus, bet atbilžu atlīdzības burvestība ir 0. Laikabiedru ceļveži apstiprina divas izvēles no septiņām pēc *Commander in the Field!* 38446 vai 38001. Iron Front un Kra’nak izvēlnes pārus vēl neizdevās atrast 7.3.5 vai jaunākajā vietējā TrinityCore arhīvā. [Divas izvēles un priekšnosacījumu ķēde](https://www.wowhead.com/guide/quests/completing-6-2-tanaan-assault-dailies-and-bonus-objectives)

## Frakciju kvesti un 26972 avoti

| Apgabals | Alliance nafta | Horde nafta | Alliance apgabala uzdevums | Horde apgabala uzdevums | Alliance / Horde izvēles burvestība |
| --- | ---: | ---: | ---: | ---: | --- |
| Ironhold Harbor | 37891 | 37940 | 37866 | 37865 | 179679 / 179904 |
| Ruins of Kra’nak | 38250 | 38252 | 37938 | 38009 | 181101 / 181117 |
| Temple of Sha’naar | 37968 | 38449 | 37966 | 38020 | 180078 / 182393 |
| Zeth’Gol | 38045 | 38044 | 38043 | 38040 | 180501 / 180499 |
| Iron Front | 38046 | 38047 | 38051 | 38054 | 184106 / 184099 |
| Fel Forge | 38440 | 38441 | 38439 | 37970 | 182339 / 182340 |
| Throne of Kil’jaeden | 38585 | 38586 | 38587 | 38588 | 183200 / 183203 |

Izvēles burvestību efekti 16 reģistrē konkrēto apgabalu un frakcijas kopējo izvēli 37887 vai 37892. Piemēram, 179679 raksta 37886 un 37887. 26972 apgabala uzdevums 37866 pārbauda 37886 vai atkļūdošanas 36666. Esošais efekta 16 atzars bez kvesta žurnāla ieraksta raksta atlasīto `TRACKING` kvestu pastāvīgi atalgotajos kvestos. Ikdienas uzskaiti serveris glabā atsevišķi. Atjaunošanā jāapstiprina izvēles saglabāšana, ielogošanās un atiestate, īpaši Alliance Iron Front 38039, kuram darba datos trūkst `DAILY` karoga.

Nolasīti arī 14 atsevišķi 39441–39454 atkārtojamie bonusa uzdevumi un astoņi 38865–38877 vienreizējie varianti. Astoņpadsmit `PlayerCondition` ierakstu 33454, 33455, 33456, 33459 un 34867–34880 nebija ne izvilktajā 26972 tabulā, ne darba hotfix datos, ne abos vietējos TDB hotfix arhīvos. Pašreizējā nosacījumu pārbaude uzskata trūkstošu ierakstu par izpildītu. Pareizai pieejamībai ir vajadzīga saite starp izvēlēto apgabalu, naftas kvesta atlīdzību un pārējo sešu apgabalu bonusiem. Pēc naftas atlīdzības laikabiedru avoti dokumentē *Pressing the Attack* un vienu rotējošu vākšanas kvestu. *Pressing the Attack* ieskaite jāiegūst citos apgabalos. [Tanaan bonusa uzdevumu un pēckvestu secība](https://www.icy-veins.com/wow/tanaan-jungle-daily-quests-guide)

Tikai lasāmās MySQL pārbaudēs nolasīti izvietojumi, izvēlnes, kvesti un atlīdzības. Divas 26972 kataloga pārbaudes beidzās bez jaunām servera kļūdām, brīdinājumiem vai avārijām. Pārbaudītās diagnostikas kopijas glabājas `build-extractors/bin/Release/fixed/2026-12-07-tanaan-planning-map-research/` ar manifesta SHA-256 `F7E23551DF4BDEF2423F6CC046F8D01D88CCB23EA606F1D34368FA159C481A0F`.

## Atjaunotā norise

Pēc *Commander in the Field!* pabeigšanas savas frakcijas karte rāda divas konkrētās dienas izvēles. Tās izmanto trīs saglabātās izvēlnes un ceturto pāri, kas lokāli apvieno Kra’nak un Iron Front. Dienu secība rekonstruēta, piesaistot četrus pārus servera ikdienas atiestatei. Ceturtajā pārī izmantoti saglabātie kvestu un naftas dati un īsi vietējie izvēles apraksti. Izvēli pieņem tikai pēc mijiedarbības ar īsto karti, pie tās atrodoties un vēl esot spēkā piedāvājumam. Oriģinālās izsekošanas burvestības tagad raksta ikdienas uzskaiti, ieskaitot laboto 38039.

Izvēlētajā apgabalā pabeigta progresa josla dod 98104 tikai atbilstošajam aktīvajam naftas kvestam. Naftu piešķir sākotnējais frakcijas aktieris, pieņemot pabeigto kvestu. Pēc atlīdzības pārējos apgabalos atveras piemērotais bonuss. Četros apgabalos, kur darba datos saglabāti atsevišķi pirmās pabeigšanas uzdevumi, tie aizņem attiecīgā apgabala dienas bonusu. Frakcijas uzdevumu devējs piedāvā *Pressing the Attack* un vienu no sešiem vākšanas uzdevumiem. Izvēlētais naftas apgabals *Pressing the Attack* skaitītājā neietilpst. Ikdienas uzskaite tiek saglabāta kopā ar atlīdzību.

## Servera puses pārbaude

- Vecajā būvē abas kartes pēc ievada kvestu nepiedāvāja, bet abi *Pressing the Attack* varianti bija pieņemami priekšlaicīgi. `-TanaanPlanningMap` pārbaudīja visas astoņas atbildes abām frakcijām, otras frakcijas kartes atteikumu, izvēli bez atvērtas kartes, atkārtotu atbildi, atmešanu un nākamās dienas rotāciju.
- Abas frakcijas pēc īstā Temple of Sha’naar progresa mērķa nāves saņēma ieskaiti un no sākotnējā aktiera tieši 600 naftas. Pēdējais sitiens pārbaudīts gan ar spēlētāju, gan ar mājdzīvnieku. *Pressing the Attack* pārbaudīti Kra’nak un Throne of Kil’jaeden līdz atlīdzībai. *A Little Wetwork* abas frakcijas savāca 15 faktiskus manifestus no 15 līķiem un nodeva tos uzdevumu devējam. Lai atkārtotā pārbaude būtu determinēta, izolētajā testā lietots divkāršs laupījuma biežums.
- Pēc atlīdzībām nolasītas testa datubāzē saglabātās dienas rindas un tās ielādētas ar darba ielogošanās lasītāju. Pārbaudīts, ka pēc pārlādes otru naftas uzdevumu nevar pieņemt un pēc atiestates iepriekšējās dienas atbilde vairs neder. Sekmīgas arī atsevišķās *Pressing the Attack* un *Infrastructure Improvements* regresijas.
- Pirmajā darba palaišanā ielādētājs konstatēja, ka 38039 dienas karogam trūkst `quest_template_addon` atkārtojamības bita. Migrācija 13 atjauno `SpecialFlags=3`, kas sakrīt ar pārējiem izvēles izsekošanas kvestiem. Izolētajā datubāzē migrāciju pāris piemērots divreiz ar vienādu rezultātu un pabeigta atkārtota abu frakciju regresija. Atjaunoti izolētās datubāzes sākotnējie dati, un testa serveris noslēdzās ar kodu 0.
- Darba MySQL abas migrācijas reģistrēja kā `RELEASED`. Migrācijas 12 SHA-1 ir `227BA1027CF4AD6DBD6BD8B6DC08A6FFECB5C9B9`, migrācijas 13 SHA-1 ir `76C2AD0A8EB31A87734DCA8B7B9923E9A9868543`. Gala saišu kartē apstiprināti `Player`, `SpellEffects` un `zone_tanaan_jungle` objektfaili. PE pārbaudītas izvēlnes, pieņemšanas, ieskaites un dienas uzskaites izsaukumu saites. Darba `worldserver.exe` SHA-256 ir `73691606EE5746FACC8FF37C61D69A13C3492DFC41A5DAD17FDD246948AF4DAC`.
- Darba serveris ar PID 29244 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Esošajā jauktajā 6 256 baitu žurnālā saglabāta arī pirmās palaišanas atrisinātā rinda. Faili ar pārbaudītām kontrolsummām glabājas `build-extractors/bin/Release/fixed/2026-12-07-tanaan-planning-map/` ar manifesta SHA-256 `F7AE67C7721DA8D7F4126CBB3969F7A4A4831E14693230141517FE0178FD2548`. Dzēsti 13 pagaidu būves faili, atbrīvojot 1 502 270 419 baitus. Saglabāta iepriekšējā izpildfaila, saišu kartes un abu bibliotēku kopija atcelšanai.

Klientā vēl jāpārbauda izvēlnes izskats, progresa joslas parādīšanās un dabiskā pārvietošanās. Pilns servera kaujas un atlīdzības ceļš pārbaudīts Sha’naar naftas maršrutam. Pārējiem sešiem naftas maršrutiem pārbaudīta izvēle, frakcijas kvests un izsekošanas burvestība.
