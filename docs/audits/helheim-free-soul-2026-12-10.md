# Helheim gūstekņi

## Free Soul atbrīvošanas ceļš

Trīs parastie *Unworthy Soul* 91818 izvietojumi 11546716, 11546717 un 11546718 jau pieņēma klikšķi ar 182355 *Free Soul*. 26972 burvestībai ir dummy efekts un darba datos tai trūka īstenojuma. Atsevišķais 12743000 izvietojums ir karotāja fāzē 8306. Tāpat atsevišķs ir Colborn būris 241778 ar uzdevuma 39837 mērķi. [Colborn uzdevuma audits](stormheim-unworthy-task-2026-10-15.json)

Migrācija piesaista skriptu esošajai *Free Soul* burvestībai. Trīs parastie gūstekņi pieņem dzīva tuvumā esoša spēlētāja klikšķi viņa fāzē, ja žurnālā ir *An Unworthy Task*, *Raze Hel* vai aktīvas rotācijas *Razing Hel*. Gūsteknis atskaņo esošo repliku. Viena atbrīvošana dod vienu 91926 grupas ieskaiti atbilstošiem dalībniekiem, un aktieris izmanto savu jau saglabāto 180 sekunžu atjaunošanās laiku. *An Unworthy Task* Colborn ieskaite joprojām nāk no paša Colborn būra.

91926 sasaisti ar atbrīvošanu rekonstruēju no abiem uzdevumu mērķu svariem. 26972 datos tas ir *Razing Hel* vienīgais 10 punktu mērķis, un spēlētāja pieraksts apraksta pilnu joslu pēc desmit gūstekņiem bez kaujas. *Raze Hel* šim mērķim dod divus punktus, kā norādīts tā laika uzdevuma aprakstā. 192433 joprojām dod to pašu mērķa ieskaiti no Kvaldir Spoils. [Razing Hel mērķis un gūstekņu pieraksts](https://www.wowhead.com/quest%3D41925/razing-hel) · [Raze Hel mērķu svari](https://www.wowhead.com/quest%3D38343/raze-hel)

## Servera pārbaudes

Pirmslabojuma salīdzinājumā abām frakcijām *Free Soul* sākās, bet gūsteknis nepazuda un ieskaites nebija. Labotajā variantā īstās klikšķa paketes atbrīvoja visus trīs gūstekņus. Pārbaudīti atteikumi spēlētājam bez kvesta, attālinātai paketei un mājdzīvnieka burvestībai, kā arī atkārtots klikšķis pie tā paša gūstekņa. Pārbaudīta viena ieskaite tuvumā esošam piemērotam grupas biedram un attālinātā biedra izslēgšana. Abas frakcijas pēc trim gūstekņiem un 47 sākotnēji izvietotiem kaujas mērķiem saņēma 200 Order Resources tieši vienu reizi. Horde izmantoja mājdzīvnieka nāvējošo sitienu. Pārbaudīts arī aktīvas un neaktīvas *Razing Hel* rotācijas atšķirīgais rezultāts ar izolētā testa rotācijas ierakstu. Colborn mērķis un karotāja fāzes burvestības ceļš saglabāja iepriekšējo darbību. [Servera zonde](../../tools/tests/NativeHelheimFreeSoul.cpp)

## Atvērtie soļi

Izolētais *Free Soul* tests sākotnēji pārbaudīja tikai atbrīvošanas ieskaiti pie aktīvas testa rotācijas. Vēlāk atrasta vēsturiskā 41925 rotācijas rinda un atsevišķi pārbaudīta piedāvājuma un atlīdzības ķēde. [Razing Hel rotācija](razing-hel-rotation-2026-12-10.md)

Parastajiem būriem un siekstiem vēl vajadzīga pierādāma saite ar katru 7.3.5 gūstekni, atvēršanas animāciju un uzvedību pēc atbrīvošanas. Trīs esošie klikšķināmie aktieri izmanto dokumentēto atbrīvošanas ieskaiti un servera atjaunošanos. Pilna klienta izspēle vēl jāapstiprina. [Legion maršruta apraksts](https://www.youtube.com/watch?v=g3mNwoSP7Pw)

### Esošo būru izvietojumu salīdzinājums

Darba datos tuvākās atbilstoši nosauktās būru veidnes no trim parastajiem aktieriem ir 20,664 līdz 28,608 jardu attālumā. 26972 modelim 7469 robežas ir aptuveni 4,64 × 4,86 × 4,28 jardi, un lielākais pārbaudītais veidnes mērogs ir 1,3. Parastajam izvietojumam 11546717 tuvumā ir *Cursed Bones* 240586. Vienīgais gūsteknis esošā būra iekšpusē ir karotāja fāzes aktieris 12743000 pie 241779, 0,854 jardu attālumā. Parastajiem būriem nebija darbības rindu, kas norādītu atbrīvojamo 91818. Šiem novietojumiem vajadzīgs 7.3.5 avots, kas sasaista būra klikšķi ar konkrēto aktieri vai apstiprina citu atbrīvošanas avotu.

## Izvietošana un diagnostika

Darba MySQL reģistrēja migrāciju `2026_12_10_03` kā `RELEASED` ar SHA-1 `636F474EC460AA225704E6D1516A54C964359847`. Gala saitē `Release` funkcija nāk no jaunā `zone_stormheim.obj`, un izvietotā `worldserver.exe` SHA-256 ir `89A530B435D5C188BFF3B97EAD8476BB3FE03E1ACBD984B17F81AD13F5B4CADF`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jauniem brīdinājumiem, kļūdām vai avārijām. Pēc starta atkārtoti pārbaudītas Colborn darba datu saites un abu nākamo uzdevumu piedāvājumi. Izolētā MariaDB noslēdzās ar kodu 0.

Arhīvā `fixed/2026-12-10-helheim-free-soul/` saglabātas 82 diagnostikas kopijas. Tajās ir arī pirmās zondes reģistrācijas kļūda, ko novērsa, zondē ielādējot pārbaudāmo burvestību atsevišķi. Gala salīdzinājums un labotais tests pabeidzās bez jaunas diagnostikas. Arhīva manifesta SHA-256 ir `E126FF838A7D71A40047CB9FE5B7C3B2BA0A3882203B5AC48864BADD8A89F3A3`. Izņemti 13 aizstāti būves faili, atbrīvojot 1 735 822 128 baitus. Dzēšanas manifesta SHA-256 ir `E62B2DC969098C09B912ADBB888A66159BFDDBA27B246DCED2674D88C148A990`. Saglabāta tūlītējā atkopšanas kopija. Pēc tīrīšanas pārbaudītas darba bināro failu, bibliotēku, konfigurācijas un jauktā `DBErrors.log` kontrolsummas.
