# Tenebrous Cavern svešais inženieris

Horde *Put It On* atkārtotā pieņemšana atklāja, ka Alliance Engineer Hexascrub kopija 41666/159235 uzbrūk Horde spēlētājam Fiasco tuvumā. Zondē kaujas laikā par uzbrucēju reģistrēts tieši 159235. Abos vietējos TrinityCore arhīvos Hexascrub ir Darkbreak Cove un citā salas posmā. Tenebrous Cavern ieraksta nevienā arhīvā nav.

Migrācija 94 izņem vienu svešo novietojumu. Darba datos salīdzināti saglabātie Hexascrub 159236 un Fiasco 159239 novietojumi, kā arī abas inženieru sākšanas un nodošanas tabulas. Papildu tuvākajā apkārtnē pārbaudītie aktieri ir uzskaitīti vietējā arhīvā.

`NativeVashjirCavernEngineers.cpp` reproducēja svešā aktiera uzbrukumu ar parasto redzamības un kaujas izsaukumu. Labotajos datos tas pats apmeklējums nepārgāja kaujā. Pie abu frakciju īstajiem inženieriem serverī pieņemts *Those Aren’t Masks*. Tālāk abām frakcijām atsevišķi pārbauda *Put It On* ainu.

Darba serveris lietoja migrāciju 94 ar SHA-1 `4A0FF7EEA57B6972850BA793F11ED9BE81390006` un statusu `RELEASED`. Darba serveris sasniedza gatavību un korekti beidzās ar kodu 0. Kontroles pārbaudē, labotajā zondē un darba servera palaišanā nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai `DBErrors.log` ierakstu.

`build-extractors/bin/Release/fixed/2026-12-18-vashjir-cavern-engineer/` saglabāti 50 faili, tostarp pilns izņemtā novietojuma ieraksts. Arhīva manifesta SHA-256 ir `AF50177088D5870816E9447AFC58E3CC3F1AA8BC780B849CF1A76A8F95C942C1`. Izņemti četri būves faili ar 198 630 233 baitiem. Dzēšanas manifesta SHA-256 ir `429C1FC35491DC9802327A3071C9741BBED40CEAB8609DEEDA1F659A7E31A760`.
