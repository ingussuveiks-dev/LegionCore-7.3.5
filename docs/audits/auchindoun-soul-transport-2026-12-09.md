# Auchindoun Soul Transport lidojumi un Teron’gor ieskaite

Transportieru secības labojums ir `d3f7a17f4`. Iepriekšējā apstrāde ik pēc trim sekundēm mēģināja sākt nākamo kustību, un pie nosēšanās atstāja spēlētājam `UNIT_FLAG_IMMUNE_TO_NPC`. To reproducēja ar iepriekšējā labojuma bibliotēku pēc pirmā faktiskā lidojuma. Tagad instance katram spēlētājam vada vienu lidojuma splainu pa attiecīgā maršruta jau esošajiem punktiem ar iepriekšējo ātrumu 60. Pabeigšana pārbauda faktiskā splaina identitāti un nosēšanās pozīciju. Tikai šī lidojuma vadības, pagrieziena un imunitātes izmaiņas tiek noņemtas. Atkārtots klikšķis nedublē lidojumu. Ja spēlētājs iziet no spēles lidojuma laikā, pirmssaglabāšanas apstrāde atgriež viņu uz izlidošanas platformas. [Transportieru atvēršanas audits](auchindoun-soul-transport-gates-2026-12-09.md)

`AuchindounSoulTransportNative.cpp` pārbaudīja Heroic un Mythic režīmu ar abām objekta lietošanas pakotnēm, īsto Azzakel nāvi, trim datubāzes platformu pretiniekiem un visiem četriem lidojumiem līdz to 7.3.5 kartes grīdai. Pārbaudīti agrīni un attāli klikšķi, atkārtoti pieprasījumi, iziešana lidojuma laikā un atkārtota lietošana, jau esošas imunitātes saglabāšana un instances saglabātā progresa atjaunošana. Lidojumu gala tests beidzās bez jauniem brīdinājumiem, kļūdām vai avārijām. Abi Leonid kvesti pārbaudīti atsevišķā pilnajā testā. Heroic režīmā spēlētāja pēdējais sitiens deva vienu 37154 ieskaiti, bet Mythic režīmā viņa mājdzīvnieka pēdējais sitiens deva vienu 37233 ieskaiti pēc īstā Teron’gor nāves. Laupījuma priekšmets šajā testā jau bija inventārā no agrākā kvesta kontrolpunkta.

Pēc Teron’gor nāves gan pirms lidojumu labojuma, gan pēc tā atkārtojās viena un tā pati kļūda par neesošu Tuulani veidni 322521. Teron’gor nāve un ieskaite abos gadījumos bija sekmīga. TDB 735.00 un TDB 1210.26091 skaitlis 322521 ir cita radījuma izvietojuma GUID. Darba Tuulani 79248 izmanto ieejas AI, un tās publicētā koordinātu atzīme neapstiprina precīzu noslēguma vietu. Tajā pārbaudē vēl trūka noslēguma aktiera izvietojuma un iesaistes pierādījuma. Abi kļūdas ieraksti un priekšnoteikumu pārbaudes saglabātas vietējās `inherited-terongor-outro/` un `full-transport-credit-final/` mapēs. [Tuulani aktieris](https://www.wowhead.com/npc%3D79248/soulbinder-tuulani) · [Vēsturiska piezīme par noslēgumu](https://warcraft.wiki.gg/wiki/Tackling_Teron%27gor)

Turpmākā pārbaudē noslēgumam identificēju Tuulani 79248 un četras ierunātās
replikas 81542–81545 ar skaņu ierakstiem 44650–44653. Legion laikmeta
aprakstā Tuulani pēc Teron’gor sakāves atgriežas gala platformā un tur
piedāvā lādes atlīdzību. Vecās izsaukšanas koordinātas sakrīt ar Azzakel
platformu. Labojums izsauc Tuulani pēc Teron’gor nāves blakus jau esošajai
*Benefactions of the Auchenai* lādei, pārbaudot kartes grīdu. Instance glabā
noslēguma un ievada aktierus atsevišķi. Noslēguma aktieris stāv pie lādes un
izmanto četras oriģinālās replikas. Precīzā stāvvieta un pauzes starp
replikām ir rekonstruētas. [Noslēguma apraksts](https://www.wowhead.com/de/zone%3D6912/auchindoun) [Repliku secība](https://warcraft.wiki.gg/wiki/Teron%27gor_%28tactics%29)

Paplašinātā regresija vēlreiz pārbaudīja četrus lidojumus un īsto Teron’gor
nāvi Heroic un Mythic režīmā. Heroic ieskaiti deva spēlētāja pēdējais sitiens,
Mythic ieskaiti deva mājdzīvnieks. Abos režīmos pēc nāves bija tieši viena
lāde un viens Teron’gor izsaukts Tuulani aktieris pie tās. Pēc 20 sekunžu
atjauninājumiem viņa palika pie lādes un neizmantoja ievada maršrutu.
Kļūdainās versijas kontrolpārbaude apstājās pie gaidītās trūkstošās veidnes
322521 un jaunu avāriju neradīja. Izlabotās versijas pārbaude beidzās bez
jaunām kļūdām, brīdinājumiem un avārijām. Tuulani attēlojums un balss
atskaņošana vēl jāpārbauda klientā.

Ar uzlikto `worldserver.exe` (SHA-256
`713BACB0B8C006D88917B94CCCADFE138DC4CDFD2537A8DD41D44DBC1DE876D8`)
abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Darba MySQL
reģistrē jau uzlikto transportieru migrāciju 39 kā `RELEASED`.
Kanoniskajā avāriju mapē nebija jaunu failu un `DBErrors.log` saglabāja
14 337 baitus. Izolētā MariaDB noslēdzās ar kodu 0. Šim noslēguma
labojumam nav vajadzīga jauna SQL migrācija.

Arhīvā `fixed/2026-12-09-auchindoun-tuulani-finale/` saglabātas 53
diagnostikas kopijas ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir
`74AD5E40032CAED6F882FEC040733EF5B690F63BC05A844A8942B78BB4A9622D`.
Noņēmu 15 atjaunojamus būves failus, atbrīvojot 2 005 525 157 baitus.
Dzēšanas manifesta SHA-256 ir
`4BEA155E48A4F33578A38C39FC1253EC83AAF2471DDE8D6D6BF2D9847E34E6DC`.
Saglabāta jaunākā atkopšanas kopija `rollback-pre-tuulani/`.

Klientā vēl jāapstiprina transportieru ikonas un animācija, fiziskā pieeja nākamajam aktierim pēc katras nosēšanās, kamera un vadības atdošana, reāla atkārtota pieslēgšanās lidojuma laikā, grupas lietošana un pilna Teron’gor cīņa ar pārvērtību un noslēguma ainu. Serverī pārbaudītas faktiskās trajektorijas, spēles pakotņu apstrāde un nāves ieskaite. Izmantots kontrolēts servera spēlētājs bez klienta.

Gala saites kartē pārbaudīti kustības, vadības atdošanas, transportiera un iziešanas āķi. Sagatavotā `worldserver.exe` SHA-256 ir `5E539DA3CBFB71155BF2FFFDF804C2B113EFF69FD9B3840E21D8074B74A27024`. Paralēlo serveru starta mēģinājumā Windows viena procesa sargi korekti noraidīja abus izolētos izpildfailus, jo darbojās lietotāja serveri. Darba starta verifikācija un izvietošana ir atlikta. Atbilstošie sagatavotie `worldserver.exe`, `worldserver.map` un `scripts.lib` saglabāti `.codex/auchindoun-soul-transport-2026-12-09/stage/`. SQL39 piemērota tikai izolētajā datubāzē. Izolētā MariaDB korekti izslēdzās ar kodu 0. Darba avāriju mape bija tukša un `DBErrors.log` saglabāja 14 337 baitus.

`fixed/2026-12-09-auchindoun-soul-transport/` arhivēti 157 pārbaudīti diagnostikas faili. Arhīva manifesta SHA-256 ir `C5D61E35D69363FA6B093F3987758E0F87C4D0B3F4296F24C90DB05DEE98A5FB`. Dzēsti 27 pagaidu faili ar 2 322 473 201 baitu. Dzēšanas manifesta SHA-256 ir `F9A2A247E086E090999561F5415AD68347C879CC6C3B86C7BFD323555F8D45B0`.
