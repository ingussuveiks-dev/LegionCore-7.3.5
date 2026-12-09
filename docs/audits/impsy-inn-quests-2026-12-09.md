# Impsy kvesti Shadowmoon Burial Grounds

*The Void-Gate* 37149 un *Whispers in the Darkness* 37245 bija
piesaistīti Impsy 88027, taču aktierim nebija izvietojuma. Pievienoju
Impsy Lunarfall un Frostwall viesu rotācijai ar rekonstruētu stāvvietu
un rotācijas dienu. Dienas kvesta teksts prasa atnest vēl vienu atslēgu.
Tagad piedāvājums atveras pēc pirmreizējā kvesta atlīdzības.
[The Void-Gate](https://warcraft.wiki.gg/wiki/Quest%3AThe_Void-Gate) · [Whispers in the Darkness](https://www.wowhead.com/quest%3D37245/whispers-in-the-darkness)

WoD `gameobject.sql` arhīva rinda 19723223 un darba rinda 105379
saglabā *Void-Gate Key* 237482 pie `1796.33, 71.7257, 264.118`,
ar pagriezienu 0 kartē 1176. Saglabāju esošos fāzes nosacījumus,
slēdzeni 1691 un laupījuma tabulu 56774. Tiesīgs spēlētājs saņem
vienu personīgo atslēgu 118651, un abus kvestus ieskaita īstā
Ner’zhul 76407 nāve. Esošā objekta maska atbalsta Normal un Heroic.
Mythic izvietojumam vajadzīgs atbilstošs 7.3.5 avots.
[Atslēgas atrašanās vieta](https://warcraft.wiki.gg/wiki/Void-Gate_Key) · [Normal un Heroic ceļvedis](https://www.wowhead.com/guide/dungeons/shadowmoon-burial-grounds-dungeon-strategy-guide)

Servera pārbaudē Alliance pirmreizējais kvests sasniedza atlīdzību
Normal režīmā. Alliance dienas un abi Horde kvesti sasniedza atlīdzību
Heroic režīmā. Pārbaudīju priekšmetu pirms bosa un bosu pirms priekšmeta,
atteikšanos ar atkārtotu pieņemšanu, nodošanu pēc rotācijas maiņas un
dienas kvesta atiestati. Normal grupā viens objekts deva katram no
diviem tiesīgiem spēlētājiem savu atslēgu, un mājdzīvnieka pēdējais
sitiens ieskaitīja Ner’zhul abiem. Mythic režīmā objekts neparādījās
un Ner’zhul nāve nedeva ieskaiti. Pārējo desmit viesu pārbaudes palika
sekmīgas. [Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Divas privātās SQL piemērošanas deva identiskus datus bez brīdinājumiem.
Klientā vēl jāapstiprina Impsy attēlojums, pieeja *Void-Gate Key*,
Ner’zhul pilnā kaujas gaita un atgriešanās pie Impsy.

Darba MySQL reģistrēja 50. migrāciju kā `RELEASED` ar normalizēto
SHA-1 `5F8AC1E83E0FB347260FF5E4F83CE34A959D4527`. Darba dati sakrita
ar pārbaudītajiem. Abi darba serveri un privātā MariaDB noslēdzās ar
kodu 0. Darba `worldserver.exe` SHA-256 ir
`CE3163EE3F5C225135207E409CE8D641D7DE6DFC29DCCD48C84C757AB8CEF866`.
Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai
`DBErrors.log` ierakstu. Esošais kļūdu žurnāls saglabāts.

`fixed/2026-12-09-impsy-inn-quests/` glabā 50 diagnostikas kopijas.
Manifesta SHA-256 ir `D6A0ACEC772A6D0AE4F601917797937744E27249FEA9298AF57CD0919B7725F7`.
Izdzēsu 16 pagaidu būves failus, atbrīvojot 1 993 695 319 baitus.
Dzēšanas manifesta SHA-256 ir `4C81E1B4C25729569B56ECE99A5A93F27692EA8FC58BE4F96FB70B3E02B0EA4F`.
Saglabāta iepriekšējās būves atrites kopija.
