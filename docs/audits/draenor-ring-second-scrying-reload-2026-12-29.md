# The Scrying Game (36005) saglabātais progress

Saglabāts `COMPLETE` ieraksts bez ainas mērķa `84931` bloķēja kvestu pie abiem tēliem. Khadgara dialogs piedāvā ainu tikai nepabeigtam kvestam, savukārt Kordana ierodas tikai pēc ieskaites. Iepriekšējās būves pārbaude ar privātajā datubāzē saglabātu ierakstu atkārtoja šo stāvokli.

Pēc mērķu ielādes serveris maina šādu `36005` ierakstu uz `INCOMPLETE`, noņem pabeigšanas atzīmi žurnālā un ļauj atsākt ainu pie Khadgara. Atlīdzības pārbaude pieprasa mērķi un atjauno kļūdaini pabeigtu ierakstu arī aktīvā sesijā. Saglabāta ieskaite ar skaitu `1` ļauj atkal satikt Kordanu un nodot kvestu.

Izlaistajā pasaules datubāzē atkārtoti nolasīta aina `845` ar pakotni `1002`, burvestība `169746`, Khadgara izvēle `16796/4`, Kordanas `83929` nodošanas saite un nākamais kvests `36006`. Datu izmaiņas nebija vajadzīgas.

## Servera pārbaudes

- Izolētajā datubāzē abi saglabātie tēli izmantoja parastos kvesta statusa un mērķu ielādes vaicājumus. Tests pārbaudīja arī kvesta žurnāla atzīmi, Khadgara izvēli, Kordanas pieejamību un atlīdzības atteikumu, ja mērķa trūkst.
- Abām frakcijām tika pārbaudīti abi Highmaul priekšnoteikumi, ainas atcelšana, pāragra pabeigšana, aiziešana no pagalma, kvesta pamešana, pieslēgšanās no jauna un atkārtota ainas pabeigšanas pakete. Pēc 87 sekunžu gaidīšanas abu dalībnieku ainas instances deva pa vienai ieskaitei. Tuvumā esošais grupas dalībnieks ieskaiti nesaņēma. Abi dalībnieki kvestu nodeva pie savas Kordanas un pieņēma *Hunter: Hunted*. Vienam dalībniekam Kordana pēc atkārtotas pieslēgšanās tika atjaunota.
- Iepriekšējās un labotās būves testi beidzās ar kodu `0` bez jaunām avārijām, brīdinājumiem, kļūdām, assert paziņojumiem vai `DBErrors.log` ierakstiem. Testa tēlu ieraksti iztīrīti, un izolētā MariaDB beidza darbu ar kodu `0`. Ainas attēls, skaņa, kameras pārejas un tēlu redzamība vēl jāpārbauda spēles klientā.

## Izvietošana un tīrīšana

Gala saitē izmantots no jauna kompilēts `Player.obj` un pārbaudītais `zone_talador.obj`. Sagatavotajā un izvietotajā izpildfailā pārbaudīti abi `36005` un `84931` nosacījumi. Kanoniskā `worldserver.exe` SHA-256 ir `821C1A11D2EDA3690DBACE914B69BD549BE4D646667B08538CC4E99D1844558C`. Serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jauniem diagnostikas ierakstiem. Esošais jauktais `DBErrors.log` ir saglabāts.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-29-second-scrying-recovery/` saglabāti 82 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. Noņemti 13 pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 855 499 955 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie gala saites faili. Diagnostikas manifesta SHA-256 ir `155E0FA30346BC089E89318B82D73301B6D568FCDB809C0128997A5F1AE9AC3D`. Dzēsto failu manifesta SHA-256 ir `B5284B98787793F5D21C52A1B603F4764AA7817B4704D8F84BE324A47094B9B7`.
