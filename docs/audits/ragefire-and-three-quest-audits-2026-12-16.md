# The Secrets of Ragefire un trīs 10 × 10 kvestu auditi

## The Secrets of Ragefire

Zonde izmantoja esošo 1131 karti, 219 scenārija posmus, īstās rindas ieejas un Elaglo 71030 izvietojumu. Tā sāka no *Sealed Gate* noslēguma un palaida Elaglo īsto *Holdout* ievadu. Visi četri uzbrukuma viļņi ar 4, 5, 4 un 4 ienaidniekiem parādījās, pabeidza ieejas lēcienus un tika sakauti. Katrs vilnis atvēra nākamo, bet ieskaiti nedeva. Pēc tiem Elaglo pabeidza savu lēcienu un kļuva uzbrūcams.

Heroic Alliance 625 un Horde 808 pēc Elaglo nāves ieskaitīja attiecīgi 32900 un 32901 tieši vienreiz, un sākotnējie kvesta devēji izsniedza atlīdzību. Horde pēdējo sitienu deva mājdzīvnieks. Normal 649 pabeidza scenāriju bez *Heroic Deeds* ieskaites. Atkārtots fināla paziņojums kredītu nepavairoja. Darba kodam un datiem labojums nebija vajadzīgs. Zondi palaiž ar `PANDARIA_RAGEFIRE_ONLY=1`. Klienta rinda un pirmās trīs nodaļas šajā pārbaudē nav izspēlētas. [Kopīgais Heroic Deeds audits](heroic-deeds-2026-12-16.md)

## Trīs audita kārtas

Darba MySQL pasaules un hotfix dati eksportēti tikai lasāmās transakcijās. Tajos bija 22 975 kvestu ieraksti ar kvesta vai minimālo līmeni no 1 līdz 100. No ieslēgtajiem atlasīti 300 atšķirīgi ieraksti ar novietotu sākuma aktieri un konkrētu signālu. Atlasē izlaisti ID, kas jau bija vecāku auditu tabulu pirmajā kolonnā. Katrā no trim kārtām ir desmit grupas pa desmit kvestiem.

1. [Mērķu ieskaite](quest-ten-by-ten-2026-12-16-1.md) — 100 kvesti ar sākotnēji neizsekotu ieskaites avotu. Trīs gadījumos jau apstiprinātie privātie aktieri vai izsaukumi izskaidro signālu. Divos *Reporting For Duty* variantos atrasti sarunu ieskaites skripti, taču Harrison Jones 84223 un Belloc Brightblade 88448 parādīšanās vēl jāizseko.
2. [Sākšana un nodošana](quest-ten-by-ten-2026-12-16-2.md) — 100 kvesti ar vismaz vienu neizsekotu aktieri. Diviem *Brackenspore* variantiem precizēts jau pārbaudītais iknedēļas garnizona piedāvājums un īstais atlīdzības aktieris.
3. [Priekšmetu avoti](quest-ten-by-ten-2026-12-16-3.md) — 100 kvesti ar priekšmetu vai laupījuma signāliem. 14 Ashran uzdevumu priekšmetu avots ir pretējās frakcijas spēlētāja ķermeņa laupījums, ko statiskās laupījuma tabulas neaptver.

296 no 300 gadījumiem vietējā TDB 735.00 arhīvā bija vismaz viena NPC vai objekta sākšanas vai nodošanas saite. Vienam no četriem atlikušajiem atradās saites jaunākajā TDB 12.1 arhīvā, un tā darba maršruts joprojām jāpārbauda 7.3.5 datos. Audits apstiprina datu saites un iepriekšējo pārbaužu esamību. Tajā atlasītos 300 kvestus šajā kārtā neizspēlēja līdz atlīdzībai un darba datubāzi nemainīja. Visas 33 auditora regresijas izturētas. Ragefire un datu pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` rindu.

## Diagnostika un vecās būves

Izolētie Ragefire dati atjaunoti, un privātais datubāzes process noslēdzās ar kodu 0. Darba `worldserver.exe` pārbaudes summa ir `B9A9E4D38D6E64198FC192ED7CB9B29CF7A65852DB54187E76475939295E3C26`. Arhīvā `build-extractors/bin/Release/fixed/2026-12-16-ragefire-and-three-audits/` ir 56 ar SHA-256 pārbaudītas diagnostikas kopijas. Pierādījumu manifesta SHA-256 ir `13A993CFC0B32FEDE27D055454ABED4FF98B077F025C5B5FB9373EDFFA94D9BB`.

Izdzēsti seši pagaidu Ragefire pārbaudes būves faili un 241 aizstāts izpildfails vai simbolu fails no trim vecajām atjaunošanas mapju kopām. Atbrīvoti 22 684 153 209 baiti. Dzēšanas manifesta SHA-256 ir `2B7720BB18C96E3305856F3B1119E950CFCCE81D40844A34A3FBD7D1C0E163F3`. Pēc tīrīšanas pārbaudītas abu darba serveru bināro failu, konfigurāciju, saites bibliotēku, aktīvā kļūdu žurnāla un pēdējās darba būves atjaunošanas kopijas kontrolsummas.
