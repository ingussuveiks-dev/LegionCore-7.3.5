# The Beating Heart (34341, 34410)

Thisalee Crow sūta Horde pie Shadow Hunter Bwu’ja un Alliance pie Lieutenant Thorn, kad Cragplume Crater pabeigti visi trīs uzdevumi. Vecajos datos Alliance piedāvājums neprasīja nevienu no trim nodošanām, un Horde piedāvājumam pietika ar *The Descent*. Abām frakcijām tagad vajadzīga faktiska *The Descent*, *A Goren’s Feast* un *Heating Up* atlīdzība. Šī piegāde izmanto esošos saņēmējus garnizonos un parasto atlīdzības ceļu. Sirdi spēlētājs jau nodeva alas uzdevumā. [Garnizona kampaņas ceļvedis](https://www.wow-pro.com/garrison-campaign/)

`NativeCragplumeBeatingHeart.cpp` pārbaudīja visas astoņas priekšnoteikumu kombinācijas katrai frakcijai, ieskaitot pabeigtus, bet vēl nenodotus uzdevumus. Tika pārbaudīts pretējās frakcijas atteikums, nepieejama atlīdzība pie Thisalee un viena atlīdzība pie faktiskā saņēmēja. Sākotnējo datu un labotā varianta gala pārbaudes `baseline-r4` un `fixed-r4` aizvērās ar kodu 0 bez jaunām diagnostikas kļūdām. Agrākie mēģinājumi atklāja divas pašas zondes problēmas. Nulles instances ID izraisīja brīdinājumu, un pie derīga instances ID zonde neatvienoja spēlētāju no instances saglabājuma pirms tā iznīcināšanas. Pārbaudē tagad tiek izmantots derīgs ID un savlaicīga atsaistīšana. Desmit sintētiskie atlīdzību ieraksti iztīrīti privātajā datubāzē, un atkārtota nolasīšana uzrādīja nulli.

Darba migrācija `2026_12_19_19_cragplume_beating_heart.sql` ir `RELEASED` ar normalizētu SHA-1 `669DFC06A456262216DC632F2D82DB3DEE9C6AE9`. Darba datos nolasīti seši sākšanas nosacījumi un abas sākotnējās garnizona saites. Kanoniskais serveris palaidās līdz gatavībai un aizvērās ar kodu 0. Avāriju, jaunu kļūdu un jaunu `DBErrors.log` ierakstu nebija.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-18-cragplume-beating-heart/` pārbaudītas 149 pierādījumu datnes. Saraksta SHA-256 ir `D211EDCE15E4CD9E8B3AD04209A068F7CDB8E1F2799CA8936DB172D6C0742296`. Izņemti četri pagaidu būves faili ar 202 451 595 baitiem. Precīzie ceļi un jaucējvērtības ir `deleted-build-files.json`.

Piedāvājuma attēlojums klientā un spēlētāja pārvietošanās atpakaļ uz savu garnizonu vēl jāpārbauda spēlē.
