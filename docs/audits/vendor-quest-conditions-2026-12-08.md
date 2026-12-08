# Tirgotāja preču pieejamība

Preču saraksts izmantoja gan konkrētā tirgotāja, gan visiem tirgotājiem piesaistītos nosacījumus. Pirkuma apstrāde pārbaudīja tikai atsevišķo `PlayerConditionID`, tāpēc agrāk izdotu pirkuma izvēli joprojām varēja apstrādāt pēc nosacījuma maiņas. Parastajam priekšmetu pirkumam tagad piemēro tos pašus divus esošos preču saraksta nosacījumus pirms naudas vai priekšmeta pārvietošanas. Saglabāta līdzšinējā spēles administratoru saraksta atbilstība.

Ar Griftah faktiskajām trim parastajām precēm izolēti pārbaudīti abi nosacījumu avoti. Vecais izpildkods apstrādāja abus pirkumus apstākļos, kuros saraksts preci slēpa. Labotais kods noraidīja abus pirkumus un atstāja naudu un somas stāvokli. Atbilstošā klasē un līmenī pirkumi notika, un pārējās preces varēja nopirkt arī sākotnējā stāvoklī. Pārbaudes izmantoja parasto pirkuma paketi. `Test-QuestObjectLootNative.ps1 -VendorQuestConditions` sekmīgs ar kanoniskajām bibliotēkām. Izolētajos datos nepalika testa tēli, priekšmeti vai nosacījumi.

Izvietotajā PE pārbaudīti abi izsaukumi un atkārtoti pārbaudītas *Walking in Shadows* un *Wisp in the Willows* sasaistes. `worldserver.exe` SHA-256 ir `F356313750AA58227199E2AEB90DF0FA1516A89F628C9AFEDF25EFB9CA369311`. Pēcpārbaudēs nav jaunu kļūdu, brīdinājumu vai avāriju. Esošais jauktais 6256 baitu `DBErrors.log` saglabāts. Abi spēles serveri palika izslēgti saskaņā ar lietotāja norādījumu. Tirgotāja logs klientā vēl jāpārbauda.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-vendor-quest-conditions/` ir 92 pārbaudīti diagnostikas faili. Manifesta SHA-256 ir `5E6B130EE7A4CECD7FF6C916292209430216DF5DA2A75E41CE738B9CE1EDF221`. Iztīrīti pārģenerējami faili 1 268 758 920 baitu apjomā. Iepriekšējās būves atrites kopija saglabāta.
