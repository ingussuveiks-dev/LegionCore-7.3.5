# Glutton for Fiery Punishment

Legion 26972 sasniegums 5448 abām frakcijām izmanto 15641. kritēriju un 15063. kritēriju koka ierakstu. Vajadzīgi desmit secīgi `66212` Fire Dancing trāpījumi. `66190` Flame Strike pārtrauc sēriju. Līdzšinējais 14300 kontrolieris pievienoja un palielināja auras stekus tieši. Tāpēc kvestu varēja pabeigt, bet burvestības trāpījuma kritērijs netika izsaukts. Spēlētājs bez aktīva kvesta rūnu sērijā netika iesaistīts. [Iepriekšējais Fire kvesta audits](trial-of-fire-2026-11-29.md)

Drošā rūna katrā sekmīgā vilnī izpilda vienu dzimto `66212` trāpījumu konkrētajam dalībniekam. Pārklājošās rūnas vērtē kā vienu vilni, kurā degošā rūna liedz drošo trāpījumu. Personīgo kvesta ieskaiti `68648` izsauc pēc faktiskas auras steka saņemšanas un ar aktīvu 14300. Liesmas trāpījums, iziešana no rūnu laukuma vai auras izbeigšanās pārtrauc nepabeigto sēriju. Atcelšana un atkārtota pieņemšana pirms nākamā viļņa sāk jaunu kvesta sēriju. Sasniegumu var iegūt arī bez 14300, fiziski piedaloties rūnu laukumā.

## Servera pārbaudes

- Sākotnējā zonde pierādīja, ka drošais vilnis deva ieskaiti aktīvajā kvestā, bet abiem dalībniekiem sasnieguma skaitītājs palika tukšs. Kandidāta un izvietoto datu zondes izmantoja visas 13 novietotās rūnas. Tās pārbaudīja brīdinājumus, īstu Flame Strike trāpījumu, atcelšanu, auras izbeigšanos, atkārtotu pieņemšanu un desmit secīgus Fire Dancing trāpījumus. Sasniegumu nopelnīja gan Horde kvesta dalībnieks, gan Alliance dalībnieks bez kvesta. Blakus esošais skatītājs ārpus rūnu laukuma nesaņēma ieskaiti. Pēc vēlāka liesmas trāpījuma kvesta dalībnieks saņēma parasto atlīdzību no novietotā Xylem 36335 un abi saglabāja sasniegumu.
- Pirmajā kandidāta zondē sasnieguma piešķiršanas brīdī trūka parastās sasniegumu ielādes inicializācijas. Zonde avarēja un pārtrauca izolētās MariaDB sesijas. Zondes sākotnējo ielādi papildināja ar sasniegumu pabeigšanas datiem un atlīdzībām, pēc tam atkārtoja pārbaudes. Izolēta tukša atlīdzību tabula deva ielādes kļūdu. Gala zondēs izmantoti darba atlīdzību dati, un nebija jaunu servera kļūdu, avāriju, brīdinājumu vai DBErrors rindu.
- Gala kartē pārbaudīti Fire viļņa un Flame Strike skripti. Kanoniskās būves SHA-256 ir `812FDE35EB9D50C37F9B13456098E458F3C4CFE194C680AE96137B92C06A5D1A`. Migrācijas 99l stāvoklis ir `RELEASED` ar SHA-1 `8B1DC2F3FED76076C58E0B41435FFA663B140A99`. Kanoniskais serveris palaidās un beidza darbu ar kodu 0 bez jaunām diagnostikas kļūdām.
- Saglabāti 146 diagnostikas faili mapē `build-extractors/bin/Release/fixed/2026-12-21-azshara-fire`. Manifesta SHA-256 ir `094CD9F60D75D73D4A3A1D1882F3952F685DF19BCE18E2B507F903900BE3F1CD`. Izdzēsti septiņi lieki būves faili, kopā 427 546 039 baiti. Paturētas kopijas pirms šī labojuma un pirms izmēģinājumu portālu labojuma.

## Klienta pārbaudes

Klientā vēl jāpārbauda rūnu brīdinājumi, Fire Dancing skaitītājs un sasnieguma paziņojums izspēles laikā. Frost un Shadow izmēģinājumu kvestu un sasniegumu norise paliek atvērta.
