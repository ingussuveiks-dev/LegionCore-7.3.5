# Moving In 33657 — Durotan pēc Last Steps

Pēc `Last Steps` 33527 nodošanas tas pats Durotan piedāvā `Moving In` 33657. Frost Wolf Howler jāizmanto turpat. Pēc brauciena atkal jārunā ar Durotanu. [Frostfire kvesta gaita](https://warcraft.wiki.gg/wiki/Quest%3AMoving_In_%28Frostfire_Ridge%29) · [Kvestu secība un koordinātas](https://www.wowhead.com/quest=33657/moving-in)

Darba tuvuma aktieris 231004/385171 izpildīja 151688 tikai tad, kamēr 33527 bija gatavs nodošanai. Nodošanas reakcija noņēma 151688 un 151728. Pēc 33527 atlīdzības atkārtota pieeja aktierim vairs neizsauca 75188, kura `creature_queststarter` saite piedāvā 33657.

Migrācija `2026_12_13_13_moving_in_durotan_after_reward.sql` 231004 esošajam 151688 notikumam atver otro nosacījumu grupu. Tā prasa 33527 atlīdzību, kamēr 33657 brauciens vēl nav pabeigts vai nodots. 151728 atzars un 33527 sākotnējais nosacījums paliek spēkā.

`frost-and-cannons-live` atkārtoja sākotnējo kļūmi pēc sagatavota 33527 atlīdzības stāvokļa. `moving-in-candidate` un `moving-in-authoritative-live` pārbaudīja, ka pirms 33527 atlīdzības Durotans nerodas, bet pēc atlīdzības 75188 rodas un piedāvā 33657. Howler 75560/346096 klikšķis izsauca 75362 un iesēdināja tēlu. Pārbaudīta viena 75560 ieskaite, izkāpšana pēc oriģinālā ceļa un viena atlīdzība pie 70860/346101. Iepriekšējā kvesta izspēle un brauciena attēlojums klientā paliek atsevišķas pārbaudes.
