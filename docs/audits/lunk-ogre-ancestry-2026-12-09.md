# Lunk un Ogre Ancestry Bloodmaul Slag Mines

*Ogre Ancestry* 37142 saglabāja piedāvājuma un atlīdzības saites uz
Lunk 88013, bet Lunk nebija aktīva Lunarfall vai Frostwall izvietojuma.
Kvests prasa Ogre Family Tree 118646 un īstu Gug’rokk 74790 nāves
ieskaiti. Atjaunoju piedāvājumu un nodošanu esošajā viesu rotācijā.
Lunk stāvvieta un diena šajā rotācijā ir rekonstruētas.
[Kvesta mērķi un vēsturiskais piedāvājums](https://www.wowhead.com/quest%3D37142/ogre-ancestry)

Darba objekta 237477 izvietojums 105411 sakrīt ar Hellscream WoD
`gameobject.sql` rindu 6730413 kartē 1175 pie `2056.26, -250.346, 230.239`.
Sākotnējā izolētā pārbaude apstājās tāpēc, ka darba objekta fāze 3613
nesakrita ar spēlētāja faktisko fāzi. Atjaunoju arhīva kopīgo fāzes
iestatījumu, saglabājot objekta vietu un pagriezienu. Slēdzene 1691 un
laupījuma avots 56769 palika spēkā. Esošā laupījuma maska 3 atbilst
Normal un Heroic režīmiem. Tiesīgs spēlētājs katrā režīmā saņem savu
priekšmetu. [Ogre Family Tree dati](https://www.wowhead.com/object%3D237477/ogre-family-tree)

Izolētajā serverī pārbaudīju abu frakciju piedāvājumu visos trīs viesnīcas
līmeņos. Alliance Normal un Horde Heroic maršruti pārbaudīti līdz
*Cache of Mingled Treasures* 119040 atlīdzībai ar parasto atvēršanas un
laupījuma paņemšanas apstrādi. Pārbaudīju priekšmetu pirms bosa un bosu
pirms priekšmeta, atmešanu, atkārtotu pieņemšanu, nodošanu pēc rotācijas
maiņas un dienas atiestati. Normal režīmā divi tiesīgi grupas biedri no
viena objekta saņēma katrs savu priekšmetu un Gug’rokk ieskaiti pēc
mājdzīvnieka pēdējā sitiena. Mythic režīmā pārbaude apstiprināja, ka
objekta nav un kvesta grūtības filtrs to nepieļauj. Pārējo sešu viesu
servera pārbaudes palika sekmīgas. [Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Gala SQL piemērošana privātajā kopijā divreiz deva vienādus rezultātus
bez brīdinājumiem. Klientā vēl jāpārbauda Lunk attēlojums, pieeja
ģimenes kokam un pilns instances maršruts.

Darba MySQL reģistrēja migrāciju 46 kā `RELEASED` ar normalizēto SHA-1
`4A21CAA77928471E159C843B0CD7B3E822777F9D`. Darba datos nolasītais
objekta izvietojums, fāze un laupījuma sasaiste sakrita ar testa datiem.
Abi darba serveri ar izvietoto `worldserver.exe` (SHA-256
`7F1C829A733F7868C66426259E42F12445369EB9B122E4861596CE9E76887E90`)
un izolētā MariaDB korekti noslēdzās ar kodu 0. Nebija jaunu servera
kļūdu, brīdinājumu, avāriju vai `DBErrors.log` ierakstu.

Arhīvā `fixed/2026-12-09-lunk-ogre-ancestry/` ir 59 pārbaudītas
diagnostikas kopijas. Manifesta SHA-256 ir
`27D07F59475A58EC19B872FBF82BC9F1A819C4886C3F4DD8CC32F0995A9C3B17`.
Noņēmu 16 testa būves failus, atbrīvojot 1 993 524 317 baitus. Dzēšanas
manifesta SHA-256 ir
`06E2C4FF2A07583410DE2591C313E5052BDD0718F0CB5EA87345E32D24E86667`.
