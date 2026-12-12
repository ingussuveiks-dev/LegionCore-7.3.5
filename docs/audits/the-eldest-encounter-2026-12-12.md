# The Eldest 32795 — Ga’nar un Grulloc

Piedāvātājs Ga’nar 70941/347379 pieņemšanas laikā sūta `DATA 1/1` uz kontrolieri 231007/385175. `SmartAI::SetData` šo notikumu apstrādā bez izsaucēja. Četri tuvumā esošo aktieru nosacījumi tādēļ nespēja pārbaudīt Grulloc 70863 un 74069 sargus. Turklāt kontrolierim nebija abu attiecīgo fāžu. Vecajos datos Ga’nar sastapšanās versija un Hatock netika izsaukti. [WoD kvesta gaita](https://warcraft.wiki.gg/wiki/The_Eldest)

Kontrolieris izmanto esošās piedāvājuma un cīņas fāzes 3374 un 3378. Nosacījumi joprojām prasa tuvumā atrast abus norādītos aktieru tipus, tagad no paša kontroliera pozīcijas. Ga’nar sākotnējā dialoga izvēle 15742/0 vada viņu pa abiem 70941 ceļa punktiem un dod pirmo kaujas ieskaiti. Viņa darbība 7094100/4 noņem Grulloc spēlētāju imunitātes karodziņu 256 pirms `DATA 3/3`. Pārējie karodziņi, sākotnējā imunitāte, atjaunošana un nāves darbības paliek spēkā.

Zondē Grulloc saglabāja imunitāti līdz konfrontācijai un pēc tās viņam varēja uzbrukt. Reālā Grulloc nāve deva gan 70863, gan oriģinālā nāves SmartAI 74006 ieskaiti. Pēc visām trim ieskaitēm atlīdzība pārbaudīta pie Ga’nar 70941/338287. Atsevišķos skrējienos pēdējo sitienu deva spēlētājs un viņa sargs. Vienlaicīgi vairāku spēlētāju mēģinājumi, atkārtota ieeja pēc servera pārstartēšanas un klienta izspēle vēl jāpārbauda.

Kanoniskais `worldserver` startā piemēroja migrāciju, pēc kuras `Test-TheEldestData.ps1` pārbaudīja saglabātās fāzes, četrus nosacījumus, imunitātes noņemšanu, uzbrukumu un saglabātās nāves un atjaunošanas darbības. Zonde atkārtoti sasniedza atlīdzību, lasot migrētos darba datus. Abi spēles serveri izslēdzās ar kodu 0. Pēc šīm pārbaudēm nebija jaunu vai mainītu avāriju, `DBErrors` ierakstu vai neizskaidrotu brīdinājumu.
