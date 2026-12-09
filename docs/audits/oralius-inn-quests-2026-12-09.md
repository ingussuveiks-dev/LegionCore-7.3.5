# Oralius kvesti Upper Blackrock Spire

*Oralius’ Adventure* 37148 un *Flamefly Trap* 37244 bija saistīti ar
Oralius 88024, taču aktierim nebija izvietojuma. Atjaunoju piedāvājumu un
nodošanu esošajā Lunarfall un Frostwall viesu rotācijā. Oralius vieta
viesnīcā un rotācijas diena ir rekonstruētas. Dienas kvesta teksts prasa
vēl vienu jāņtārpiņu. Darba datos tas tagad atveras pēc pirmreizējā
kvesta atlīdzības. [Oralius un sākuma kvests](https://warcraft.wiki.gg/wiki/Oralius%27_Adventure) · [Dienas kvesta apraksts](https://www.wowhead.com/quest%3D37244/flamefly-trap)

WoD `gameobject.sql` arhīva rinda 5644018 un darba rinda 105290
novieto *Bottled Flamefly* 237481 pie `206.85, -308.434, 78.8801`,
ar pagriezienu 0 kartē 1358. Saglabāju vietu, fāzi, slēdzeni 1691 un
laupījuma avotu 56773. Abi kvesti izmanto vienu personīgo
*Spire Flamefly* 118650 un parasto Warlord Zaela 77120 nāves ieskaiti.
[Upper Blackrock Spire priekšmeta pieraksts](https://www.wowhead.com/ptr-2/zone%3D7307/upper-blackrock-spire)

Abiem kvestiem saglabāju Normal un Heroic pieeju, ko nodrošina īstā
izvietojuma maska un darba laupījuma rinda. Vēsturiskie komentāri par
dienas kvesta **priekšmeta** pieejamību Normal režīmā atšķiras. Pārbaudē
ar sākotnēji pieļauto Mythic režīmu lāde neparādījās. Trūkst 7.3.5
ieraksta, kas šai lādei apstiprinātu Mythic izvietojumu. Gala pārbaudē
Mythic režīmā apstiprināts gan lādes trūkums, gan tas, ka Zaela nāve
neieskaita abus kvesta variantus. [Atšķirīgie spēlētāju ziņojumi](https://www.wowhead.com/quest%3D37244/flamefly-trap#comments)

Servera pārbaudē Alliance pirmreizējais kvests sasniedza atlīdzību
Normal režīmā. Alliance dienas un abi Horde kvesti sasniedza atlīdzību
Heroic režīmā. Pārbaudīju abos virzienos sakārtotus mērķus, priekšmeta
noņemšanu pēc atteikšanās, nodošanu pēc rotācijas maiņas un dienas
atiestati. Normal grupā divi tiesīgi spēlētāji katrs saņēma savu
priekšmetu un kopīgo ieskaiti pēc mājdzīvnieka pēdējā sitiena.
Pārējās deviņas viesu pārbaudes palika sekmīgas.
[Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Klientā vēl jāpārbauda Oralius attēlojums un pilns maršruts līdz
atlīdzībai, ieskaitot iešanu no kastes līdz Zaela un viņas kaujas gaitu.

Divas privātās SQL piemērošanas deva vienādus datus bez brīdinājumiem.
Darba MySQL reģistrēja 49. migrāciju kā `RELEASED` ar normalizēto
SHA-1 `D2570D6B22D8B755AD86A6238CFDA96ED6957530`. Darba abi serveri
un privātā MariaDB noslēdzās ar kodu 0. Darba `worldserver.exe`
SHA-256 ir `4B6D1909060A6EDC18BEF0564E95BF06D3B85768723CBEF8AA2A8E79017F16FD`.
Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai
`DBErrors.log` ierakstu. Esošais kļūdu žurnāls saglabāts.

`fixed/2026-12-09-oralius-inn-quests/` glabā 66 diagnostikas kopijas.
Manifesta SHA-256 ir `B88E0132B75DFFD1E99F57B186D74247BA666E948A786DB9016A161F86C357FB`.
Izdzēsu 16 pagaidu būves failus, atbrīvojot 1 993 776 395 baitus.
Dzēšanas manifesta SHA-256 ir `6200A6F2FB099052068674E7C1FAD65F364237C88E7762D796729D614D560CF3`.
Saglabāta iepriekšējās būves atrites kopija.
