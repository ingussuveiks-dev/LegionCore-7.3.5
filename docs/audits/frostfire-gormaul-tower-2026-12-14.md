# Gormaul Tower (33784)

Horde kvestu pēc *Rally the Frostwolves* 34380 dod personīgais Durotans 76557. *Honor Has Its Rewards* 33816 ir atsevišķs šamaņakmens kvests. Vietējā pieņemšanas tabula prasīja abu kvestu atlīdzības. Migrācija noņem 33816 nosacījumu un saglabā 34380 kā priekšnoteikumu. [WoD maršruts un izvēles šamaņakmens kvests](https://warcraft.wiki.gg/wiki/Gormaul_Tower_%28quest%29)

## Servera pārbaude

- Dabiskā 34380 pieņemšana, Drakas klikšķis, Thrall 154500 izsauktais Durotans un viena 34380 atlīdzība. Pirms 34380 atlīdzības 33784 nepiedāvā. Negatīvajā kontrolē bez 33816 tas bija bloķēts arī pēc 34380 atlīdzības.
- Pēc migrācijas 33784 pieņemšana bez 33816. 154277 publicē sākotnējo vilku 76426. 151920 iesēdina Durotanu vienīgajā 3137 transportlīdzekļa vietā 13376. Zondes spēlētājs seko vilkam, kurš iziet visus 22 ceļa punktus. 162117 dod ierašanos 76183. [Laikabiedru apraksts par sekošanu Durotanam un Thrall](https://www.wowhead.com/quest=33784/gormaul-tower)
- Pie torņa vietējā fāzē 3323 pieveikti ogri. 231001/385169 ieskaita 78969 un publicē sākotnējo divu 78173 pretuzbrukuma grupu. Nogalināts Ogrons dod 78970. Nākamā grupa publicē 76208, kura nāvi pārbaudīja ar mājdzīvnieka pēdējo sitienu. Durotans 76240/345586 izmaksā atlīdzību vienreiz.
- Klientā vēl jāapstiprina sekošana nepārtrauktā izspēlē, pavadoņu vizuālā pāreja un izvēles *Call to Arms* lietošana. Zonde pārvietoja spēlētāju līdz vilkam, kamēr vilka kustību izpildīja serveris. WoD avotos aprakstīta arī īslaicīgā 2014. gada ierašanās automātiskā ieskaite. Pārbaudītā secība ietver torņa kauju un Razortusk nāvi. [Būves 26972 atsaucei izmantotais WoD izspēles apraksts](https://www.wowhead.com/quest=33784/gormaul-tower)

## Diagnostika

Sākotnējām zondēm bija nepilnīga fāžu atlase, divreiz izveidotas pagaidu tabulas un neielādēts izvēles kritēriju koks 35755. Pēdējais izraisīja zondes piekļuves izņēmumu un četrus pārtrauktus privātās MariaDB savienojumus. Zonde tagad ielādē kritērijus, izmanto vienu tabulu kopu un aktivizē torņa redzesloka taimeri ar parasto NPC atjauninājumu. Atkārtotajās pārbaudēs šie traucējumi neatkārtojās. Iepriekšējās zondes un apturētās privātās MariaDB žurnāli saglabāti ar pārbaudītām summām vietējā `fixed/2026-12-14-draenor-open86-gormaul-investigation/` arhīvā. `manifest.json` SHA-256 ir `7CF0F97572D443B58F5A2E04CA29B9D8447503A4BC046AC4D3A2F71E8E135E97`.

Pēc migrācijas abi darba serveri sasniedza gatavību un pabeidza darbu ar kodu 0. Zondē ar darba pasaules datiem atlīdzība atkārtoti apstiprināta. Jauni brīdinājumi, kļūdas, `DBErrors.log` ieraksti un avāriju faili neparādījās. Arhīvā `fixed/2026-12-14-draenor-open86-gormaul-reward/` ir 76 diagnostikas faili. `manifest.json` SHA-256 ir `40F505BDB159122F7AB5E7D9DE3E449B1479E70723EEE3180D9518FE758E6952`.
