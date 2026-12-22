# Capturing the Keystone (10257)

Archmage Vargoth 19481 Violet Tower piedāvā kvestu pēc *Finding the Keymaster* 10256. Mērķim 253153 vajag vienu *Keystone* 28769 no Commander Sarannis 17976 Botanica instancē. TDB 735.00 world arhīvā ir garantēta viena vienība kvesta spēlētājam. Darba datos Sarannis laupījumam iespēja bija 3,5841%, un pēc kvesta atmešanas paņemtais priekšmets palika somā.

Arhīvā ir rindas parastajai 17976 un vēsturiskajai Heroic veidnei 21551. LegionCore abās grūtībās lieto izvietojumu 34332 ar masku 6, veidni 17976 un laupījuma tabulu 17976 ar režīmu 3. Migrācija `2026_12_22_14_botanica_keystone.sql` atjauno 100% iespēju šajā rindā un piesaista vienas vienības izņemšanu. Pagaidu MySQL tabulās migrācija izpildīta divreiz un pārējās laupījuma rindas salīdzinātas ar sākotnējiem datiem.

## Serveris

Sākotnējo datu zonde atkārtoja Keystone palikšanu somā pēc kvesta atmešanas gan Normal, gan Heroic. Tikai sākotnējo datu testa sesijā izmantota garantēta iespēja, lai atkārtotu paņemšanu un atmešanu. Labotajos datos abās grūtībās izmantota Botanica instance ar sākotnējo Sarannis skriptu. Pārbaudīts piedāvājums pēc priekškvesta, laupījuma liegums spēlētājam bez kvesta, sastapšanās pabeigšana pēc mājdzīvnieka pēdējā sitiena, vienas vienības paņemšana bez dublikāta, atmešana un jauna pieņemšana. Nākamajā instances mēģinājumā spēlētājs ar savu pēdējo sitienu ieguva jaunu Keystone un nodeva to Vargoth.

Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunām kļūdām, brīdinājumiem vai avārijām. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Iepriekšējās laupījuma rindas un pārbaužu pierādījumi saglabāti `build-extractors/bin/Release/fixed/2026-12-22-botanica-kirinvar/`.

## Klients

Atvērtas faktiskā ceļa uz Botanica, cīņas, līķa atvēršanas un atgriešanās pie Vargoth pārbaudes abās grūtībās. Zonde pārvietoja spēlētāju no Vargoth pie sastapšanās un atpakaļ.
