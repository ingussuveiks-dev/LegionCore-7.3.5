# Keep Them off the Front pārbaude

**Keep Them off the Front** (26755) ir salabots un uzlikts darba serverī. Atvērti paliek **94** gadījumi. [Iepriekšējais audits](deepholm-rally-2026-12-17.md)

| Iepriekšējā kārta | Vēl atvērti |
| --- | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 60 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 32 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 |

Sākotnējā pārbaude apstiprināja, ka abas frakcijas var pieņemt kvestu pie Pyrium pēc `26632`, bet Earthen Catapult `43952` trūka šaušanas spējas. Iekāpšanai saglabāta oriģinālā burvestība `82261` un tās viena vadītāja vieta (`1009`/`8327`). Dublētais vispārīgais iekāpšanas ieraksts noņemts. Vadītāja vieta ir pieejama tuvumā esošam dzīvam spēlētājam ar aktīvu kvestu, kad tā ir brīva. [Kvesta mērķis](https://www.wowhead.com/quest=26755/keep-them-off-the-front) · [Earthen Catapult](https://warcraft.wiki.gg/wiki/Earthen_Catapult)

Šāviens izmanto 7.3.5 `82294` trajektoriju un `82297` triecienu ar sākotnējo bojājumu un atgrūšanu. Nāvējošs trāpījums vietējam Fungal Terror `43954` vai Stone Trogg Reinforcement `43960` dod vienu ieskaiti `43978` faktiskajam vadītājam. Ieskaiti pārbauda pret tā paša uzņemtā kvesta stāvokli, un šāviens netiek pārnests uz nākamo vadītāju.

Servera regresijā abas frakcijas tika līdz 30 ieskaitēm, atlīdzībai un `26762` pieņemšanai pie Pyrium. Tā izmantoja divas katapultas to sākotnējās vietās. Fungal Terror centrs ir nedaudz aiz 100 jardu robežas, tāpēc pārbaudē trāpījumu deva šāviens tā tuvākajā pusē. Pārbaudīta arī aizņemtas vietas aizsardzība, uz kājām nogalināts mērķis bez ieskaites, vadītāja maiņa, kvesta atmešana ar lidojošu šāvienu un atkārtota pieņemšana. Ātrā atkārtotā iekāpšanā tests sākotnēji uzskrēja oriģinālajam burvestības atdzišanas laikam. Gala tests sagaidīja tā beigas un saglabāja sākotnējo atdzišanu. Spēles klientā vēl jāapstiprina pogas attēlojums, tēmēšana un trieciena animācija. [NativeNeedlerockCatapult.cpp](../../tools/tests/NativeNeedlerockCatapult.cpp)

Pārbaudīti gala sasaistes ievades faili, darba servera kopija un migrācija `2026_12_17_15_needlerock_catapult.sql` ar statusu `RELEASED` un SHA-1 `E3E1C7278751A42AC34B5A05A2FF3CFB65FB76DB`. Darba servera izpildfaila SHA-256 ir `D845CC5817D67B7B8E1B53B26833B06F6D450B27508F04F82D7AEAB2B2250BF3`. Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Iepriekšējais jauktais kļūdu žurnāls saglabāts.

Izolētā MariaDB pabeidza darbu ar kodu 0. Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-95/diagnostics` saglabāti 211 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `236D39502116F084BA9FDB7EBA2BE2295C6DF7059F74E3739A4268D0CCDF3D31`. Dzēsti seši aizstāti būvējuma faili, atbrīvojot 353 862 793 baitus. Dzēsto failu manifesta SHA-256 ir `68D92F3A8584159363E4958812B99DC3DDE64DC6D13A8E529124A2D1A4EC2378`. Saglabāti gala sasaistes objektu faili, regresijas avots un iepriekšējā izpildfaila atjaunošanas kopija.
