# Grunwald galvas laupījums (14464)

Captain Grunwald `36680/97991` dod vienu galvu `49540` ar 100% kvesta laupījuma iespēju. *Lightning Strike Assassination* `14464` tajā pašā laikā trūka vienas rindas standarta kvesta priekšmetu izņemšanai, tāpēc pēc atmešanas galva palika somā. Pievienota šī rinda. Saglabāta sākotnējā ieskaite un Chawg atlīdzība.

## Servera pārbaudes

- `NativeAzsharaGrunwaldLoot.cpp` izgāja īsto ievadu *Where's My Head?* no Chawg līdz Slinky. Slinky noraidīja priekšlaicīgu pieņemšanu un izsniedza `14464` pēc ievada atlīdzības. Zonde tēlus novietoja uz torņa, lai pārbaudītu tur novietoto Grunwald un parasto laupījuma apstrādi.
- Spēlētājam bez kvesta galva nebija pieejama arī pēc viņa pēdējā sitiena. Pēc mednieka mājdzīvnieka pēdējā sitiena galvu no īstā līķa saņēma kvesta īpašnieks. Sākotnējos datos pēc atmešanas viņa somā palika viena galva. Labotajos datos tā pazuda. Pēc atkārtotas pieņemšanas un jauna tieša pēdējā sitiena īstais līķis deva vienu jaunu galvu, ko Chawg pieņēma parastajā atlīdzības pakotnē.
- Migrācija izpildīta divreiz privātajās tabulās. Abas zondes, privātā datubāze un darba serveris pabeidza darbu ar kodu `0`, bez jauniem brīdinājumiem, kļūdām, assertion, avāriju ziņojumiem vai `DBErrors.log` papildinājumiem. Darba nolasījums apstiprināja sākotnējo laupījumu un mērķi, vienas galvas tīrīšanas rindu un `RELEASED` migrācijas SHA-1 `C3B5D8A8EA6A203C987B0BD02AD459892DC52213`.

## Atvērtā torņa secība un klients

Vēlākā servera pārbaude aptver Slinky izvēli, kāpšanu, cīņu un nolaišanos. [Torņa secības audits](azshara-grunwald-tower-2026-12-21.md)

Darba datos Slinky `36729/98011` trūkst uzkāpšanas izvēlnes un skripta. Klienta `26972` datos atrasti `69194/69177` troses nostiepšanai, `69250/69185` āķa izšaušanai, `69224`–`69226` spēlētāja piesaistei trim sēdvietām ar `69213`–`69215`, `69265` lādiņa izsaukšanai un `69272` izpletņa sagatavošanai. Kartē saglabāti trīs atsevišķi uzkāpšanas sēdekļi gan spēlētājam, gan Slinky. Atrastas sākotnējās replikas un izvēle `36641`–`36647`. Piesaiste un kustības apstiprinājumi vēl jāatjauno. [Kvesta secības apraksts](https://warcraft.wiki.gg/wiki/Lightning_Strike_Assassination)

Izolētā uzkāpšanas prototipā trīs īstās burvestības `69224`–`69226` pēc kārtas iesēdināja spēlētāju kartē novietoto transportlīdzekļu `36716/98008`, `36718/98005` un `36720/97998` sēdvietā 0. Zonde atlasīja mērķus privātās pārbaudes tabulās un pati izsauca burvestības. Pārbaudīti vēsturiskie sēdekļi `6346`, `6346`, `6349`, balstošā torņa grīda un vadības atdošana pēc izkāpšanas. Zonde un privātā datubāze pabeidza darbu ar kodu `0`, bez jaunas kļūdu diagnostikas. Prototipa 21 diagnostikas fails glabājas lokāli `build-extractors/bin/Release/fixed/2026-12-21-azshara-grunwald-rappel/` kopā ar manifesta SHA-256 `6B56B06195C378C2554D9A5EF50BD2AC4E97051FA5B734FF148C8E7543E01BAA`. Noņemti trīs prototipa būves faili ar 65 800 487 baitiem.

Trīs 2015.–2016. gada ierakstu vizuālās izlases aptvēra visu ierakstu ilgumu bez audio. Redzama uzkāpšana ar divām trosēm, Grunwald un Mariel cīņa, īsta laupīšana, Slinky sagatavošanās iziešanai un nodošana Valormokā. Vienā ierakstā spēlētājs pēc lēciena no torņa nomira, bet citā nolēca un saņēma kritiena bojājumus. Trešajā redzams jau degošs tornis un Slinky uz margām. Šajos kadros nevarēja apstiprināt sekmīgu izpletņa sēdvietu un piezemēšanos. Darba klienta izspēle, izpletnis un torņa efekti paliek atvērti. [2015. gada ieraksts no pieņemšanas līdz nodošanai](https://www.youtube.com/watch?v=CvIxo-uX630) · [2015. gada ieraksts ar kritienu](https://www.youtube.com/watch?v=tFajSn0AsO8) · [2016. gada ieraksts](https://www.youtube.com/watch?v=wIl2Iw0Jg0w)

## Diagnostika

Lokālajā `build-extractors/bin/Release/fixed/2026-12-21-azshara-grunwald/` arhivēti 66 pārbaudīti faili. Manifesta SHA-256 ir `47ADE3E18282A92839889E34C0808B2387A279C17F9BB3D3E84D949E9DFC93B7`. Noņemti trīs pagaidu būves faili ar 65 985 641 baitu.
