# Heroic Deeds 32900 un 32901

26972 `LFGDungeons` abos režīmos piedāvā sešas trīs spēlētāju Pandaria kartes. Tās ir 1005, 1030, 1099, 1130, 1131 un 1144. Atbilstošajā `MapDifficulty` katalogā nebija nevienas šo karšu rindas. Turklāt visiem 1031 NPC un 134 objektu izvietojumiem bija nulles maska. Atjaunoti abi režīmi (Heroic 11 un Normal 12) un esošo izvietojumu maska 6144. [Pandaria Heroic scenāriji](https://www.wowhead.com/guide/5-3-heroic-scenarios-and-scenario-changes-1716)

Galvenā Heroic scenārija pabeigšanas notikums piešķir 71496 spēlētājam attiecīgajā instancē ar nepabeigtu savas frakcijas kvestu. Pārbaudes izmanto scenārija karti, grūtību un trīs spēlētāju Pandaria LFG ierakstu. Bonuss, Normal režīms un viena spēlētāja Noodle Time kredītu nedod. Atlīdzības joprojām jāsaņem no 64101 vai 66998.

Native zonde izmantoja `A Brewing Storm` agrāko nodaļu pabeigšanas notikumus, lai pārbaudītu finālu. Tā sagaidīja Borokhula lēciena beigas, pārbaudīja, ka bosam var uzbrukt, tad izpildīja viņa nāves un atlīdzības ceļu. Alliance izmantoja paša tēla pēdējo sitienu, Horde izmantoja mājdzīvnieku. Heroic 639 un 810 deva tieši vienu kredītu un ļāva nodot abus kvestus. Normal 517, bonusa notikums un iepriekšējā dzinēja Heroic salīdzinājums kredītu nedeva. Pārbaudīta abu grūtību ielāde visām sešām kartēm. Klienta rinda, grupa un pārējo piecu scenāriju iziešana praksē paliek atsevišķas pārbaudes.

## Izvietojums un diagnostika

- Darba būves SHA-256 ir `A12D74FDCD1DA02104C6C036C0689D4C527DDF5C8EFA40DE288A4BE6DD60EDFF`. Gala saites karte parādīja aktuālos `Scenario.obj` un `GameObject.obj`, kā arī saglabāto `zone_krasarang_wilds.obj` iepriekšējam labojumam.
- Grūtību migrācija ir `RELEASED` ar SHA-1 `5960DC3616ED09B85D3C87FF566D64FD7176D609`. Izvietojumu masku migrācija ir `RELEASED` ar SHA-1 `FBB227C39FF612E7BD192B3B39F3A3CCA4EA5726`. Darba serveris sasniedza gatavību un noslēdzās ar kodu 0. Gala zondēs un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` rindu. Vecās rindas aktīvajā žurnālā saglabātas.
- Sākotnējā zonde atklāja trūkstošās grūtības un ievadīja pasažieru zonu pārāk vēlu ģeometrijas ielādei. Zondē salabota arī tikai lasāmās sesijas izmantošana rakstošam ielādētājam, kapteiņu publicēšanas un modeļa fāzes pārbaude, instancei piešķirtā bosa GUID atrašana, kritēriju inicializācija un nāves pārbaudes laiks. Agrīnā testa MariaDB ziņoja par pārtrauktiem savienojumiem pēc abām zondes avārijām. Pārlaižot privāto procesu, šis DB žurnāls tika pārrakstīts. Zondes avāriju izdrukas paliek arhīvā. Gala privātā MariaDB sesija pabeigta bez brīdinājumiem ar kodu 0 pēc testa rindu izņemšanas.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-16-shore-leave-heroic-deeds/` ir 175 pārbaudītas diagnostikas kopijas. Pierādījumu manifesta SHA-256 ir `E419FD19EF825377875A2045FC91A97CDFA636EB89476E6B2FC02124E2A34E13`. Izņemti 20 pagaidu būves faili jeb 644 438 133 baiti. Dzēsto failu manifesta SHA-256 ir `79F0B3B3A1E28896C326E6E7A0031D50B705B1C780A57091E13C5E0CC4D76BA8`. Saglabāta iepriekšējās darba būves rezerves kopija.

Turpinājumā pārbaudīti un salaboti *Battle on the High Seas* abu frakciju posmi astoņiem grūtību un rindas ierakstiem. [Kuģu kaujas atlases pārbaude](high-seas-faction-routes-2026-12-16.md)

## Crypt of Forgotten Kings un pārējie fināli

Paplašinātā `NativePandariaShoreHeroic.cpp` zonde ierosināja pirmo divu nodaļu pabeigšanas notikumus un tālāk izmantoja klienta ieejas paketi un īsto bosa nāvi. Pakete ārpus 8340 tilpuma neatvēra pēdējo posmu. Ieeja tajā pārslēdza *Search the Crypt* uz *Destroy the Sha*, un atkārtota pakete posmu vairs nemainīja. Abomination of Anger 61707 nāve Heroic 648 un 813 ieskaitīja abus frakciju kvestus un ļāva saņemt atlīdzību. Horde pēdējo sitienu deva mājdzīvnieks. Normal 504, atkārtots fināla paziņojums un bonuss papildu ieskaiti nedeva. *A Brewing Storm* un *Extended Shore Leave* regresijas arī izturēja pārbaudi.

*Blood in the Snow*, *The Secrets of Ragefire* un *Dark Heart of Pandaria* darba datos ir uzstādīti pareizie instances skripti. 26972 posmu katalogā finālu kārtas numuri 5, 3 un 4 sakrīt ar attiecīgo skriptu pabeigšanas ceļiem. Šī ir koda un datu pārbaude. Vispirms jāpārbauda *Blood in the Snow* kauja, jo atlīdzībai vajag gan bosa sakāvi, gan trolļu grupas iztīrīšanu pie Moiras. Visu šo scenāriju pilna izspēle klientā paliek atvērta.

Pirmajā zondē sintētiskajam mājdzīvniekam trūka īpašnieka frakcijas, ko spēlē piešķir `Pet` ielāde. Pēc zondes labojuma nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` rindu. Privātās datubāzes testa dati atjaunoti, un process noslēdzās ar kodu 0. Darba servera izpildfails un dati šajā pārbaudē saglabāja iepriekšējās versijas.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-16-crypt-heroic-deeds/` ir 36 pārbaudītas diagnostikas kopijas. Pierādījumu manifesta SHA-256 ir `029BCE85F5869B1654D27B28F04FB5BE2179991E4ABC5437290F1E071C405D26`. Izņemti seši pagaidu būves faili jeb 154 423 282 baiti. Dzēsto failu manifesta SHA-256 ir `EE3780ED1A3804139AF35DCE8E2268D8C5BFD9A1C51F030BD280ABFDC028C581`.

Turpmākajā *Blood in the Snow* pārbaudē salabots mājdzīvnieka pēdējais sitiens. Pārbaudīta Hekimas sakāve un troļļu iztīrīšana abās secībās, abu frakciju atlīdzības un Normal režīms. [Blood in the Snow pārbaude](blood-in-the-snow-heroic-deeds-2026-12-16.md)

*The Secrets of Ragefire* pārbaudīti četri *Holdout* viļņi un Elaglo sakāve Alliance un Horde Heroic režīmā. Normal režīms kvestu neieskaitīja. [Ragefire pārbaude](ragefire-and-three-quest-audits-2026-12-16.md)
