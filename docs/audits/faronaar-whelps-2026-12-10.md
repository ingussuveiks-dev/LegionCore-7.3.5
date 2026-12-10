# Won’t Anyone Think of the Whelps? 42274

## Faronaar rotācija un būri

2017. gada 14. aprīļa arhīva rinda `(42274,86400,11702,1,21737)` sakrīt ar Legion 7.3.5.26972 izteiksmi 19429. Apgabalu grupā 4709 ir Faronaar apgabali 8192 un 8194. Darba datos šajos divos apgabalos ir 20 Legion Cage izvietojumi ar veidnēm 250265 un 250266. Abas veidnes izsauc *Free Whelps* 212748. Tās 26972 efekts 134 dod 107171 ieskaiti. [Legion kvesta apraksts](https://warcraft.wiki.gg/wiki/Won%27t_Anyone_Think_of_the_Whelps%3F)

Atjaunota trūkstošā 24 stundu rotācija. Ar veco kodolu kontroles pārbaudē attāla lietošana aktivizēja būri. Abām veidnēm attiecīgajos 1220 kartes apgabalos tagad tiek prasīts tuvums, redzamības līnija, fāzes sakritība, gatavs objekts un aktīvs glābšanas mērķis. Darbojas sākotnējā burvestība un tās parastā ieskaites apstrāde.

## Pārbaude līdz atlīdzībai

Sākotnējie dati nespēja izveidot rotāciju. Ar labojumu Alliance un Horde katra izmantoja desmit izvietotus būrus apgabalā 8192, ieskaitot abas veidnes, un sakāva Legion Jailer 107216. Tika pārbaudīta lietošana bez aktīva uzdevuma, attālums un tūlītējs atkārtots klikšķis. Horde nāvējošo sitienu izdarīja mājdzīvnieks. Abas frakcijas saņēma vienu rotācijas atlīdzību, kas neatkārtojās pēc ieiešanas apgabalā. Pēc rotācijas beigām stāvoklis 11702 atgriezās nullē un piedāvājums pazuda. [Servera pārbaude](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

Ar to pašu spēles bibliotēku sekmīgi atkārtotas *Not On My Watch* enkuru, Gate of Valor, Witchwood, Helheim un pārējo pārbaudīto Legion bonusu regresijas. Klientā vēl jāapstiprina vizuālā atbrīvošana, ceļš pa alām un pilna izspēle. Atsevišķa grupas pārbaude 212748 ieskaitei vēl jāveic.

## Darba serveri

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `2227F060D326638FBD12AD4810735B54C35AA4AF`. Izlaidums un izolētā pārbaude izmantoja vienu laboto spēles bibliotēku. Izlaiduma saišu kartē pārbaudīts `GameObject.obj`, un darba `worldserver.exe` SHA-256 ir `888ED09A301EBD9C2CE9DEE0E23DA72498966C1453C7B1AAF86C60AFFA533507`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.
