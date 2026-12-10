# Razing Hel 41925

## Rotācijas avots

2017. gada 14. aprīļa arhīva `2017_04_14_00_world_world_quest.sql` tabulā `world_quest_update` atrasta rinda `(41925,86400,11447,1,22594)`. Arhīva faila SHA-256 ir `C626014370D83E951613F5E0CF6B4BB7F78C6111D4EE9F57F20EC2A1D96E164F`. Vēlākajā LegionCore kopijā šīs rindas trūka.

26972 `QuestV2CliTask` kvesta 41925 izteiksme 19093 pārbauda pasaules stāvokli `11447 = 1`. Vietējais apgabalu grupas 4282 ieraksts nosaka Helheim apgabalus 7588, 7629 un 7630. 7.3.5 kartes marķierim paliek divas atsauces, viena Helheim kartē un otra Stormheim pie pieejas portālam. Kvesta sākšanu nosaka Helheim apgabalu grupa. 110. līmeņa piekļuve saglabā 39338 nosacījumu ar *Uniting the Isles* un pārbaudi, vai žurnālā vēl ir bonusa uzdevums *Raze Hel*. [Vēsturiskais Helheim maršruts](https://www.wowhead.com/quest%3D41925/razing-hel)

Migrācija atgriež 24 stundu rindu, ja 41925 rotācija trūkst. Pasaules kvesta atlīdzību turpina izvēlēties esošā Stormheim atlīdzību tabula. [Vēsturiskie atlīdzību varianti](https://beta.wowdb.com/quests/41925-razing-hel)

## Pārbaudes līdz atlīdzībai

Pirmslabojuma salīdzinājumā sākotnējais rotācijas mehānisms 41925 nevarēja izveidot. Pēc migrācijas ielādes divreiz tas izveidoja vienu 24 stundu rotāciju, publicēja 11447 un pievienoja kvestu visos trijos Helheim apgabalos. Tēls saņēma piedāvājumu Helheim pēc *Uniting the Isles* un 110. līmenī. Pārbaudīts atteikums pirms priekšnoteikuma, 109. līmenī, pie Stormheim ārējā marķiera un ar aktīvu bonusa uzdevumu *Raze Hel*.

Abām frakcijām tika izmantoti trīs sākotnējie gūstekņi ar *Free Soul* un septiņas Kvaldir Spoils kastes. Desmit darbības piepildīja joslu un piešķīra servera izvēlēto rotācijas atlīdzību tieši vienu reizi. Gala mēģinājumos pārbaudīti artefakta spēka priekšmeti un bruņas. Atkārtota ierašanās un pabeigšanas mēģinājums atlīdzību neatkārtoja. Rotācijas noņemšana dzēsa piedāvājumu un atgrieza 11447 nulles stāvoklī. [Servera zonde](../../tools/tests/NativeHelheimFreeSoul.cpp)

Klienta kartes signāls un pilna klienta izspēle vēl jāapstiprina. [Būru un gūstekņu sasaistes pārbaude](helheim-free-soul-2026-12-10.md)

## Izvietošana un diagnostika

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `68A90ACFC5E3337121E3D34C385CD774857C3A77`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem. `worldserver.exe` SHA-256 ir `89A530B435D5C188BFF3B97EAD8476BB3FE03E1ACBD984B17F81AD13F5B4CADF`. Izolētā MariaDB noslēdzās ar kodu 0 pēc divu sintētisko tēlu testa priekšmetu un ieskaišu tīrīšanas.

Arhīvā `fixed/2026-12-10-razing-hel-rotation/` saglabātas 159 diagnostikas kopijas. Pirmajā zondes mēģinājumā izolētajiem datiem trūka iepriekšējās Kvaldir Spoils migrācijas, un priekšmetu pārbaudē zonde nebija ielādējusi nejaušo piemaksu tabulas vai noņēmusi testa priekšmetus pirms tēla iznīcināšanas. Pēc šo zondes kļūdu novēršanas trīs pilni mēģinājumi pabeidzās bez jaunas diagnostikas. Arhīva manifesta SHA-256 ir `BF9130577E9D293F5E27EAD712096EAF8EC1274E53F5C0E9E266FCC49AB542BE`. Dzēsti četri pagaidu būves faili, atbrīvojot 192 529 858 baitus. Dzēšanas manifesta SHA-256 ir `1F1E0FC7518BBDACA68C67B81C824E4A89F08D341EB0C30442BF5F5B1CA4D39E`.
