# Bron Skyhorn lidojuma ieskaite

Horde kvestu *It's a Matter of Strategy* (34681) un *Taking the Fight to Nagrand* (34794) vienīgais žurnāla mērķis ir izvēles lidojums. Abi kvesti uzreiz pēc pieņemšanas ir gatavi nodošanai. Bron sarunas 42010 izvēles 1 un 3 izsauc attiecīgi 164201 un 164317. Abām burvestībām 26972 datos sākumā ir taksometra efekts un pēc tam personīgā ieskaite 81426 vai 81563. Parastā ieskaites apstrāde jau pabeigtā kvestā skaitītāju neatjaunina. [Nagrand WoD maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

Serveris ieraksta attiecīgo izvēles mērķi vienu reizi, kad tuvumā esošā Bron sāktais precīzais maršruts ir izgājis parastās taksometra pārbaudes un pareizais kvests ir aktīvs. Spēlētājam pieņemot kvestu, lidojuma skaitītājs sākas no nulles. Esošie burvestību un izvēles mērķu dati palika spēkā.

## Servera pārbaudes

- Pirms labojuma pieņemšana, lidojums no 1152 uz 1116 un atlīdzība strādāja abos maršrutos. Lidojuma skaitītājs palika 0. Pēc labojuma vispirms pārbaudīts nepieejams piedāvājums pirms pieņemšanas un noraidīta lidojuma izvēle, kad spēlētājs nevar pārvietoties. Abos gadījumos ieskaite palika 0. Pēc atļautās izvēles katrā kvestā skaitītājs kļuva 1 un saglabājās visā pārejā.
- Pārbaudīti abi klienta DB2 taksometra ceļu galapunkti. 4263 sasniedza mezglu 1463, pēc tam kontrolētā pieejā Grobash deva atlīdzību. 4270 sasniedza mezglu 1466, aptuveni 347 jardus no Brox pie karavānas. Kontrolētā pieejā Brox bija pareizajā fāzē un deva atlīdzību.
- Bron datu pārbaude salīdzina kanonisko 42010 sarunu, abu 26972 burvestību efektus un attiecīgo izvēles mērķu struktūru. Klienta kamera, lidojuma vizuālā norise un ceļš no nolaišanās līdz aktierim vēl jāpārbauda spēlē. Šajā kārtā servera zondē pārbaudīti 34681 un 34794. Tiem pašiem sarunas atzariem ir atsevišķie 36953 un 36952 varianti.
- Kanoniskie `worldserver` un `bnetserver` sasniedza gatavību un pabeidza korektu izslēgšanu ar kodu 0. Tīrajā pirmslabojuma salīdzinājumā, uzbūvētā labojuma zondē, datu pārbaudē un kanoniskajā palaišanā nebija jaunu vai mainītu avāriju, jaunu `DBErrors` ierakstu vai neizskaidrotu servera brīdinājumu. Izvietotā `worldserver.exe` SHA-256 ir `383DCE4DC19F2E4470E90E09F71A894745724B401190E3979AEB3135CD0C2F7B`.
