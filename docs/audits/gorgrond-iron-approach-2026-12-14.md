# The Iron Approach, scenārijs 723

| Kvests | Frakcija un priekšnoteikums | Scenārija kritērijs | Artefakts |
|---|---|---|---|
| 36573 | Horde pēc 35136 | 38400 | Heart of the Magnaron |
| 36574 | Horde pēc 35416 | 38411 | Will of the Genesaur |
| 36575 | Alliance pēc 35255 | 38396 | Will of the Genesaur |
| 36576 | Alliance pēc 35702 | 38398 | Heart of the Magnaron |

26972 `TaxiPathNode` satur 16 Grinslicer lidojuma punktus ceļam 4577 un 13 Rangari Rajess punktus ceļam 4578. Pirmie punkti ir pie izvietojumiem 383460 un 383479. Abi lidojumi beidzas dažus jardus no 1402. kartes sākuma punkta 4879. Abām rindām `TaxiPath` sākuma un beigu mezgls ir 0, un punktos nav ierašanās notikuma. Tās ir izsaukto lidojuma aktieru trajektorijas. Parastajiem Iron Docks atpakaļceļiem ir mezgls 1524. Uz Highpass ved 4773, uz Beastwatch 4667. WoD ceļvedis apstiprina parasto atpakaļceļa izvēli pie Nisha pēc Gar sakāves. [Alliance maršruts](https://www.wow-pro.com/alliance-gorgrond-source-code/) · [Horde maršruts](https://www.wow-pro.com/horde-grogond-source-code/)

Abu izsaukumu 171589 un 171593 īpašībām 64 ir vadība 0 un tips 0. Darba veidnēs 85890 un 85891 transportlīdzekļa konfigurācija ir 0. Atjaunoti abi oriģinālie aktieri un maršruti. Izsaukuma brīdī izmantots jau pārbaudītais lidojuma sēdeklis 3137. Vēsturiskā sēdekļa konfigurācija paliek neatrasta. Lidojuma ieskaite tiek piešķirta pēc faktiskās ierašanās 1402. kartē.

172875 ir 293. tipa burvestības aizstāšanas aura. 541 ir `OverrideSpellData` rinda ar 172674. 172674 nosūta 42719, un 26972 atdzišanas kategorija ir 60 sekundes. Tātad 541 ir papildu spējas definīcija. 173905 noņem šo pašu auru. WoD Horde izspēlē ap 4.06 redzama piekļuve artefaktam, ap 4.41 redzams Earthtwister. WoD aprakstos spējas izsaukums darbojas 30 sekundes. [36574 izspēles kadri](https://www.youtube.com/watch?v=z-Ws3y3H99g) · [Alliance izspēles kadri](https://www.youtube.com/watch?v=U3QaBzYd7xw) · [WoD piecu posmu apraksts](https://warcraft.wiki.gg/wiki/Strike_While_the_Iron_is_Hot_%28Lumber_Mill%29_%28Horde%29)

Sarunai 114 ir četri vietējie ieraksti un beigu rindas sākums 28 347 ms. 115 sasaista Gar ar artefakta bojāeju, bet 117 ir pabeigšanas saruna. Izvietojumi nāk no 6.x izspēles arhīva. [Izvietojumu un izspēļu uzskaite](draenor-video13-2026-12-12.md#vēsturiskie-izvietojumi)

## Pārbaudes līdz atlīdzībai

Visiem četriem variantiem zonde pieņēma kvestu pie sākotnējā priekšposteņa vadītāja, izvēlējās īsto lidojuma dialogu, iekāpa attiecīgajā aktierī un izgāja pilnu lidojuma ceļu. Pirms pasaules pārejas apstiprinājuma lidojuma objektīvs palika 0. Pēc pārejas ieslēdzās scenārijs 723. Draka vai Yrel palaida ievadu un artefakta spēju. Spēlētājs un viņa aizbildnis ar īstiem nāvējošiem sitieniem sakāva pirmo grupu, abus papildspēku viļņus, Goc un Gar. Goc nāve noņēma papildu spēju. Gar nāve pabeidza piekto posmu, un parastā sasniegumu apstrāde piešķīra attiecīgā kvesta kritēriju. Pēc Nisha izvēles un pārejas uz pasaules karti zonde izmantoja parasto taksometra pakotni. Pēc īstā lidojuma pie Durotan vai Maraad saņemta viena atlīdzība ar izvēlēto priekšmetu. Pārbaudīta arī atkārtota atlīdzības pakotne un agrīnas atlīdzības noraidīšana.

Zonde izmantoja kontrolētu pieiešanu kaujas un dialoga dalībniekiem. Pretinieku sadalījums pa viļņiem atjaunots no vēsturiskajiem izvietojumiem un aprakstītās posmu kārtības. 7.3.5 klientā vēl jāpārbauda kameras un sarunu attēlojums, kaujas līdzsvars un atgriešanās pēc savienojuma pārtraukuma. Iron Star 85579 sākuma punkti un 172351/3048 *Steam Roll* ir atrasti, taču darba apgabala trigera 3048 darbību tabula ir tukša. Sākotnējie ritošo zvaigžņu ceļi un trāpījuma darbība paliek neapstiprināti.

## Izvietošana un diagnostika

Kanoniskās būves SHA-256 ir `9CDC95693BB724449FA5491E7F6F0457AD4F83B41F50BA81CAA07B48A75C499E`. Gala sasaistē izmantota pārbaudītā spēles bibliotēka `4974055C1EA060197F50E3ADEA37F33C432810FD7BF5654D7F07C997D5AAC602` un skriptu bibliotēka `7DCB3E4226A134E50B6A0CA49F2CDBD98361EB0D07257747319992500FF8FDEE`. Darba datubāze ielādēja migrāciju `2026_12_14_25_gorgrond_iron_approach.sql`. Gan četras zondes ar izolētām kandidāta tabulām, gan četras zondes pret uzliktajiem darba datiem beidzās bez jauniem brīdinājumiem, kļūdām, avārijām vai `DBErrors.log` ierakstiem. Abi kanoniskie serveri sasniedza gatavību un tika korekti apturēti ar kodu 0.

Sākotnējās zondēs datora testa vide nebija ielādējusi sasniegumu atsauču un pabeigto sasniegumu tabulas. Tās pievienotas pirms gala zondēm. Sākotnējā pasaules pāreja arī atklāja neatvienotu transportlīdzekļa kameru, kas izlabota pirms atkārtotajiem lidojumiem. Testa priekšmeti tagad noņemti pirms tēla iznīcināšanas. Privātās MariaDB divpadsmit pārtrauktie savienojumi plkst. 08.23–08.26 pieder trim agrākajām sasniegumu zondes avārijām. MariaDB aizvērās ar kodu 0. Pēc tīrīšanas privātajā shēmā testa priekšmetu un kvesta atlīdzību atlikums ir nulle. Darba MySQL palika ieslēgts.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-14-draenor-open86-iron-approach/` saglabāti 366 diagnostikas faili. `manifest.json` SHA-256 ir `4BC6E27DCB14C4C191DD77CB21434F51340823596BF3677ACBA8A40BA5BF5C07`. Dzēsti 14 aizstāti būves faili, kopā 1 629 721 781 baits. Paturētas divas jaunākās atjaunošanas kopijas un aktuālās sasaistes bibliotēkas. `cleanup.json` SHA-256 ir `42F2DE41D7EA9EA5BED116B0A44A7B251BEA02DB0ED188C1D2ABC20A69CA50E9`.

Atkārtotā kanoniskā palaišanā automātiskais atjauninātājs pārlasīja galīgo migrāciju un saglabāja vienu Nisha izvietojumu un četras burvestību saites. Migrācijas SHA-256 ir `3B2A92BE478D76BAD98BC9293215B344EB439C399228D203F6E810C234E4AE82`. Abi serveri atkal sasniedza gatavību un beidza darbu ar kodu 0 bez jaunām diagnostikas kļūdām. Arhīvā `build-extractors/bin/Release/fixed/2026-12-14-draenor-open86-iron-approach-updater/` saglabāti 17 faili. `manifest.json` SHA-256 ir `CC61A801D630361CEB27BF2AAB247BC4E183F1498A5FAE0A5286333B2EEA46A2`.
