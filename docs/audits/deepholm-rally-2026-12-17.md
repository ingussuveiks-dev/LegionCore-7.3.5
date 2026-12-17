# Rallying the Earthen Ring pārbaude

**Rallying the Earthen Ring** (26827) ir salabots un uzlikts darba serverī. Atvērti paliek **95** gadījumi. [Iepriekšējais audits](find-fanny-2026-12-17.md)

| Iepriekšējā kārta | Vēl atvērti |
| --- | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 61 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 32 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 |

Vecajos datos abas frakcijas varēja pieņemt kvestu pie Torunscar, taču abas esošās izvēlnes `11872` un `11873` nebija piesaistītas vervējamiem šamaņiem. Tās piesaistītas astoņiem konkrētiem Tempļa aktoriem. Seši izmanto esošos novietojumus. Windspeaker Lorvarius `43836` un Stormcaller Jalara `44633` ieguva kvestam paredzētas vietas pēc aprakstītajām koordinātām un 7.3.5 kartes grīdas pārbaudes. Jalara vēlākā ainas versija `45038` saglabāja savas auras un atrašanās vietu. [Kvesta secība](https://warcraft.wiki.gg/wiki/Rallying_the_Earthen_Ring) · [Šamaņi un abas telpas](https://www.wowhead.com/quest=26827/rallying-the-earthen-ring) · [Lorvarius](https://www.wowhead.com/npc=43836/windspeaker-lorvarius)

Sākotnējā pārbaude reproducēja trūkstošo dialogu un Lorvarius neesamību. Labojuma pārbaudē abi spēlētāji izgāja servera kvesta un dialoga apstrādi no priekšnoteikuma līdz piecām ieskaitēm, atlīdzībai pie Maruut un `26828` pieņemšanai. Izvēli nevarēja izmantot ar nepareizu izvēlni, citas radības dialogu vai pēc mērķa pabeigšanas. Ja diviem spēlētājiem bija atvērts viens dialogs, tikai pirmais saņēma ieskaiti līdz šamaņa atgriešanās brīdim. Diviem šamaņiem pārbaudīts faktisks servera atgriešanās cikls un atkārtota uzrunāšana. [NativeDeepholmRally.cpp](../../tools/tests/NativeDeepholmRally.cpp)

Atgriešanās laiks iestatīts uz 30 sekundēm pēc aiziešanas, balstoties uz aprakstos novēroto atkārtotas uzrunāšanas iespēju. Precīzs sākotnējais laiks un pilna izspēle spēles klientā, ieskaitot šamaņu aiziešanas vizuālo izskatu, vēl jāpārbauda.

Darba servera būvējuma SHA-256 ir `506FBFC1BE27224764D5EF3C8E852A6162010CB5339904D93A1C72D6F7F34DF7`. Pārbaudīti gala sasaistes ievades faili, kopija, astoņu aktoru ieraksti un migrācija `2026_12_17_14_deepholm_rally.sql` ar statusu `RELEASED`. Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Izolētā MariaDB pabeidza darbu ar kodu 0. Iepriekšējais jauktais kļūdu žurnāls saglabāts.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-96/diagnostics` saglabāti 142 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `2413D9DDE892F665E232DEFB7E324F8FAA644FEFC651BCA2778A0155441F8427`. Dzēsti 10 aizstāti būvējuma faili, atbrīvojot 504 495 477 baitus. Dzēsto failu manifesta SHA-256 ir `E143E9FB1B9A3F790ABAC057E0181998AC47254D7D65C9416954F77D24DC4AC9`. Saglabāti gala sasaistes objektu faili, regresijas avots un iepriekšējā izpildfaila atjaunošanas kopija.
