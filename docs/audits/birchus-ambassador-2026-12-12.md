# Birchus saruna kvestā Ambassador to the Ancient

Kvestā 33685 pēc pieņemšanas pie Rakthoth pie Birchus atvērās 16665, proti, pēdējā dialoga lapa. Tās izvēle neieskaitīja 81723. Servera zonde atkārtoja šo sākotnējo rezultātu ar iepriekšējās datubāzes rindām. Frakcijām ir atsevišķi kvesti 33685 un 36437, bet abi prasa 81723.

## Norise un labojums

7.3.5 darba datos jau bija visas trīs teksta lapas. Aptuveni 0:07–0:14 video kadros Birchus piedāvā dialogu un ieskaite parādās pēc pēdējās atbildes. Aptuveni 0:26 redzams nākamais piedāvājums pēc nodošanas. Pārbaudīti norādītie video kadri un salīdzināts kvestu teksts. [Izspēle](https://www.youtube.com/watch?v=Csm_OYGtT1I) · [Kvesta teksts un secība](https://warcraft.wiki.gg/wiki/Quest%3AAmbassador_to_the_Ancient)

Migrācija atjauno 16662 → 16664 → 16665 ar esošajiem tekstiem. Birchus ieskaita savu ierakstu 81723, kad spēlētājam attiecīgais kvests ir aktīvs un izvēlēta patiešām atvērtās pēdējās lapas atbilde. Pirmās divas lapas darbojas caur parasto dialoga apstrādi. SQL skar tieši sākotnējo Birchus veidni un abu sākuma lapu saites.

## Pārbaudes

- Izolētā pārbaudē caur servera dialoga paketēm pirmās divas izvēles nedeva ieskaiti. Priekšlaicīgs pēdējās lapas pieprasījums un atkārtota nosūtīšana ieskaiti nepiešķīra. Horde pieņēma 33685, pabeidza dialogu un saņēma atlīdzību pie Rakthoth. Alliance caur parasto Altauur piedāvājumu un Birchus dialogu saņēma 36437 mērķa ieskaiti. Alliance gala aktiera izvietojums un atlīdzība paliek atvērti.
- Ar publicētajiem darba datiem atkārtotajā servera dialoga pārbaudē Horde atkal saņēma atlīdzību, un sānu pārbaudes izgāja abām frakcijām. Pirmais mēģinājums pirms veidņu pārlādes pēc skriptu reģistra ielādes bija nepilnīgs. Darba datubāzes pārbaude apstiprināja sākuma lapu, abas pārejas, pēdējo atbildi un abu kvestu mērķus. Kanoniskie serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Pēc palaišanas nebija jaunu servera brīdinājumu vai kļūdu, jaunu avāriju vai papildinājumu DBErrors.log.
- Gala saistīšanas pārbaudē izmantots jaunais zone_gorgrond.obj no kanoniskās scripts.lib kopijas ar SHA-256 9261A7FA79E42AB286C4F428112A6CFCD04CF63582ADF538079196B28E34D1AA. Kanoniskā worldserver.exe SHA-256 ir 1627A0D0B4FD4505B0E9F839589EDD6B49158D63B97127B1F718E1C6F8E09EDF.
- Klientā vēl jāpārbauda visu lapu attēlojums un faktiskā nodošana.
