# Lost Isles Lumber Yard un Release the Valves

Darba datos četriem KTC Oil Platform vārstiem 202609–202612 trūka saites uz kvestu 25204. Sākotnējā konfigurācijā parastā slēdzenes atvēršana aktivizēja vārstu pirms kvesta pieņemšanas. Vārsta veidnei trūka arī saites, ko serveris izmanto kvesta mijiedarbības marķēšanai. Migrācija 57 iestata `Data1 = 25204` visiem četriem sākotnējiem type 10 objektiem. Saglabāta slēdzene 1690, automātiskā aizvēršana un efekts 73838.

## Servera pārbaudes

- Pārbaude sākās pēc iepriekšējā Wild Mine Cart kvesta atlīdzības. Sākotnējā stāvokļa pārbaudē vārsts tiešām atvērās ar standarta burvestību 3365 pirms 25204 pieņemšanas. Ar migrāciju tas palika aizvērts.
- Ar Greely un Coach pieņemti 25200 un 25201. Astoņas atsevišķas Steamwheedle haizivis nogalināja pārmaiņus tēls un tā pets. No tiem pašiem līķiem ar parasto laupījuma pieprasījumu paņemti astoņi Shredder Spare Parts. Pārbaudes vidē paaugstināta izkrišanas iespēja, lai atkārtojami pārbaudītu astoņas sākotnējās haizivju atrašanās vietas. Darba laupījuma tabula saglabāta.
- Pēc pirmās atlīdzības Greely vēl nepiedāvāja 25204. Pēc abu kvestu nodošanas piedāvājums darbojās. Platform Control Panel 202613 noraidīja priekšlaicīgu nodošanu un 25207 pieņemšanu. Ar aktīvu kvestu standarta atvēršana aktivizēja visus četrus oriģinālos vārstus. Katrs ieskaitīja vienu savu mērķi, arī pēc atkārtota pirmā vārsta pieprasījuma. Pēc ceturtā vārsta panelis pieņēma 25204 un piedāvāja 25207, kuru pārbaudes tēls pieņēma.
- Atkārtoti izturētas 25201 kastu, kā arī 25202 un 25243 laupījuma, atmešanas un atkārtotas pieņemšanas pārbaudes.
- Darba serveris ielādēja migrāciju ar statusu `RELEASED` un SHA1 `6916A643145AD5524F1F82F27BBF7906D2A81F72`. Datu nolasījums apstiprināja visus četrus vārstus un paneļa veidni. Serveris sasniedza gatavību un korekti beidza darbu ar kodu 0. Pēc servera pārbaudēm nebija jaunu avāriju, brīdinājumu vai kļūdu. Iepriekšējais jauktais `DBErrors.log` saglabāts.

## Klienta pārbaudes

Atsevišķā 7.3.5 klienta izspēlē vēl jāpārbauda vārstu izcelšana, animācija, efekti un secība līdz paneļa logam. Nākamā kvesta *Good-bye, Sweet Oil* pieņemšana ir pārbaudīta serverī. Sarkanās pogas un platformas sprādziena norise paliek atsevišķa pārbaude.
