# Find Fanny pārbaude

**Find Fanny** (28378) ir salabots un uzlikts darba serverī. Kopā ar **The Lord Reclaimer** un **For Family** pabeigti trīs no iepriekšējiem 99 atvērtajiem gadījumiem. Atvērti paliek **96**. [Ruins of Korja audits](ruins-of-korja-2026-12-17.md)

| Iepriekšējā kārta | Vēl atvērti |
| --- | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 62 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 32 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 |

## Labojums un pārbaudes

Vecajos datos Colin piedāvāja kvestu pirms tā priekšnoteikuma, un alas galā nebija Fanny. Novietota Fanny `48499`, kuras tuvumā sākas spēlētājam privāta saruna starp Fanny un Keegan `48500`. Izmantoti esošie 7.3.5 dialogi `48736–48741`. Ieskaiti `48489` dod pēc Fanny faktiskās kustības pa alas eju. Ainas novietojums un iešanas posms rekonstruēti pēc kvesta kartes marķiera, vietējās kartes grīdas un redzamības, kā arī rakstiskā apraksta. [Kvesta aina](https://warcraft.wiki.gg/wiki/Find_Fanny) · [Vēsturiskā aktora pārbaude](https://github.com/WoWManiaUK/Blackwing-Lair/issues/291)

Ar spēles servera kvesta un kustības apstrādi pārbaudīta sākotnējā pieņemšana, abu spēlētāju privātās ainas, atmešana un atkārtota pieņemšana, aiziešana no alas un atgriešanās. Nepareizās frakcijas tēls ainu nevarēja sākt. Katrs no abiem grupas biedriem ieskaiti saņēma no savas sastapšanās. Colin pieņēma pabeigto kvestu, un `28407` parādījās pēc abiem priekšnoteikumiem. Faktiskā izspēle spēles klientā un nākamā kvesta nodošana Kirthaven vēl jāpārbauda. [NativeFindFanny.cpp](../../tools/tests/NativeFindFanny.cpp)

## Darba serveris un diagnostika

Darba servera būvējuma SHA-256 ir `29ECBE1AB39791C6442EA7269910D2AED036088A6E28B367F7EDA27B8CDB760B`. Pārbaudīti gala sasaistes ievades faili, abu Ruins of Korja un Glopgut reģistrāciju klātbūtne, kopija, alas aktors un trīs nosacījumi. Migrācijas `2026_12_17_12_ruins_of_korja.sql` un `2026_12_17_13_find_fanny.sql` ir `RELEASED`.

Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Izolētā MariaDB pabeidza darbu ar kodu 0. Aktīvā `Crashes` mape bija tukša. Iepriekšējais jauktais `DBErrors.log` saglabāts ar 15 659 baitiem. Agrīnā sākotnējā pārbaude konstatēja, ka izolētajā nosacījumu tabulā bez migrācijas nebija neviena ieraksta. Atkārtotā pārbaude apstiprināja tīru sākotnējā defekta reprodukciju.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-97/diagnostics` saglabāti 157 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `152E81A9CE8F400A40F4396133CA3C23941BDAB3322FCDAA6DC525B2C6085628`. Dzēsti 10 aizstāti būvējuma faili, atbrīvojot 503 411 032 baitus. Dzēsto failu manifesta SHA-256 ir `E7AA23BD7F6DAFF8CF3645FACA77B60D34676CAEA12CF555853E71E4DDAF4D31`. Saglabāti gala sasaistei vajadzīgie objektu faili, regresijas avots un iepriekšējā servera izpildfaila atjaunošanas kopija.

## Atvērts 26827 Rallying the Earthen Ring

Atrastas vecās abām telpām paredzētās izvēlnes `11872` un `11873`, izvēle `44674`, atbildes `44675–44682` un vairāku dokumentēto šamaņu darba ieraksti. Nevienam darba aktoram nav piesaistīta kāda no abām izvēlnēm. Spēlētāju apraksti apliecina, ka šamanis pēc promiešanas var atgriezties un to var uzrunāt vēlreiz. Darba datos vairākiem šamaņiem ir atšķirīgas lomas un vienādas vārdformas. Vēl jāapstiprina konkrētie šamaņu novietojumi, izvēlnes piesaiste un atgriešanās laiks abās Tempļa telpās. [Kvesta secība](https://warcraft.wiki.gg/wiki/Rallying_the_Earthen_Ring) · [Abu telpu apraksts](https://www.wowhead.com/ptr/quest=26827/rallying-the-earthen-ring)
