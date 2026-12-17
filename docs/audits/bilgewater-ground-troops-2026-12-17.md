# Ready the Ground Troops pārbaude

**Ready the Ground Troops** (26374) ir salabots. Atvērti paliek **92** gadījumi. [Iepriekšējais audits](deepholm-diplomacy-2026-12-17.md)

| Iepriekšējā kārta | Vēl atvērti |
| --- | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 59 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 31 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 |

Visas 15 esošās AWOL Grunt `42646` vietas Bilgewater Harbor izmantoja `80017` spell-click, bet burvestībai trūka servera darbības un kvesta ieskaites. Saglabāta 7.3.5 *Chewing Out* burvestība ar 2,5 sekunžu metienu un 10 jardu diapazonu, kā arī esošā `80109` aura un atgriešanās laiks. Atjaunota viena ieskaite `42893` par izvēlēto gruntu pēc paklausīšanas vai padošanās ap 30% dzīvības. Sitiens, kas citādi nogalinātu gruntu, beidz cīņu ar padošanos. Padošanos var panākt spēlētājs vai viņa kontrolētais kaujas sabiedrotais. [Kvesta mērķis](https://www.wowhead.com/ptr/quest=26374/ready-the-ground-troops) · [Burvestība un padošanās](https://www.wowhead.com/ptr/spell=80017/chewing-out)

Sākotnējā pārbaude reproducēja klikšķi bez ieskaites. Servera regresijā Ordas tēls sāka kvestu pie Krogg pēc *Where Is My Warfleet?*, saņēma 12 ieskaites par gruntu pārliecināšanu un nodeva kvestu. Pārbaudīta tūlītēja paklausīšana, padošanās pēc saimnieka mājdzīvnieka sitiena, trešās personas sitiens bez progresa, klikšķa atkārtošana, blakus esošā grunta aizsardzība, pārtraukts metiens un kvesta atmešana ar vēl nepabeigtu metienu. [NativeBilgewaterGroundTroops.cpp](../../tools/tests/NativeBilgewaterGroundTroops.cpp)

Pretošanās varbūtība iestatīta uz 20%, un pēc sveiciena ir divu sekunžu pauze līdz aiziešanai. Precīza sākotnējā varbūtība, pauze un mijiedarbības animācija spēles klientā vēl jāpārbauda.

Gala sasaistes kartē `AddSC_awol_grunts` ir no jaunā `awol_grunts.obj`, un `AddKalimdorScripts` ir no atjaunotā ielādētāja. Darba servera izpildfaila SHA-256 ir `1DE291072156E08CC486AB34E56C28B37CA4CC76EA3EF2E829A4723CDF61BC41`. Migrācija `2026_12_17_17_bilgewater_awol_grunts.sql` ir `RELEASED` ar SHA-1 `F836A2999D90557ABB91C0251A7238D8E3F42C2E`. Darba serveris startēja un pabeidza darbu ar kodu 0 bez jaunām kļūdām, brīdinājumiem vai avārijām. Izolētā MariaDB pabeidza darbu ar kodu 0.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-93/diagnostics` saglabāti 76 faili ar pārbaudītām kontrolsummām. Arhīva manifesta SHA-256 ir `EC00E3CA3F5141FA5F52E1BD9F03566D03B4614F18C86AF7110956C5827F443E`. Dzēsti desmit aizstāti būvējuma faili, atbrīvojot 380 296 149 baitus. Dzēsto failu manifesta SHA-256 ir `25D091EF6F1E43BBFC016FFD568DA60D4669A79F2A9311107A01B0BC51D68E2D`.
