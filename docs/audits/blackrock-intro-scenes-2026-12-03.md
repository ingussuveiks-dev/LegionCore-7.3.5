# Blackrock Quarry un bēgšanas ainas

Atjaunotas sešas sākotnējo auru rindas. *The Battle of the Forge* (`34439`) izmanto ainu `163263` Blackrock Quarry (`7043`) pieņemtā kvestā līdz atlīdzībai. *The Gunpowder Plot* (`34987`) tajā pašā rajonā izmanto `162676` pēc kvesta mērķu pabeigšanas. Abas *The Home Stretch* versijas (`34446`, `35884`) izmanto `163618` un `178256` Tanaan ievada zonā (`7025`), kamēr kvests ir nepabeigts. Katras rindas otrā maska vienlaikus prasīja citu tā paša kvesta statusu. [The Gunpowder Plot norise](https://warcraft.wiki.gg/wiki/The_Gunpowder_Plot) [The Home Stretch norise](https://www.wowhead.com/quest=34446/the-home-stretch)

Sākotnējām ainu pakotnēm `893`, `908` un `912` nav `spell_scene_event` kredīta ierakstu. Saglabāta `893` dialoga un Khadgar animācijas sasaite. `178256` izmanto sākotnējo pārvietošanās ātruma auru. Kvestu mērķi, savākšanas un Makeshift Plunger darbības, kā arī atsevišķā Khadgar doku progresa aura palika sākotnējā ceļā.

`Test-BlackrockIntroSpellAreas.ps1` pārbaudīja sešas rindas pirms migrācijas, pēc tās un pēc atkārtotas izpildes, kā arī darba bāzē. Dzimtā `DraenorIntroVisualSpellAreasNative.cpp` pārbaude pret sākotnējiem datiem apstiprināja, ka jaunās ainas un ātruma aura nepalaidās. Ar labotajiem datiem tās izsūtīja `Player::UpdateArea` pareizajā statusā. Pārbaudīti abi bēgšanas kvestu varianti un ātruma atjaunošanās pēc statusa `COMPLETE`. Testā mērķu stāvokļi bija sagatavoti, lai pārbaudītu precīzos auru nosacījumus. Plungera spēle, maršruta iziešana un ainu atveide klientā paliek atsevišķi pārbaudāma.

Kanoniskais serveris sekmīgi ielādēja migrāciju un izslēdzās ar kodu 0. Gala diagnostikā nebija jaunu `DBErrors.log` ierakstu, neizskaidrotu brīdinājumu vai avāriju. Lokālajā `build-extractors/bin/Release/fixed/2026-12-03-blackrock-intro-scenes/` saglabāti 44 pārbaudīti faili. `sha256.json` SHA-256 ir `533FBE7F6FF59F530CE7AE2E0F5C1A324B55630A6711F8C098932EFC04B42977`. Kopējais kanoniskā starta žurnāls saglabāts Yrel arhīvā.

## The Home Stretch servera pārbaude 2026-12-11

Horde 34446 un Alliance 35884 pieņemti pie Thaelin 259443 pēc 34445. Lauka pārbaude apstiprināja `167421`, ātruma auru `178256` un ainu 740. Vēl pirms dokiem ieskaites nebija. Nonākot sākotnējā Khadgar's Watch darbības punktā, īstais auras notikums deva 81024. Pēc vienas atlīdzības pie 259628 sākās kuģa aina 817 Horde vai 818 Alliance. Ainas pabeigšanas un worldport apstiprinājuma paketes ievietoja spēlētājus kartē 1116 abu frakciju galamērķos.

Pirmajā mēģinājumā pārbaudes sesija nebija reģistrēta pārcelšanai un tai bija sajauktas darba pasaules un vecākas hotfix shēmas. Pēc sesijas sagatavošanas un atbilstošo darba datu pieslēgšanas atkārtotā pārbaude abām frakcijām pabeigta bez jauniem brīdinājumiem, kļūdām vai avārijām. Pārvietošanos līdz doku punktam veica testa zonde. Klienta ainu attēlojums un viss skrējiens spēlē paliek pārbaudāms.
