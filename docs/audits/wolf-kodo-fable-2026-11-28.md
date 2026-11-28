# The Wolf and The Kodo (25205)

Kopīgais Kodo `39365` ieskaites un teleporta brīdī divreiz neatkarīgi meklēja tuvāko spēlētāju. Fable izvēle pie Shin `39380` bija pieejama arī bez aktīva kvesta. Labojums sasaista visu nobeigumu ar tā vilku braucamrīka vadītāja sēdvietā tiešām iekāpušo spēlētāju, kura pieņemtais kvests izveidoja izsaukumu. [Sākotnējais audits](early-smartai-ten-by-ten-03-2026-11-28.md)

## Aina un ieskaite

- 26972 Spell un SpellEffect dati apstiprināja izsaukumu `73840`, vilku `39364` un summon īpašības `161`. Vilks izmanto esošo braucamrīku `227` un esošās Hunting `73841` un Dash `73851` pogas. Hunting efekta mērķi `105` šis kodols vēl neapstrādāja. Tikai šai burvestībai tas aizstāts ar vadītāja sēdvietu 0, un izkāpjot tiek noņemta konkrētā vilka uzliktā aura.
- Shin sarunas opcija `11209/0` prasa nepabeigtu `25205`. Izsaukumam papildus pārbauda dzīvu spēlētāju pie Shin, karti, redzamības līniju, pareizo tēlu un summon īpašības, kā arī jau izsaukta personīgā vilka neesību. Vilks pirms publicēšanas kartē iegūst aktīvā kvesta piesaisti.
- Vadītājs pats dodas līdz kodo vietai. Abi ainas kodo tiek izsaukti sākotnējo `146730818` un `146730816` pozīcijās un manto vilka kvesta piesaisti. Šie divi statiskie novietojumi paliek datubāzē kā sākotnējās vietas un spēlē ir paslēpti. Viena kodo nāves attēlojumam izmantota tā pati `29266` aura. Nobeigums izmanto esošās teksta grupas un atgriešanās koordinātas. Kodo kustību un kaujas attēlojums ir rekonstruēts.
- Tikai pēc pēdējās replikas un atgriešanās pieprasījuma pieņemšanas īstais jātnieks saņem esošā `39365` mērķa ieskaiti. Izkāpšana atjauno spēlētāja vadību. Agrīna izkāpšana, nederīgs kvesta mēģinājums vai pazudis tēls aptur ainu. Saglabājas iespēja vēlreiz sākt sarunu pie Shin.

Pārskatīti visa 1:46 Legion laika ieraksta kadri ik pēc četrām sekundēm. Redzama Shin saruna, spēlētāja vadīts vilks, tuvošanās kodo, kodo ainas nobeigums, atgriešanās pie Shin un nodošana. Repliku sekundes un klienta kameras darbība no šī parauga netika pārbaudīta kadru pa kadram. [Kodo spēles ieraksts](https://www.youtube.com/watch?v=DF0g4nA14j8)

## Pārbaude un uzstādīšana

- `Test-QuestObjectLootNative.ps1 -WolfKodoFable` izmantoja Shin īsto novietojumu, SmartAI sarunas izvēli, sākotnējo SpellEffect summon izsaukumu un faktisku iekāpšanu sēdvietā 0. Pārbaudīta atteikšana bez kvesta, atkārtots izsaukums, Hunting uzlikšana un noņemšana, izkāpšana un atkārtota sākšana. Testā vilka ierašanās vieta un ainas laiks kontrolēti. Savukārt divu Kodo izsaukšana un piesaiste, reālā teleporta apstiprinājuma pakete, ieskaite un pārcelšana ir servera parastās darbības. Otrs spēlētājs ar aktīvu kvestu stāvēja pie Kodo un nesaņēma ieskaiti vai teleportu. Ar pabeigtu kvestu ainu vairs nevarēja sākt.
- Pirmajos mēģinājumos salabota SQL shēmai neatbilstoša kolonna un testa inicializācija. Native testa process avarēja, kad nebija atvērts izolētais LoginDatabase savienojums. Tas izraisīja četrus pārrautus savienojumus privātajā MariaDB. Pēc testa inicializācijas un Hunting mērķa labojuma pārbaude divreiz pabeidzās ar kodu 0. Tīrā atkārtojumā privātā MariaDB apstājās korekti, un pēc pārbaudes nebija jaunu avāriju failu, brīdinājumu, kļūdu vai `DBErrors.log` papildinājumu.
- Gala saistes karte apstiprināja abas jaunās skriptu klases ar pārbaudītām Release `game.lib` un `scripts.lib`. Kanoniskā `worldserver.exe` SHA-256 ir `F9826B3A16C1040197AF2DFEB0F8460F85F70420AF4349955E12E2FE12E5220B`. Tas ielādēja `2026_11_28_23_wolf_kodo_fable.sql` ar statusu `RELEASED` un SHA-1 `1B6D200E715E60BDD94EB3EF4610FB29D00A8ADF`, sasniedza gatavību un korekti izslēdzās ar kodu 0. Dzīvā datubāze apstiprināja abus skriptus, sarunas nosacījumu un abas vilka pogas.
- Ar SHA-256 pārbaudīti 145 vietējie diagnostikas faili. Izdzēsti 11 atjaunojami būvējuma faili, kopā 537 841 910 baiti. Saglabāta iepriekšējā servera EXE kopija un jauktie kanoniskie žurnāli. [Diagnostika un dzēšanas saraksts](../../build-extractors/bin/Release/fixed/2026-11-28-wolf-kodo-fable/)

Spēles klientā vēl jāpārbauda vilka vadība un Dash, pilna ainas redzamība un animācijas, paralēli braucieni, kvesta atmešana ainas laikā un nodošana pie Shin.
