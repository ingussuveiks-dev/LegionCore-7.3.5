# In Search of Farahlite (10290)

Zuben Elgenubi 20067 pieprasa četrus *Raw Farahlite* 29163. Vietējā TDB 735.00 world arhīvā Farahlon Giant 18885, Farahlon Breaker 18886 un Cragskaar 20202 katrs var dot vienu gabalu ar 80% iespēju. Darba datos izredzes bija attiecīgi 66,7486%, 84,8993% un 5,939%. Savāktie gabali pēc kvesta atmešanas palika somā.

Migrācija `2026_12_22_21_raw_farahlite.sql` atjauno arhīva laupījuma iespēju visiem trim avotiem un piesaista līdz četru vienību izņemšanu atmešanai. Cragskaar atsevišķais *Farahlite Core* 29164 paliek pieejams *Hitting the Motherlode* 10293. Migrācija izpildīta divreiz pagaidu MySQL tabulās un pārbaudīta pārējo laupījuma rindu, izvietojumu un kustības datu saglabāšana.

## Serveris

Katram no trim avotiem pārbaudīts īstais izvietojums, laupījuma liegums spēlētājam bez kvesta, mājdzīvnieka un spēlētāja pēdējais sitiens, vienas vienības paņemšana no līķa un atteikums paņemt to otrreiz. Sākotnējā zonde atkārtoja priekšmeta palikšanu somā pēc atmešanas. Pēc labojuma parasta atmešana izņēma gan vienu savākto gabalu, gan visu četru gabalu krājumu. Pie četriem gabaliem svaigs līķis vairs nedeva piekto. Pēc atkārtotas savākšanas Zuben saņēma priekšmetus un piedāvāja 10293.

Darba serveris ielādēja migrāciju un aizvērās ar kodu 0 bez jaunas kļūdu diagnostikas. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Abu šīs kārtas labojumu servera diagnostika un tīrīšanas manifests ir vienā lokālajā arhīvā. [Arhīva apraksts](netherstorm-mana-wraith-essence-2026-12-22.md)

## Klients

Atvērtas faktiskās cīņas, laupījuma loga, kvesta atmešanas un nodošanas pārbaudes klientā.
