# Commander Jarrodenus cīņa

Jarrodenus 36884 izmantoja vispārīgo AI, kaut arī darba datos bija saglabāti viņa *Hadouken* 81005 un *Flaming Dragon Kick* 81014 SmartAI taimeri. Sākotnējā zonde novēroja abus uzbrukumus. Pēc pārtrauktas pirmās *Hadouken* burvestības vispārīgais AI atkārtoja to pēc 6,4 sekundēm, un neparādījās neviena Jarrodenus cīņas replika.

Lokālajā TDB 735.00 *Commander Jarrodenus* izmanto SmartAI. Īstie taimeri paredz *Hadouken* 0–40 jardu distancē ar 25–26 sekunžu atkārtojumu un *Flaming Dragon Kick* ar 6–7 sekunžu sākumu un 14–21 sekunžu atkārtojumu. Piesaistīta šī rotācija un 7.3.5 *BroadcastText* ieraksti 36716, 36717, 43407 un 43408. *Hadouken* iesākuma un noslēguma replika piesaistītas īstajai burvestībai pie sākotnējā Talrendis Point izvietojuma 97961. Pirmā replika seko burvestības uzsākšanai, noslēguma replika seko tās izpildei. [Jarrodenus spējas un replikas](https://warcraft.wiki.gg/wiki/Commander_Jarrodenus) [Vēsturiskie spēlētāju novērojumi](https://www.wowhead.com/quest=24439/the-conquest-of-azshara#comments)

## Servera pārbaudes

- `NativeAzsharaJarrodenus.cpp` pārbaudīja sākotnējo un laboto cīņu pie īstā aktiera. Labotajā zondē reģistrēta uzbrukuma sākuma replika, īstā *Hadouken* pārtraukšana, noslēguma replikas iztrūkums pēc pārtraukšanas, atkārtojums pēc 25,4 sekundēm un noslēguma replika pēc veiksmīgas izpildes. Servera trasē reģistrēta abu spēju izpilde un abi bojājumu efekti. Īsta nāve izraisīja atsevišķu nāves repliku. Cīņas vizuālā un audio atskaņošana spēles klientā nav pārbaudīta.
- Pirmais salīdzinājums kļūdaini sagaidīja, ka vispārīgais AI nelietos nevienu no burvestībām. Gala salīdzinājums fiksē faktisko atšķirību taimerī un dialogā. Abos gala variantos nebija jaunu servera brīdinājumu, kļūdu, assertion, avāriju vai `DBErrors.log` ierakstu. Izolētā datubāzē labojums pārbaudīts divos migrācijas izpildījumos pēc kārtas.
- Darba izpildfaila SHA-256 ir `9CF1984DA088C09AF5B4087CBA777DBDEA700FD07504B0F7FECD359A87479426`. Zondē un darba būvē izmantots viens un tas pats pārbaudītais `zone_azshara.obj`. Pēc izpildfaila uzstādīšanas darba serveris ielādēja migrāciju ar `RELEASED` SHA-1 `F652918AFCD996BD91DBB78DA75217C931BFD34C`. Tas sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām kļūdām, brīdinājumiem vai avārijām. Pēc starta darba datos nolasīti četri teksti, abi cīņas taimeri un burvestības piesaiste.
- Līķa laupījumu apstrādā oriģinālie 36884 un 49674 dati. Īstie spēlētāja un mājdzīvnieka pēdējie sitieni, galvas laupīšana, atmešana un abas atlīdzības pārbaudītas atsevišķajā kvesta auditā. [Kvesta audits](azshara-conquest-handoff-2026-12-21.md)

Diagnostika, saišu ievades kontrolsummas un tīrīšanas manifests ir lokālajā `build-extractors/bin/Release/fixed/2026-12-21-azshara-jarrodenus/` mapē.
