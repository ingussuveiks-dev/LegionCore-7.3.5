# Vēsturiskais Ner’zhul Challenge Mode piedāvājums

No Challenger Sunforge 88161 izņemta atlikusī *A Worthy Challenge: Ner’zhul* 37263 piedāvājuma saite. Kvests prasīja pabeigt Shadowmoon Burial Grounds Draenor Challenge Mode, kuru Blizzard slēdza Legion priekšielāpā. 7.3.5 un 1210.26091 TrinityCore arhīvos joprojām ir šī sākuma saite. Darba datos tas bija vienīgais sākums starp 14 nosauktajiem Draenor *A Worthy Challenge* variantiem. Pārbaudītajiem variantiem nebija cita spēles notikuma, objekta vai SmartAI sākuma. Darba varoņu datubāzes kopsavilkumā šiem ierakstiem nebija aktīvu mēģinājumu vai atlīdzības vēstures rindu. [Blizzard paziņojums par sezonas beigām](https://worldofwarcraft.blizzard.com/en-us/news/20172197) [Kvesta mērķis un izņemšanas versija](https://warcraft.wiki.gg/wiki/A_Worthy_Challenge:_Ner%27zhul_(Alliance))

## Servera pārbaudes

Pagaidu MySQL tabulā pirmais migrācijas izsaukums noņēma tieši vienu piedāvājumu. Otrais nemainīja nevienu rindu. *Alchemy Experiment* 37270, *Standing United* 37276 un trīs Tormmok piedāvājumi palika saistīti ar saviem sākuma aktieriem. Darba datos pēc izvietošanas nolasīta nulle sākuma saišu un saglabāta viena 37263 nodošanas saite. Saglabāta arī kvesta veidne un objektīva ieraksts. Kataloga 56 testi pārbaudīja arī 37263 klasifikāciju, ja piedāvājums ir aizvērts, un noteikumu, pēc kura reāls piedāvājums joprojām jāuzrāda auditā.

Darba serveris startēja un apturējās bez jaunām avārijām, brīdinājumiem vai `DBErrors.log` ierakstiem. Pirmajā migrācijas komentārā bija nosaukta Savina. Darba aktiera datu pārbaude precizēja, ka saite pieder Challenger Sunforge. Pēc komentāra labojuma darba atjauninātājs atkārtoti ielādēja to pašu dzēšanas vaicājumu. `2026_12_21_99r_draenor_retired_nerzhul_challenge_offer.sql` ir `RELEASED` ar SHA-1 `B25B517458E7A8672B918624301AE9D5207A508B`.

`build-extractors/bin/Release/fixed/2026-12-21-retired-nerzhul-offer` ir 41 pārbaudīta diagnostikas datne ar manifesta SHA-256 `A80C6461FBBF3E7019B056323FD9AA83A8045CF4C0A50DC0D1BA73066B2AF398`. Labojumam izpildfails nebija jāpārbūvē. Spēles klientā sarunu ar Challenger Sunforge vēl nepārbaudīju.
