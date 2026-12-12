# The Secrets of Gorgrond 33533

Būves 26972 burvestība 171127 ar `DISCOVER_TAXI` atver Wildwood Wash mezglu 1518. Lunarfall mezgls 1476 ved uz to pa 4496. Visi 20 ceļa punkti ir kartē 1116. Dungar 81103 izvietojumi 351743, 261401 un 261090 ir attiecīgi Lunarfall kartēs 1158, 1159 un 1331. Kvests pie Yrel jau var būt nododams, jo saruna ar Dungar ir izvēles mērķis. [WoD maršruts](https://warcraft.wiki.gg/wiki/The_Secrets_of_Gorgrond)

Atverot īsto Dungar lidojumu izvēlni ar aktīvu 33533, serveris izmanto 171127. Pēc servera pieņemtas izvēles 1476 → 1518 tas ieraksta slēptā mērķa 274860 ieskaiti arī tad, kad kvesta statuss jau ir Complete. Citas Dungar un lidojumu meistaru izvēles iziet parasto ceļu.

Ar iepriekšējo izpildāmo kodu izolētā 7.3.5 zonde atkārtoja tieši destination 1518 atvēršanas trūkumu. Ar atlasīto `TaxiHandler.obj` atvēršana, ceļš 4496 un 1/1 ieskaite pārbaudīti visos trijos Lunarfall līmeņos. Pārbaudīti arī spēlētājs bez kvesta, lidojuma pieprasījums pirms galamērķa atvēršanas, izvēlnes atvēršana bez lidojuma un atkārtots lidojuma pieprasījums. Tas pats izolētais skrējiens pārbaudīja pieņemšanu no Yrel pēc 33256 un atlīdzību pie īstā 80978/303889 kontrolētā ierašanās pārbaudē. Izmantots parastais lidojuma pieprasījuma apstrādātājs un lidojuma ģenerators.

Abās zondēs pārskatīti izejas statusi un žurnāli. Jaunu avāriju, papildinātu `DBErrors` vai neizskaidrotu brīdinājumu nebija. Vēl jāpārbauda pilna viena spēlētāja pāreja no garnizona uz pasaules karti un ierašanās spēles klientā. Pārbaudes brīdī Wamp MySQL pakalpojums bija apturēts, tāpēc pārbaude izmantoja privāto 7.3.5 pasaules datu kopiju.
