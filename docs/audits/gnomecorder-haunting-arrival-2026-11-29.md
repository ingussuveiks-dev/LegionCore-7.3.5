# Field Test: Gnomecorder (25621) un A Haunting in Hillsbrad (28635)

Legion klienta `AreaTrigger` 5881 un 6571 ir oriģinālie mērķa apgabali. Datu vecā `SmartTrigger` darbība 15 izmantoja novecojušo kvesta pabeigšanas izsaukumu, kas reģistrēja kļūdu un mainīja statusu bez faktiskās `AreaTrigger` mērķa vērtības. Katram kvestam joprojām ir tieši viens oriģinālais 10. tipa ierašanās mērķis.

Parastā ierašanās atļauj saglabāt vienu ieskaiti konkrētajam pieņemtajam kvestam. Tas izmanto native ierašanās apgabalu, aktīvo kvesta žurnāla ierakstu un parasto pabeigšanas pārbaudi. Abi esošie nodošanas adresāti un abu turpinājumu priekšnoteikumi saglabāti.

Native pārbaudē lietota faktiskā klienta tipa ierašanās pakete no abiem sākotnējiem apgabaliem. Pārbaudīts, ka apmeklējums bez kvesta nepiešķir statusu, atkārtota ierašanās reizē ieskaite paliek viens, atmešana un atkārtota pieņemšana sāk jaunu mēģinājumu, un atlīdzība pie faktiskā saņēmēja atver `25622` vai `28636`. Klienta ceļš un attēlojums paliek atsevišķa pārbaude. [Native pārbaude](../../tools/tests/QuestArrivalNative.cpp)

Darba migrācija `BD3347F73E34C4D1A768AAE991A9DD2DEAEDB4F2` ir `RELEASED`. Kanoniskais worldserver `13BDB61E656C316D131AD6B4D0E93286239912902471B703998E9BD04FC9583F` palaidās un korekti noslēdzās. Pabeigtajās pārbaudēs nav jaunu avāriju, `DBErrors` ierakstu vai brīdinājumu.
