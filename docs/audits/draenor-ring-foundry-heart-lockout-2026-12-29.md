# Heart of the Fury (36009) Blast Furnace nedēļas laupījums

Darba datubāzē sirds `115479` ir viena kvesta priekšmeta balva no Heart of the Mountain (`76806`, vieta `501883`). Pārbaudē ar iepriekšējo servera būvi spēlētājs pēc pirmās nedēļas uzvaras pieņēma kvestu un varēja saņemt sirdi no jauna līķa gan tajā pašā, gan citā grūtības pakāpē. Tajā pašā mēģinājumā esošā Furnace ieskaite bloķēja *Elemental Runes*. Vēsturiskās kvesta piezīmes apstiprina, ka aktīvs laupījuma ierobežojums liedz sirds saņemšanu. [Kvesta piezīmes](https://www.wowhead.com/quest=36009/heart-of-the-fury)

Sirds izmanto esošo pirmās nedēļas uzvaras ieskaiti kopā ar Furnace rūnām. Īstais līķis saglabā savu saņēmēju sarakstu, tāpēc pēc vietas atbrīvošanas somā spēlētājs var atkārtot sākotnējo laupīšanu. Saņemtā sirds paliek piesaistīta konkrētajam spēlētājam. Datu migrācija nebija vajadzīga.

## Servera pārbaudes

- Normal, Heroic, Mythic un Raid Finder pārbaudīti divi tiesīgi reida biedri, spēlētāja un peta pēdējais sitiens, vienlaicīgs sirds un rūnu laupījums, pilnas somas un atkārtota atvēršana, kā arī nodošana Khadgaram. Tēls, kas pieņēma kvestu pēc pirmās uzvaras, sirdi no vecā līķa un atkārtotas uzvaras nesaņēma. Pēc nedēļas atiestatīšanas tas saņēma sirdi.
- Sākotnējā testa mēģinājumā nepiederošais tēls atradās privātajā instancē jau bosa nāves brīdī un saņēma ieskaiti. Gala testā tas ieradās pēc uzvaras. Pirmais labojuma tests atklāja, ka saņēmēju saraksts ieslēdza sirds pagaidu tirgojamību. Tas arī uzrādīja bāreņrindu izolētajā testa datubāzē. Gala būvē sirds tirgojamība ir novērsta, un bāreņrinda izņemta no testa datubāzes.
- Atkārtoti izturēja visu desmit Foundry cīņu *Elemental Runes* pārbaude četrās grūtības pakāpēs, ieskaitot tablētu salikšanu un nodošanu Khadgaram. Gala salīdzinājums un abi labotās būves testi beidzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa tēlu dati iztīrīti, un izolētā MariaDB beidza darbu ar kodu `0`.

Pārbaude sākas pēdējā Blast Furnace fāzē. Pilnā cīņas gaita, Raid Finder rindas iziešana un laupījuma logs vēl jāpārbauda klientā.

## Izvietošana un tīrīšana

Gala saitē izmantoti pārbūvēti `LootMgr.obj` un `Player.obj`. Izvietotajā binārajā failā apstiprināta sirds laupījuma nedēļas pārbaude un piesaistītā priekšmeta saglabāšanas ceļš. Kanoniskā `worldserver.exe` SHA-256 ir `A085F0E4B3A1D6D2E8CC08BC9AC456C45C6A0ECD3F7FDAFB11C39E5EDF38CABB`. Serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jauniem diagnostikas ierakstiem. Esošais jauktais `DBErrors.log` saglabāts.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-29-foundry-heart-lockout/` saglabāti 164 diagnostikas faili ar pārbaudītām kontrolsummām. Noņemti 12 pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 560 163 741 baitu. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie gala saites faili. Diagnostikas manifesta SHA-256 ir `7A5BC1F8A4BCDCC8CC589BAD3432FF78DC82E1F7B769AC37A74232B0CB9999C2`. Dzēsto failu manifesta SHA-256 ir `FF050BBC9D8F9B59DD5F8930489BEA6DEE74D0983060D0FF79654ADCCF83ED23`.
