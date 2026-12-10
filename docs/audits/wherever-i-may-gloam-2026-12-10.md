# Wherever I May Gloam 43758

## Rotācija

2017. gada 14. aprīļa pasaules uzdevumu arhīvā ir rinda `(43758,86400,12319,1,22248)`. Legion 7.3.5.26972 izteiksme 20136 gaida `12319 = 1`. Apgabalu grupa 4867 uzdevumu sasaista ar Gloaming Reef 8368. Darba datos šajā apgabalā ir 26 *Underlight Sentry* 111459, 24 *Underlight Crusader* 111460 un astoņi *Underlight Supplicant* 111461. Abi pēdējie veidi izmanto 111459 papildu ieskaiti. Atjaunota trūkstošā 24 stundu rinda, izmantojot esošos radījumus un Val’sharah atlīdzību tabulu. [Legion kvesta apraksts](https://www.wowhead.com/quest%3D43758/wherever-i-may-gloam)

## Servera pārbaude

Sākotnējos datos rotācijas mehānisms 43758 nevarēja izveidot. Pēc migrācijas tas publicēja 12319 vērtību 1 un piedāvāja kvestu Gloaming Reef. Abām frakcijām pārbaudīts 110. līmenis, *Uniting the Isles* un kvesta apgabals. Visi trīs Underlight veidi ieskaitījās pa vienam. Alliance pārbaudīta ar spēlētāja sitieniem, Horde ar mājdzīvnieka nāvējošiem sitieniem. Abas saņēma vienu rotācijas atlīdzību pēc piecpadsmitās ieskaites. Atkārtota ieiešana atlīdzību neatkārtoja. Rotācijas izbeigšana noņēma piedāvājumu un atgrieza 12319 nullē. Atkārtota *Clear the Skies* pārbaude abām frakcijām arī bija sekmīga. [Servera pārbaude](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `ACC8FB9FA5A051469C8042B27505E0262497548F`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.

Klienta kartes atzīme, kaujas attēlojums un pilna klienta izspēle vēl jāapstiprina. Arhīva *Where’s the Reef?* 43759 vērtība 2 izmanto to pašu selektoru. Šī migrācija atjauno vērtības 1 rotāciju. [Gloaming Reef pretinieks](https://warcraft.wiki.gg/wiki/Underlight_Sentry)
