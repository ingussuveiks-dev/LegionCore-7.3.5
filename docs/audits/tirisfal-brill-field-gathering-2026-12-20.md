# Brill un Tirisfal tīrumu kvestu materiāli

Deviņiem aktīviem kvestiem pēc atmešanas somā palika savāktie materiāli. Izņemšanas ceļš tagad izmanto šo kvestu mērķu daudzumus un saglabā otra joprojām pieņemtā varianta vajadzīgos priekšmetus.

| Kvests | Materiāls | Daudzums |
|---|---|---:|
| Fields of Grief 24975 | Tirisfal Pumpkin 2846 | 10 |
| The Chill of Death 24988 | Duskbat Pelt 2876 | 5 |
| Darkhound Pounding 24990 | Darkhound Blood 2858 | 5 |
| Doom Weed 24994 | Doom Weed 13702 | 10 |
| Off the Scales 24995 | Vile Fin Scale 2859 | 5 |
| Graverobbers 24997 | Notched Rib 2834 | 6 |
| Maggot Eye 24998 | Maggot Eye’s Paw 3635 | 1 |
| A Little Oomph 25013 | Viscous Ichor 2872 | 4 |
| Gordo’s Task 25038 | Gloom Weed 12737 | 3 |

Pirms labojuma īsts laupījums atveidoja materiālu palikšanu visos deviņos kvestos. Pēc labojuma serverī atkārtoti savāca vajadzīgo daudzumu un pie paredzētajiem saņēmējiem saņēma atlīdzību. *Graverobbers* pārbaudīti astoņi graverobberi, pieci mongreli un īpašnieka ieskaite par peta pēdējo sitienu. Vecā astoņu ribu un jaunā sešu ribu varianta pārbaudēs abi atmešanas virzieni saglabāja vajadzīgo daudzumu, arī ar daļēju krājumu. *Maggot Eye* atvērās pēc *Graverobbers* atlīdzības. Īstā *Doom Weed* atlīdzība atvēra *Off the Scales*. *A Little Oomph* priekšnoteikumu zonde pārbaudīja ar izolēti sagatavotu 25056 atlīdzības ierakstu. [Brill zonde](../../tools/tests/NativeTirisfalBrillGathering.cpp)

Ķirbji un abi augi savākti no oriģinālajiem objektiem ar slēdzenēm 43 un 259 un parasto laupījuma pieprasījumu. Zonde paātrināja atkārtotai savākšanai vajadzīgā objekta atjaunošanu izolētajā kartē. Pirmajā kontrolē testam trūka divu *Graverobbers* kaujas mērķu un laika, kurā tukšs ķirbis pāriet atjaunošanas stāvoklī. Pēc zondes precizēšanas kontroles atveidoja veco kļūdu līdz atlīdzībām. Izgāja labotās un pēc izvietošanas atkārtotās pārbaudes, trīs iepriekšējie Tirisfal kvesti un pieci iepriekšējie Mulgore kvesti. Klienta izspēle vēl jāpārbauda. [Tīrumu zonde](../../tools/tests/NativeTirisfalFieldGathering.cpp)

Izvietotā EXE SHA-256 ir `741EE6205FAAFC48C0C7F6EACC818F26C9ABAE5C7271BA061C94470833ABBE03`. Darba serveris sasniedza gatavību un korekti izslēdzās ar kodu 0. Pēc izvietošanas zondēs un darba startā nebija jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu. Izolētajā testa datubāzē no pārbaudēm palikušo ierakstu skaits pēc sakopšanas bija 0. [PE pārbaude](../../tools/tests/verify_tirisfal_gathering_release.py)

Arhīvā `fixed/2026-12-20-tirisfal-brill-field` saglabātas 188 datnes. Arhīva manifesta SHA-256 ir `1D5818D82AFFB5AA3C8CC9AA1661784E852F86F0E02ADF56AFEDE22519394B71`. Izņemtas 22 būves un novecojušas atrites datnes ar 760 593 875 baitiem. Dzēšanas manifesta SHA-256 ir `0D02078C0976805B8676D2B345D20D23B04D1FBD8495BDB63AB6DA45D759CE8E`. Saglabāti divi jaunākie atrites pāri.
