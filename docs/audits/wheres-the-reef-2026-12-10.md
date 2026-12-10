# Where’s the Reef? 43759

## Rotācija

2017. gada 14. aprīļa pasaules uzdevumu arhīvā ir rinda `(43759,86400,12319,2,21863)`. Legion 7.3.5.26972 izteiksme 20139 gaida `12319 = 2`. Apgabalu grupa 4867 sasaista uzdevumu ar Gloaming Reef 8368, kur darba datos ir 15 *Clackbrine Snapper* 111474. Atjaunota trūkstošā 24 stundu rinda. Izmantoti esošie radījumi un Val’sharah atlīdzību tabula. [Legion kvesta apraksts](https://warcraft.wiki.gg/wiki/Where%27s_the_Reef%3F)

*Wherever I May Gloam* 43758 izteiksme 20136 prasa `12319 = 1`. Zondē ar iepriekšējo kodolu abu rotāciju sākšana pārrakstīja pirmā kvesta stāvokli un vienlaikus atstāja abus aktīvus. Atlases pārbaudē selektoram 12319 tagad piemēro jau esošo savstarpējās izslēgšanas kārtību.

## Pārbaude līdz atlīdzībai

Ar labojumu serveris noraidīja otras rotācijas sākšanu, saglabāja pirmās vērtību un publicēja tikai tās uzdevumu. Pēc pirmā uzdevuma izbeigšanas otrs sāka darboties. Pārbaudītas abas secības. Abām frakcijām *Where’s the Reef?* pārbaudīts 110. līmenis, *Uniting the Isles*, piedāvājums Gloaming Reef un viena atlīdzība pēc 15 *Clackbrine Snapper* ieskaitēm. Alliance izmantoja spēlētāja sitienus, Horde — mājdzīvnieka nāvējošos sitienus. Ar abām rotāciju rindām vēlreiz pārbaudīta arī *Wherever I May Gloam* atlīdzība abām frakcijām. Klientā jāpārbauda kartes atzīme, kaujas attēlojums un pilnā izspēle. [Servera pārbaude](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

## Izvietošana un diagnostika

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `8656B93D19753B7092CDD9A0C79A555DF6F1E88B`. Darba `worldserver.exe` SHA-256 `AAEC8C925E60C9F0E29BE7869EA6A272D99BDE52F68DCB933F7F8C53770AEE95` sakrita ar pārbaudīto izlaidumu. Saišu karte apstiprināja pārkompilēto `QuestData.obj`, un izlaiduma un servera zondes sasaistēs lietota viena un tā pati labotā spēles bibliotēka.

Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Avāriju mape palika tukša, un darba `DBErrors.log` saglabāja 14 337 baitus bez jauniem ierakstiem. Izolētajā datubāzē noņemti divi testa atlīdzības priekšmeti ar to inventāra saitēm. Pēc tīrīšanas nebija atlikušu testa priekšmetu vai kvesta atlīdzību ierakstu. Privātā MariaDB noslēdzās ar kodu 0.

Arhīvā `fixed/2026-12-10-next-world-rotations/` saglabātas 189 diagnostikas kopijas ar pārbaudītiem SHA-256. Manifesta SHA-256 ir `2620A92C8F206C93E43949EAA6E256112169A54854125C3260DBC8C842C9A94D`. Izdzēsti deviņi pagaidu būves faili, atbrīvojot 800 860 428 baitus. Dzēšanas manifesta SHA-256 ir `EB880C8BB2BC3B3A328B3098AD473B7E6C890DE3410776DC8BF018E543E95D18`. Pēc tīrīšanas salīdzinātas darba izpildfailu, bibliotēku un konfigurāciju kontrolsummas. Saglabāta tūlītējā atkopšanas kopija pirms selektora labojuma.
