# Lost Isles laupījuma priekšmeti pēc kvesta atmešanas

Bāzes pārbaude apstiprināja, ka pēc četru Lost Isles kvestu atmešanas somā palika no līķiem savāktie priekšmeti. Darba datos šie priekšmeti ir katra konkrētā kvesta mērķi. Labojums izmanto esošo kvesta atmešanas apstrādi un izņem savākto daudzumu līdz mērķī prasītajam skaitam.

| Kvests | Pārbaudītais laupījums |
| --- | --- |
| 24816 *Who’s Top of the Food Chain Now?* | Pieci `50381` no Ravenous Lurker |
| 24859 *Naga Hide* | Pieci `50437` no Vashj’elan Warrior, arī pēc mājdzīvnieka pēdējā sitiena |
| 24954 *Children of a Turtle God* | Pieci `52035` no Child of Volcanoth |
| 25093 *The Heads of the SI:7* | Pa vienam `52346`, `52347` un `52349` no trim SI:7 komandieriem |

Servera pārbaudē izmantoti īstie Lost Isles novietojumi, fāzes, kvesta pieņemšana, līķa laupījums un atlīdzība. Iepriekšējo kvestu atlīdzības sagatavotas kā sākuma stāvoklis. Atmetot pirmos trīs kvestus pēc daļējas savākšanas un `25093` pēc visu trīs priekšmetu paņemšanas, somas tika iztīrītas. Pēc atkārtotas pieņemšanas un pilnas savākšanas oriģinālie saņēmēji piešķīra atlīdzību un patērēja priekšmetus. Grupas laupījums un klienta izspēle paliek atsevišķas pārbaudes. [Servera pārbaude](../../tools/tests/NativeLostIslesGathering.cpp)

Darba `worldserver.exe` ar SHA-256 `470B4F43F033CDBE1BBDC62DD09F484CC42BB2C928505F2F5D7E437E1256D228` satur jaunos izņemšanas noteikumus. Iepriekšējais *Skull Rock* servera tests izgāja ar jaunā būvējuma gala sasaistes objektu. Pārbaudīta arī iepriekšējā *Fizzled* piesaiste. Darba starts un korekta izslēgšana beidzās bez jauniem avāriju, brīdinājumu vai `DBErrors.log` ierakstiem.

Arhīvā `fixed/2026-12-20-lost-isles-gathering` saglabātas 138 datnes. Arhīva manifesta SHA-256 ir `C278B2F2EF542985287AA6E32610032BF140E3C0F27EFE3933B53F2377A96F2F`. Izņemtas desmit liekas pagaidu un vecākās atrites datnes ar 490 692 169 baitiem. Dzēšanas manifesta SHA-256 ir `4B9CA53F2B3C66877764EC2A9F1CF87EE54A4997EC45AE877A9512554B11B35E`. Saglabāti divi jaunākie atrites pāri un gala sasaistes `Player.obj`.
