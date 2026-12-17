# Ruins of Korja kvestu pārbaude

**The Lord Reclaimer** (30359, Alianse) un **For Family** (30174, Orda) ir salaboti, pārbaudīti servera pusē līdz atlīdzībai un uzlikti darba serverī. Palikuši atvērti **97** audita ieraksti no iepriekšējiem 99. [Iepriekšējais audits](quest-open-103-follow-up-2026-12-17.md)

| Iepriekšējā kārta | Sākumā atvērti | Pabeigti | Vēl atvērti |
| --- | ---: | ---: | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 65 | 2 | 63 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 32 | 0 | 32 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 | 0 | 2 |

## Labojums un pārbaudes

Darba datos kvesta pieņemšana bija iespējama abām frakcijām, taču Ruins of Korja nebija abu gūstekņu un viņu atbrīvošanas sastapšanās. Pietuvinoties atbilstošajam gūsteknim, kvests tagad sāk konkrētā spēlētāja sastapšanos. Brojai `58380` izmanto sākotnējo izsaukuma identitāti `110553`. Sastapšanās ieskaiti `58224` piešķir spēles standarta nogalināšanas un grupas atlīdzības ceļš pēc īstas uzvaras. [Alianses secība](https://warcraft.wiki.gg/wiki/The_Lord_Reclaimer) · [Ordas secība](https://warcraft.wiki.gg/wiki/For_Family)

Sākotnējā pārbaude ar vecajiem datiem apstiprināja, ka kvestus varēja pieņemt, bet gūstekņi un Brojai neparādījās. Pēc labojuma tika pārbaudīta sākotnējā priekšnoteikuma ievērošana, abu frakciju dialogs, nepareizās frakcijas atteikums, abu spēlētāju vienlaicīgas privātas sastapšanās, atkārtota dialoga izvēle, kvesta atmešana un atkārtota pieņemšana. Brojai nevarēja nogalināt ievadā. Pēc cīņas sākuma viņa `111242` sekmīgi atdzīvināja privāto aizsargu, un koplietotā statuja palika akmenī.

Ar vienu letālu sitienu uzvarēja gan pats spēlētājs, gan mājdzīvnieks. Ieskaiti saņēma saimnieks un tuvumā esošais atbilstošais grupas biedrs. Tālākais biedrs ieskaiti nesaņēma. Abi kvesti tika nodoti pie sākotnējiem saņēmējiem un nākamie kvesti `30445` un `30241` tika pieņemti. Pārbaude beidzās pie nākamā kvesta pieņemšanas. [NativeRuinsOfKorja.cpp](../../tools/tests/NativeRuinsOfKorja.cpp)

Ainas biedru izvietojums un dialogu intervāli rekonstruēti pēc 7.3.5 kartes, sākotnējiem tekstiem un abu stāsta variantu rakstiskajiem aprakstiem. Pilna izspēle spēles klientā, ieskaitot animācijas, skaņu un kustību, vēl jāpārbauda.

## Darba serveris un diagnostika

Darba servera būvējuma SHA-256 ir `B070A9DBD15648EDBB1C91A8CF1AD845D82EB2DCA7A133EB6A21E1D6A9AFE4C2`. Pārbaudīti gala sasaistes ievades faili, kopija, migrācija `2026_12_17_12_ruins_of_korja.sql` ar statusu `RELEASED` un abi gūstekņu ieraksti. Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Izolētā MariaDB pabeidza darbu ar kodu 0. Aktīvā `Crashes` mape bija tukša. Iepriekšējais jauktais `DBErrors.log` saglabāts ar 15 659 baitiem.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-99/diagnostics` saglabāti 257 faili ar pārbaudītām kontrolsummām, tostarp agrīno diagnostisko pārbaužu rezultāti. Manifesta SHA-256 ir `0779631DC426082CF7B6CD1BB618C7C21D73EF0C7E16581FB0A85F938DB26178`. Dzēsti 14 aizstāti būvējuma faili, atbrīvojot 636 801 416 baitus. Dzēsto failu manifesta SHA-256 ir `3191223F25A7F7C149BFBEA4729551A7385AC9C74DC3A37AA055A4D31F50FC5B`. Saglabāti gala sasaistei vajadzīgie objektu faili, regresijas avots un iepriekšējā servera izpildfaila atjaunošanas kopija.

## Nākamie atvērtie kvesti

- **28378 Find Fanny.** Atrasti īstie alas aktori Fanny `48499` un Keegan `48500`, dialogi `48736–48741` un mērķa reģistrators `48489`. Darba datos abi ainas aktori alā trūkst. 7.3.5 kartes pārbaudē pārbaudīta grīda un redzamība pie alas aizmugures. Jāsasaista ierašanās, ainas norise un ieskaite ar sākotnējo kvesta zaru. [Ainas apraksts](https://warcraft.wiki.gg/wiki/Find_Fanny) · [Vēsturiskais gadījums](https://github.com/WoWManiaUK/Blackwing-Lair/issues/291)
- **26827 Rallying the Earthen Ring.** Esošie kvesta devēja un saņēmēja ieraksti ir vietā. Jāatrod atbilstošais šamaņu dialogs un piecas īstās ieskaites darbības Tempļa kartē `646`.
