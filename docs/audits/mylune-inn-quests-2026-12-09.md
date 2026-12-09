# Mylune kvesti The Everbloom

*For the Birds* 37150 un *Put a Bird on It* 37227 bija piesaistīti
Mylune 88025. Aktierim trūka izvietojuma, tāpēc pievienoju viņu abu
frakciju viesu rotācijai. Stāvvieta un rotācijas diena ir rekonstruētas.
Dienas kvests atveras pēc pirmreizējā kvesta atlīdzības.
[Pirmreizējais kvests](https://warcraft.wiki.gg/wiki/For_the_Birds) · [Dienas kvests](https://www.wowhead.com/quest%3D37227/put-a-bird-on-it)

WoD arhīva rinda 83194493 un darba rinda 106388 apstiprina ligzdas
237483 izvietojumu kartē 1279 pie `746.571, 1567.3, 108.295`, ar
pagriezienu 0,0687468. Saglabāju koordinātas, fāzi, slēdzeni 1691 un
laupījuma tabulu 56775. Pievienoju ligzdai Mythic izvietojuma bitu,
jo darba laupījuma rinda jau paredzēja šo režīmu un vēsturiskais
spēlētāja ziņojums apstiprina paņemšanu un dienas kvesta pabeigšanu
Mythic. Normal aktīvā vieta un laupījuma rinda saglabāta. Agrīnā
komentārā par dienas kvestu minēts Heroic priekšmets un Normal bosa
ieskaite. [Ligzda pie Xeri’tac alas](https://www.tentonhammer.com/guides/guide-to-garrison-building-battle-pets) · [Mythic un Normal ziņojumi](https://www.wowhead.com/ptr/quest%3D37227/put-a-bird-on-it#comments)

Izolētā serverī *For the Birds* pārbaudīts līdz *Everbloom Peachick*
118921, un *Put a Bird on It* līdz *Box of Storied Treasures* 119036.
Alliance pārbaudes veiktas Normal un Heroic režīmā, Horde abas
atlīdzības sasniedza Mythic. Pārbaudīju priekšmetu pirms Yalnu un
Yalnu pirms priekšmeta, atmešanu, atkārtotu pieņemšanu, nodošanu pēc
rotācijas maiņas un dienas atiestati. Normal grupā katrs tiesīgais
dalībnieks no ligzdas saņēma savu priekšmetu, un mājdzīvnieka pēdējais
sitiens deva abiem ieskaiti. Yalnu skripts pabeidza instances
tikšanos. Pirmajā pārbaudē testa tēls paturēja visu iepriekšējo
kvestu atlīdzības, un pēdējās atlīdzības pārbaude apstājās. Regresija
tagad pēc katras pārbaudītās atlīdzības un atkārtota pieprasījuma
atbrīvo testa somas vietu. [Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Klientā vēl jāapstiprina ligzdas un Mylune attēlojums un pilns instances
maršruts. Divas privātās SQL piemērošanas deva identiskus datus bez
brīdinājumiem. Darba MySQL reģistrēja 51. migrāciju kā `RELEASED` ar
normalizēto SHA-1 `C3031B4F65CEDC86FC5CBF715E6CB190AA5E0F25`.
Abi darba serveri un privātā MariaDB noslēdzās ar kodu 0. Darba
`worldserver.exe` SHA-256 ir
`4706EF09209720CF8D104FA000E85E9271BB2E0ADE01F4E402485201687E4195`.
Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai
`DBErrors.log` ierakstu.

`fixed/2026-12-09-mylune-inn-quests/` glabā 66 diagnostikas kopijas ar
manifesta SHA-256 `BC1F7B514C0DAAF4D07A30D86D979D9355BCDACED30A08DAF92934695E01ABEE`.
Noņēmu 16 pagaidu būves failus, atbrīvojot 1 993 857 477 baitus.
Dzēšanas manifesta SHA-256 ir `A9AD68E75FEED24AF1D0F2ACA778272644FC22AE25840CD734140683B1402FF3`.
Saglabāta iepriekšējās būves atrites kopija.
