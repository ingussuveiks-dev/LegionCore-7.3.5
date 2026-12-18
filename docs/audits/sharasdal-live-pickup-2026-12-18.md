# Sharas’dal paņemšana un modelis

Spēlētājs pēc fināla kaujas un Grash dialoga atvēra 249342 un patiešām saņēma 128911 kopā ar saistīto 128934. Paziņojums par laupījumu un iegūšanas sasniegumu parādījās, bet scenārija pēdējais mērķis palika 0/1 arī pēc ieroča uzvilkšanas. Darba datos priekšmeti bija spēlētāja somā un vēlāk ekipējumā, un 40341 joprojām bija aktīvs.

Iepriekš kontrolieris sāka 209683 tikai no iztukšotā laupījuma loga aizvēršanas paziņojuma. Tagad apstiprināta glabāšana no īstā 249342 objekta instancē nodod ieroča saņēmēju tā AI. Esošā 209683 kustība un 209684 aina izpildās nākamajā objekta atjaunināšanā. Ar reāli saņemtu ieroci atkārtots klikšķis iedarbina to pašu kontrolieri. Beigu 209685 ieskaitei un izejai paliek spēkā īstais scenārija posms, ainas pabeigšana, ieroča un vairoga piederība un specializācijas glabāšanas kārtība.

Pie paņemšanas objekta bija 105787 ieskaites NPC ar pirmo modeli 328. Tā otrs native modelis 21072 ir neredzamais marķieris. Migrācija piesaista šo modeli konkrētajam izvietojumam un aizstāj 249342 neredzamo `Clickable_Box` ar Legion `Sharas’dal Appearance` 37929. Lokālā 26972 arhīvā 37929 resursā 1346298 apstiprināts `doodad_Mace_1H_ArtifactAzshara_D_02` modelis. Ekipējamā ieroča pamata resurss 1241178 ir `Mace_1H_ArtifactAzshara_D_01`. Pasaules objektam lietots atbilstošais jau reģistrētais modelis.

Release saites kartē pārbaudīti jaunie `Player.obj` un `Sharasdal.obj`. Atsevišķs pārbaudes serveris un automātiska scenārija izspēle netika veikti, kamēr spēlētājs pārbauda šo kvestu. Klientā vēl jāapstiprina aina un atgriešanās. Pasīvajā žurnālā atrasts arī atsevišķs `Stormstrike` 51876 kļūdas ieraksts par neesošu trigera burvestību. Šai kļūdai joprojām nepieciešams labojums.

Būve uzlikta kanoniskajā Release mapē pēc spēlētāja servera apturēšanas. Uzbūvētā un kanoniskā faila SHA-256 ir `DAE42CF3B569404C7C8F64C11FB310E001338ECC4A582776F334FE950D65AC2C`. Lokālajā būves mapē paliek iepriekšējais izpildfails un pirms palaišanas saglabātie diagnostikas metadati.

Spēlētāja palaistais worldserver sasniedza gatavību un uzlika 52. un 53. migrāciju. Agrim ar iepriekš iegūto ieroci atkārtoja paņemšanu un apstiprināja ainu un `Bubble to the Maelstrom` parādīšanos. Darba datos pēc atgriešanās 40341 reģistrēts kā nodots. `DBErrors.log` palika 16 058 baiti, un jaunu avāriju failu nebija. `Stormstrike` 51876 kļūda atkārtojās cīņas laikā, un tā paliek atsevišķs neatrisināts defekts. Spēlētājs papildus pamanīja, ka jaunais sceptera modelis guļ pie grīdas un ir grūti pamanāms.
