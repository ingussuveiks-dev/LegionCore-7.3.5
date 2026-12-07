# Draenor Garnizona iknedēļas reidu kvesti

Trešā līmeņa Frostwall kartē 1153 atjaunots Saurfang 91195 piedāvājums blakus esošajiem zāles aktieriem. Tā ir atjaunota spēlējama vieta ar 7.3.5 kartes pārbaudītu grīdas augstumu. Sākotnējais precīzais stāvpunkts arhīvos neatradās. Lunarfall kartē 1159 izmantots esošais Muradin 89763 izvietojums. Rokhan 78487 un Bodrick Grey 81492 paliek atlīdzības aktieri. Blizzard apraksta nedēļas reidu piedāvājumus kā trešā līmeņa Garnizona viesu saturu. Hordes 6.x ierakstā dokumentēti Rokhan nodošanas ID. [Blizzard 6.1](https://worldofwarcraft.blizzard.com/en-gb/news/18061638/the-adventure-continues-in-61) · [Blizzard 6.2](https://worldofwarcraft.blizzard.com/en-gb/news/19803855/patch-62-hotfixes-august-26) · [TrinityCore 6.x ieraksts](https://github.com/TrinityCore/TrinityCore/issues/15411)

Vietējā rotācija izvēlas vienu pāri abām frakcijām katrā servera nedēļā. To aprēķina no datubāzē saglabātā nākamā nedēļas atiestatīšanas laika. 12 nedēļu cikla secība ir atjaunota pēc reidu un kvestu saraksta. Blizzard precīzais viesu ierašanās grafiks un izvēles algoritms nav atgūts. Piedāvājumu nosacījumi attiecas uz kvestu pieņemšanu. Iepriekš pieņemtu uzdevumu var pabeigt un nodot arī pēc nākamā pāra aktivizēšanās. Esošās dungeon piedāvājumu rindas paliek pie saviem aktieriem. Tā kā Saurfang tagad ir izvietots, viņš var piedāvāt arī viņam jau piesaistīto Auchindoun dienas kvestu.

| Reids | Horde un Alliance | Ieskaite |
| --- | --- | --- |
| Highmaul | 37756 / 37766 | Brackenspore 78491 |
| Highmaul | 37757 / 37767 | Ko’ragh 79015 |
| Highmaul | 37758 / 37768 | Imperator Mar’gok 77428 |
| Blackrock Foundry | 37762 / 37769 | Heart of the Mountain 76806 |
| Blackrock Foundry | 37763 / 37770 | Kromog 77692 |
| Blackrock Foundry | 37764 / 37771 | Admiral Gar’an 77557 |
| Blackrock Foundry | 37765 / 37772 | Blackhand 77325 |
| Hellfire Citadel | 39221 / 39250 | DungeonEncounter 1787 |
| Hellfire Citadel | 39225 / 39253 | DungeonEncounter 1783 |
| Hellfire Citadel | 39228 / 39256 | DungeonEncounter 1784 |
| Hellfire Citadel | 39231 / 39259 | DungeonEncounter 1795 |
| Hellfire Citadel | 39232 / 39260 | DungeonEncounter 1799 |

Pirmajiem 14 variantiem saglabāta Greater Bounty Spoils lāde 123975. Pārējiem desmit saglabāti katras frakcijas 26972 kritēriju koki un atlīdzība 1000 Apexis Crystal. Servera datu pārbaudē izsekoti pieci `instance_encounters` avoti ar pareizajām bosa veidnēm. Bosa nāves ceļš izmanto jau esošo `Unit::Kill` saņēmēju atlasi, ieskaitot saimnieku un attālumam atbilstošo grupu. Native scenārija regresija izmanto ieskaites ieejas punktus, līdz ar to atsevišķu boss cīņu izspēle, pet un guardian pēdējie sitieni, reidu grupas un klienta logi paliek pārbaudāmi spēlē.

Abām frakcijām pārbaudīti visi 12 rotācijas soļi. Serverī izveidots īsts piedāvājuma aktieris, pieņemšanai lietota standarta kvesta pakete, pārbaudīts pretējās frakcijas atteikums un nesaistīta ieskaites avota ignorēšana. Pēc rotācijas pārbaudīta nodošana, reālā priekšmeta vai valūtas atlīdzība un nedēļas atkārtojuma ierobežojums. Hellfire kokiem darbināti abi vietējie aizkavētie soļi līdz kvesta pabeigšanai. Migrācija piemērota divas reizes izolētā shēmā.

Agrīnajos testa mēģinājumos atklājās izolētās vides ielādes secības kļūdas. Tās novērstas, pirms palaists sekmīgais 24 kvestu tests. Noslēguma testā nebija jaunu servera brīdinājumu, kļūdu, `DBErrors.log` rindu vai avāriju ziņojumu.

Darba MySQL migrāciju reģistrēja ar statusu `RELEASED` un SHA-1 `BF629871B6149A1607E90E9566378D90B8491AA2`. Pārbaudīti visi 24 pieņemšanas nosacījumi un Saurfang izvietojums. Izvietotā `worldserver.exe` SHA-256 ir `51AD99050A237D21D4BCEC008A1080B957B6836206C08C14A9BC841BA2B147EE`. Linkotāja kartē pārbaudīts `OnConditionCheck` simbols no pārbūvētā `garrison_general.obj`. Kanoniskais serveris sasniedza gatavību un noslēdzās ar kodu 0, bez jaunām kļūdām, brīdinājumiem vai avārijām. Saglabāts agrākā jauktā `DBErrors.log` saturs.

Pēc atsevišķa 24 kvestu kontrolmēģinājuma izolētā MariaDB noslēdzās bez brīdinājumiem. Agrākie atvienošanās brīdinājumi atbilst testa procesa pārtraukumiem un ir saglabāti kopā ar testa izdruku. Arhivēti 215 diagnostikas faili ar verificētām kontrolsummām zem `build-extractors/bin/Release/fixed/2026-12-07-draenor-raid-weeklies/`. Manifesta SHA-256 ir `3C984772ECADE22A3EF3689160359B8AB4F99D7FC7F8E14301A4B630B2FA574F`. Dzēsti desmit vairs nevajadzīgi testa un būves faili, atbrīvojot 1 325 787 710 baitus. Paturēta iepriekšējās kanoniskās būves atjaunošanas kopija.
