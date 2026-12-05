# Legion iebrukumu mērķi Val’sharah, Highmountain un Azsuna

## Zagmothar 45927

Iebrukuma ierakstam trūka sākšanas apgabala un aktiera 117964. Migrācija 29 pievieno Val’sharah apgabalu un Zagmothar patruļu pie pierakstītā 65,2/67,0 punkta ceļā uz Suramar. Augšējā ceļa virsmu pārbaudīju 7.3.5 kartē. Četri patruļas punkti rekonstruēti pēc vietējās kartes augstumiem. Hateful Smash 238586 ir 7.2 laikam atbilstošais fiziskā trieciena un īsā apdullinājuma ieraksts. Servera sākšanas apgabals ir Val’sharah 7558. Precīzā sākotnējā patruļa un attēlojums kartē paliek klienta pārbaudei. [Iebrukuma apraksts](https://warcraft.wiki.gg/wiki/Assault_on_Val%27sharah) [Zagmothar uzvedība](https://warcraft.wiki.gg/wiki/Zagmothar)

`NativeLegionAssaultObjectives.cpp` pārbaudīja neaktīvu rotāciju, 11473 piekļuves nosacījumu, ielādēto patruļas ceļu, Alliance spēlētāja un Horde mednieka mājdzīvnieka nāvējošo triecienu, automātisko atlīdzību un fāzes noņemšanu pēc atlīdzības un rotācijas dzēšanas. Darba MySQL reģistrēja migrāciju ar SHA-1 `633C62024E8089341F4F2203FB578F066F6E5D28` kā `RELEASED`.

## Save the Tadpoles! 46262

Migrācija 30 pievieno Shipwreck Cove 7883, trīs 268380 būrus un 16 pretiniekus no četrām zināmajām sugām. Izvietojumi rekonstruēti no vietējās piekrastes datiem. Saglabāta īstā būra kvesta saite, burvestība 240352 un pārējo trīs sugu ieskaite ar sākotnējo 119654 atsauci. Vēsturiskajā uzdevumā jāatver trīs būri un jāuzvar 16 pretinieki. [Shipwreck Cove uzdevums](https://warcraft.wiki.gg/wiki/Save_the_Tadpoles%21) [Pretinieki un mērķi](https://www.wowhead.com/ptr/quest%3D46262/save-the-tadpoles)

Abām frakcijām pārbaudīta būru atvēršana ar parasto klienta paketes apstrādi, atkārtota klikšķa atteikums un 16 spēlētāja, mājdzīvnieka un sarga nāvējošie triecieni līdz atlīdzībai. Pārbaudīta arī fāzes noņemšana, beidzot nepabeigtu rotāciju. Būru glābšanas kustību attēlojums, izvēles 119630 mērķis un katras pretinieku sugas sākotnējā uzvedība vēl nav pārbaudīta. Darba MySQL migrāciju reģistrēja ar SHA-1 `8AB351C8D64857C1E27CEDFA56F183B742AFFA5F` kā `RELEASED`.

Pēc abu migrāciju ielādes darba kontrolstarts sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, `DBErrors.log` ierakstiem vai servera diagnostikas.

## Release the Wardens! 45058

Migrācija 31 atjauno Farondale 7556 iebrukuma rotācijas apgabalu un fāzi, desmit notvertos Scalewarden 115969, četras iebrukuma pretinieku sugas un Qixgor 117792. Izvietojumus rekonstruēju pie esošajiem Farondale aktieriem un katra punkta augstumu izmērīju ielādētajā 7.3.5 kartē. Glābšana izmanto sākotnējo 230905 burvestības ieskaiti. Serveris pieņem klikšķi no tuvumā esoša dzīva spēlētāja ar redzamību uz vēl notvertu pūķi. Kad burvestība sasniedz pūķi, SmartAI noņem klikšķi un aktieris aiziet. [Farondale uzdevums](https://warcraft.wiki.gg/wiki/Release_the_Wardens)

Izolētā serverī katra frakcija ar parasto klikšķa paketi izglāba desmit dažādus pūķus līdz atlīdzībai. Pārbaudīju atkārtota klikšķa atteikumu un fāzes noņemšanu, kad beidzas nepabeigta rotācija. Pirmais mēģinājums atklāja, ka tuvējā aktiera augstuma pārnešana uz nobīdīto punktu var aizsegt redzamību. Pēc katra faktiskā augstuma iestatīšanas visas glābšanas izdevās un diagnostika bija tīra. Izvēles 117757 mērķim vietējā datu kopijā ir vispārīga neredzama veidne. Sākotnējā kartes darbība un izglābto pūķu klienta attēlojums vēl nav apstiprināti. [Servera regresija](../../tools/tests/NativeLegionAssaultObjectives.cpp)

Darba MySQL reģistrēja migrāciju ar SHA-1 `FFDB401E8668052193C1912C9E754988CB678767` kā `RELEASED`. Ar izvietotās būves arhīvu atkārtoti pārbaudīju visus trīs iebrukumus. Darba kontrolstarts un regresijas beidzās ar kodu 0 bez jaunām avārijām, `DBErrors.log` ierakstiem vai servera diagnostikas.

## Iebrukumu izvēles mērķu pārbaude

*Save the Tadpoles!* 7.3.5 dati sasaista būri 268380 ar atvēršanas burvestību 240352 un glabā atsevišķu slēptu mērķi deviņiem Captured Tadpole 119630. Pārskatīju visu 2017. gada ierakstu ar 2,5 sekunžu kadru soli, kā arī būra atvēršanu no 3:14 līdz 3:24 ar ceturtdaļsekundes soli. Ierakstā redzama būru atvēršana un cīņa līdz atlīdzībai. Precīzu tadpoļu skaitu pie viena būra un to bēgšanas trajektoriju no kadriem nevarēju droši nolasīt. Migrācija 34 izvieto trīs esošās, pret kauju aizsargātās veidnes katrā būrī atbilstoši trim būru un deviņām slēptā mērķa ieskaitēm. [2017. gada spēles ieraksts](https://www.youtube.com/watch?v=KcDU4vikomw) [Captive Tadpole atrašanās vietas](https://www.wowhead.com/npc%3D119630/captured-tadpole)

Atvēršana pārbauda dzīvu spēlētāju, attālumu, redzamību, aktīvu rotāciju un trīs konkrētajam būrim piesaistītus dzīvus tadpoļus. Pēc atvēršanas viņi sāk bēgt un pēc četrām sekundēm pazūd. Ieskaiti saņem būra atvērējs. Servera regresijā abām frakcijām pārbaudīju atteikumu no pārāk liela attāluma, trīs būrus ar deviņām izvēles ieskaitēm, dzīvu radījumu bēgšanu, atkārtota klikšķa atteikumu, standarta kaujas mērķi un atlīdzību. Darba MySQL migrāciju reģistrēja kā `RELEASED` ar SHA-1 `A15B010CEF94A50919996753EBA6E5771B43C6A9`. Klienta kustību attēlojums un vēsturiskais novietojums katrā būrī vēl nav apstiprināti. [Servera regresija](../../tools/tests/NativeLegionAssaultObjectives.cpp)

*Release the Wardens!* apraksts apstiprina klikšķināmas kartes. Vietējā 7.3.5 burvestība 234183 piešķir personīgu 117757 ieskaiti, bet divos TrinityCore arhīvos un darba datos nav kartes izvietojuma vai objekta saites uz šo burvestību. Arī 117757 kataloga ierakstam nav zināmas koordinātas. Izvēles mērķim vēl jāatgūst klikšķināmais objekts un izvietojums. [Farondale uzdevums](https://warcraft.wiki.gg/wiki/Release_the_Wardens%21) [Map 117757 kataloga ieraksts](https://www.wowhead.com/npc%3D117757/map)

## Farondale kartes mijiedarbības atjaunošana

Migrācija 35 ievieto trīs klikšķināmas kartes Farondale 7556 iebrukuma fāzē 7467. Izmantoju esošo Legion kaujas kartes modeli 26338 un pārbaudīju augstumu katram izvietojumam ielādētajā 7.3.5 kartē. Divus 2017. gada Azsuna iebrukuma ierakstus pārskatīju ar trīs un piecu sekunžu kadru soli. Pirmajā pie 0:20 redzama *Release the Wardens!* pabeigšana kaujā. Tuvāks 0:15–0:27 pārskats ar ceturtdaļsekundes soli neuzrāda kartes klikšķi. Tāpēc kartes izskats un izvietojums ir rekonstrukcija, kuras pamatā ir vietējie Legion dati un apraksts par klikšķināmām kartēm. [Iebrukuma ceļvedis](https://www.youtube.com/watch?v=Jj6lAZpx9xc) [Otrs 2017. gada ieraksts](https://www.youtube.com/watch?v=kO5qlLe4ngo) [Kartes mijiedarbības apraksts](https://warcraft.wiki.gg/wiki/Release_the_Wardens%21)

Klikšķis izmanto sākotnējo 234183 personīgās ieskaites burvestību. Serveris pārbauda dzīvu spēlētāju, attālumu, redzamību, fāzi, aktīvu rotāciju un trūkstošu 117757 ieskaiti. Izolētā pārbaudē abām frakcijām tika ielādētas visas trīs kartes, pārbaudīts atteikums no attāluma un viena ieskaite ar vairākiem klikšķiem. Pēc kartes izmantošanas kvestu joprojām vajadzēja pabeigt ar glābšanu. Pārbaudīta arī kartes fāzes noņemšana, kad beidzas nepabeigta rotācija. Faktiskais izskats, klikšķa kursors un atteikuma attēlojums jāpārbauda klientā. [Servera regresija](../../tools/tests/NativeLegionAssaultObjectives.cpp)

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `155181E44200B0B7DCBB9D3069E34A4930DEF1AF`. Pārbaudīju visas trīs objektu rindas darba datos. Izvietotās būves kontrolstarts sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, servera brīdinājumiem vai `DBErrors.log` ierakstiem.
