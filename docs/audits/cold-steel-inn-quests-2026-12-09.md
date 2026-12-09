# Cold Steel kvesti Grimrail Depot

*Cold Steel* 37151 un *Cold Steel Part II* 37209 bija saistīti ar
John J. Keeshan 88026. Aktierim trūka izvietojuma. Viņš tagad ir abu
frakciju viesu rotācijā ar rekonstruētu stāvvietu un rotācijas dienu.
Dienas kvests atveras pēc pirmreizējā kvesta atlīdzības.
[Pirmreizējais kvests](https://www.wowhead.com/quest%3D37151/cold-steel) · [Dienas kvests](https://warcraft.wiki.gg/wiki/Cold_Steel_Part_II)

WoD `gameobject.sql` arhīva rindas 83194320 un 83194321 sakrīt ar
darba izvietojumiem 25700083 un 25700084 kartē 1208. Viens *Iron
Autocannon* 237484 atrodas uz vilciena pie `1656.75, 1836.93, 109.747`,
otrs avārijas vietā pie `-2366.62, -1834.82, 9.57157`. Abiem saglabāts
pagrieziens 5,31828, kopīgā fāze, slēdzene 1691 un laupījuma tabula
56776. Vēsturiskie spēlētāju ziņojumi apraksta paņemšanu pie Nitrogg
un atsevišķu paņemšanu pēc vilciena avārijas. Saglabāju piekļuvi
Normal, Heroic un Mythic atbilstoši darba izvietojumu un laupījuma
maskām. Komentāri par dienas kvesta priekšmeta pieejamību Normal režīmā
atšķiras. [Abas vietas un Mythic ziņojums](https://www.wowhead.com/quest%3D37151/cold-steel#comments) · [Dienas kvesta komentāri](https://www.wowhead.com/quest%3D37209/cold-steel-part-ii#comments)

Abiem kvestiem vajag vienu personīgo *Iron Autocannon* 118653 un
Skylord Tovra 80005 nāves ieskaiti.

Pirmajā pilnajā priekšpārbaudē Rakun 80004 izsauca Tovra, taču viņa
neiekāpa. 26972 transportlīdzeklim 3571 ir viena sēdvieta ar indeksu 0
un veidni 14215. Darba rinda Tovra norādīja indeksu 1. Migrācija labo
šo vienu rindu un saglabā pasažiera veidni un savienošanas burvestību.
Izolētā pārbaude pēc labojuma apstiprināja Tovra iekāpšanu, trīs īsto
Grom’kar Farseers nāves, Rakun ielidošanu, Tovra nokāpšanu un viņas
faktisko nāvi uz vilciena. Atkārtoti sekmīgas arī abas Lonika
pārbaudes ar to pašu gala pretinieku.
[Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Alliance pirmreizējā un dienas kvesta pārbaudē priekšmetu paņēmu
vilcienā pirms Tovra, attiecīgi Normal un Heroic režīmā. Abos Horde
Mythic maršrutos vispirms ieskaitīju Tovra, tad testa vidē pārvietoju
tēlu uz avārijas vietas objektu un paņēmu priekšmetu ar parasto
atvēršanas un laupījuma paketi. Abi ceļi sasniedza attiecīgi *Bloody
Bandanna* 118918 un *Box of Storied Treasures* 119036. Pārbaudīju priekšmeta
noņemšanu pēc atteikšanās, atkārtotu pieņemšanu, nodošanu pēc rotācijas
maiņas un dienas atiestati. Normal grupā katrs tiesīgais spēlētājs
saņēma savu priekšmetu un ieskaiti pēc mājdzīvnieka pēdējā sitiena.

2014. gada izspēles ierakstā apskatīju kadrus no Nitrogg posma ap
3:53–6:52, Tovra kaujas ap 7:16–10:11 un noslēguma ap 10:17–10:39.
Redzama cīņa uz vilciena un tai sekojošā avārijas aina. Atlasītajos
kadros nav redzama *Iron Autocannon* paņemšana. Klientā vēl jāpārbauda
ainas pabeigšanas pāreja uz avārijas vietu un pilns maršruts līdz
atlīdzībai. Testa pārvietošana apstiprina objekta darbību avārijas vietā.
[Nitrogg nodaļa](https://www.youtube.com/watch?v=NfedwXHSFmI&t=233s) · [Avārijas aina](https://www.youtube.com/watch?v=NfedwXHSFmI&t=617s)

Izolētās SQL migrācijas atkārtotas piemērošanas deva identiskus datus
bez brīdinājumiem. Agrākā testa ielādē trūka Rakun
`npc_spellclick_spells` un Grom’kar Farseer laupījuma rindu. Pēc šo
pašu darba datu ielādes testa diagnostika bija tīra.

Darba MySQL reģistrēja 52. migrāciju kā `RELEASED` ar normalizēto
SHA-1 `5663401F1DF81573920F8861AB59EB4BCAD6DDF1`. Darba datos
atkārtoti apstiprināju abus objektus, kvesta nosacījumus un Tovra
sēdvietu. Abi darba serveri un privātā MariaDB noslēdzās ar kodu 0.
Darba `worldserver.exe` SHA-256 ir
`F3EC4ADC1F734F713E5B916A254D46C19E0D5812738FCB4F79E8EB02C7736CF5`.
Gala pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai
`DBErrors.log` ierakstu. Esošais kļūdu žurnāls saglabāts.

`fixed/2026-12-09-cold-steel-inn-quests/` glabā 126 diagnostikas kopijas.
Manifesta SHA-256 ir `153F976846E95511DFB18892D82CEA9B871BAB2B582550FE7C1C172CE1956082`.
Izdzēsu 16 pagaidu būves failus, atbrīvojot 1 994 321 081 baitus.
Dzēšanas manifesta SHA-256 ir `B7C70703A25B902B46DFA0FDA1F452626BCECFCAEC78E5D4AB7A3BC52EAC32F8`.
Saglabāta iepriekšējās būves atrites kopija.
