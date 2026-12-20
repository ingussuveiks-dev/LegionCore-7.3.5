# Coldridge un Loch Modan troggu kvesti

Agrākos Coldridge 170, 233 un 234 un Loch Modan 217 ierakstus aizstāja Cataclysm maršruti. Darba dati un 26972 klienta mērķi atbalsta pašreizējos variantus. Divas izolētas servera pārbaudes izgāja piedāvājumus, ieskaiti un nodošanu ar esošo bināro failu un darba datu kopijām. [Vēsturisko ierakstu audits](level-quest-retired-routes-2026-12-20.md)

| Maršruts | Servera pārbaude |
| --- | --- |
| Coldridge 24469 un 24470 | Pēc sagatavota iepriekšējā ievada 13635 Joren Ironstock 37081 piedāvāja *Hold the Line!*. Seši atšķirīgi Rockjaw Invaders deva sešas ieskaites. Pēc atlīdzības Joren piedāvāja *Give ’em What-For*. Trīs Rockjaw Goons nāves, ieskaitot peta pēdējo sitienu, pabeidza uzdevumu, un Joren izsniedza atlīdzību. |
| Loch Modan 26146, 26148 un 26176 | Captain Rugelfuss pieņēma *In Defense of the King’s Lands* un izsniedza atlīdzību pēc 12 Stonesplinter Trogg nāvēm. *A Decisive Strike* pirms pirmās atlīdzības un nodošana pirms Grawmug nāves tika noraidītas. Īstā Grawmug 42230 nāve ar peta pēdējo sitienu deva ieskaiti. Kapteinis izsniedza atlīdzību un piedāvāja *Onward to Thelsamar*. Spēlētājs saņēma vienu Status Report 60495, kuru Mountaineer Kadrell 1340 pieņēma un patērēja. |

Izmantoja īstos novietojumus, pieņemšanas un atlīdzības paketes, spēlētāja un peta nāves ieskaiti. Zonde kontrolēja pārvietošanos un cīņu, tāpēc klienta marķieri, piekļuve pa karti un pilna kaujas norise paliek klienta pārbaudē. Darba dati un izpildfails šajā pārbaudē netika mainīti. [Native zonde](../../tools/tests/NativeEarlyTroggRoutes.cpp)

Pirmais mēģinājums izpildīja kvestu apgalvojumus, bet zondē nebija ielādētas četru pretinieku laupījuma tabulas. Darba datu nolasījums apstiprināja visas četras. Pēc vietējo rindu ielādēšanas ar parasto laupījuma ielādētāju abi maršruti izgāja atkārtoti ar kodu 0, tukšu stderr un bez jaunām avārijām, DB kļūdām vai servera brīdinājumiem. Agrākie diagnostikas ieraksti saglabāti.

Arhīvā `fixed/2026-12-20-early-trogg-routes` ir 37 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `EBBF820FE21D3C18033A0D16792D86FAF87B42F4DD0D34C90465A196107CB1F4`. Pēc tam izņemti trīs atjaunojami zondes faili ar 64 838 888 baitiem. Dzēšanas manifesta SHA-256 ir `0D3536EA4F3E1140CCA5E527190BE9E7E0311B0BD1307A08C53C6FB89180F766`.
