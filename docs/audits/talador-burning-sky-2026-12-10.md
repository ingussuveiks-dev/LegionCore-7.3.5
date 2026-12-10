# Burning Sky (33740)

Crystal-Shaper Barum 75896 pie Aruuna piedāvā kvestu, un 75913 Terokkar Refuge pieņem nodošanu. Darba datos trīs ievadi norādīja `NextQuestID=33740`, tāpēc kodols prasīja vismaz viena ievada atlīdzību, arī sasniedzot Barum patstāvīgi. *As the Smoke Rises* ir izvēles norāde uz Barum. *They Came From Above* ved uz to pašu aktieri, un *A New Threat* ir novecojis ievads. [Kvests un maršruts](https://warcraft.wiki.gg/wiki/Burning_Sky) [As the Smoke Rises](https://warcraft.wiki.gg/wiki/As_the_Smoke_Rises) [They Came From Above](https://www.wowhead.com/quest%3D36843/they-came-from-above) [A New Threat](https://www.wowhead.com/quest%3D33577/a-new-threat)

Migrācija noņem tikai šo trīs ievadu saites, kas veido obligāto priekšnoteikumu. Saglabātas to `RewardNextQuest` saites, tāpēc Barum pēc ievada nodošanas joprojām var piedāvāt `33740`. Noliegums sākt ievadu pēc *Burning Sky* pieņemšanas paliek parastajā ķēdes pārbaudē. Saglabāta abu Barum izvietojumu loma un `75283` ieskaites avoti Wing-Guard, Squallbringer un Sun-Caller. [Pretinieki un nodošanas vieta](https://www.wowhead.com/quest%3D33740/burning-sky)

Izolētā servera salīdzinājumā kvests abām frakcijām sākumā bija nepieejams un kļuva pieejams pēc `34685` atlīdzības. Ar migrāciju abas frakcijas varēja pieņemt kvestu pie Barum bez ievada atlīdzības, savākt 12 ieskaites no trim oriģinālajām veidnēm un saņemt atlīdzību pie Barum Terokkar Refuge. Zonde pārbaudīja arī minimālo līmeni, atkārtotas atlīdzības noraidīšanu un saglabātās trīs `RewardNextQuest` saites.

Agrīnā zonde, sasniedzot oriģinālo nepārveidoto pretinieku nāves burvestību, izraisīja `c0000005` pie `SpellMgr::GetSpellBonusData`. Zondē tagad tiek ielādētas spēles parastajā palaišanā pieejamās burvestību bonusu un draudu tabulas. Atkārtotais salīdzinājums un labotā zonde beidzās bez jauniem `DBErrors.log` ierakstiem, avāriju ziņojumiem vai servera diagnostikas.

Darba MySQL apstiprināja migrāciju `2026_12_10_20_burning_sky_breadcrumbs.sql`. Visiem trim ievadiem `NextQuestID` ir 0, un `RewardNextQuest` joprojām ir 33740. Abi kanoniskie serveri sasniedza gatavību un korekti beidzās ar izejas kodu 0 bez jaunas diagnostikas.

Klientā vēl jāpārbauda automātiskais nākamā kvesta piedāvājums pēc ievada nodošanas un Barum marķieris Terokkar Refuge. Pārvietošanās un Iskar aina pieder atsevišķajam `33579` ceļam.
