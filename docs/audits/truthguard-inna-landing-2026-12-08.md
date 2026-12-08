# Inna the Cryptstalker nosēšanās

Shield’s Rest otrajā posmā spēlētājs novēroja, ka Inna vizuāli stāv daļēji zemē. Viņš varēja uzbrukt Innai, sakaut viņu un Shae un turpināt cauri kapa ieejai.

Inna ir Shae sēdvietas 0 pasažiere. Pēc nokāpšanas kodols sāk pārvietošanos uz drakona pozīciju. Cīņas pirmkodā abiem NPC bija kopīgs lidojošā kritiena stāvoklis, kuru Inna varēja nolasīt pirms inicializācijas. Tagad kritiena stāvoklis ir inicializēts un drakona atiestatīšanas kustība attiecas tikai uz Shae. Nokāpšanas pozīcija tiek piesaistīta vietējam statiskajam reljefam. Inna sāk gājienu uz sākotnējo cīņas punktu ar ieslēgtu gravitāciju un izslēgtu lidināšanos, izmantojot tajā izmērīto zemes augstumu.

Legion kartes 1495 apgabalā 7744 statiskā zeme Innas sākotnējā cīņas punktā ir −8,286. Shae kritiena punkta zeme ir −9,620. Pārbaudīti arī abu punktu tuvākie reljefa paraugi. Saglabāta abu pretinieku sakaušanas prasība kapa atvēršanai. Darba būvējums sāka darbu un aizvērās bez jauniem žurnāla ierakstiem par kļūdām vai avārijām. Fiksētā izvietojuma un nolaišanās izskatu pārbauda klientā ar laboto būvējumu.

## Labojums pēc atkārtotās izspēles

Atkārtotajā izspēlē spēlētājs redzēja Innas šūpošanos gaisā un slīdēšanu uz nogāzi, kur modelis palika daļēji zemē. Iepriekšējā versija vispirms izmantoja transportlīdzekļa nokāpšanas kustību un pēc tam sāka otru kustību ar zemes maršruta meklēšanu. Legion video atlasītajos kadros no 0:57 līdz 1:03 Inna stāv pie ieejas ar loku, kamēr Shae paliek gaisā. Vēlākajos kadros ir redzama cīņa vispirms ar Innu, tad ar dzīvo Shae. [Shield’s Rest izspēle](https://www.youtube.com/watch?v=y2_QRpKitO4&t=57s)

Tagad vienīgi dzīvas Innas faktiskā izkāpšana no dzīvas Shae 0. sēdvietas kartē 1495 izmanto vienu krītošu kustību līdz sākotnējās cīņas punkta grīdai. Pirms kustības kodols noņem lidošanas un lidināšanās karogus, ieslēdz gravitāciju un iestata zemes animāciju. Kustībai ir tiešs galamērķis, tāpēc zemes maršruta ģenerators vairs nepārrēķina augstumu gaisā. Cīņas aktivizācija gaida kustības beigas, pēc kurām Inna ieņem loka stāju. Pārbaudīts avots, gala saites ievades un izvietotā faila SHA-256 `4FE45E3B9972D0EF4F118CC933AFF0B68DA499F89DC370D3B3E09F70D2F4345C`. Abi darba serveri sasniedza gatavību un aizvērās ar kodu 0. Avāriju, jaunu kļūdu un brīdinājumu nebija. Kritiena atveide un kāju novietojums vēl jāpārbauda spēlē.

Spēlētājs pēc `281f16ce7` izvietošanas apstiprināja labojumu. Kadrs rāda, ka Inna pēc otrās replikas stāv uz zemes ar loku, kamēr Shae ir gaisā. Diagnostikas arhīvā `build-extractors/bin/Release/fixed/2026-12-08-inna-dismount/` pārbaudītas 19 failu kontrolsummas. Manifesta SHA-256 ir `928FB23BB7223BA82D73CA2D206EA1560D3CA8723A3653B6D1B9C3A5670D4AE8`. Pagaidu būvējuma failu noņemšana atbrīvoja 1 358 889 528 baitus. Iepriekšējais izpildfails un arhivētā diagnostika ir saglabāti.
