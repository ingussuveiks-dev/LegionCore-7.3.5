# Alliance Paratrooper kustība kaujā (39069)

Lost Isles NPC `39069` pārbaudīja 30–50 jardu distanci līdz savam kaujas mērķim. Saistītā `FOLLOW` darbība izvēlējās pirmo spēlētāju no atsevišķa saraksta šajā diapazonā. Sākotnējā servera pārbaudē abos izvietojumos NPC sekoja spēlētājam, kamēr kaujas mērķis bija mednieka mājdzīvnieks. Izvietojumā `242469` sekošana saglabājās arī pēc iziešanas no kaujas.

Notikums `2` tagad izsauc SmartAI darbību `79` pašam NPC. Tā sāk distances vajāšanu pret konkrēto `getVictim()` ar mērķi turēties 20 jardu attālumā. SmartAI izpildītājs jau atbalstīja šo darbību, taču datu ielādētājs izlaida visu rindu kā neatbalstītu. Ielādētājs tagad lieto esošo darbības validācijas ceļu, tāpat kā vietējā TrinityCore atsauce. Pirms migrācijas pamatdatubāzē nebija citu `79` rindu.

Saglabāts 0–30 jardu `Shoot 6660` pret aktuālo kaujas mērķi, 4500–5700 ms intervāls, 20–30 jardu kustības karogi un 30–50 jardu karogu noņemšana. Visas 15 izvietojuma rindas un abas fāžu maskas saglabātas. Kvesta `25024` ieskaite joprojām attiecas uz atsevišķo NPC `39042`.

## Pārbaude un uzlikšana

- `Test-QuestObjectLootNative.ps1 -AllianceParatrooper` ielādēja faktiskās rindas `242469` un `146735681` privātajā MariaDB un reproducēja sākotnējo defektu. Ar labojumu abos izvietojumos apstiprināta vajāšana pret mājdzīvnieku, pārslēgšanās uz spēlētāju pēc draudu maiņas un parastās atgriešanās kustības uzsākšana pēc kaujas.
- SmartAI žurnāls abos izvietojumos fiksēja `6660` darbību uz faktisko mājdzīvnieku. Izvietojumā `242469` kaujā reģistrēts veselības zudums. Izvietojumā `146735681` izolētajā pārbaudē veselības zudums netika novērots. Šāviena bojājumi šajā izvietojumā, animācija un kustība ar īstiem klientiem vēl jāpārbauda.
- Privātajā MariaDB migrācija izpildīta divreiz. Pamatdatubāzē tā ir `RELEASED` ar atjauninātāja teksta SHA-1 `5F3AD44C082D7435039B8AF6505035209F856D4D`. Release sasaistē izmantots pārbūvētais `game.lib`, uzliktā servera SHA-256 ir `9AB1CEC724807992BFA5BF6B4C808C816E8D31E91348F9A3469327BE7899EB02`.
- Gala pārbaudēs un pamatservera startā nebija jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu. Pamatserveris un privātā MariaDB apturēti ar to pārvaldības komandām. Agrākie nesaistītie žurnāla ieraksti saglabāti.
- Arhīvā `build-extractors/bin/Release/fixed/2026-11-29-paratrooper` saglabāti 233 diagnostikas faili ar pārbaudītām kontrolsummām. Dzēsti 24 pagaidu faili un atbrīvoti 908 203 973 baiti. Saglabāts pēdējais atkāpšanās būvējums `.codex/paratrooper-20261129/worldserver.previous.exe`.
