# Auchindoun Dungeon Finder pabeigšana

Darba tabulā `instance_encounters` trūka visu četru Auchindoun bosu. Kvestu parastā slepkavības ieskaite pēc Teron’gor nāves darbojās, bet Dungeon Finder nevarēja reģistrēt uzvarētās cīņas vai pabeigt grupai piešķirto instanci. Būves 26972 `DungeonEncounter` dati sasaista Azzakel 75927 ar 1678, Soulbinder Nyami 76177 ar 1685, Vigilant Kaathar 75839 ar 1686 un Teron’gor 77734 ar 1714.

Migrācija pievieno četrus parastās bosa nāves ierakstus esošajai kartei 1182. Pabeigšana seko grupai piešķirtajai 820. vai 845. instancei un četriem faktiskās uzvaras ierakstiem. Abi vietējie TDB arhīvi apstiprina aktieru identitāti. Burtiskās piesaistes atjaunotas no Legion klienta datiem un darba bosu skriptiem.

Sākotnējā zonde reproducēja četru nāvju iznākumu ar nulles encounter masku. Labotā zonde divreiz piemēroja migrāciju privātajā tabulā, nogalināja četrus īstos bosu veidņu aktierus un pārbaudīja masku pēc katra soļa. Normal režīms piešķīra standarta Dungeon Finder atlīdzību. Heroic režīmā abas frakcijas saņēma standarta atlīdzību un *Numismatics* monētas, tostarp pēc peta pēdējā sitiena. Nyami un Azzakel tika izsaukti pie esošajiem instances kontrolpunktiem. Pilnas lidojumu ķēdes iepriekšējās servera pārbaudes saglabātas atsevišķi. [Soul Transport audits](auchindoun-soul-transport-2026-12-09.md)

Pirmajā izolētajā zondē trūka lappušu un sasniegumu tabulu ielādes, kas izraisīja divus lappušu kļūdu ierakstus un procesa pārtraukumu pie bosa sasnieguma. Pēc servera parastās ielādes pievienošanas sākotnējā un labotā r2 zonde beidzās bez jaunām servera kļūdām, brīdinājumiem vai avāriju failiem. Saglabāti astoņi privātās MariaDB sesijas pārtrauktie savienojumi no pirmās zondes. Privātais process korekti izslēdzās, testa datu atlikums bija 0.

Kanoniskajā pasaules datubāzē `2026_12_19_12_auchindoun_instance_encounters.sql` ir `RELEASED` ar SHA1 `46C2B382D2F41F58CF1DB65B095608DD328D62A6`. Pārbaudīti visi četri faktiskie ieraksti. Kanoniskais process sasniedza gatavību un izslēdzās ar statusu 0 bez jaunām avārijām, brīdinājumiem vai `DBErrors.log` ierakstiem.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-18-auchindoun-finder` ir 78 datnes ar manifesta SHA256 `DC669B79B838D52E64B4CF6437F666204D118B0FC3F0F36E88D943E4C77ED72A`. Noņemti četri pagaidu būves faili ar 202 477 304 baitiem. Klientā vēl jāpārbauda pilna Dungeon Finder gaita. Pirms labojuma sāktas instances ar jau uzvarētiem bosiem bez veciem encounter ierakstiem nav pārbaudītas.
