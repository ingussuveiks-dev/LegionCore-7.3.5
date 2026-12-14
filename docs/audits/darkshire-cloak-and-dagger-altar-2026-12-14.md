# Darkshire altāris kvestā Cloak and Dagger

Spēlētāja 7.3.5 ekrānattēlā kalves galvaskauss 250682 bija redzams virs grīdas. Pievienotajā Legion video kadrā ap 2.47 zem tā redzams altāris, blakus stāv Chef Grual. Darba datubāzē altāra izvietojums 127557 izmanto objektu 250685, modeli 27636 un mērogu 0,35. Tas atrodas aptuveni 0,97 jardus zem galvaskausa, tajā pašā kalves vietā. [Legion kvesta gaita](https://www.wowhead.com/quest%3D42539/cloak-and-dagger)

Altāra ieraksts kopā ar oriģinālajām rūnām un Darkshire kvesta aktieriem izmanto `6620 6598`. 26972 `Phase.db2` satur abas fāzes kā kopiju rindas, un burvestība 214310 noņem 6598. Darba fāžu definīcijās trūka piesaistes pie 42539. Migrācija 29 piešķir 6598 Darkshire apgabalā 42 rogue ar nepabeigtu kvestu vai pabeigtu kvestu pirms atlīdzības. Esošās koordinātas, modelis un galvaskausa laupījums saglabāti.

Pārbaudītas sešas darba datubāzē ielādētās fāzes prasības, abi objektu izvietojumi un galvaskausa laupījuma saite uz 138112. Migrācija reģistrēta kā `RELEASED` ar SHA-1 `363D1C4141966EFC956404206960101935E4E3F3`. Abu darba serveru kopējā Grommashar izvietošanas pārbaude beidzās ar kodu 0 bez jauniem brīdinājumiem, kļūdām vai avārijām. [Kopējā palaišanas diagnostika](nagrand-grommashar-scenario-1329-2026-12-14.md)

2026-12-14 spēlētājs pēc `01a2f0cd7` izvietošanas apstiprināja Darkshire kalves izskatu klientā. Ekrānattēlā ar aktīvu 42539 altāris ir zem iezīmētā galvaskausa, un Chef Grual stāv tam blakus. Tajā pašā kadrā galvaskausa mērķis vēl ir `0/1`.

Pēc spēles sesijas darba datubāzē ar lasāmu vaicājumu pārbaudīta šī tēla saglabātā atlīdzība par 42539 *Cloak and Dagger* un nākamo kvestu 42568 *Preparation*. Neviens no abiem vairs nav aktīvajā kvesta žurnālā. 42539 galvaskausa mērķis prasa vienu 138112, un sākotnējā lāde 250682 izsniedz tieši šo priekšmetu. Saglabātā atlīdzība apliecina, ka spēlētājs ticis pāri iepriekšējai vietai un pabeidzis abus kvestus. Atsevišķs galvaskausa klikšķa kadrs nav pieejams.
