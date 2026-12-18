# Xuen saruna ārpus artefakta scenārija

Spēlētājs Kun-Lai Summit nodeva `The Coming Storm` (43334) pie Xuen un izvēlējās sarunas atbildi. Xuen paziņoja par cīņas sākumu, lai gan spēlētājs atradās āra kartē 870. NPC 60968 veidni izmanto gan četri āra izvietojumi, gan scenārija Xuen 371066 kartē 1526. Veidnes noklusētās izvēlnes 19100 atbilde bija pieejama āra NPC. Tās SmartAI 18. notikums izsauca scenārija dialogu un caur saiti noņēma kvesta devēja karogu.

Kartes 1526 nosacījums piesaistīts Xuen 21 SmartAI sākuma notikumam un abu scenārija izvēlņu 19076 un 19100 atbildei. Nosacījums pārbauda NPC karti arī notikumos bez spēlētāja izsaucēja. Četri sākotnējie scenārija posmu nosacījumi, notikumu saites un NPC karogu konfigurācija saglabāti. Āra Xuen atkal var parādīt kvestu izvēlni. `The Codex of Ra` (43338) saglabā prasību nodot 43334 un servera parasto nākamā ķēdes kvesta pārbaudi.

Darba MySQL migrācija izpildīta ar apturētu worldserver. Atkārtoti nolasīts 21 notikuma un divu sarunas atbilžu kartes nosacījums, četri sākotnējie posmu nosacījumi, scenārija Xuen sarunas karogs un abu kvestu piesaistes. Atsevišķa servera vai automatizētas izspēles pārbaude netika veikta.

Pēc spēlētāja palaišanas serveris ielādēja migrāciju un 15.03.21 sasniedza `ready`. Spēlētāja ekrānattēlā pie āra Xuen bija parastā kvestu izvēlne ar atkārtojamiem Pandaria tempļa treniņiem. Scenārija atbilde vairs nebija piedāvāta. `The Codex of Ra` šim tēlam sarakstā nebija, jo jau bija atlīdzināts nākamais ķēdes kvests `The Voice of Thunder` (39771). To apstiprināja saglabātais atlīdzības ieraksts un `Player::SatisfyQuestNextChain`, kas pārbauda 43338 lauku `RewardNextQuest=39771`. Pirmā 43338 pieņemšana ar tiesīgu tēlu un scenārija saruna vēl jāpārbauda spēlē.

Pēc palaišanas un klienta pārbaudes `Crashes` bija tukša un `DBErrors.log` palika 16 058 baiti. Jaunajā `Server.log` daļā nebija jaunu servera brīdinājumu vai kļūdu.
