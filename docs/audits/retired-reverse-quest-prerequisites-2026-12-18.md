# Sešu kvestu bloķētie piedāvājumi

Iepriekšējās migrācijas noņēma sešu kvestu tiešo `PrevQuestID` prasību. Pilnais pasaules ielādētājs vēl nolasīja atslēgto ievada kvestu `NextQuestID` kā prasību pēc to atlīdzības. Agrākās zondes ielādēja tiešo priekšnoteikumu. Tādēļ to pieņemšanas pārbaudēs šis otrais ceļš neparādījās.

| Kvests | Atslēgtais priekšnoteikums | Sākotnējais devējs |
| --- | --- | --- |
| 1204, *Mudrock Soup and Bugs* | 1260 | Morgan Stern 4794 |
| 5581, *Portals of the Legion* | 5381 | Felgur Twocuts 5395 |
| 7141, *The Battle of Alterac* | 7221 | Prospector Stonehewer 13816 |
| 7142, *The Battle for Alterac* | 7222 | Voggah Deathgrip 13817 |
| 9345, *Preparing the Salve* | 9344 | Grelag 16858 |
| 25021, *Blood to Thrive* | 27081 | Mazoga 38927 |

Migrācija noņem tieši šīs sešas vecās saites, ja avota kvests ir atslēgts un galamērķim jau noņemta tiešā prasība. Pirms un pēc ieviešanas pārbaudītas abas devēju un saņēmēju tabulas, sešu ievada kvestu atslēgšana un esošie turpinājumi 1258, 10213 un 25025.

`NativeRetiredReverseQuestPrerequisites.cpp` ielādēja abas priekšnoteikuma saites. Izolētajam momentuzņēmumam testa pagaidu tabulā piemēroja sešus agrākos tiešās saites labojumus, kas jau bija darba datos. Sākuma pārbaudē visi seši devēji noraidīja jauna tēla pieņemšanas paketi. Pēc jaunās migrācijas divkāršas piemērošanas visi seši pieņēma paketi un izveidoja nepabeigtu ierakstu bez agrā ievada atlīdzības. Agrākie atsevišķie testi aptver priekšmetu vākšanu, peta un grupas ieskaiti, Alterac frakciju uzvaras ieskaiti, nodošanu un turpinājumus. Šajā kārtā tie netika pilnībā atkārtoti. Klientā vēl nav pārbaudīti marķieri un parastā izspēle. [Morgan Stern](morgan-stern-2026-11-30.md) [Desolace](desolace-demon-portals-2026-11-30.md) [Alterac un Grelag](level-50-60-quests-2026-12-01.md) [Mazoga](retired-quest-prerequisites-2026-12-01.md)

Pirmā zonde beidzās pie datu stāvokļa pārbaudes, jo momentuzņēmums bija pirms iepriekšējām migrācijām. Nākamajā mēģinājumā pārbaudes vidē trūka kartes 0 sadursmju inicializācijas, kas izraisīja assert un astoņus pārtrauktus izolētās MariaDB savienojumus. Pēc karšu inicializācijas otram testam vēl vajadzēja ielādēt Alterac notikuma karogu. Abu noslēdzošo režīmu un darba kontrolstarta pārbaudes beidzās tīri. Izolētā MariaDB korekti beidzās ar kodu 0, un tās palaišanas pārbaude atgrieza kļūdu agrāk ierakstīto astoņu brīdinājumu dēļ. Testu varoņiem izolētajā datubāzē nepalika kvesta vai inventāra rindu.

Darba migrācijas statuss ir `RELEASED` ar SHA-1 `85D5487466FE6B8EB037C28E42440982FB6A4D3C` un faila SHA-256 `62216449500F0F372182FF9EEBB6C6FF47BADEC066BB73EC71D30D80BE9F771F`. Darba `worldserver.exe` SHA-256 ir `DB7CCC690E4F14CEB4E063B70DD55F7CF188D52E0B9B0FF26132CC0DC148B01D`. Uzdevumam palaistais serveris sasniedza gatavību un korekti beidzās ar kodu 0. Darba un gala testu žurnālos netika atrasti jauni brīdinājumi, avāriju pārskati vai `DBErrors.log` ieraksti.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-18-retired-reverse-prerequisites/` saglabāti 130 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `A1548F4D8B3548A4B6F8F04457D7ADCB6CE50E3BE7B9C6B03F6D9412B6B9C37E`. Izdzēsti četri atjaunojami zondes būves faili ar 197 233 975 baitiem. Dzēšanas manifesta SHA-256 ir `D6BBFDA93FC3333C1604368955AE47F7F09D944F2CB24624E66B0ACA751E33D2`. Darba konfigurācija, izpildfails un jauktais kļūdu žurnāls pārbaudīti arī pēc dzēšanas.
