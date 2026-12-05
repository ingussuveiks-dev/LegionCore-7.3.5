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
