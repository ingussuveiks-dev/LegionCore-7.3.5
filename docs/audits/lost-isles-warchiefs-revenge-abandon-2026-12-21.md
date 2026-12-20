# Warchief’s Revenge kvesta atmešana lidojumā

Pirmslabojuma pārbaudē Warchief’s Revenge `14243` atmešana lidojuma laikā paturēja spēlētāju ciklonā un atstāja spēlētāja vadību pie ciklona. Tagad konkrētais kvesta izsaukums pārbauda sava spēlētāja kvesta stāvokli. Atmetot kvestu lidojuma laikā, serveris atdod vadību spēlētājam, atgriež viņu sākotnējā iekāpšanas vietā un noņem šī mēģinājuma transportlīdzekli. Atgriešanās iekāpšanas vietā pasargā no izkāpšanas gaisā virs klāja vai jūras.

Servera pārbaudē kvests atmests pēc reālas pacelšanās. Pārbaudīta izkāpšana, oriģinālās iekāpšanas vietas atjaunošana, pārvietošanas apstiprinājums, atjaunota spēlētāja vadība un vecā ciklona pazušana. Pēc atkārtotas pieņemšanas no tā paša Thrall spēlētājs iekāpa jaunā ciklonā ar tukšu ieskaites skaitītāju. Pārbaudīta atkārtota atmešana un tīrīšana. Atvienošanās un izkāpšana klientā, kamēr kvests vēl aktīvs, paliek atsevišķas pārbaudes. [Servera regresija](../../tools/tests/NativeLostIslesCyclone.cpp)

Pārbaudīti darba binārā faila kvesta un pārvietošanas izsaukumi, kā arī 53 kataloga testi. Izolētais un darba serveris izslēdzās ar kodu `0`. Gala pārbaudēs nebija jaunu avāriju, SQL kļūdu vai brīdinājumu.

Arhīvā `fixed/2026-12-21-lost-isles-cyclone` saglabātas 172 diagnostikas datnes. Manifesta SHA-256 ir `853C24A82C5630450AE311E55E03A65D1CF398D63634D5034E1D583253727F4D`. Dzēstas 14 liekas būvju un vecākās atrites datnes ar 624 881 465 baitiem. Dzēšanas manifesta SHA-256 ir `B8F1FAADF2DFC0896363E812A9D8CFCF8CE2FC08292C6C0476FD78AC421B76E6`.
