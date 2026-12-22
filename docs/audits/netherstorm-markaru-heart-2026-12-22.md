# When Nature Goes Too Far (10429)

Aurine Moonblaze 20871 piedāvā un pieņem kvestu pēc *Creatures of the Eco-Domes* 10427. Mērķim 261949 vajag vienu *Hulking Hydra Heart* 29768. Darba Markaru 20775 izvietojums Stormspire ezerā un piecu minūšu atdzimšanas laiks atbilst vietējam TDB 735.00 world arhīvam. Arhīva laupījuma rindā šim pretiniekam ir viena sirds ar 100% iespēju tikai atbilstoša kvesta spēlētājam. Darba datos iespēja bija 91,4894%, un kvestam trūka sirds izņemšanai vajadzīgā `ItemDrop` ieraksta.

`2026_12_22_07_netherstorm_markaru_heart.sql` atjauno arhīva iespēju un piesaista vienas sirds izņemšanu esošajai kvesta atmešanas un atlīdzības kārtībai. Labojums izmanto Markaru esošo līķa laupījumu un saglabā pretinieka novietojumu un pārējās laupījuma rindas.

## Serveris

MySQL pagaidu tabulās migrācija izpildīta divreiz. Atsevišķā 7.3.5 native pārbaudē sākotnējam variantam tikai testa sesijā garantēts viens laupījums, lai reproducētu atmešanas kļūdu bez nejaušības. Sākotnējā variantā sirds palika somā. Labotajā variantā Aurine noraidīja piedāvājumu pirms 10427, spēlētājs bez kvesta sirdi nesaņēma, mājdzīvnieka pēdējais sitiens deva īpašniekam iespēju paņemt vienu sirdi no līķa, un atkārtota atvēršana to nedublēja. Atmetot kvestu, sirds tika izņemta. Pēc atkārtotas pieņemšanas un atdzimšanas spēlētājs nogalināja Markaru, paņēma jaunu sirdi un nodeva kvestu Aurine.

Pirmajā native mēģinājumā pārāk plaša testa nosacījumu kopa atsaucās uz aktieriem un kvestiem ārpus zondes. Zondei piesaistīti tikai attiecīgie sākotnējie nosacījumu ieraksti, un abas atkārtotās pārbaudes izgāja bez jauniem brīdinājumiem, kļūdām vai avārijām. Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunas diagnostikas. Darba datubāzes ieraksts ir `RELEASED` un atbilst SQL SHA-1.

Testu un palaišanas diagnostika ar SHA-256 ir `build-extractors/bin/Release/fixed/2026-12-22-netherstorm-markaru/`. Pirmā testa diagnostika ir saglabāta kopā ar atkārtoto pārbaužu rezultātiem. Izdzēstas trīs atjaunojamas testbūves datnes ar 65 718 964 baitiem.

## Klients

Atvērta Markaru cīņas, līķa laupījuma loga un kvesta atmešanas un nodošanas pārbaude spēles klientā.
