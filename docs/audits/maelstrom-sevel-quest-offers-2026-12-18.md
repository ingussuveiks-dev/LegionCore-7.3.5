# Advisor Sevel klases zāles kvestu piedāvājumi

Spēlētājs apstiprināja `Lesser Elementals` vervēšanu, `Recruiting The Troops` nodošanu un `Troops in the Field` pieņemšanu. Abi NPC rādīja vienu un to pašu piedāvājumu. Pieņemšana to aizvēra pie abiem, bet nodošanu rādīja tikai Advisor Sevel. Darba datos Guardian 400009 bija tikai sākuma saites, savukārt 41741 sākums un nodošana pieder Sevelam 96746. [Troops in the Field](https://warcraft.wiki.gg/wiki/Troops_in_the_Field_%28shaman_quest%29)

Atrasti 16 abiem NPC piesaistīti sākuma kvesti. Visu šo kvestu priekšnoteikumu ķēdes iet caur `Call of the Earthen Ring` (44544), kura atlīdzība saglabā aktīvu Sevela fāzi 5352. Pārbaudīta arī `Unleashing the Elements` alternatīvā saite uz `The Twilight Master`. Tās abi ievadi sākas no `Destroying the Cult` un iet caur to pašu kampaņu.

Migrācija noņem 16 norādītās Guardian sākuma saites, ja ir atbilstoša Sevela saite un viņa Maelstrom izvietojums. Darba MySQL atkārtotā izpildē izmaiņu nebija. Pārbaudītas visas 16 Sevela sākuma saites, pārējie 25 Guardian piedāvājumi un nodošanas saišu kontrolsumma. `Troops in the Field` saglabāja Sevelu kā vienīgo sākuma un nodošanas NPC.

Spēlētāja palaistais worldserver jaunos piedāvājumus ielādēs nākamajā palaišanas reizē. Atsevišķa palaišana vai automatizēta spēles pārbaude netika veikta. Vēl jāpārbauda nākamais pieejamais Sevela kvestu piedāvājums klientā. Pirms un pēc SQL `Crashes` bija tukša un `DBErrors.log` palika 16 058 baiti.
