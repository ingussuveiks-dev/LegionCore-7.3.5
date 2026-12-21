# Blacken the Skies pieņemšana pie Hackel (24430)

Darba datos Jr. Bombardier Hackel 36903 piedāvāja 24430 arī pirms Valormok iepriekšējo uzdevumu atlīdzībām. Vēsturiskajā Azshara ceļvedī šo piedāvājumu atver abas atlīdzības par *Push the Button!* 14477 un *Let Them Feast on Fear* 24433. Atjaunoti abi piedāvājuma nosacījumi. Atsevišķais *Grounded Wind Rider* 36900 nosacījums joprojām prasa aktīvu un nepabeigtu 24430. [Vēsturiskais Azshara ceļvedis](https://www.wow-pro.com/source-code-azshara/)

## Servera pārbaudes

- Sākotnējā zonde pie īstā Hackel reproducēja piedāvājumu pirms abām atlīdzībām. Labotajā zondē abi vienas atlīdzības varianti tika noraidīti. Pēc abu prasīto atlīdzību ierakstīšanas Hackel pieņēma kvestu. Zonde pārbaudīja atteikumu iekāpt bez kvesta, pēc atmešanas un pēc atlīdzības. Pēc atkārtotas pieņemšanas parastais klikšķis iekāpināja spēlētāju īstajā 36793 vēja jātniekā.
- Īstā bumba tornī deva nulles ieskaiti komandpunktam. Oriģinālā komandpunkta trāpījums deva vienu, atkārtots trāpījums skaitītāju nepalielināja. Seši *Talrendis Glaive Thrower* bija atsevišķi nāves mērķi. Pēc izkāpšanas Hackel piešķīra atlīdzību. Bumbas pozīcijās transportlīdzekli novietoja zonde. [Komandpunkta labojuma audits](blacken-command-post-2026-11-29.md)
- Pirmajā zondē privātajā datu kopijā trūka agrākā komandpunkta labojuma. Pilnas zonas skriptu reģistrācija tur arī ziņoja par nepiesaistītiem nesaistītu kvestu skriptiem. Gala zondē izmantota īstā iepriekšējā migrācija un mērķētā komandpunkta reģistrācija. Abās gala zondēs un darba servera startā nebija jaunu servera brīdinājumu, kļūdu, assertion, avāriju vai `DBErrors.log` ierakstu.
- Darba būve `351E32400BD317BC27580C02F1FC527800FE03EA2238622212C6B34FEE426980` un native zonde izmantoja vienu un to pašu pārbaudīto `zone_azshara.obj`. Darba serveris ielādēja migrāciju ar `RELEASED` SHA-1 `24082DBDC6426F3FDA22621F8E89813AC8C5AD6C`, sasniedza gatavību un noslēdzās ar kodu 0. Darba datos nolasīti abi piedāvājuma nosacījumi un sākotnējais akceptēta kvesta nosacījums iekāpšanai. Arhīvs un tīrīšanas manifests ir lokālajā `build-extractors/bin/Release/fixed/2026-12-21-azshara-blacken/`.

## Spēles klients

Darba klientā vēl jāpārbauda Hackel piedāvājums pēc abu kvesta ķēžu izspēles, iekāpšana, stūrēšana, bumbas tēmēšana, lidojuma attēlojums un faktiskā nodošana.
