# Reporting For Duty abām frakcijām

Ashran koplietotā PvP instance kartē 1191 tika veidota ar 29. režīmu. 26972 `MapDifficulty` un sākotnēji novietotie NPC un objekti izmanto 25. režīmu. Kopīgā ieeja un spēlētāja režīma izvēle tagad izmanto 25. režīmu. Ashran saglabā līdzšinējo līmeņa mērogošanu. Instances kontrolieris turpina izslēgt savu dinamiski izvietoto tēlu un objektu statiskos dublikātus.

Alliance 36130 sarunu tagad ieskaita novietotais Misirin Stouttoe 88682. Horde 36197 to dara Warspear Cymre Brightblade 94864. Cymre X/Y ir no 22908 klienta kvesta mērķa `36197/274422`. Augstums pārbaudīts pret 26972 kartes ģeometriju, un pagrieziena virziens izvēlēts pēc tuvākajiem statiskajiem aktieriem. Angļu tekstiem izmantoti esošie 26124 lokalizācijas ieraksti. Horde Welcome kvests 36196 tagad ved uz 36197. Misirin un Cymre piedāvā arī fragmentu uzdevumus 36133 un 36198. Gorgrond pet battle trenerei 83837 saglabātas savas darbības. Harrison un Belloc paliek piesaistīti viņu izrakumu uzdevumiem. [Blizzard 6.2 Ashran izmaiņas](https://worldofwarcraft.blizzard.com/en-us/news/19366714/patch-62-preview-ashran-updates) [Abu frakciju ievadi un dalībnieki](https://warcraft.wiki.gg/wiki/Reporting_For_Duty) [Cymre Warspear veidne](https://www.wowhead.com/npc=94864/cymre-brightblade)

## Servera pārbaudes

- Vecajā būvē īstā koplietotā 29. režīma instance neielādēja kvesta sākuma NPC. Pārbaudes 25. režīmā abām frakcijām reproducēts arī trūkstošais aizstājēja kredīts.
- Labotā būve izveidoja vienu koplietotu 25. režīma instanci un izmantoja vienādu spēlētāja režīmu. Abi `NativeAshranReporting.cpp` ceļi izmantoja faktiskos novietojumus, pieņemšanas, sarunu un atlīdzības paketes. Attāls pieprasījums nesniedza ieskaiti. Atkārtota saruna skaitītāju nepalielināja. Anne un Ushet piešķīra atlīdzību, un aizstājēji piedāvāja attiecīgo fragmentu uzdevumu. Ecilam un Fura izvietojumi pārbaudīti. Fragmentu savākšanu, šo divu blakus kvestu atlīdzības un klienta izspēli vēl jāpārbauda.
- `Test-AshranLifecycle.ps1` pārbaudīja koplietoto instanci, kontroliera dzīves ciklu un kvesta atiestati. Tajā saglabāts esošais kompilatora brīdinājums par testā slēptu mainīgo. Gala servera zondēs un kanoniskajā startā nebija jaunu servera brīdinājumu vai kļūdu, avāriju failu vai `DBErrors.log` rindu. Privātā datubāze pabeidza tīro atkārtoto pārbaudi ar kodu 0. Agrīnā testa avāriju izraisīja nepareizais kartes objekta tips, ko zondei nomainīja pret `InstanceMap`. Cits agrīns mēģinājums lietoja 26972 neatbalstītu izvietojuma režīma masku. To atmeta un izlaboja koplietotās instances izvēli. Abu mēģinājumu diagnostika ir saglabāta.

## Darba būve un diagnostika

Migrācija `2026_12_16_34_ashran_reporting_for_duty.sql` ir `RELEASED` ar SHA-1 `1B60863B144918238D2223E1186658EE912FB8C6`. Kanoniskais `worldserver.exe` sasniedza gatavību un pabeidza darbu ar kodu 0. Tā SHA-256 ir `A320D8E6299EB2BCF9DEB90080A748794BF21829F3750D0ED9DE0E34C90C0EDA`. Linkera karte apstiprina `MapInstanced.obj`, `Map.obj`, `Player.obj`, `AshranNPCAlliance.obj` un `AshranQuest.obj`. Iepriekšējais 15 659 baitu jauktais kļūdu žurnāls ir saglabāts.

`build-extractors/bin/Release/fixed/2026-12-16-ashran-reporting-for-duty/` glabā 241 ar kontrolsummām pārbaudītu pierādījumu failu. Arhīva manifesta SHA-256 ir `DDA643D4DC3C2E70606768CD7C56600F8060CA433FC660CD95F9E5B443999255`. Noņemti 23 atjaunojami būves faili, kopā 502 029 101 baits. Dzēšanas manifesta SHA-256 ir `3CE764B5F62F3DC3E6CBD27363D22D603345735534CB11D66B324543C1CA4FD3`. Iepriekšējās kanoniskās būves kopija ar pārbaudītu kontrolsummu saglabāta vietējā uzdevuma atjaunošanas mapē.

## Fragmentu nodošanas pārbaude

Paplašinātais `NativeAshranReporting.cpp` pārbaudīja 36133 un 36198 no sākotnējā piedāvājuma līdz Ecilam un Fura atlīdzībai. Testa pretiniekam ielika fragmentus testa sākuma stāvoklī. Spēlētājs pēc tam paņēma 499 un vēl vienu no diviem pretinieku līķiem ar parasto Ashran laupījuma paketi. Atkārtota nāves vai laupījuma apstrāde piešķīrumu nedublēja. Pie 499 kvestu vēl nevarēja nodot. Pie 500 sākotnējais NPC piešķīra atlīdzību un izņēma 500 fragmentus. Spēles kodu mainīt nevajadzēja.

Pārbaudē `fragments-02` saistīti arī faktiskie `Player.obj`, `Map.obj` un `MapInstanced.obj`, lai aptvertu 25. režīma izvēli. Izejas kods 0. Pēc pārbaudes nebija jaunu vai mainītu avāriju, jaunu `DBErrors.log` rindu vai servera brīdinājumu un kļūdu. Pārbaude aptver PvP laupījumu un atlīdzības paketes. Spēlētāja vadīta izspēle un PvE fragmentu avoti ir atsevišķas pārbaudes.
