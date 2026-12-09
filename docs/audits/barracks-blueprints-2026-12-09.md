# Build Your Barracks rasējumi (34461, 34587)

Horde kvesta rasējuma veidne 231012 un tās laupījuma rinda jau bija pieejama, bet nevienā Frostwall līmenī objekts nebija izvietots. Migrācija atjauno trīs izvietojumus pēc 7.3.5 kvesta 275371 kartes punktiem uz faktiski izmērītas grīdas. Saglabāts Lunarfall izvietojums 133282. Vēsturiskajos avotos atrasta darbības vieta un secība. Precīza sākotnējā objekta rotācija nav atgūta. [Build Your Barracks maršruts](https://www.wowhead.com/quest=34461/build-your-barracks) · [Rasējuma veidne](https://www.wowhead.com/object=231012/garrison-blueprint-barracks)

Abas veidnes izsniedz 111956 aktīvā kvesta īpašniekam. Īpašnieks var atkārtoti paņemt pazaudētu rasējumu līdz apgūšanai. Lunarfall izvietojuma divu stundu atjaunošanas laiku aizstāju ar tūlītēju atjaunošanu šim kvesta objektam. Vecā konfigurācija noraidīja likumīgo atkārtotās paņemšanas pieprasījumu un reģistrēja brīdinājumu par piekļuvi objektam atjaunošanas laikā. Pēc labojuma tas vairs neatkārtojās.

## Servera pārbaudes

- Ar iepriekšējām bibliotēkām apstiprināti trīs trūkstošie Horde izvietojumi un sākotnējā Alliance rasējuma darbība. Ar darba bibliotēkām visas četras kartes pārbaudītas ar `Test-QuestObjectLootNative.ps1 -BarracksBlueprint`. Pārbaudīta sākotnējā atvēršanas burvestība 6478, faktiskais laupījuma pieprasījums un atkārtojums, abu kritēriju ieskaite un rasējuma apgūšana ar 161384. Sveša garnizona viesis to nevarēja atvērt. Pēc apgūšanas jauna kopija vairs netika piedāvāta arī pēc mantas izņemšanas no somas. Rasējuma sākotnējai burvestībai ir nulles patēriņš, tādēļ lietošana pati mantu neizdzēš.
- Darba MySQL reģistrēja migrāciju `2026_12_09_05_barracks_blueprints.sql` kā `RELEASED` ar SHA-1 `3723539B8FC772F426A241BAF66DCE7746B573ED`. Izvietotais `worldserver.exe` SHA-256 ir `CEEEAB56B9313B6929D71BAF72EF34EF3F0F8014FE0187169A2E6A0C93541BA2`. Arhīvā saglabāta saite ar atkārtoti kompilēto `GameObject.obj` un atbilstošo `game.lib`.
- Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. `fixed/2026-12-09-barracks-blueprints/` pārbaudītas 233 diagnostikas kopijas. `manifest.json` SHA-256 ir `6417DB6C4804D9E0BCC3269D126BEA3E8CA46967524B7AD4FC2766AD56635631`. Izņemts 31 pagaidu fails, atbrīvojot 1 835 609 220 baitus. Iepriekšējā darba būve saglabāta kā jaunākā atkopšanas kopija.

Rasējuma redzamība klientā, būvniecības sākšana, gājiens uz laukumu, būves pabeigšana un abu kvestu nodošana ir atsevišķi pārbaudes posmi.
