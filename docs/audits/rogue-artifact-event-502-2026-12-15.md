# Rogue EventObject 502 trūkstošā darbības saite

Darba `DBErrors.log` atkārtoti reģistrēja, ka 502 avota 13 notikuma 0 saite norāda uz nederīgu notikumu 1. Vienīgā darba rinda izpilda 113244 ieskaiti kvestam 44041, kad spēlētājs sasniedz EventObject 502. Vēsturiskajā LegionCore pasaules eksportā 502 jau bija tāda pati saite uz neesošu rindu. Turpat blakus 501 bija savs īsts otrās darbības ieraksts, kas pieder citam notikumam un citam mērķim.

Migrācija `2026_12_15_07_rogue_artifact_event_502.sql` labo tikai šo konkrēto bāreņsaiti un tikai tad, ja nākamās rindas joprojām nav. Sākotnējais notikums, darbība, mērķis un nosacījumi paliek spēkā. Migrācijas SHA-1 ir `BB309C41BC21258A342D52BA49E2A1112F8DF3B8`. Darba žurnālā pirms starta saglabāti iepriekšējie ziņojumi. Jāpārbauda migrācijas ielāde un atkārtota pieeja EventObject klientā.

Pēc lietotāja starta migrācija reģistrēta kā `RELEASED` ar paredzēto SHA-1. Darba rindai nolasīta saite 0, notikums 89 un sākotnējā ieskaite 113244. `DBErrors.log` palika 15 517 baitus garš. Atkārtota pieeja objektam klientā vēl nav apstiprināta.
