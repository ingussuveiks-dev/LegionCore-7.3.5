# Venison for the Troops (14118)

Atmetot kvestu, somā palika no Weakened Mosshoof Stag `35096` iegūtā gaļa `47038`. Kvestam trūka laupījuma ieraksta, kuru esošā atmešanas un atlīdzības apstrāde izmanto priekšmetu izņemšanai. Migrācija reģistrē gaļu kā kvesta laupījumu un izmanto esošo visa atlikuma izņemšanu. Tas attiecas arī uz lieko gaļas gabalu, ja pēdējais līķis dod divus. Mērķim joprojām vajag 15 vienības. Briežu laupījumam saglabāta 70% iespēja un 1–2 vienību apjoms. Ag'tor Bloodfist `8576` paliek kvesta devējs un saņēmējs.

## Servera pārbaudes

- `NativeAzsharaVenison.cpp` pārbaudīja kartē novietoto briedi `96920`, Ag'tor `96919`, īsto cīņas un līķa laupījuma apstrādi, kvesta pieņemšanu, atmešanu un atlīdzību. Sākotnējie dati pēc daļēja laupījuma un kvesta atmešanas atstāja vienu vienību somā. Pēc divkāršas migrācijas piemērošanas izolētajā datubāzē somā palika nulle.
- Izlabotais variants pārbaudīja mednieka un mājdzīvnieka pēdējo sitienu, laupījuma nepieejamību bez kvesta, atmešanu ar daļēju un pabeigtu mērķi, savākšanu no jauna un atlīdzību ar pilnu daudzumu. Abas gala zondes un to datubāzes beidzās ar kodu `0`. Pirmajā mēģinājumā izolētajai zondei pievienots blakus esošā radio izvietojums un korekts mājdzīvnieka kaujas stāvoklis, lai tā varētu iziet sākotnējo ceļu. Gala zondēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu. Privātajā datubāzē pēc uzkopšanas nepalika testa tēla ierakstu.
- Darba serveris ielādēja migrāciju `2026_12_21_90` ar statusu `RELEASED` un SHA-1 `8C3CD98EF2A9C766ABE56DC1E577C45C358A059B`. Pēc gatavības pārbaudes serveris korekti izslēdzās ar kodu `0`. Avāriju saraksts un jauktais `DBErrors.log` palika tādi paši, un jaunajā izvadē nebija brīdinājumu, kļūdu vai assertion. Darba `worldserver.exe` SHA-256 ir `9ADE8E0F580D3C4C4C0E548A2204993602FAB32F485D81C97D37BB47F1AE3838`.

## Klienta pārbaudes

Laupījuma logs, skaitītāja attēlojums un faktiskā nodošana 7.3.5 klientā vēl jāpārbauda.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-venison/` glabā 78 failus ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `3465107D1A3FB2FCDB93341C7F891A8E1F327BEB8E6651C053ADDA1380542755`. Pēc darba servera pārbaudes izdzēsti trīs šīs zondes būves faili, kas aizņēma 65 986 797 baitus. Izņemšanas saraksts ir tajā pašā arhīvā.
