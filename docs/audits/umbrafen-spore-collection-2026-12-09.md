# Fun with Fungus

*Fun with Fungus* 34784 prasa 12 *Volatile Spores*. Sākotnējais *Shimmershroom* 232533 piešķir maskēšanās efektu 165892 un sākotnējā sporas burvestība 166018 ieskaita mērķi 91062. Sporu var savākt ar maskēšanos, aktīvu kvestu un sasniedzamu dzīvu Umbrafen sporu. Spora pazūd pēc ieskaites. Viena savākšana joprojām dod vienu dzimto ieskaiti tuvumā esošajiem atbilstošajiem grupas biedriem. [Kvesta mērķi un maskēšanās](https://www.wowhead.com/quest%3D34784/fun-with-fungus)

## Servera pārbaudes

Vecā servera klikšķa apstrāde ieskaitīja sporu arī bez maskēšanās. Tam sekojošā SmartAI darbība saņēma klikšķi arī pēc neveiksmīgas burvestības. Labojums piesaista izvēli precīzam sākotnējam sporas aktierim un patērē to pēc ieskaites. Burvestības 134. efekts vienreiz izsauc parasto grupas ieskaiti. Pārbaudē diviem tuviem grupas biedriem vienu sporu ieskaitīja pa vienai reizei, un atkārtota tūlītēja darbība pie tās pašas sporas neko neieskaitīja.

`Test-QuestObjectLootNative.ps1 -UmbrafenSpore` ar darba bibliotēkām pārbaudīja atteikumu bez maskēšanās, attālu klikšķi, atkārtotu un pabeigta kvesta klikšķi, oriģinālo maskēšanos un 12 savākšanas ar atlīdzību pie Naielle. Pirmais mēģinājums piesaistīja patērēšanu 90. efektam, bet 26972 dati apstiprināja 134. efektu. Pēc piesaistes labošanas atkārtota klikšķa pārbaude bija sekmīga. Faktiskais klienta klikšķa rādītājs un sporu sprādziena attēlojums vēl jāpārbauda.

## Izvietošana un diagnostika

Darba MySQL reģistrēja `2026_12_09_16_umbrafen_spore_collection.sql` kā `RELEASED` ar SHA-1 `B0DDDE4D73FE69EA73AA9C4AA11CCE14ADB5985C`. Gala sasaistē pārbaudīts jaunais burvestības skripts no atjauninātās `scripts.lib`. Darba `worldserver.exe` SHA-256 ir `B0060A10AF27BCE9E3E74EE9C0972D46A5427C7E506FC1FA9DB7B33D761A830A`. Sekmīga arī atkārtotā *Defenstrations* pārbaude.

Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Pēc pārbaudēm nebija jaunu avāriju, brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu. `fixed/2026-12-09-umbrafen-spore-collection/` saglabāti 177 diagnostikas faili. Arhīva manifesta SHA-256 ir `3031542F08508EB1B54C50743EB9ED98CC6B17066D739211AE2C8CD95928D174`. Noņemti 28 pagaidu būves faili ar 2 431 668 108 baitiem. Dzēšanas manifesta SHA-256 ir `6B08A69422FB3959717EF0EDEE946E641FB1DEB95101A685724750296989CE3F`.
