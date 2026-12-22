# Delivering the Message (10406)

Iepriekš Protectorate Demolitionist 20802 aizgāja līdz desmitajam punktam, nospēlēja darba animāciju un pēc pauzes ar novecojušu SmartAI 15. darbību piešķīra ieskaiti apkārtējiem spēlētājiem. Abās iepriekšējās pilnā maršruta zondēs serveris reģistrēja `Deprecated function AreaExploredOrEventHappens called for quest 10406`. Trūka aizsardzības posma ar diviem *Ethereum Nexus-Stalker*.

Vietējais TDB 735.00 arhīvs un TrinityCore vēstures komits `d54bd739f2` saglabā uzbrucēju koordinātas un sarunu secību. Vēlākajā labojumā izmantotā ieskaites burvestība 35680 nav pieejama vietējā 26972 spell katalogā. Ameer saglabā reālo pieņemšanu un izsaukumu ar 35679 un parametriem 64. Desmit esošie ceļa punkti saglabāti, un pievienots atkāpšanās punkts no vietējās TrinityCore vēstures. Sarunām izmantoti pārbaudītie 18432–18442 teksta ieraksti. Darba un kaujas posms atjaunots ar diviem 20474 no arhīvā saglabātajām koordinātām, reālo Shadowsurge 36517 un atsevišķu atkāpšanos pirms 35517 teleportēšanās vizuālās darbības.

Demolitionist un uzbrucēji ir piesaistīti faktiskajam pieņemtā kvesta mēģinājumam. Ieskaiti pie atkāpšanās punkta saņem dzīvs spēlētājs ar aktīvu kvestu un viņa klātesošs, tiesīgs grupas biedrs. Atmešana atceļ mēģinājumu un noņem izsaukuma auru. Pavadoņa nāve izbeidz īpašnieka mēģinājumu. Ameer pieņemšanas darbība izmanto to pašu izsaukuma burvestību arī tad, kad spēlētājam vēl darbojas globālais atdzišanas laiks.

## Serveris

Izolētā zonde nosūtīja īsto Ameer pieņemšanas paketi vairākiem spēlētājiem. Pārbaudīja atsevišķus mēģinājumus, atkārtota izsaukuma liegumu, atmešanu, atkārtotu pieņemšanu, pavadoņa nāvi un tā neveiksmes atzīmi. Pēc atkārtošanas zonde izgāja ceļu līdz abiem īstajiem uzbrucējiem, kurus pieveica spēlētājs un viņa mājdzīvnieks. Agrīna abu uzbrucēju nāve kvestu nepabeidza. Pie atkāpšanās punkta ieskaiti saņēma īpašnieks un tuvumā esošs grupas biedrs. Blakus esošs spēlētājs ar savu 10406 palika nepabeigtā stāvoklī. Pārbaudīta nodošana Ameer un nākamā kvesta 10408 pieejamība.

Izolētā pārbaude atklāja, ka vecā pieņemšanas darbība uzreiz pēc atmešanas var neizsaukt jaunu pavadoni. Labotajā atkārtojumā pārbaudīts gan dublikāta atteikums, gan jauns pavadonis pēc atmešanas. Pagaidu laupījuma tabulai sākumā trūka Nexus-Stalker rindu. Ar oriģinālajām rindām gala zonde pabeidzās bez jaunas kļūdu diagnostikas. Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunām avārijām, servera brīdinājumiem vai `DBErrors.log` ierakstiem.

Darba migrācija ir `RELEASED` un atbilst SQL SHA-1. Gala saites kartē pārbaudīti `zone_netherstorm.obj`, `Map.obj` un `Player.obj`. Darba `worldserver.exe` SHA-256 ir `1ED6C0097F99CFA8CFCA2C2746282D76C63249C5C5B4E21BB661029A3B99BF9D`. Lokālajā arhīvā `build-extractors/bin/Release/fixed/2026-12-22-protectorate-demolitionist/` saglabātas 175 datnes, ieskaitot iepriekšējās ieskaites kļūdas un labotās zondes diagnostiku. Diagnostikas manifesta SHA-256 ir `7E2BB36E64353C02BA339AD39FF03331EF386E88A3F739120E9F8A8E4CC42EC9`. Pēc astoņu lieku būves failu dzēšanas pārbaudītas 194 paturēto datņu kontrolsummas. Dzēsto failu kopapjoms ir 314 275 887 baiti, manifesta SHA-256 ir `D039AFB48FEFBF03ED22485D4CB81F2324D5C32977EA7121F450527F6F637D27`.

## Klients

Atvērtas faktiskā ceļa, dialoga, aizsardzības kaujas attēlojuma, teleportēšanās vizuālās darbības un nodošanas pārbaudes. Izolētajā testā spēlētāju pozīcijas tika pārvietotas līdzi pavadonim. Tuvumā esošu grupas biedru scenārijs ir pārbaudīts servera zondē.
