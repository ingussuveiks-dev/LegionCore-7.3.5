# All Hands on Deck kuģubūvētavas būvniecība

Alliance `38259` un Horde `38574` prasa 150 zelta un 150 garnizona resursu (`824`). Pēc *Nothing Remains* atlīdzības būvniecībai vajag savas frakcijas trešā līmeņa garnizonu un kvests jānodod pie piekrastes Solog Roark. Servera tests abām frakcijām pārbaudīja atteikumu, ja trūka vienas no valūtām vai nodošana nenotika pie attiecīgā Roarka.

Pēc apmaksas abiem testa tēliem palika 17 zelta un 11 resursu. Atkārtots atlīdzības pieprasījums atlikumu nemainīja. Izolētajā datubāzē katram tēlam saglabājās viena kvesta atlīdzība un viena aktīva 1. līmeņa kuģubūvētava (`205`) uz zemesgabala `98`. Garnizona ielāde atjaunoja saglabāto būvi. Divi papildu tēli ar vecu apmaksāta kvesta ierakstu atguva savu būvi bez atkārtotas maksas un bez automātiskas pārcelšanas.

Servera tests apstiprināja abu filmu pabeigšanas un kartes ielādes pieprasījumus. Pēc tiem tēli ieradās Lunarfall Shipyard (`1473`) vai Frostwall Shipyard (`1474`). Pēc iziešanas abi varēja atgriezties no krasta un attiecīgajam būvdarbu vadītājam pieņemt *Let’s Get To Work* (`39082` vai `39236`). Katrai frakcijai pārbaudīts arī atteikums ieiet otras frakcijas dokā. Klientā vēl jāpārbauda filmu attēlojums un pārvietošanās pa dokiem.

Pirmajā testa mēģinājumā izolētajā datubāzē nebija saglabāta sākotnējā garnizona ieraksta. Testa sagatavošanā to tagad saglabā caur garnizona saglabāšanas metodi un sagaida asinhronās transakcijas apstiprinājumu. Starpmēģinājuma sinhronā saglabāšana mēģināja izmantot tikai asinhronajam savienojumam reģistrētu vaicājumu, tādēļ testa process apstājās un izolētā MariaDB reģistrēja pārtrauktos savienojumus. Pēc labojuma pilnais tests un privātās datubāzes apturēšana beidzās ar izejas kodu `0`. Testa ieraksti no privātās datubāzes izņemti. Darba servera kodam un datiem labojums nebija vajadzīgs.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Noslēdzošajā testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-all-hands-recheck` pārbaudītas 134 datnes, ieskaitot abu agrāko testa mēģinājumu diagnostiku. Saraksta `diagnostics-manifest.csv` SHA-256 ir `71A9A28E51B022E7C1AAF2335021F6AB1023B762FF44B949DED33FC45F88B9C6`. Izdzēsti trīs lieki testa būves faili, kopā 65 897 830 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `D5B2CCCC980AFEBCE5CE614C07BD5ABD0BF719A614FFFA234EBEBD50A2E70717`.
