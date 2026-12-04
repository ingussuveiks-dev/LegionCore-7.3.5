# Shrouding Stones 33115

Trīs sākotnēji izvietotie akmeņi ir 227272, 222690 un 227271. Atvēršanas burvestības 3365 un 8386 nonāca līdz kopējai objekta lietošanai, kas pārbaudīja aktīvu kvestu un piešķīra ieskaiti bez saskarsmes attāluma pārbaudes. Izolētā pirmslabojuma pārbaude ieguva ieskaiti par ziemeļu akmeni no Starfall Outpost.

33115 trīs objekti tagad pārbauda dzīvu spēlētāju, fāzi, redzamību, attālumu un redzes līniju pirms objekta darbības. Katra akmens iepriekšējā ieskaite tiek pārbaudīta atsevišķi. Saglabāju to sākotnējās slēdzenes, 146196 atsitienu un parasto objekta ieskaiti. [Kvesta mērķi un to secība](https://warcraft.wiki.gg/wiki/Shrouding_Stones)

`Test-QuestObjectLootNative.ps1 -StarfallEye -FixtureConfig <ceļš>` pārbaudīja noraidītu attālo klikšķi un attālo burvestību, svešas fāzes noraidi, katra akmens atvēršanu ar sākotnējo burvestību, atkārtotu lietošanu, nosēšanās paketi pēc atsitiena un atlīdzības saņemšanu no Khadgar. Pārbaudē tika pieņemts arī nākamais 33112. Tēla pozīcijas starp objektiem mainīja pārbaudes rīks. Faktiskais klienta gājiens un 33112 piespiešanas rituāls vēl jāpārbauda.

Darba `worldserver.exe` SHA-256 ir `B92F382AF27874F7D6903AF31BB9198028488594FC87FFBA9BB707D13200946E`. Saitē pārbaudīts `GameObject.obj` un ielādētais `game.lib`. Pirmajā pārbaudē izolētā MariaDB saņēma savienojumu vēl pirms tās gatavības paziņojuma. Pārbaudes startu izmainīju tā, lai savienojumu atvērtu pēc šī paziņojuma. Tīrā izolētā pārbaude un darba serveris pabeidza darbu ar kodu 0 bez jaunām avārijām, neizskaidrotiem brīdinājumiem vai `DBErrors.log` ierakstiem.

Mapē `build-extractors/bin/Release/fixed/2026-12-04-shrouding-stones/` saglabāti 148 diagnostikas faili. Arhīva manifesta SHA-256 ir `B2D7FAB1B997DEA60D9B4A7BF993AA9F0B9E7DA4B926B642CAC0259870C56C0D`. Noņemti 12 aizstāti būvējumu faili ar 1 284 512 987 baitiem. Dzēšanas manifesta SHA-256 ir `F55A792E821F2572E4DC723723B3FB27055F8B8938BEF6862FD9A5ACB4E0D55C`. Saglabāta `starfall-stones-rollback` kopija.
