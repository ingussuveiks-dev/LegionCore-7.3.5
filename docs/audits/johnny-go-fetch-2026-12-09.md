# Johnny Awesome un Go Fetch Auchindoun

*Go Fetch* 37146 jau bija piesaistīts Johnny Awesome 88022 kā
piedāvātājam un saņēmējam, taču viņam trūka aktīva Lunarfall un Frostwall
izvietojuma. Kvests prasa vienu Nightmare Bell 118648 un īstu Teron’gor
77734 nāves ieskaiti. Atjaunoju piedāvājumu un nodošanu esošajā viesu
rotācijā. Johnny stāvvieta un diena šajā rotācijā rekonstruētas.
[Kvesta mērķi un laikabiedru pieraksti](https://www.wowhead.com/quest%3D37146/go-fetch)

Hellscream WoD objekta rindā 83194200 un LegionCore-Reforged objekta
rindā 25800023 ir vienādas koordinātas un orientācija priekš 237479
Auchindoun kartē 1182. Atjaunotais izvietojums ir
`1734.24, 2793.38, 40.643` ar orientāciju `6.21213`. Kvestam jau bija
kartes punkts `1734, 2793`. Saglabāju slēdzeni 1691 un priekšmeta avotu
56771. Tā esošais laupījuma režīms 1 un laikabiedru norādes pamato Normal
ceļu. Pārbaudītā pieeja izmanto kartes grīdu zem vēsturiskā objekta.
[LegionCore-Reforged izvietojums](https://api.github.com/repos/Titans-Project/LegionCore-Reforged/git/blobs/51e52bf1c140a6959a9a76d54cf2b51e1f9a55b5)

Izolētajā serverī abas frakcijas pieņēma kvestu pie Johnny, atvēra bell
objektu ar sākotnējo atvēršanas burvestību un parasto laupījuma paketi,
ieskaitīja Teron’gor un saņēma Crate of Valuable Treasures 119042.
Pārbaudīju priekšmetu pirms bosa un bosu pirms priekšmeta, kā arī
personīgo laupījumu un ieskaiti diviem tiesīgiem grupas biedriem pēc
mājdzīvnieka pēdējā sitiena. Svešs spēlētājs laupījumu nesaņēma.
Heroic pārbaudē objekts neparādījās un bosa nāve Go Fetch neieskaitījās.
Pārbaudīju atmešanu, atkārtotu pieņemšanu, nodošanu pēc rotācijas maiņas
un dienas atiestati. Iepriekšējo piecu viesu pārbaudes palika sekmīgas.
[Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Privātā SQL piemērošana divreiz deva vienādus datus bez brīdinājumiem.
Klientā vēl jāpārbauda Johnny un zvana attēlojums, pieeja zvanam un
pilns instances maršruts.

Darba MySQL reģistrēja migrāciju 45 kā `RELEASED` ar normalizēto
SHA-1 `C7E6C43C3D27B02A2112741F7609B0B099D54C70`. Darba datos nolasītais
objekts un laupījuma sasaiste sakrita ar testa datiem. Abi darba serveri
ar izvietoto `worldserver.exe` (SHA-256
`98C859DBAF0F5672B6483E5C43BAFD352AD4D2129ABB6C77055FD0F721C5B98E`)
un izolētā MariaDB korekti noslēdzās ar kodu 0. Nebija jaunu servera
kļūdu, brīdinājumu, avāriju vai `DBErrors.log` ierakstu.

Arhīvā `fixed/2026-12-09-johnny-go-fetch/` ir 41 pārbaudīta diagnostikas
kopija. Manifesta SHA-256 ir
`2E4BF514B1E155D90AD5BC695EE69148AD713D3027C45A9B8660952586D23FD7`.
Noņēmu 16 testa būves failus, atbrīvojot 1 993 446 160 baitus. Dzēšanas
manifesta SHA-256 ir
`6A73589C2B93D5F17C43FF0A12BBA35D7CFA294F91C4BBD83AF053A2DCCE8BAC`.
