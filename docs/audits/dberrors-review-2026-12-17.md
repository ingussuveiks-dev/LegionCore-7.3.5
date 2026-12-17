# DBErrors.log pārbaude 2026. gada 17. decembrī

Pārbaudītas visas 112 rindas ar 25 dažādiem ziņojumiem no 26. novembra līdz 17. decembrim. Darba žurnāla pārbaudītā versija bija 15 804 baitus gara ar SHA-256 `54096378511E987C3BAF2523E3E08F66677EFA3E110DC519FEB78492E0E73E24`. Aktīvais fails saglabāts, jo žurnālā ir vēl neatrisināti gadījumi. Tāda pati kopija ir lokālajā `build-extractors/bin/Release/fixed/2026-12-17-maelstrom-ritual-of-tides/DBErrors.before-client.log`. Avāriju mapē pārbaudes laikā failu nebija.

| Ziņojums | Rindas | Pārbaudes rezultāts |
| --- | ---: | --- |
| SmartAI 120144, reset saite 2 | 33 | Uzlikts 052568598. Reset darbība un kaujas slieksnis saglabāti, nederīgā saite noņemta. Darba startā kļūda neatkārtojās. [Audits](suspicious-villager-reset-2026-12-03.md) |
| SmartAI 27225 un 23689, saite 3 | 41 | Atjaunotas paredzētās Forgotten Rifleman un Proto-Drake darbības. Abi atkārtoti pārbaudīti servera pusē. [Audits](northrend-smart-links-2026-12-08.md) |
| Trūkstoši modeļi 27241, 27661 un 24258 | 10 | Visi desmit izvietojumi ar atbilstošiem Legion modeļiem ielādēti servera pārbaudē. [Audits](northrend-display-overrides-2026-12-08.md) |
| SmartAI 120156, saite 3 | 2 | Uzlikts d3c8ac849. Atbrīvošanas klikšķis un ieskaite pārbaudīti abām frakcijām. [Audits](rooksguard-release-2026-12-16.md) |
| SmartAI 102018, saite 4 | 1 | Atvadu replika un aizvākšana pārbaudīta servera pusē. Darba migrācija reģistrēta kā `RELEASED`. [Audits](ravenholdt-courier-farewell-2026-12-16.md) |
| SmartAI EventObject 502, saite 1 | 5 | Uzlikts a7189eee8. Darba dati apstiprina laboto saiti un saglabāto 113244 ieskaiti. Atkārtota pieeja objektam klientā vēl nav apstiprināta. [Audits](rogue-artifact-event-502-2026-12-15.md) |
| SmartAI 116409, Raest viļņi | 4 | Uzlikts f4950387b. Timed list izpilda reģistrētais SmartAI atvasinājums. Klienta cīņas atkārtojums vēl nav apstiprināts. [Audits](mage-tower-twins-raest-timed-list-2026-11-30.md) |
| SmartAI 35845, palīga aizvākšana | 1 | Uzlikts 4e9810d5c. Darba veidnei nolasīts `AIName=SmartAI` un saglabātais Stormheim skripts. Darbības atkārtojums klientā vēl nav apstiprināts. [Audits](stormheim-helper-smart-ai-2026-12-15.md) |
| SmartAI 106346, totēma saite 3 | 1 | Uzlikts d97bdb711. Spēlētājs pie Neptulona atvēra atlīdzības logu, un darba datubāzē ir saglabāta atlīdzības ieskaite. Jauna rituāla izsaukuma saruna līdz pēdējai replikai vēl jāpārbauda klientā. [Audits](maelstrom-ritual-of-tides-2026-12-17.md) |
| Nepiesaistīts `npc_spirit_bomb` | 1 | Atjaunota Lich King Spirit Bomb piesaiste. Darba veidne 39189 joprojām to izmanto. [Audits](marley-final-flight-2026-12-01.md) |
| Nepiesaistīts `scene_frostfire_fury_rescue` | 1 | Migrācija `RELEASED`. Ainas 605/306 piesaiste pārbaudīta darbībā. [Audits](in-the-shadow-of-giants-2026-12-08.md) |
| Kvestam 38039 trūka repeatable karoga | 1 | Uzlikts aefc293fa. Darba datos nolasīts `SpecialFlags=3` ar vajadzīgo bitu. [Audits](tanaan-planning-map-2026-12-07.md) |
| Kvestiem 48381 un 60093–60095 nebija derīgas rasu maskas | 4 | Uzlikts 103995293. Darba datos visiem četriem pārbaudīta visu rasu maska. [Auditi](obsidian-deathwarder-2026-12-07.md), [Dark Memento](dark-memento-2026-12-08.md) |
| Ravencrest izvēlnes 20524 opcija un tās nosacījums | 2 | Uzlikts 867d058d3. Darba datos vairs nav nosacījuma dzēstajai opcijai. |
| Kingslayers AreaTrigger 7337, burvestība 0 | 2 | Labota ielādētāja rinda, darba datos kļūdainās rindas vairs nav. Vēlākā klienta sesija un darba starts fiksēti [auditā](kingslayers-fel-wind-2026-12-14.md). |
| `gameobject_loot_template` 2284 | 1 | **Atvērts.** Darba tabulā ierakstu nav. Uz 2284 norāda Black Rook Hold lāde 245019 un četri vecāki konteineri. TDB 735.00 satur vecāko lāžu 2284 avotu. Black Rook Hold lādes balvas izcelsme vēl jāapstiprina. [Sākotnējais ieraksts par lādi](black-rook-illysanna-2026-12-02.md) |
| `creature_loot_template` 1 | 1 | **Atvērts.** Darba tabulā ierakstu nav. Non-Ashran battleground spēlētāja līķa insignia ceļš tieši pieprasa šo tabulu. Žurnāls neidentificē konkrēto battleground. [Koda ceļš](../../src/server/game/Entities/Player/Player.cpp) |
| SmartAI `Creature(entry: 0)` | 1 | **Atvērts.** Diagnostikas funkcija raksta 0 arī tad, ja darbībai vispār nav Creature avota. Sākotnējā ziņojumā trūkst SmartAI avota, notikuma un darbības ID. Tā paša brīža kaujas rindas nenosaka, kura darbība tika noraidīta. [Iepriekšējā pārbaude](level-quest-followthrough-2026-11-26.md) |
