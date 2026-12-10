# Drive Back the Tideskorn 39998

## Karogi un Nether Circle

Gates of Valor apgabalā 7643 saglabāti visi 17 *Tideskorn Banner* 244704 un pieci *Nether Circle* izvietojumi ar veidnēm 244703, 244729, 244730, 244731 un 244733. Native 26972 burvestības 193190 un 193191 dod attiecīgi divu un piecu punktu grupas ieskaiti caur 97947 un 97949. Slēdzene 1691 prasa parasto *Open* 3365. Agrākais datu labojums noņēma sākotnējo `IN_USE` karodziņu. [Sākotnējais datu audits](stormheim-tideskorn-2026-10-17.json)

Ar pirmslabojuma izpildkodu abām frakcijām spēlētājs bez kvesta ar lietošanas paketi aktivizēja sākotnēji izvietotu karogu. Tagad darba kodols apgabalā 7643 pieņem tuvumā esoša, dzīva spēlētāja mijiedarbību ar gatavu objektu viņa fāzē, ja kvestam 39998 vai 41930 vēl vajag attiecīgo ieskaiti. Tiek izmantotas sākotnējās burvestības un to grupas ieskaite. Karoga gadījumi citos apgabalos turpina izmantot savu tur paredzēto uzvedību.

## Servera pārbaudes

Abām frakcijām servera zonde pārbaudīja *A Familiar Fate* 40002 priekšnoteikumu, attālinātas paketes atteikumu, sākotnējo *Open* uz faktiskā karoga un atbilstošu grupas ieskaiti tuvumā. Pārbaudīti visi 22 izvietojumi ar vienu ieskaiti katram, viens atkārtots mēģinājums pie katra aktivizētā objekta un 41 īsts kaujas mērķis. Atlīdzība bija 200 Order Resources pie 100 punktiem, un atkārtota ierašanās to neatkārtoja. Horde kaujas ieskaite pārbaudīta ar mājdzīvnieka nāvējošo sitienu. Pasaules kvesta 41930 aktīvam žurnāla ierakstam abi kopīgie objekti deva ieskaiti. Tā rotācija un atlīdzība šajā pārbaudē netika izspēlēta. Atkārtoti sekmīgas bija 21 reģionālā kaujas ceļa un 27 bonusa atlīdzību pārbaudes. [Servera zonde](../../tools/tests/NativeLegionBonusObjectiveResources.cpp)

Pirmais zondes mēģinājums izmantoja slēdzenei neatbilstošo 6478 un pareizi saņēma atteikumu. Gala pārbaude izmantoja 26972 slēdzenei atbilstošo 3365 un pabeidzās bez jauniem brīdinājumiem, kļūdām vai avārijām. Pārlinkotais `worldserver.exe` ar SHA-256 `FC8F062C9781C58BB8DB7E2196FC276450B4726CE8151BF223FA35FA975DE666` un darba `bnetserver.exe` sasniedza gatavību un noslēdzās ar kodu 0. Darba `DBErrors.log` saglabāja iepriekšējo saturu.

Klientā jāapstiprina karogu un apļu rādījums, animācijas un parastā atjaunošanās. Vēsturiskajā uzdevuma aprakstā minēti arī *Felblood Cups* un *Vrykul Armaments*. Šo divu mijiedarbību saites ar 26972 progresa ieskaiti un izvietojumiem šajā pārbaudē palika neatrisinātas. [Uzdevuma vēsturiskais apraksts](https://warcraft.wiki.gg/wiki/Quest%3ADrive_Back_the_Tideskorn)
