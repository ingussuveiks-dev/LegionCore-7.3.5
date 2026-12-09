# Lilian Voss un Soulsever Blade Auchindoun

*The Soulcutter* 37156 un *Soulcarver Voss* 37232 jau bija sasaistīti ar
Lilian Voss 87996, taču viņai nebija aktīva Lunarfall vai Frostwall
izvietojuma. Abi uzdevumi prasa Soulsever Blade 118619 un īstu Teron’gor
77734 nāves ieskaiti. Dienas piedāvājums 37232 atveras pēc 37156 atlīdzības.
[Vienreizējais kvests](https://www.wowhead.com/quest%3D37156/the-soulcutter)
[Dienas kvests](https://warcraft.wiki.gg/wiki/Soulcarver_Voss)

Lilian pievienota esošajai viesu rotācijai. Viņas stāvvieta rekonstruēta uz
viesnīcas ieejas grīdas un pārbaudīta abām frakcijām visos trīs būves
līmeņos. Pabeigtu kvestu var nodot arī ārpus viņas rotācijas. Soulsever
Blade objekts 237464 paliek pie esošā izvietojuma 25680018. Slēdzene
1691 un priekšmeta avots paliek spēkā. Heroic un Mythic režīmā tiesīgajam
spēlētājam tagad ir savs laupījums, un Normal režīmā šī kvestu lāde
neparādās. Pamešana noņem tikai kvestam paredzēto asmeni.

Ar parasto pieņemšanas, atvēršanas, laupījuma paņemšanas un atlīdzības
apstrādi serverī pārbaudīju abus kvestus Alliance Heroic un Horde Mythic
maršrutos. Pārbaudīju arī atteikšanos un atkārtotu pieņemšanu, Normal
liegumu, nodošanu pēc rotācijas maiņas un dienas atiestati. Divi tiesīgi
grupas dalībnieki no vienas lādes saņēma katrs vienu asmeni un piedalījās
vienā Teron’gor ieskaitē pēc mājdzīvnieka pēdējā sitiena. Pārējo četru
viesu pārbaudes palika sekmīgas. [Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Privātā SQL pārbaude divreiz deva vienādus datus. Pirmās SQL versijas
atkārtotajā piemērošanā bija divi paredzami dublēto atslēgu paziņojumi.
Gala versija jaunu rindu pievieno tikai tad, ja tās nav. Pārbaudītā otrā
piemērošana beidzās bez paziņojumiem. Darba MySQL reģistrēja migrāciju 44
kā `RELEASED` ar normalizēto SHA-1
`27ACC148FDB63D25CBADD0BF5FCDE557BD50D0C4`.

Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Darba
`worldserver.exe` SHA-256 ir
`E0920820450CB73D5650A4B9F7987D7F8B6701E2ADAE86233FD52BB0995E925D`.
Izolētā MariaDB noslēdzās ar kodu 0. Nebija jaunu avāriju, servera kļūdu
vai `DBErrors.log` ierakstu. Diagnostika ar pārbaudītām kontrolsummām
saglabāta `fixed/2026-12-09-lilian-inn-quests/`. Noņēmu 16 pagaidu failus,
atbrīvojot 1 993 435 415 baitus. Klientā vēl jāpārbauda Lilian un asmens
attēlojums, pieeja objektam un pilns instances maršruts.
