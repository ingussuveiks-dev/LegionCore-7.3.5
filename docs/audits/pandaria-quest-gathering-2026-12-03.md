# Pandaria kvesta vākšanas objekti

Septiņu kvestu vākšanas objektiem kartē 870 bija oriģinālie novietojumi, kvesta priekšmetu marķieri un 26972 slēdzene 259. Sešās faktiskajās laupījuma atslēgās trūka vajadzīgās rindas. Daļa rindu atradās zem objekta veidnes ID. Vienai no tām bija arī `LootMode=0`. Vietējā 5.4.8 bāze apstiprina priekšmetu un vākšanas objektu pārus. Migrācija saglabā Legion atslēgas, tostarp Solidified Amber 212902 atslēgu un Volatile Blooms Legion daudzumu 4–7.

| Kvests | Objekts | Laupījuma atslēga |
| --- | --- | --- |
| 29581 The Golden Dream | 209987 Dreamleaf Bush | 40747 |
| 30130 Herbal Remedies un 30351 Lotus Tea | 210209 Imperial Lotus | 41153 |
| 30479 A Gift For Gina | 211025 Goldenfire Orchid | 41463 |
| 30790 Golgoss Hungers | 211517 un 211518 Snarlvine | 41640 |
| 30943 Handle With Care | 211684 Volatile Blooms | 42013 |
| 31086 Blood of Ancients | 212902 Solidified Amber | 212902 |

- Type 50 objekti izmantoti caur esošo `QuestLootChest` vākšanas ceļu. Tas pārbauda reālo aktīvo kvestu, laupījuma atbilstību un sūta objekta aktivizācijas, spīduma un atlasāmības karodziņus. Imperial Lotus saglabā vienu kopīgu vākšanas avotu abām frakcijām. Viena Lotus kvesta atmešana atstāj kopīgo lapu inventārā.
- Izolētā pārbaude pēc laupījuma atjaunošanas atklāja, ka Imperial Lotus mēģina izsaukt neesošu burvestību 42231. Arī Goldenfire Orchid, Volatile Blooms un Solidified Amber bija izmantots burvestības lauks ar ID 24982. Hotfix katalogā abi ir uzraksti *Harvesting* un *Gathering*. Spell 24982 klienta katalogā ir *Remove Trick or Treat*. Labojums pārvieto četrus ID uz ievades teksta lauku. Zonde apstiprināja faktiskos `BroadcastText` ierakstus un nolasīja tos pareizajā veidnes laukā.
- Gala native pārbaude visiem septiņiem kvestiem izpildīja pieņemšanu no faktiskā izsniedzēja, vākšanu ar 259 slēdzenes burvestību, laupījuma paketes, atmešanu, atkārtotu pieņemšanu un atlīdzības paketi. Tā pārbaudīja abas Lotus frakcijas un visus avotus, ieskaitot abus Snarlvine modeļus. Gina 366230 bija sasniedzama Halfhill tirgū ar spēlētāja 6824 bāzes fāzi. Esošais 6800 ieraksts vietējā 26972 `Phase` katalogā neeksistē, tāpēc dzimtais ielādētājs to izlaida un saņēmēja dati nebija jāmaina. Izdevās arī 18 iepriekšējās kopīgo objektu, Plague Tangle spēlētāja un mājdzīvnieka, spaiņa, tīstokļu un Hyjal pārbaudes.
- Darba serveris ielādēja `2026_12_03_10_pandaria_quest_gathering.sql` un beidza darbu ar kodu 0. Darba MySQL `RELEASED` SHA-1 ir `C2244D91D758A2CE1BD9B5A40E852B22D515F894`. Gala sasaistē `IsImperialLotus`, `GetRequiredLootQuest` un `ActivateToQuest` nāk no `game:GameObject.obj`. Kanoniskā `worldserver.exe` SHA-256 ir `1F19FE824E7E12B50159707C5F3547CAE3BB7E0FD04168DAB971CE532C63B06E`. Gala pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju.

Klientā vēl jāpārbauda vākšanas noformējums un divu spēlētāju paralēla vākšana.
