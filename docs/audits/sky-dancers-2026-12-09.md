# Sky Dancers Skyreach

*Sky Dancers* 37147 sākas un beidzas pie Taoshi 88023. Abas kvesta
saites jau bija darba datos, bet Taoshi nebija izvietojuma. Pievienoju
viņu esošajai Lunarfall un Frostwall viesu rotācijai. Viņas stāvvieta
un diena šajā rotācijā ir rekonstruētas.
[Kvesta mērķi, saņēmēja un atlīdzība](https://www.wowhead.com/quest%3D37147/sky-dancers)

WoD `gameobject.sql` arhīva rinda 23303186 apstiprina *Bottled
Windstorm* 237480 izvietojumu kartē 1209 pie
`942.389, 1889.45, 217.404`, ar pagriezienu 0 un kopīgo objektu fāzi.
Tas sakrīt ar darba izvietojumu 105691. Saglabāju koordinātas, fāzi,
slēdzeni 1691 un laupījuma tabulu 56772. Esošā laupījuma maska 1
atbilst Normal režīmam. Šajā režīmā tiesīgajam spēlētājam tagad ir
viens personīgais *Bottled Windstorm* 118649.
[Pudeles atrašanās vieta pretī Rukhran](https://warcraft.wiki.gg/wiki/Bottled_Windstorm)

Izolētā pārbaude aptvēra visu līmeņu abu frakciju viesnīcas un Normal
ceļus līdz *Trove of Smoldering Treasures* 119043. Pārbaudīju pudeles
atvēršanu no spēles kartes stāvēšanas virsmas, divus tiesīgus grupas
biedrus pie viena objekta, atteikšanos no kvesta un atkārtotu
pieņemšanu. Priekšmeta un High Sage Viryx 76266 ieskaite pārbaudīta
abās secībās ar spēlētāja un mājdzīvnieka pēdējo sitienu. Viryx
skripts pabeidza īsto Skyreach cīņu. Heroic režīmā pudele neparādījās
un Viryx nāve nedeva kvesta ieskaiti. Nodošana pie Taoshi izdevās arī
pēc apmeklētāju maiņas. Iepriekšējo astoņu viesu pārbaudes palika
sekmīgas. [Servera regresija](../../tools/tests/NativeDraenorInnGuests.cpp)

Izolētajā datubāzē divas migrācijas piemērošanas deva identiskus
datus bez brīdinājumiem. Klientā vēl jāapstiprina Taoshi attēlojums,
pudeles paņemšana un pilns Skyreach maršruts.

Darba MySQL reģistrēja migrāciju 48 kā `RELEASED` ar normalizēto
SHA-1 `44329443F06D83A5D6EBA61C0F274E1FC5F840FC`. Darba dati sakrita
ar testa datiem. Abi darba serveri un izolētā MariaDB korekti
izslēdzās ar kodu 0. Darba `worldserver.exe` SHA-256 ir
`EFA9E2582C92F6C179B8017320301BF394EEEECCC1F4FA6B4FAEE93F540440EF`.
Pārbaudēs neradās jaunas avārijas, brīdinājumi, kļūdas vai
`DBErrors.log` ieraksti.

`fixed/2026-12-09-sky-dancers/` glabā 50 diagnostikas kopijas ar
manifesta SHA-256 `32E1CE0C98DAFB2016D67B16B5534D2C336E68AAD15705124BFE5D9969A116F2`.
Izdzēsti 16 pagaidu būves faili, atbrīvojot 1 993 692 860 baitus.
Dzēšanas manifesta SHA-256 ir `4E05BBCF950E98DAAA013008355B2301C7DFD443A9B26DDEEF32B8A96547FA91`.
Pārbaudītā iepriekšējās būves kopija saglabāta lokālai atritei.
