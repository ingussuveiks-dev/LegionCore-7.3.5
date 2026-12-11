# The Fall of the Warlord 33467

Kvesta apraksts prasa izmantot arēnas smailes, lai izvilinātu Warlord Bult. Vēsturiskajā WoD maršrutā spēlētājs izmanto statīvu. Vietējais Ogre Spike 227291/125849 jau bija novietots Circle of Blood, un tā burvestība 150348 sūta 7.3.5 notikumu 38226. Notikumam trūka servera darbības un Bult 73763 jau stāvēja arēnā kā statisks NPC. [Vēsturiskais Horde maršruts](https://www.wow-pro.com/horde-frostfire-ridge/), [WoD kvesta video apraksts](https://www.youtube.com/watch?v=41VagOkgG-s)

Migrācija izmanto īsto Ogre Spike un tā notikumu. Spike un burvestība pārbauda aktīvu 33467. Burvestība pārbauda Circle of Blood, attālumu līdz Spike un tuvumā esošu Bult. Notikums izsauc kaujas aktieri vecā arēnas izvietojuma koordinātēs ar piecu minūšu termiņu, kas atbilst vecā izvietojuma atdzimšanas laikam. Esošā kaujas veidne un kritušo laupījuma tabula nodrošina parasto apbalvošanu.

Servera pārbaudē tēls bez kvesta neizsauca Bult. Kvesta īpašniekam Spike izsauca vienu aktieri un uzreiz nepiešķīra ieskaiti. Atkārtots klikšķis neizsauca otru Bult. Īsta nāve pēc aizbildņa pēdējā sitiena deva ieskaiti, un oriģinālais nodošanas aktieris izsniedza atlīdzību vienreiz. Klientā vēl jāpārbauda Spike vizuālā reakcija un tas, kā Bult sāk kauju.

Pirmajā pārbaudē MySQL neļāva ievietot rindā un tajā pašā vaicājumā pārbaudīt tās pašas pagaidu tabulas datus. Nākamajā pārbaudē pagaidu laupījuma atlasē trūka 11 darba datubāzē esošo Bult rindu, jo tā balstījās uz statisku izvietojumu. Abas problēmas labotas pirms tīrās atkārtotās pārbaudes.

Pēc migrācijas abi darba serveri sasniedza gatavību un aizvērās ar kodu 0. Darba datos pārbaudīts 38226 izsaukums, Spike piesaiste un statiskā 1000014 izņemšana.
