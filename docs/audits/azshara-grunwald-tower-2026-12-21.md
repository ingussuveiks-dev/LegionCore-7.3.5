# Lightning Strike Assassination torņa secība (14464)

Slinky `36729/98011` tagad sāk kāpšanu pēc kvesta pieņemšanas, kamēr spēlētājs vēl ir pie viņas. To var sākt arī ar sākotnējo gatavības izvēli `36644`. Katram spēlētājam ir privāta Slinky, troses enkuri un trīs sēdekļu pāri no oriģinālajiem novietojumiem. Āķa `69250/69185` trāpījums sāk pārbaudītās `69224`–`69226` spēlētāja piesaistes ar `69213`–`69215`. Nākamā pāreja gaida, līdz gan spēlētājs, gan Slinky ir attiecīgajā sēdeklī. Izkāpšanas mērķi atrodas uz torņa grīdas.

Saglabātas kartē novietotās Grunwald un Mariel cīņas un Grunwald parastais līķa laupījums. Pēc cīņas Slinky izsauc lādiņu ar `69265` un sagatavo Sharpshiv's Parachute `36761` ar `69272`. Izpletnis aizņem Slinky sēdvietu 0, un spēlētājs ar galvu somā var iekāpt sēdvietā 1. Torņa efekti sākas pēc privātās nolaišanās galapunkta sasniegšanas. Nolaišanās līkne un torņa efektu izvietojums rekonstruēti no vietējās kartes, sākotnējiem aktieriem un 2015.–2016. gada video vizuālās secības. Chawg joprojām pieņem galvu caur parasto atlīdzības ceļu. [Kvesta secības apraksts](https://warcraft.wiki.gg/wiki/Lightning_Strike_Assassination) · [Kāpšanas un cīņas ieraksts](https://www.youtube.com/watch?v=CvIxo-uX630) · [Laupījuma audits un pārējo ierakstu salīdzinājums](azshara-grunwald-loot-2026-12-21.md)

## Servera pārbaudes

- `NativeAzsharaGrunwaldTower.cpp` sākotnējā būvē atkārtoja trūkstošo izvēli. Gala būvē zonde pieņēma īsto ievadu pie Chawg un kvestu pie Slinky. Ar īstām sarunas paketēm viens spēlētājs izvēlējās sākt kāpšanu, bet otrs sāka automātiski pēc pieņemšanas. Abas ainas izmantoja atsevišķus sēdekļus. Spēlētājs un viņa Slinky izgāja visus trīs sēdekļu pārus. Atkārtota izvēles pakete neizsauca otru ainu.
- Otrs spēlētājs atmeta kvestu kāpšanas laikā un atgriezās pie sākuma. Vienlaikus pirmā spēlētāja kāpšana turpinājās līdz torņa grīdai. Atkārtota pieņemšana izveidoja jaunu kāpšanu. Atvienošanās apstrāde atbrīvoja sākotnējo kustības vadību un pirms saglabāšanas pārvietoja spēlētāju uz sākuma vietu.
- Grunwald nogalināja mednieka mājdzīvnieks, bet Mariel nogalināja spēlētājs. Izpletnī nevarēja iekāpt nepiederošs spēlētājs vai īpašnieks pirms galvas paņemšanas no īstā līķa. Pēc laupījuma paketes īpašnieks ar parasto klikšķi iekāpa Slinky sēdvietā 1 un pabeidza īstu nolaišanās kustību līdz zemei. Pārbaudīta privāto aktieru noņemšana, galvas saglabāšana nolaišanās laikā un Chawg atlīdzība.
- Pirmajās zondēs atjaunota testam vajadzīgo sākotnējo izvēlnes un Mariel laupījuma datu ielāde. Darba labojumā Slinky sēdekļu izkāpšanas koordinātes piesaistītas transportlīdzekļa izkāpšanas apstrādei, kas tiek izmantota, noņemot braukšanas auru. Gala zonde un privātā datubāze pabeidza darbu ar kodu `0`. Privātās datubāzes testa tēlu atlikums bija nulle. Nebija jaunu servera brīdinājumu, kļūdu, assertion, avāriju ziņojumu vai `DBErrors.log` papildinājumu.
- Gala zonde un darba būve saistīta ar vieniem un tiem pašiem `zone_azshara.obj` un `azshara_grunwald_tower.obj`. Darba `worldserver.exe` SHA-256 ir `9ADE8E0F580D3C4C4C0E548A2204993602FAB32F485D81C97D37BB47F1AE3838`. Serveris sasniedza gatavību un pabeidza darbu ar kodu `0` bez jaunas kļūdu diagnostikas. Darba nolasījums apstiprināja Slinky izvēlni, burvestību un aktieru saites, lādiņa galamērķi un `RELEASED` migrācijas SHA-1 `4DA758957D30CE0C34988D788156166702D27367`.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda pilna izspēle, tostarp troses, kamera, mājdzīvnieka uzvedība, izpletņa modelis, torņa efekti un divu klientu vienlaicīga kāpšana. Pārskatītajos video var apstiprināt sākotnējo kāpšanu, cīņu, galvas laupīšanu un gatavošanos nolaišanai. Nolaišanās trajektoriju pārbaudīja servera zonde.

## Diagnostika un diska vieta

`build-extractors/bin/Release/fixed/2026-12-21-azshara-grunwald-tower/` arhivēti 162 pārbaudīti faili. Manifesta SHA-256 ir `71808529C30C548144A0E4BF6132DCE0EDB9982DEF1E7A4C3F13376324577FE9`. Pēc palaišanas pārbaudes noņemti septiņi aizstāti būves un atjaunošanas faili ar kopā 426 616 655 baitiem. Dzēsto failu kontrolsummas glabājas līdzās arhīva manifestam. Saglabāti abi gala saites objekti un divas jaunākās atjaunošanas kopijas.
