# Fourth and Goal Kezanā

Parasts klikšķis uz Bilgewater Buccaneer 48526 pirms labojuma ieskaitīja vārtus abiem kvesta variantiem, 24503 un 28414. Izolētā serverī tas atkārtojās ar īsto pieņemšanas un iekāpšanas pakešu apstrādi. Klikšķis piešķīra 37203 ieskaiti un uzreiz pabeidza kvestu, kamēr spēlētājs vēl atradās statiskajā transportlīdzeklī.

Coach Crosscheck pēc *Necessary Roughness* piedāvā 28414, kas ir trenera piedāvājums 7.3.5 TDB arhīvā. Vecajā 24503 žurnālā pieņemtie kvesti joprojām ir spēlējami un nododami pie trenera. Aktīvs vai atalgots 24503 ieraksts vairs nerada otru tā paša uzdevuma piedāvājumu. Abu variantu atlīdzības ceļš ved uz *Give Sassy the News*. Noņemti divi 70075 sākuma komandu dublikāti un abi statiskā mērķa SmartAI ieskaites un ainas palaidēji. Agrāko žurnālu ieraksti ar ieskaitītiem vārtiem saglabāti, jo to dati neatšķir īstu iepriekšēju trāpījumu no kļūdainās ieskaites.

Spēlētājs no sākotnējā 48526/240083 aktiera izsauc savam pieņemtajam kvestam piesaistīto 37213 ar 70075/3110. Pēc faktiskas iekāpšanas nultajā sēdvietā 70051 palaiž bumbu pa 7.3.5 trajektoriju. Tikai tās 70052 trieciens pa pasaules mērķi 37203/338297 ieskaita vārtus un izsauc spēlētāja privāto Deathwing ainu ar saglabāto septiņu punktu ceļu un dialogiem. Scenārija aprakstos vārti jāiesit starp skursteņiem pirms Deathwing parādīšanās. [Kvesta 28414 apraksts](https://www.wowhead.com/quest=28414/fourth-and-goal) · [Kvesta 24503 apraksts](https://www.wowhead.com/quest=24503/fourth-and-goal)

## Servera pārbaudes

Ar parastajām kvesta un transportlīdzekļa paketēm pārbaudīta jaunā varianta pieņemšana, vecā žurnāla atjaunošana, faktiskā sēdvieta, sveša spēlētāja iekāpšanas atteikums, abu spēlētāju īstie sitieni, garām raidīta bumba, dubultieskaites novēršana, izkāpšana un atkārtojums. Atmetot kvestu ar bumbu lidojumā, tika atcelts šis mēģinājums. Abas privātās ainas atsevišķi uzsāka ceļu un pabeidza braucienu. Pārbaudīta nodošana trenerim un *Give Sassy the News* saņemšana no abiem variantiem. Atsevišķi sekmīgi atkārtota *Necessary Roughness* pārbaude ar astoņiem haizivju trāpījumiem un pāreju uz 28414.

Sākotnējie izolētie mēģinājumi palīdzēja precizēt trajektorijas lidojuma laiku, ielādēt agrāko SmartAI migrāciju testa tabulās un pārbaudīt nākamā kvesta ierakstu pēc automātiskās pieņemšanas. Gala pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. Privātais datubāzes process korekti izslēdzās, un pārbaudes tēlu ieraksti tika iztīrīti.

Kanoniskais `worldserver.exe` ar SHA-256 `C0F7CF013D884B46A6FF6C02F4BCA4BB0D85C3A66EF907D4506489BC5D0A0086` sasniedza gatavību un korekti izslēdzās ar kodu 0. Darba datubāzē migrācija `2026_12_21_71_kezan_fourth_and_goal.sql` ir `RELEASED` ar SHA-1 `ECEB8C8468EF3A2717035303661C762B950A6CC7`. Pārbaudītas dzīvās kvesta, trenera, objektīvu un ainas rindas ar `Test-FourthAndGoalCredit.ps1 -VerifyLiveData`. Atsvaidzināts 23 748 kvestu katalogs, un izpildfailā atrastas visas 1 021 kataloga skriptu saites. Sekmīgi izpildīti 53 kataloga testi.

Lokālajā `build-extractors/bin/Release/fixed/2026-12-21-kezan-fourth-and-goal/` arhīvā ir 290 pārbaudīti diagnostikas faili. Manifesta SHA-256 ir `68197664F036F721BAE602EF28A495F2251FFC683F4C696EBB9D01C55B94E1E3`. Pēc arhīva pārbaudes dzēsti 15 aizstāti būves faili ar 508 887 169 baitiem. Saglabātas abas jaunākās atkāpšanās kopijas, nepieciešamie saistīšanas ievadi un jauktais `DBErrors.log`. Kanoniskās avāriju mapes failu skaits ir nulle.

## Klienta pārbaudes

Atvērtas faktiskā 7.3.5 klienta pārbaudes ietver iekāpšanu un skatu, mērķēšanas vadību, bumbas un Deathwing atveidi, skaņu, abu spēlētāju ainu redzamību un kvesta nodošanas logu. Servera pārbaudes izmantoja klienta pakešu servera apstrādātājus.
