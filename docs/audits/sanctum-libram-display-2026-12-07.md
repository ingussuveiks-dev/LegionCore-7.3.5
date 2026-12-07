# Libram of Ancient Kings modelis

Pēc *We Meet at Light’s Hope* 42811 nodošanas spēlētājs pieņēma *A United Force* 38566 un aizgāja līdz grāmatai. Rīka padoms bija pareizs, taču grāmatas vietā klientā bija redzams infernālis. Spēlētāja dotajā salīdzinājuma kadrā tajā pašā vietā virs zelta apļa redzama grāmata. [Kvesta gaita](https://www.wowhead.com/quest%3D38566/a-united-force)

Darba 92403 izvietojumam 11317975 fāzē 4690 modeļa izvēle bija atstāta veidnei. 26972 klienta dati un lokālais failu saraksts apstiprina, ka abi veidnes modeļi tiek nolasīti kā derīgi. Displejs 1126 izmanto `creature/infernal/infernal.m2`, bet 63025 izmanto `paladin_libram_book03.m2`. Kodols šādā izvietojumā nejauši izvēlas vienu no abiem. Migrācija 21 konkrētajam grāmatas izvietojumam piesaista displeju 63025 un saglabā fāzi 4690 un esošo klikšķa burvestību 183124. 26972 burvestības 183124 personīgā ieskaite ir 96651 *Libram Signed*.

Migrācija 21 ir ielādēta darba datubāzē. Spēlētājs attēlos apstiprināja grāmatas modeli un pēc vairākiem klikšķiem sasniedza «Ready for turn-in». Atlīdzība par 38566 saglabājās. Klikšķu skaits vienā novērotajā izspēlē nenosaka, kad serveris pieņēma pirmo derīgo mijiedarbību.

## Zīmogs zem grāmatas

Spēlētāja attēlā pēc nodošanas zelta zīmoga apmale mirgoja un lielāko apļa daļu aizsedza paklājs. Darba datos objektam 243962 *Seal of the Light*, izvietojumam 115881, ir displejs 28496 (`paladin_empoweredseals_base01.m2`) ar mērogu 2. Tā 26972 `GameObjectDisplayInfo` Z robežas ir 0,220907 līdz 0,226136. Esošajā Z 51,2166 zīmoga apakša ir Z 51,6584. Izvilktajā 0. kartes VMAP telpas grīda visos deviņos tuvākajos lasījumos bija Z 51,6555.

Migrācija 23 paceļ šo vienu esošo zīmogu par 0,1034 līdz izvietojuma Z 51,32. Zīmoga apakša tad ir aptuveni 0,106 virs izmērītās telpas grīdas. MySQL `EXPLAIN` pieņēma migrācijas `UPDATE` un atrada izvietojumu un tā veidni pēc primārajām atslēgām. Darba datu lasījumā migrācijas priekšnoteikumi atbilda tieši šim izvietojumam. Pilns apļa attēlojums virs paklāja jāpārbauda klientā pēc migrācijas ielādes.

## Novērotā atvienošanās pēc nodošanas

Klients paziņoja `WOW51900319` pēc 38566 nodošanas. 2026-12-07 plkst. 16.30.49 darba servera žurnālā izrakstīšanās ierakstam uzreiz seko `~SpellEvent` kļūda par nedzēšamu 191445. Klienta žurnāls fiksēja sesijas beigšanos tajā pašā sekundē. `worldserver` turpināja darboties, `Crashes` nebija jauna pārskata, un `DBErrors.log` nepagarinājās. Darba datubāzē 38566 bija reģistrēts kā atalgots, un nākamā veiksmīgā ielogošanās fiksēta plkst. 16.32.41.

26972 dati sasaista kvesta atlīdzības burvestību 191465 *Flyover* ar 191445 *Cleanup Clones*, kas savukārt izsauc fāžu burvestību 81040. Esošie žurnāli neuzrāda savienojuma aizvēršanas iemeslu vai to, kura `SpellEvent` īpašumtiesību aizsardzība nostrādāja. Atvienošanās un 191445 kļūda paliek atvērtas, un diagnostika saglabāta darba žurnālos. Aktīvās izspēles laikā izmantoti tikai datu lasījumi un pasīva žurnālu apskate.
