# Yrgrim ievada dialogu secība

Spēlētājs dzirdēja divas balsis ievada klipa sākumā. 26972 burvestība 210269 aktivizē ainu 1260, un darba `spell_scene` rinda atskaņo pakotni 1616. Tās klipa skripts 14096 atskaņo `BroadcastText` 109079 un 109080 ar balss ierakstiem 63303 un 63304. Iepriekš servera aktieris vienlaikus varēja atskaņot `ZoneTalk(0)`, kura 109092 replika ar balss ierakstu 63305 aicina spēlētāju uz cīņu.

Tagad Yrgrim sagaida, līdz oriģinālā klipa aura pazūd pēc pabeigšanas vai izlaišanas, pirms pāriet uz izaicinājuma posmu, izrunā uzaicinājumu un nolec arēnā. Serveris pārbauda skatītāju arī tad, kad spēlētājs stāv uz vietas. Ja klipa auru neizdodas pievienot, sākotnējo dialogu var turpināt. Ja termināla pakete pazūd, pēc 30 sekundēm serveris atceļ iestrēgušo klipu un atbloķē izaicinājumu. Izaicinājuma izvēle pieejama piektajā posmā. Vietējā 26972 skripta gaidīšanas posmi kopā ilgst 21 sekundi.

Aktīvās klienta izspēles laikā veicu avota, datu un kompilācijas pārbaudi. Atsevišķu automatizētu vai servera palaišanas testu šim solim nelietoju. Faktiskā abu repliku atskaņošana, klipa izlaišana un izaicinājuma uzsākšana vēl jāapstiprina spēlē.

Pēc izvietošanas spēlētājs atkārtoti noskatījās ainu un apstiprināja, ka dialogs tagad skan skaidri. Klipa izlaišana un atkopšana pēc pazudušas pabeigšanas paketes šajā izspēlē netika pārbaudītas.
