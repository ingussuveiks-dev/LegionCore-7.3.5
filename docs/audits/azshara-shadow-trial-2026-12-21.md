# The Trial of Shadow un Glutton for Shadowy Punishment

Darba datos *Touch to Begin* 201597 bija kvesta devēja tipa objekts bez dzimtās vajāšanas burvestības. Visai 31 Shadow Rune 195661 vietai trūka rūnas burvestības. Apkārt izvietotie palīgaktieri aizvietoja rūnas darbību, un Weeping Soul vecā SmartAI saite piešķīra 36345 ieskaiti līdz 200 jardu attālumā. Vietējie TrinityCore 735 un 1210 arhīvi norāda burvestību `69872` starta kristālam un `68242` rūnai. Abos arhīvos kvesta 24479 mērķim ir viena 36345 ieskaite par pārbaudījuma pabeigšanu.

Kristāls sāk personisku mēģinājumu. Burvestības `69863`, `69881` un `68233` nodrošina periodisko vajāšanu, lidojošo izsaukumu un Weeping Soul parādīšanos. Deviņas parādīšanās vietas atgūtas no vietējā agrākā `3633700` saraksta. Izmantota secīga rotācija pa šīm vietām un 26972 datos atrodamais četru sekunžu intervāls. Dvēsele seko savam izsaucējam un rūna ar `68242` uzņem tikai šī mēģinājuma dvēseli. Parasta spēlētāja, mājdzīvnieka vai aizbildņa izraisīta nāve rūnas ieskaiti nedod.

Par īstu rūnas trāpījumu īpašnieks saņem vienu `69862` Shadow Bait steku. Dvēseles saskare ārpus rūnas noņem vienu steku un pārtrauc nepabeigto sasnieguma 5547 sēriju. Sasniedzot 20 stekus ar pieņemtu kvestu, dzimtā pabeigšanas burvestība `68651` dod vienu 36345 ieskaiti. Sasniegumam vajadzīgi 20 secīgi tīri trāpījumi, un tas ir pieejams abām frakcijām. Pēc atkārtotas pieslēgšanās vecs daļēji ieskaitīts nepabeigts kvests jāsāk no jauna. Pabeigta kvesta nodošana paliek pie oriģinālā Xylem 36337.

## Servera pārbaudes

- Sākotnējā zonde reproducēja trūkstošo vajāšanu un tukšo rūnas burvestības ierakstu. Izolētajā zondē pārbaudīts kristāla klikšķis, periodiskais izsaukums, reāla dvēseles kustība pāri izvietotai rūnai, divu vienlaicīgu dalībnieku redzamība un ieskaites izolācija. Pārbaudīta saskare, atkārtota rūnas apstrāde, parastās nāves, zonas pamešana, kvesta atmešana un atkārtota pieņemšana, kā arī nepabeigta un pabeigta ieraksta atkārtota ielāde.
- Izvietoto datu zonde abiem spēlētājiem sasniedza 20 tīros trāpījumus un ieguva abus sasniegumus. Horde spēlētājs nodeva kvestu Xylem un saņēma atlīdzību. Ar to pašu sasaistes objektu atkārtoti izgāja arī Frost zonde. [Shadow servera zonde](../../tools/tests/NativeAzsharaShadowTrial.cpp)
- Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0. `worldserver.exe` SHA-256 ir `3D2F78DC17042715E731481EE240C377804E40BEC759F8D67A8509FF60AEFD47`. Migrācija `99n` ir `RELEASED` ar SHA-1 `C32D98C0424F9A98B956D272CD5F83D36D833CCE`. Izvietotajās pārbaudēs netika konstatētas jaunas avārijas, brīdinājumi, kļūdas vai `DBErrors.log` rindas.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-21-azshara-shadow` pārbaudītas 256 datņu kontrolsummas. Manifesta SHA-256 ir `945FF1533E28A753370ABB01AAB5F64624A7295856135587E2BB1778C3FBA081`. Pēc pārbaudes dzēsti desmit aizstāti būves faili ar 495 857 929 baitiem. Paturētas kopijas pirms Frost un Shadow labojumiem.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda kristāla lietošana, dvēseļu attēlojums un vajāšanas temps, rūnas un kontakta efekti, sērijas paziņojumi un pilna nodošana Xylem. Servera zonde pārbaudīja vienu īstu pārvietošanos līdz rūnai, savukārt atkārtoto 20 trāpījumu pārbaudēs dvēseles novietoja uz rūnas, lai pārbaudītu ieskaiti, neieskaiti un atkārtošanu determinēti.
