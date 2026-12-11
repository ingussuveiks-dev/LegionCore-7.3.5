# Gazmolf trofeju atkārtota nodošana Nagrand

Deviņas Gazmolf Futzwangler trofejas no Nagrand retajiem radījumiem paredzētas atkārtotai maiņai pret naudu un 500 Steamwheedle Preservation Society reputācijas punktiem. Šis ceļš izmanto Gazmolf 87706 pie Ruins of Na’gwa un vienu atbilstošo trofeju katrai nodošanai. [Gazmolf apraksts](https://warcraft.wiki.gg/wiki/Gazmolf_Futzwangler) · [Trofeju tabula un sākotnējās atsauces](https://www.wowhead.com/quest%3D37225/thektalons-talon)

Darba datos visiem deviņiem kvestiem bija `SpecialFlags=0`. Izolētajā servera kontrolpārbaudē abām frakcijām izdevās pirmā nodošana un otrās trofejas iegūšana no tā paša sākotnējā radījuma. Gazmolf noraidīja otro nodošanu. Migrācija `2026_12_11_00_gazmolf_repeatable_trophies.sql` atjauno atkārtojamības bitu visiem deviņiem kvestiem. Saglabāti esošie kvesta veidi, trofeju avoti, krišanas iespējas un atlīdzības.

| Kvests | Retais radījums | Trofejas priekšmets |
| --- | --- | --- |
| 37210 | Aogexon 86774 | 118654 |
| 37211 | Bergruu 86732 | 118655 |
| 37221 | Dekorhan 86743 | 118656 |
| 37222 | Direhoof 86729 | 118657 |
| 37223 | Gagrog the Brutal 86771 | 118658 |
| 37224 | Mu’gra 87666 | 118659 |
| 37225 | Thek’talon 86750 | 118660 |
| 37226 | Xelganak 86835 | 118661 |
| 37520 | Vileclaw 88951 | 120172 |

Ar labojumu Alliance un Horde katram kvestam divreiz izmantoja sākotnējo radījuma izvietojumu un īsto līķa laupījuma paketi. Otrajai reizei zonde atsvaidzināja radījumu ar servera atdzimšanas ceļu. Katrā no 36 nodošanām serveris noņēma vienu trofeju un izmaksāja naudu un 500 reputācijas punktus. Pieprasījums pirms pirmās trofejas vai pēc tās patērēšanas atlīdzību nepiešķīra. Saglabātas arī pārbaudes ar spēlētāja, mājdzīvnieka un aizbildņa pēdējo triecienu.

Darba MySQL visas deviņas rindas nolasītas ar atkārtojamības bitu un migrāciju `RELEASED`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Spēles klientā vēl jāapstiprina Gazmolf piedāvājuma un atlīdzības logi.
