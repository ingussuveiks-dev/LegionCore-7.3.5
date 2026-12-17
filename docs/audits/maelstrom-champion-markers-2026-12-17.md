# Maelstrom čempionu nodošanas marķieri

Spēlētājs pie Duke Hydraxis redzēja izsaukuma zīmi, kamēr atvērtajā Champion: Duke Hydraxis logā varēja uzreiz saņemt atlīdzību. Spēlētājs to pašu novēroja pie Stormcaller Mylra. Darba datos abiem kvestiem `42197` un `42198` ir tips 0 un nav savu mērķu. Abi izmanto NPC nodošanu un Rise, Champions `42383` pieņemšanas nosacījumu.

Šiem diviem kvestiem parastā kvestu izvēlne atvēra atlīdzības dialogu bez ieraksta kvestu žurnālā, bet marķiera funkcija šādā stāvoklī izvēlējās jauna kvesta izsaukuma zīmi. Marķiera funkcija tagad izvēlas pabeigta kvesta jautājuma zīmi, ja tas pats NPC pieņem kvestu un izpildās gan kvesta pieejamības, gan atlīdzības nosacījumi. Atlīdzību, čempiona ieskaiti un pašu sarunu joprojām apstrādā esošais ceļš.

Darba `worldserver.exe` sasaistes kartē `Player::GetQuestDialogStatus` nāk no pārbūvētā `Player.obj`. Pārējie sasaistes objekti ņemti no iepriekšējās darba būves, ieskaitot Isle of Thunder rituālus. Pēc servera apturēšanas izpildāmais fails kopēts ar SHA-256 `97958B9A256F96572ABA8CA182FC93341B4E3279FD0E26A0345910DA449BE214`. Iepriekšējais izpildāmais fails, karte un diagnostika saglabāti `build-extractors/bin/Release/fixed/2026-12-17-maelstrom-champion-markers/`. `DBErrors.log` pirms nodošanas joprojām bija 15 804 baiti ar sākotnējo kontrolsummu.

Izmantota lietotāja aktīvās spēles darbplūsma. Veikta kompilācija, pārbaudīti sasaistes ievaddati, darba dati un kopijas kontrolsumma. Sākotnējā labojuma nodošanas reizē atsevišķa servera palaišana un automātiska spēles pārbaude netika veikta.

2026-12-17 spēlētājs apstiprināja Duke Hydraxis marķieri spēles klientā. Virs Hydraxis bija dzeltena jautājuma zīme, kamēr atvērts **Champion: Duke Hydraxis** atlīdzības dialogs ar pogu **Complete Quest**. Nākamajā ekrānattēlā čatā redzama Hydraxis pieņemšana, **Rise, Champions** nodošana ar atlīdzību un nākamā kvesta **Summoner Morn** pieņemšana. Mylra bija ieskaitīta pirms Hydraxis, un viņas jautājuma zīmes attēlojums pēc labojuma vēl jāpārbauda.
