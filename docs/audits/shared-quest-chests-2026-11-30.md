# Četru savākšanas kvestu laupījums un nodošana

Katram kvestam vairāki priekšmetu modeļi izmanto vienu kopīgu laupījuma tabulu. Vecās rindas ar atsevišķiem objektu identifikatoriem auditā parādījās kā nepiesaistītas. Izmēģinājumā izmantota objektu pašreiz norādītā laupījuma tabula, faktiskā 26972 slēdzene un atvēršanas burvestība. Darba dati un servera kods šiem četriem kvestiem paliek tādi paši.

| Kvests | Faktiskais laupījums | Serverī apstiprinātā nodošana |
| --- | --- | --- |
| `24941` Langridge Shot | Piecas trīs šāviņu kaudzes. Tabula `27894`, slēdzene `43`, atvēršana `6478`. | Paxton’s Field Cannon nodots 15 šāviņu. |
| `25767` Capturing Memories | Astoņas relikvijas no trim modeļiem. Tabula `29585`, slēdzene `1691`, atvēršana `3365`. | Neophyte Starcrest saņēma astoņas relikvijas. |
| `26062` Da Voodoo: Resonite Crystal | Astoņi kristāli no trim modeļiem. Tabula `178104`, slēdzene `99`, atvēršana `8386`. | Witch Doctor Jin’Zil saņēma astoņus kristālus un atvēra `26067`. |
| `28325` Green Living | Astoņas kannas no abiem modeļiem. Tabula `35870`, slēdzene `43`, atvēršana `6478`. | Serge Hinott saņēma astoņas kannas. |

`Test-QuestObjectLootNative.ps1 -SharedQuestChests` izmantoja pasaules objektu sākotnējās pozīcijas, servera atvēršanas burvestību un parastās laupījuma un atlīdzības paketes. Ārpus kvesta nevarēja paņemt kvesta mantu. Nevienu kvestu nevarēja nodot pirms prasītā daudzuma. Resonite Crystal piedāvājums saglabāja priekšnoteikumu `26061`. Pēc visu četru nodošanas no somas tika izņemtas savāktās kvesta mantas.

Pirmajā mēģinājumā pārbaudes vide nebija ielādējusi lappušu tekstus. Pēc dzimtās ielādes secības atjaunošanas tika identificēta arī kristālu slēdzenes burvestība un ielādēts kvestu objektu indekss. Pēdējā pārbaude beidzās ar kodu 0 un bez jauniem žurnālu brīdinājumiem, kļūdām vai avārijām. Pierādījumi glabājas `build-extractors/bin/Release/fixed/2026-11-30-shared-quest-chests`. Klienta animācijas un pilna pārvietošanās starp objektiem šajā pārbaudē netika mērīta.
