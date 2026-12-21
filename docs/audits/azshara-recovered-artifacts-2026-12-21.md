# A Thousand Stories in the Sand 14201

Malynea Skyreaver 35087 prasa piecus *Recovered Artifacts* 48525 no *Ancient Debris Pile* 195455. Iepriekš spēlētājs bez kvesta varēja atvērt kopīgo atradumu vietu ar tukšu laupījumu. Spēlētājam ar kvestu abi savāktie artefakti palika somā pēc atmešanas.

Lake Mennar esošajām 195455 atradumu vietām tagad darbojas esošā kvestu lāžu pārbaude. Atvēršanai vajadzīgs aktīvs 14201 un vēl nesavākts artefakts. Paturēta sākotnējā slēdzene, izvietojumi, atjaunošanās laiki un parastā laupījuma tabula. Kvesta atmešana izņem līdz pieciem 48525 ar esošo savākšanas uzdevumu apstrādi.

## Servera pārbaudes

Kontrolpārbaudē spēlētājs bez kvesta atvēra tukšu atradumu vietu, un dalībnieks pēc atmešanas paturēja abus priekšmetus. Ar laboto būvi blakusstāvētāja atvēršana neiedarbojās. Malynea pieņēma kvesta atkārtotu sākšanu pēc tam, kad atmešana izņēma abus artefaktus. Pēc atkārtotas pieņemšanas piecas dažādas sākotnējās atradumu vietas katra deva vienu artefaktu, un nodošana patērēja visus piecus. Privātās datubāzes testa dati izņemti.

Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0. Zondē un darba palaišanā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Darba `worldserver.exe` SHA-256 ir `30970040867DCBC22EA6B0A89182F289C39E28E767D886A662A5C218FD20921D`. Gala saistīšanā izmantots atsevišķs `GameObject.cpp` ar šī labojuma izmaiņām. Izgāja visas 54 atjaunotā 1.–100. līmeņa kataloga pārbaudes. Katalogā paliek spēles klientā pārbaudāma statisko modeļu redzamība.

75 diagnostikas datnes glabājas `build-extractors/bin/Release/fixed/2026-12-21-azshara-recovered-artifacts/`. Manifesta SHA-256 ir `F200DF5320BE21D982DCBD2D5BBAF247A8F829B7D4ED443F94E2EC0A13A16CC4`. Dzēstas deviņas liekas būves un vecākās atkāpšanās datnes, kopā 490 706 309 baiti. Dzēsto failu manifesta SHA-256 ir `3019A79C314C5FAF65EEE49485FAAA04E9862B54679980FFA2D27B264A5F66B4`.

## Klienta pārbaudes

Atvērta atradumu atzīmēšana pirms un pēc kvesta pieņemšanas, faktiskā atvēršanas animācija, atradumu atjaunošanās un Malynea nodošanas logs.
