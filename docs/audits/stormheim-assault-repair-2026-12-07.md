# Stormheimas iebrukuma kvestu atjaunošana

Abiem uzdevumiem pievienota sešu stundu rotācija ar 26972 stāvokļiem. `Assault on Stormheim` 45839 tagad tiek pievienots, ieejot Stormheimas zonā aktīva iebrukuma laikā. Iepriekš galvenā uzdevuma apgabals bija tukšs un serveris to sasaistīja tikai ar vēlākā posma aktiera apgabalu 7857. Atlīdzības burvestības 233145 un 233142 joprojām izmanto savu vietējo 121407 ieskaiti.

## Souls of the Vrykul

Lord Kormag 117673 ir novietots pie saglabātā 7.3.5 kvesta punkta `(4235, 1360)`. Viņa vairogs ir piesaistīts diviem konkrētiem Soul Focus aktieriem. Abi izmanto 232645 Soul Beam. Veiksmīga 234177 darbība salauž izvēlēto fokusu. Pēc otrā atvienošanas boss nolaižas ar servera kustības spline un kļūst ievainojams pēc ierašanās pie zemes. Jaunā rotācijā vairogs un fokusu stāvoklis sākas no jauna. Atsevišķajam 117673 scenārija aktierim paliek tā parastā AI atlase.

Piecām iekārtu burvestībām saglabāta personīgā astoņu punktu ieskaite un Soul Focus saglabāta vietējā tuvējās grupas ieskaites kārtība. Abas darbības dod ieskaiti tikai pēc veiksmīga trāpījuma attiecīgajam aktierim. Bosa nāvi un pilnu progresa joslu var sasniegt jebkurā secībā. [2017. gada Storm’s Reach ieraksts](https://www.youtube.com/watch?v=sBDiKs_-21U)

## An Invasion of... Murlocs?

233080 `Burn It Up!` saglabā tieši izvēlēto Tainted Cod vai Fel Blood Cauldron GUID cauri vietējai tuvējā mērķa atlasei. Izvietotā zivs un centrālais katls katrs dod astoņus punktus. Saglabāti atsevišķie bezsvara katlu un izsauktās zivs mērķi. Atkārtots klikšķis uz jau izmantota aktiera ieskaiti nedod.

Murgulis tiek izsaukts ar vietējo 233047 un seko savam saimniekam. Pilna josla atver Zemorath fāzi konkrētajam spēlētājam un palaiž vietējo 233125 sarunu un ainas efektus. Boss ir kopīgs spēlētājiem, kuru josla ir pilna. Faktiskā saistītā Zemorath nāve joprojām nepieciešama atlīdzībai. Grupas ieskaitē katram saņēmējam atsevišķi pārbauda fāzi un pilnu joslu. [2017. gada Morheim ieraksts](https://www.youtube.com/watch?v=BeWkpt5iAhU)

## Atjaunoto datu robežas

68 aktieru vietas ir rekonstruētas Storm’s Reach, Morheim un Bilgefin Shore no saglabātajiem kvesta poligoniem un 26972 augstuma režģiem. Kormag pacelšanas augstums un tuvāko fokusu stāvvietas ir rekonstruētas pēc video redzamās secības. Zemorath novietojumu nosaka vecais bosa poligons, spēlētāja koordinātu pieraksts un sauszemes augstums. Servera fāzēm izmantoti trīs 26972 kataloga ID, kuriem darba datos nebija piesaistītu izvietojumu. Klienta renderēšana, Murgulis izskats, ainas skaņa un pilna maršruta izspēle spēlē paliek atsevišķa pārbaude. [Sākotnējo datu audits](stormheim-assault-actors-2026-12-07.md)

## Servera pārbaudes un izvietošana

`NativeStormheimAssaults.cpp` pārbaudīja 12 norises līdz faktiskajai pasaules kvesta atlīdzībai un tieši vienai 45839 ieskaitei. Katram uzdevumam izmantotas abas frakcijas, kā arī spēlētāja, peta un guardiana pēdējais sitiens. Pārbaudīti neatļauta un attāla klikšķa atteikumi, atkārtoti klikšķi, abas Kormag mērķu izpildes secības, abi stari, nolaišanās un Zemorath fāze pie pilnas joslas. Atsevišķi pārbaudīta reāla Zemorath grupas ieskaite ar sagatavotu otra dalībnieka progresa joslu un vienu dalībnieku, kura josla vēl bija tukša. Rotācijas maiņas un beigu pārbaude apstiprināja vecās ieskaites, vairoga stāvokļa, redzamības un atlīdzības pieejamības pārejas.

Abas migrācijas divreiz piemērotas izolētā shēmā. Darba MySQL tās reģistrēja ar statusu `RELEASED` un SHA-1 `4356594135115846D5F6026208BBEE036624E64A` un `A8EF96B6837B26B91702995BBF6CFEC0F10B4E18`. Pārbaudīti 68 izvietojumi, trīs fāzes, septiņi burvestību skripti un Kormag kustības ieraksts. Linkotāja kartē pārbaudīti atjaunotie `Player.obj`, `Spell.obj` un `zone_stormheim.obj` simboli. Izvietotās `worldserver.exe` SHA-256 ir `907F3695FA014586E598B0BEAFFE6D7CDB15F74C7391DF60F9D5DCACB1FEC229`. Darba serveris sasniedza gatavību un noslēdzās ar kodu 0.

Noslēguma scenārijos, atkārtotajā kontrolmēģinājumā un kanoniskajā startā nebija jaunu servera brīdinājumu, kļūdu, `DBErrors.log` rindu vai avāriju ziņojumu. Agrīno izolēto mēģinājumu diagnostika dokumentē testa palīgvides trūkstošās proc un laupījuma tabulu ielādes un ar izmēģinājumu pārtraukumiem saistītos savienojumu brīdinājumus. Ar verificētām kontrolsummām arhivēti 212 diagnostikas faili zem `build-extractors/bin/Release/fixed/2026-12-07-stormheim-dual-assault/`. Manifesta SHA-256 ir `3389668DD777ADAC84B0B5E8580986DB85D3BC813E2F0B107A74A5083C8D488F`. Dzēsti 14 pagaidu būves faili, atbrīvojot 1 757 747 947 baitus. Paturēta iepriekšējās kanoniskās būves atjaunošanas kopija.
