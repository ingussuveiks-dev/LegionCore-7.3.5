# Šamaņa artefaktu izvēle pie Thrall

Thrall 96527 ir gan Maelstrom, gan Crumbling Depths. Abi izmantoja vienu SmartAI gossip izvēli un burvestību 205790. Izvēlei 266 trūka parādīšanas un izvēles apstiprināšanas filtra. Tāpēc alā varēja atvērt pirmā artefakta logu un pēc *The Hammer in the Deep* atlīdzības joprojām rādījās Doomhammer.

Alas kartē 1503 tiek slēpta attiecīgā Thrall 19365 opcija un bloķēta tās burvestība. Ieroču izvēli citur pārbauda gan pirms loga parādīšanas, gan pirms izvēles pieņemšanas. Pirmā izvēle ir no 98. līmeņa uzdevuma *The Elements Call...* laikā. Otrā un trešā izvēle prasa 102. līmeni un iepriekšēju artefakta uzdevuma atlīdzību. Katras atbildes pamatā ir attiecīgā uzdevuma stāvoklis. Aktīvu, nododamu vai jau atalgotu ceļu vairs nerāda. Pēc atmešanas var atkārtoti izvēlēties iepriekš izvēlēto ceļu.

Darba datubāzē nolasīti visi trīs izvēles atbilžu nosacījumi. Agrim bija nodevis 40224 un pieņēmis 39771. Viņa pašreizējā stāvoklī izvēlnē paliek Sharas’dal ceļš. Doomhammer atrašanās somā atbilst cita specializācijas artefakta saņemšanai un neprasa specializācijas maiņu.

Release x64 būve ar MSVC v143 izmantoja iepriekšējās kanoniskās būves saites ievades un jaunus `Player.obj` un `MiscHandler.obj`. Abu izvēles funkciju īpašnieki apstiprināti saites kartē. Uzliktā `worldserver.exe` SHA-256 ir `B65946ADCD5BFE4F186D2C19E66E6DA02381AADBE4DCDE717676CCFC561DDD27`. Vecais izpildfails un saites karte saglabāti lokālajai atritei. Vienības pārbūvē kompilators ziņoja par esošiem brīdinājumiem neskartās `Player.cpp` rindās.

Pēdējās lietotāja sesijas žurnālā nekonstatētas jaunas `ERROR` vai `WARN` rindas. `Crashes` bija tukšs, un `DBErrors.log` pirms un pēc uzlikšanas bija 15 659 baiti. Pārbaudīts, ka darba datos 35845 atkal ir SmartAI un ka notikumam 502 vairs nav nederīgās saites. Jauktais diagnostikas fails saglabāts. Atsevišķs pārbaudes serveris netika palaists. Klientā vēl jāpārbauda alas izvēlnes nepieejamība, atlikušais piedāvājums Maelstrom un atteikums izvēlēties no veca, atvērta loga.
