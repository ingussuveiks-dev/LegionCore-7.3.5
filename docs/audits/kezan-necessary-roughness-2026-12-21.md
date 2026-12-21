# Necessary Roughness (24502)

Pirms labojuma klikšķis uz Kajaro Field transportlīdzekļa pabeidza kvestu ar nulli abos skaitītājos. Servera pārbaudē spēlētājs iekāpa stacionārajā `48526`, kas ir paredzēts kā sākšanas tēls.

Klikšķis pie esošā sākšanas tēla izsauc spēlētāja Bilgewater Buccaneer `37179` ar burvestību `70015` un parametriem `3090`. Iekāpšanu ieskaita pēc nulles sēdvietas apstiprinājuma. Transportlīdzeklis izsauc astoņus savam kvesta mēģinājumam piesaistītus Steamwheedle Sharks `37114` pa esošajiem astoņiem maršrutiem. Vadītāja `69992` palaiž `69993`, kas ieskaita katru šī raunda Shark vienreiz. Parasta pretinieka nāve nedod Footbomb ieskaiti.

Iziešana, atmešana un nesekmīgs raunds izņem konkrētā spēlētāja tēlus. Ja Shark sasniedz maršruta beigas, spēlētājs var mēģināt vēlreiz. Nodošanai vajag abas ieskaites. Vecu nepabeigtu ierakstu ar saglabātu pabeigšanas statusu var atjaunot, atgriežoties pie transportlīdzekļa.

Servera pārbaudē no Coach Crosscheck pieņemts īstais kvests, ar parasto klikšķa paketi izsaukts sākotnējais transportlīdzeklis un ar vadītā transportlīdzekļa burvestības paketēm trāpīts astoņiem kustīgajiem Sharks. Pārbaudīta atkārtota šaušana vienā vietā, divi patstāvīgi spēlētāji, izkāpšana, atkārtota iekāpšana, atmešana, nokavēts raunds un faktiska nodošana Coach Crosscheck. Testa mērķēšanā izmantots pašreizējais Shark kustības splains un burvestības lidojuma laiks. [Servera regresija](../../tools/tests/NativeKezanFootbomb.cpp)

7.3.5 klientā vēl jāpārbauda transportlīdzekļa vadība, mērķēšanas rādījums, trāpījumu attēlojums un skaņa. *Fourth and Goal* pirms sitiena ieskaitītais rezultāts paliek atvērts kā atsevišķs gadījums. [Vēsturiskais Kezan maršruts](https://www.wow-pro.com/source-code-kezan-the-lost-isles/)

Abos gala testos astoņi trāpījumi izgāja bez jauniem `DBErrors.log` ierakstiem, brīdinājumiem vai avārijām. Saglabāju arī diagnostikas mēģinājumus, kuros testa pakete saskārās ar mājdzīvnieku spēju atdzišanu, šāviņš vēl bija ceļā vai pēdējais tēls vēl gaidīja savu sekundes ilgo aizvākšanu. Gala pārbaude izmanto vadītā transportlīdzekļa spējas paketi un turpina atjaunināt mērķus pēc transportlīdzekļa aiziešanas. Izgāja visas 53 kataloga pārbaudes.

Darba `worldserver.exe` SHA-256 ir `BA021394548DC5CBF57E8B97A70F0D8C6C4F4FCF1E108585DD4DEBE4AC1DE1FF`. Gala sasaistes kartē pārbaudīti pārbūvētie `kezan`, `Map`, `Player` un `Spell` objekti un jaunie apstrādātāji. Darba serveris ielādēja 70. migrāciju ar SHA-1 `49F4FEBBBBF165D997805E8B3B718AF1FCE94992`, sasniedza gatavību un korekti izslēdzās ar kodu `0`. Izolētā datubāze izslēdzās ar kodu `0`. Jaunu kanoniskā servera kļūdu vai avāriju nebija.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-21-kezan-roughness` saglabātas 300 diagnostikas datnes. Pārbaudītā manifesta SHA-256 ir `2C3DADC0AB446B389DB1257224C42ED995180C6E037CB996A0EF360DB463B040`. Izdzēstas 15 aizstātas testa būvju un atrites datnes ar 522 528 709 baitiem. Dzēšanas manifesta SHA-256 ir `C78E8B4A094E0EAD114FB746F5548657AE5217001342989496710CCB581B520A`. Saglabāti aktīvie sasaistes ievades faili un divi jaunākie atrites komplekti.
