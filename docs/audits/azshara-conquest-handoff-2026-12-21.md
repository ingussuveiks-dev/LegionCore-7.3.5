# The Conquest of Azshara (24439)

Chawg 36730 piedāvāja 24439 pirms *Blacken the Skies* 24430 pabeigšanas. Kroum 36728 piedāvāja *Probing into Ashenvale* 24463 pirms Chawg atlīdzības. Oriģinālajā ķēdē Hackel vispirms pieņem bombardēšanas ziņojumu, Chawg pēc tam uzdod sakaut Jarrodenus, un pēc viņa atlīdzības Kroum sūta spēlētāju pie Kulg. [Vēsturiskais Azshara ceļvedis](https://www.wow-pro.com/source-code-azshara/) [Kvesta apraksts un vēsturiskie komentāri](https://www.wowhead.com/quest=24439/the-conquest-of-azshara)

Atjaunoti abi pabeigtu kvestu priekšnoteikumi. Kroum joprojām personīgi piedāvā 24463. Jarrodenus 36884, izvietojums 97961, jau deva vienu 49674 tikai atbilstošam kvesta īpašniekam. Pievienota viena tā paša priekšmeta rinda standarta kvesta priekšmetu izņemšanai, jo zonde pēc atmešanas galvu joprojām atrada somā.

## Servera pārbaudes

- Sākotnējā zonde reproducēja abus priekšlaicīgos piedāvājumus un galvas palikšanu somā pēc atmešanas. Labotajā zondē Chawg atteica 24439 arī tad, kad bombardēšanas kvests bija pabeigts un vēl gaidīja Hackel atlīdzību. Zonde iestatīja abus bombardēšanas skaitītājus un izmantoja īsto atlīdzības apstrādi. Iepriekšējā pārbaude bombardēšanas ieskaiti ieguva ar īstu bumbu. [Blacken the Skies audits](blacken-command-post-2026-11-29.md)
- Pēc Hackel atlīdzības Chawg pieņēma Horde tēlu, un Alliance tēlu ar tādu pašu kvesta vēsturi atteica. Garāmgājējs bez kvesta nesaņēma galvu arī pēc sava pēdējā sitiena. Kvestu īpašnieks saņēma vienu galvu no īstā līķa pēc mājdzīvnieka pēdējā sitiena. Atmešana izņēma galvu. Atkārtoti pieņemot kvestu, pabeigšanai bija vajadzīgs vēl viens īsts līķa laupījums. Pārbaudīta nodošana Chawg, galvas patērēšana, piedāvājums pie Kroum un Kulg atlīdzība Ashenvale.
- Migrācija izpildīta divreiz izolētajā datubāzē. Darba serveris ielādēja migrāciju ar `RELEASED` SHA-1 `85F3B17A027C46F2DCC9022416C58ABE6BFA8468`, sasniedza gatavību un noslēdzās ar kodu 0. Gala zondēs un darba servera startā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Diagnostikas un būves tīrīšanas kontrolsummas glabājas lokāli `build-extractors/bin/Release/fixed/2026-12-21-azshara-conquest/`.

## Spēles klients

Darba klientā vēl jāpārbauda Chawg piedāvājums, līķa laupījuma logs, izvēlētā atlīdzība un Kroum pāreja uz Ashenvale. Cīņas īpašās burvestības ir atsevišķa Jarrodenus pārbaude.
