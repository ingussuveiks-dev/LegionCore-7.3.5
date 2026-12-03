# Atiesh 9251 versijā 7.3.5

Jaunam tēlam Atiesh ķēde 7.3.5 nebija pieejama. Šķembas nāca no Classic 40 spēlētāju Naxxramas Austrumu mēra zemēs. Wrath reids Dragonblight ir cita šī reida versija. 7.3.5 serverī 9251 joprojām prasa atlīdzinātu 9250, Staff Head of Atiesh (22733) un Base of Atiesh (22734). [Blizzard par Classic Naxxramas](https://worldofwarcraft.blizzard.com/en-us/news/23572632/wow-classic-naxxramas-is-now-live) [Blizzard par Wrath Naxxramas](https://news.blizzard.com/en-gb/article/23837381/wrath-classic-naxxramas-eye-of-eternity-and-obsidian-sanctum-now-live)

C’Thun (15727) bija sākotnējais pamatnes avots. Retrospektīvs spēlētāja ziņojums parāda, ka arī pēc Classic Naxxramas izņemšanas veca kvesta turētājs pamatni varēja iegūt no C’Thun, kamēr zižļa galva vairs nekrita. Vietējā datu kopā trūka pamatnes laupījuma rindas. Migrācija atjauno vienu pamatni C’Thun sākotnējā laupījuma tabulā ar 100% iespēju, ja aktīvā kvesta mērķim tā vēl vajadzīga. [Spēlētāja ziņojums par C’Thun pamatni Blizzard forumā](https://us.forums.blizzard.com/en/wow/t/atiesh-the-befouled-greatstaff/1603148)

## Pārbaudes bez spēles klienta

- `Test-QuestObjectLootNative.ps1 -AtieshLegacyQuest` sākotnējā datu kopā atkārtoja pamatnes trūkumu. Izolētā datubāzē divkārša migrācija izveidoja vienu ierakstu. Labotais tests izmantoja paša servera laupījuma ģenerēšanu un inventāra apstrādi ar C’Thun īsto tabulu, kā arī Anachronos pieņemšanas un nodošanas paketes. Svaigam tēlam 9251 pieņemšana un laupījums tika atteikts. Testa tēls ar sākotnējā rāmja nodotu kvestu saņēma pamatni. Ar pamatni vien nodošana tika atteikta. Kad izolētajā testa inventārā bija arī vēsturiskā zižļa galva, nodošana patērēja abas detaļas un atvēra maga nākamo uzdevumu. Tests neizspēlēja AQ40 cīņu vai nākamo Stratholme posmu.
- Halls of Reflection atkārtotā `Test-QuestObjectLootNative.ps1 -HallsOfReflectionQuest` pārbaude izgāja abām frakcijām Normal un Heroic režīmā. Visi četri servera testi sasniedza kvesta nodošanu, un Horde Normal pārbaude apstiprināja atsākšanu no sestā viļņa pēc Falric un saglabātas instances ielādes.

Pirmajā Atiesh testa sagatavē bija iekļauts vizuālais ieraksts no 30052 bez tā saistītā mērķa. Ielādētājs mēģināja dzēst šķietami bāreņa ierakstu, bet izolētā testa lasīšanas režīms noraidīja šo darbību. Otrais sākotnējo datu tests ar visu attiecīgo 30052 ierakstu un labotā datu pārbaude vairs neradīja šo diagnostiku.

## Izvietošana

Kanoniskais atjauninātājs izpildīja `2026_12_03_03_atiesh_legacy_base.sql` ar SHA-1 `C7E46A616C9A4B2A7A79077C73E1A7320597E8B2`. Serveris sasniedza `ready` un korekti apstājās bez jaunām avārijām, DB kļūdām vai brīdinājumiem. Automātiskā drošības pārbaude noraidīja atsevišķu tiešās datubāzes nolasīšanas komandu. Kanoniskās piemērošanas pierādījums ir atjauninātāja žurnāls. Precīzā rinda un migrācijas atkārtojamība pārbaudītas izolētajā datubāzē.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-03-atiesh-legacy` glabājas diagnostikas oriģināli, 76 pārbaudītas SHA-256 kontrolsummas un tīrīšanas saraksts. Pagaidu testu izvadēm atbrīvots 1 451 753 241 baits.
