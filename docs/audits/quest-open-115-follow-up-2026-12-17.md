# Turpinājums 115 atvērtajiem kvestiem

Turpmākā pārbaudē pabeigti vēl četri ieraksti, un atvērti paliek 99. [Jaunākais audits](quest-open-103-follow-up-2026-12-17.md)

No sākotnējiem **115** atvērtajiem ierakstiem **11 salaboti un pārbaudīti** un **viens pārbaudīts ar jau esošajiem datiem**. Atvērti paliek **103**. Skaitļi attiecas uz audita ierakstiem. Spēlētāja pilna izspēle klientā vēl jāpārbauda.

| Sākotnējā kārta | Sākumā atvērti | Šajā turpinājumā pārbaudīti | Vēl atvērti |
| --- | ---: | ---: | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 72 | 4 | 68 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 41 | 8 | 33 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 | 0 | 2 |

| Pabeigtie audita ieraksti | Pārbaudītā gaita |
| --- | --- |
| 27899, 28198, 34034, 35837, 35861, 35876, 35988 | Sešu trūkstošo Uldum un Draenor saņēmēju atjaunošana, pieņemšana, nodošana un attiecīgie nākamie piedāvājumi. [Pierādījumi](uldum-draenor-delivery-receivers-2026-12-17.md) |
| 29236 | Thysta transports, sava Bwemba pēc ierašanās, atlīdzība un *Voodoo Zombies*. [Pierādījumi](hardwrench-bwemba-arrival-2026-12-17.md) |
| 31067, 31340 | Azzix nogalināšana un Sheepie apskate līdz nodošanai abām frakcijām. [Pierādījumi](pandaria-quest-targets-2026-12-17.md) |
| 27659 | Visu trīs portālu ierīču piekļuves nosacījumi, novājināto pretinieku nāves un atlīdzība. [Pierādījumi](twilight-portal-overload-2026-12-17.md) |
| 10426 | Desmit īstas *Energy Field Modulator* lietošanas, mērķu pārveidošana un nogalināšana, nodošana un **10427** piedāvājums. Pārbaudīts arī **10190** ar mājdzīvnieku. [Pārbaudes kods](../../tools/tests/NetherstormTransformsNative.cpp) · [Iepriekšējais audits](level-60-70-quests-2026-12-01.md#netherstorm-pārvērtības-10190-un-10426) |

## Turpināmais darbs

- **27747/28872 Total War.** Darba datos ir četri `206195` novietojumi ar piecu minūšu atjaunošanos. Lokālajā TrinityCore vēsturē atrasti papildu 27326 novietojumi. Legion 26972 `86855` ir divu sekunžu lietošana ar īsto `86872` objekta efektu. Otrais izsauktais `86871` klienta katalogā trūkst. Jāsaglabā sākotnējais kega objekts un jāpierāda vienreizēja ieskaite pēc sekmīgas īstā kega lietošanas abos kvestos. [Sākotnējais kvests](https://www.wowhead.com/quest=27747/total-war) · [Dienas variants](https://www.wowhead.com/quest=28872/total-war)
- **32708, 32640 un 32641.** Legion datos `138054` lieto trīs `94221`, un darba kartē jau ir deviņi akmeņi, katrs piesaistīts savam pretiniekam. `32708` prasa atsevišķu Echo of Kros izsaukšanas `70514` ieskaiti un īstu nāvi. `139912` ir divi nedēļas kvesta pabeigšanas efekti. Vēl jāizseko `32707` atlīdzības auras iedarbinātais `140175` un jāpārbauda trīs akmeņu patēriņš pie reālas izsaukšanas. Nedēļas kvestos jāapstiprina ieskaite par īstām uzvarām. [Kros kvests](https://www.wowhead.com/quest=32708/setting-the-trap)
- **34337 The Giant Cauldron**, **28613 See You on the Other Side!** un **29335 Into Slashing Winds**. Atrodami galamērķu klienta marķieri. Vēsturiskā gaita piesaista saņēmēju attiecīgi Choluna transportam, Maker’s Ascent ainai un Thrall gaisa elementāļu ievadam. Jāatjauno šie posmi līdz ar saņēmēju. [Choluna](https://www.wowhead.com/quest=34337/the-giant-cauldron) · [Maker’s Ascent](https://warcraft.wiki.gg/wiki/See_You_on_the_Other_Side%21) · [Cyclonas](https://warcraft.wiki.gg/wiki/Cyclonas)
- **36219, 36280, 36281 un 36282.** Visi četri *The Ring of Blood* varianti datos sasaistīti ar vienu garnizona paziņojumu. Gurgthock novietojuma kandidāts pārbaudīts kartē. Vēl jāatjauno atbilstošā kampaņas varianta piedāvājums un jānovērš vairāku variantu vienlaicīga pieņemšana ar savstarpēju progresijas apiešanu. [Kampaņas secība](https://www.wowhead.com/guide/the-garrison-campaign-troubleshooter-fixing-incomplete-campaigns-3302)
- **37644 un 37645.** Darba petu komandu tabulā ir sākotnējo un vēlāk izmantoto Gnawface, Carrotus Maximus un Gorefu sugu kandidāti. Attiecīgie tēli darba kartēs nav izvietoti. Priekšmetam `116378` jānāk no īstas uzvaras garnizona dienas pretinieku rotācijā. Vēl jāizseko izaicinājuma sākšana, rotācija un uzvaras atlīdzība abās frakcijās. [Priekšmeta izcelsme](https://www.wowhead.com/item=116378/mark-of-pet-mastery) · [Ordas izaicinājuma sākšana](https://www.wowhead.com/ptr/quest=37645/mastering-the-menagerie)

## Darba serveris un diagnostika

Darba `worldserver.exe` gala SHA-256 ir `31FACB55ED69F24529DDBA6F0D6ED83F80F7672A31EF97B0A537590AB9A39332`. Izolētie darba servera starti sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Kanoniskā `Crashes` mape tukša. Iepriekšējais jauktais `DBErrors.log` saglabāts ar 15 659 baitiem. 10426 atkārtotajam testam izolētajā datubāzē ielādētas divas jau darba bāzē esošas Manaforge skripta saites, kuru vecajā kopijā trūka. Pārbaudes MariaDB process beidza darbu ar kodu 0. Tās diagnostikā saglabāti pārtrūkušo savienojumu brīdinājumi trīs testa procesu avāriju laikā. Attiecīgie gala testi pēc testa rīka labojumiem beidzās bez jauniem brīdinājumiem.

`build-extractors/bin/Release/fixed/2026-12-17-follow-up-115/diagnostics` arhīvā saglabāts 551 fails ar pārbaudītām oriģinālo baitu kontrolsummām. Manifesta SHA-256 ir `8A0B0018E36D6E715A5D69407BBE2ADB37779E8C5EAD1416B3BD3C12F526A584`. Noņemtas 34 pārbaudes un dublējošas sasaistes izejas ar kopējo apjomu **1 386 441 981 baits**. Dzēsto failu manifests, jaunākās rollback kopijas un turpmākajai gala sasaistei vajadzīgie `.obj` ir saglabāti.
