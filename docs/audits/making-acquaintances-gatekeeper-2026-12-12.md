# Making Acquaintances — Gatekeeper un Khadgar portāls

Attiecas uz Horde 34814 un Alliance 34815. Pieņemšana izsauc Khadgar 80182, un viņš pirmā ceļa galā izsauc Gatekeeper 80183 ar 161751. Gatekeeper sākotnēji pastāvēja 30 sekundes, un viņa atbildes taimeris bija uz tām pašām 30 sekundēm. Iepriekšējo datu pārbaudē izsaukums beidzās pirms atbildes, un Khadgar palika pirms portāla. Sākotnējā mēģinājumā nosūtīt atbildi sinhroni radās atsevišķs SmartAI reentrances kļūdas ieraksts. [Horde maršruts](https://www.wowhead.com/quest=34814/making-acquaintances), [Alliance maršruts](https://warcraft.wiki.gg/wiki/Making_Acquaintances)

Khadgar pēdējais oriģinālā dialoga `DATA 1/1` vispirms atskaņo 730 animāciju un tad ieplāno vienu Gatekeeper atbildi pēc 750 ms. Atbilde izpildās pēc tekošās Khadgar darbību secības un ieslēdz oriģinālo otro ceļu 8018200. Aktīvajiem 34814 un 34815 spēlētāja 161751 izsauktā Gatekeeper darbības laiks kartē 1116 palielināts līdz vismaz 35 sekundēm. Saistītās auras ilgums nāk no oriģinālajiem burvestības datiem.

Abām frakcijām vietējā servera zondē pārbaudīts pareizais priekšnoteikums, piedāvājums 80142/377200, pirmā un otrā Khadgar ceļa pāreja, 230872/123458 portāla izmantošana, viena 80166 ieskaite un faktisks 4579 lidojums uz Zangarra. Ierašanās izsauca frakcijas Khadgar versiju. Pēc ierašanās pārbaudīta atlīdzība pie Magister Krelas 79393/338137 Horde un Magister Serena 79392/338167 Alliance.

Saistīšana veikta ar pārkompilēto `SpellEffects.obj`. Linkera karte identificē šo moduli kā `Spell::EffectSummonType` avotu, un uzliktā `worldserver.exe` SHA-256 ir `5EDF9CF093656EEA5D744E68A5536297C5A1B1BFEDC9FB2E8A1FAA89DD24B8B0`. Pēc migrācijas un abiem atkārtotajiem darba datu skrējieniem nebija jaunu avāriju, `DBErrors` ierakstu vai neizskaidrotu brīdinājumu. Kanoniskie serveri izslēdzās ar kodu 0.

26972 dati un burvestību žurnāls joprojām rāda 161737 un 161753 atsauci uz 167764, kura efekta definīciju šajā pārbaudē neizdevās atrast. Dzīvajā klientā vēl jāapstiprina precīzā dialoga, portāla, kameras un ierašanās vizuālā norise. Vairāku spēlētāju vienlaicīga pāreja un pārstartēšana posma vidū paliek atsevišķa pārbaude.
