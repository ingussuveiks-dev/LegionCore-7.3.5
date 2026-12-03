# Back to Work koku marķēšana

Frostfire Ridge kvesta 34375 `spell_area` ieraksts prasīja, lai viens kvesta statuss vienlaikus atbilstu maskai `10` (`INCOMPLETE` vai `COMPLETE`) un maskai `64` (`REWARDED`). `SpellArea::IsFitToRequirements` katru nosacījumu pārbauda atsevišķi. Tāpēc spēlētājam netika automātiski pielietota 49416 redzamības aura, kas atbilst sākotnējo Tree Marking 230527 aktoru neredzamības kategorijai 7.

Migrācija noņem otro statusa ierobežojumu tikai šai rindai. Pirmais nosacījums ļauj redzēt marķierus pieņemtā kvestā līdz atlīdzības saņemšanai. Esošais `go_wod_q34375` marķēšanas laikā joprojām prasa nepabeigtu kvestu un dzīvu nemarķētu koku. Saglabāti seši obligātie marķējumi, 160657 burvestība un citas 49416 rindas.

`Test-FrostfireTreeMarking.ps1` pārbaudīja maskas pirms migrācijas, pēc migrācijas un pēc atkārtotas izpildes, reālo objektu novietojumu un mērķu sasaisti. Pēc servera starta `-VerifyLiveData` atkārtoja pārbaudi darba shēmā. Kanoniskais process sasniedza gatavību un pabeidza darbu ar kodu 0. Pēc pārbaudēm nebija jaunu `DBErrors.log` ierakstu, neizskaidrotu servera brīdinājumu vai avāriju. Spēlētāja koku marķēšana un kvesta nodošana klientā vēl nav novērota.

Lokālajā `build-extractors/bin/Release/fixed/2026-12-03-frostfire-tree-marking/` saglabāti 24 pārbaudīti diagnostikas faili. `sha256.json` SHA-256 ir `84D3DE6B4491F832C04A4D36361110505D2523359F146723EF6640A16642AB67`.
