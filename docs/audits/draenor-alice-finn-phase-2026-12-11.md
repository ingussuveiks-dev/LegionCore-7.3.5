# Alice Finn fāze Admiral Taylor’s Garrison

Alice Finn 82126/343376 pieņem *A Parting Favor* 35339 un piedāvā *A Piece of the Puzzle* 35353. Viņas fāze 3378 agrāk atvērās tikai pēc 35353 izpildes vai atlīdzības. Spēlētājam, kurš bija pabeidzis 35339, fāze vajadzīga jau pie iepriekšējā kvesta nodošanas. [A Parting Favor un A Piece of the Puzzle maršruts](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/), [Alice Finn kvesta apraksts](https://warcraft.wiki.gg/wiki/A_Piece_of_the_Puzzle)

Migrācija `2026_12_11_16_alice_finn_phase.sql` atlasa to pašu Alice izvietojumu pēc 35339 pabeigšanas vai nodošanas, kamēr vēl nav nodots 35353. Tā saglabā vecās fāzes darbību pēc 35353 un 35380 pabeigšanas secību. Abu frakciju servera pārbaudē Alice piedāvāja 35353, Watch Commander Branson 82136 nāve ieskaitījās un Alice izsniedza vienu atlīdzību. Klientā vēl jāpārbauda Alice parādīšanās un dialogs.

Abu frakciju fāžu pārbaudē Alice vēl nebija redzama pirms 35339 pabeigšanas. Testa tēlam ar pabeigtu 35339 aktivizējās viņas fāze un bija pieejama nodošanas saite. Pēc 35339 atlīdzības sekoja 35353 pieņemšana, Branson ieskaite un atlīdzība. Pēc 35380 atlīdzības viņas fāze vairs nebija aktīva.

Darba serverī nolasītas visas sešas jaunās nosacījumu rindas un migrācija reģistrēta kā RELEASED ar SHA-1 EF51AFA8A872B6E0621525996384655FEFCE27A2. Worldserver un bnetserver palaidās un korekti beidza darbu ar kodu 0. Pārbaudē nebija jaunu avāriju, DBErrors ierakstu vai servera brīdinājumu.
