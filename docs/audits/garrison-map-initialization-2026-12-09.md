# Garnizona kartes inicializācija

Pārbaudot *War Planning Map* ar parasto iebūvēto servera testu, kartes režģa ielāde divreiz pārtrūka ar piekļuves kļūdu `GarrisonMap::onEnsureGridLoaded`. `GarrisonMap` konstruktors atstāja `_garrison` bez sākumvērtības. Režģa ielāde var atnākt pirms īpašnieka pievienošanās, kad kartei vēl nav viņa garnizona datu. Konstruktors tagad nepieslēgtu garnizonu inicializē ar `nullptr`.

Vietējā pārbaude pirms spēlētāja pievienošanās apstiprina tukšu garnizona atsauci. Abu frakciju faktiskie dēļi pēc tam ielādējas un pieņem izvēli, progress tiek ieskaitīts apgabalā, un atlīdzība tiek izsniegta pie izlūka. Atjauninātajam `worldserver.exe` SHA-256 ir `BFB2660252738ACA524D27806E86B3930C74B071EE5009F727C2DA1A6434E521`. Saites karte apstiprina, ka kanoniskais izpildfails izmanto laboto `GarrisonMap` objektu. Abi serveri startēja un korekti izslēdzās ar kodu 0 bez jaunām kļūdām vai avāriju ziņojumiem.

Tā pati `Test-QuestObjectLootNative.ps1 -DraenorWarPlanning` komanda pēc izvietošanas pabeidza pārbaudi ar darba bibliotēkām. Abu sākotnējo piekļuves kļūdu pilnie izvadi un sekmīgā atkārtojuma diagnostika ir `fixed/2026-12-09-draenor-war-planning/`, kura manifesta SHA-256 ir `92B58D0E9355E34A663D368684AB41EFCB8D0918EAA9FECE80E96E67B8F465F0`. [War Planning Map pārbaude](draenor-war-planning-map-2026-12-09.md)
