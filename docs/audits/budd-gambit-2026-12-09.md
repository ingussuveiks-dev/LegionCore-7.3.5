# Budd’s Gambit Iron Docks

*Budd’s Gambit* 37145 saglabāja piedāvājuma un atlīdzības saites uz
Budd 88017, bet aktierim nebija izvietojuma. Budd tagad izmanto esošo
Lunarfall un Frostwall viesu rotāciju. Viņa vieta viesnīcā un rotācijas
diena ir rekonstruētas. Kvests prasa *Very Shiny Thing* 118647 un
Skulloc 83612 nāves ieskaiti. [Kvesta mērķi un piedāvājums](https://www.wowhead.com/quest%3D37145/budds-gambit)

WoD `gameobject.sql` arhīva rinda 83194429 un darba izvietojums
105196 objektam 237478 sakrīt kartē 1195 pie
`6717.33, -1172.26, 7.12244`, ar pagriezienu 0 un kopīgo objektu fāzi.
Saglabāju šo vietu, slēdzeni 1691 un laupījuma tabulu 56770. Tabulas
esošā laupījuma maska 1 atbilst Normal režīmam. Objekts tagad parādās
šajā režīmā un dod tiesīgajam spēlētājam vienu personīgo priekšmetu.
[WoD laika ziņojums par Normal režīmu un kastes vietu](https://www.wowhead.com/ptr/quest%3D37145/budds-gambit)

Izolētā pārbaude aptvēra Budd piedāvājumu visu līmeņu viesnīcās un
abu frakciju Normal maršrutus līdz *Strongbox of Mysterious Treasures*
119041. Pārbaudīju priekšmetu pirms bosa un bosu pirms priekšmeta,
atmešanu un atkārtotu pieņemšanu, nodošanu pēc rotācijas maiņas,
tiesīgo īpašnieku un divus tiesīgus grupas biedrus. Pārbaude izmantoja
īstos Koramar, Zoggosh un Skulloc izvietojumus un bosa skriptu. Abu
palīgu nāve vien nedeva ieskaiti. Spēlētāja un mājdzīvnieka pēdējais
sitiens pa Skulloc deva ieskaiti Normal režīmā. Heroic režīmā pārbaudīju,
ka objekts neparādās un nāve nedod kvesta ieskaiti. Iepriekšējo septiņu
viesu pārbaudes palika sekmīgas. [Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Migrācijas divas atkārtotas piemērošanas izolētajā datubāzē deva
identiskus datus bez brīdinājumiem. Klientā vēl jāpārbauda Budd
attēlojums, pieeja kastei un pilns Iron Docks maršruts.

Darba MySQL reģistrēja migrāciju 47 kā `RELEASED` ar normalizēto
SHA-1 `425AA96EA7413166B894B050BF40184323234A11`. Pēc palaišanas
darba dati sakrita ar pārbaudītajiem. Abi darba serveri un izolētā
MariaDB korekti beidza darbu ar kodu 0. Darba `worldserver.exe`
SHA-256 ir `F15B4BBE4AAC2C21032867C01D207978043B05DCF628BF56430D2E38E0EB3A9E`.
Pārbaudēs neradās jaunas avārijas, brīdinājumi, kļūdas vai
`DBErrors.log` ieraksti. Esošais kļūdu žurnāls saglabāts.

`fixed/2026-12-09-budd-gambit/` glabā 65 diagnostikas kopijas ar
manifesta SHA-256 `7E6739DD91A30C21867BE183F1C2703937847987524E6AA96DF1BE0B03AFE2D2`.
Izdzēsti 16 pagaidu būves faili, atbrīvojot 1 993 642 170 baitus.
Dzēšanas manifesta SHA-256 ir `DEBFE4E22BA97AF56DBE1588217F5A33028C2C195A434428F4BFB0661D5B49DB`.
Pārbaudītā iepriekšējās būves kopija saglabāta lokālai atritei.
