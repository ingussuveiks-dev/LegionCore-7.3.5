# Turpinājums 103 atvērtajiem kvestiem

Četri ieraksti salaboti, pārbaudīti servera pusē līdz atlīdzībai un uzlikti darba serverī. Atvērti paliek **99**. Pilna izspēle spēles klientā vēl jāpārbauda.

| Iepriekšējā kārta | Sākumā atvērti | Šajā turpinājumā pabeigti | Vēl atvērti |
| --- | ---: | ---: | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 68 | 3 | 65 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 33 | 1 | 32 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 2 | 0 | 2 |

- **27747 un 28872 Total War.** Abos variantos desmit atšķirīgas mucas, pārtraukta lietošana, atmešana, vienlaicīgs mēģinājums lietot vienu mucu un atlīdzība. Labojums `468d08794`. [Pārbaudes](total-war-kegs-2026-12-17.md)
- **30794 Emergency Care.** Īstā dzira, tiešā dziedināšana, būtnes īpašnieka ieskaite, Liao pāreja, atkārtota pieņemšana un *Justice*. Labojums `39c6cfaa7`. [Pārbaudes](emergency-care-2026-12-17.md)
- **31538 A Worthy Brew.** Īstā Ellas dzira un degustācija pie Chen Halfhill krogā abām frakcijām. Labojums `d6e8a3bbf`. [Pārbaudes](a-worthy-brew-2026-12-17.md)

## Atvērtie izpētītie posmi

- **31084 Bind the Glamour.** Rakstiskajos avotos Chief Rikkitun vada spēlētāju līdz rituāla vietai. Darba datos glabājas Chief sākuma aktors un rituāla teksti. Vēl jāatrod ceļa punkti un galvenā rituāla aktoru secība. Divi atrastie video nebija pieejami pārbaudes rīkam. [Kvests](https://warcraft.wiki.gg/wiki/Bind_the_Glamour) · [Vēsturiskā secība](https://www.wow-pro.com/source-code-dread-wastes-neutral/)
- **27669 Do the Honors.** Klienta kataloga priekšmets `62054` sāk vienas sekundes `89314` darbību. Atrasti sākotnējie ainas efekti `89315`, `89316`, `89317`, `89322` un īstā ieskaites burvestība `89324`. Darba datos trūkst saņēmēja `48034`. Sevišķi jāpārbauda ainas pāreja uz virszemi, saņēmējs un saistība ar `27899`. [Ainas apraksts](https://warcraft.wiki.gg/wiki/Do_the_Honors)
- **32118 Taking Advantage.** Abiem esošajiem portāliem ir sākotnējās burvestības `134550` un `134562`, kurām nav galamērķu. Atpakaļportāls un apkārtnes Horde aktori ir kartē `870`. Šajā kartē Legion sadursmju pārbaude zem kvesta marķiera neatrada alas grīdu. Tajās pašās koordinātās grīda un ejamā virsma ir slānī `1062`. Vēl jāpārbauda, kā spēlētājam tiek rādīts atbilstošais alas slānis un kā to sasniedz Kaelis `68274` un saistītie dailies. [Kaelis atrašanās vieta](https://warcraft.wiki.gg/wiki/Kaelis_Sunsoar) · [Kvesta vēsturiskā secība](https://www.wow-pro.com/horde-dominance-offensive-source-code/)
- **30359 The Lord Reclaimer.** Darba datos ir kvesta devējs un saņēmējs, taču nav Groundbreaker Brojai `58224` novietojuma. Ir divi Ruins of Korja klienta punkti. Vēl jāizseko Lyalia un Brojai sastapšanās sākumam un abām iesaistītajām aktoru lomām.

## Darba serveris un diagnostika

Darba `worldserver.exe` gala SHA-256 ir `4264911CCC0FF38D0F95A5E12FBD568F93FFADB2C7D9C7938E73ABA4293CCE49`. Trīs darba servera starti sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Migrācijas 09–11 ir `RELEASED`. Iepriekšējais jauktais `DBErrors.log` saglabāts ar 15 659 baitiem. Aktīvā `Crashes` mape tukša. Izolētā MariaDB pabeidza darbu ar kodu 0. Agrīnās nepabeigtās pārbaudes un konstatētā `86871` sākotnējā kļūda ir saglabātas diagnostikā.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-17-quest-open-103/diagnostics` saglabāti **675** faili ar pārbaudītām oriģinālo baitu kontrolsummām. Manifesta SHA-256 ir `7FEFA4B48F89BBD1445AB2D7588A6647876B2E063FEFC0C00150CE373990EA48`. Dzēsti **18** aizstāti būvējumu faili ar kopējo apjomu **804 825 017 baiti**. Dzēsto failu manifesta SHA-256 ir `1810A6403B1343E5CD88849F8A1784D63B84D215B5A00B004B71311A444A9E47`. Saglabāti gala sasaistei vajadzīgie objektu faili, regresiju avoti un iepriekšējās darbīgās kopijas.
