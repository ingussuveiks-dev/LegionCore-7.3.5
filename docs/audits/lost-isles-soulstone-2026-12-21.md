# Lost Isles — Throw It On the Ground! (25123)

Iepriekš Blastshadow dzīvs saņēma burvestību 73702, kas iztērēja dvēseles akmeni un piešķīra kvesta ieskaiti. Dati ļāva burvestībai trāpīt gan dzīviem, gan mirušiem mērķiem. Blastshadow SmartAI piešķīra ieskaiti, pārbaudot tikai burvestības ID.

Labojums piesaista akmens lietošanu aktīvajam kvesta mēģinājumam. Spēlētājam jānēsā īstais akmens somā, un mērķim jābūt spēlētāja vai viņa grupas nogalinātā Blastshadow līķim. Akmens tiek iztērēts pēc trāpījuma, kad līķis un kvesta mēģinājums joprojām ir spēkā. Pēc viena akmens iztērēšanas ieskaiti izdala servera grupas progresa mehānisms. Migrācija noņem agrāko SmartAI ieskaiti un piesaista 73702 jaunajam skriptam.

## Servera pārbaudes

- Ar pirmslabojuma būvi pārbaudīta kļūda uz dzīva mērķa un paredzētā ieskaite pēc peta pēdējā sitiena uz līķa.
- Pārbaudes spēlētājs pieņēma un nodeva Kaja’Cola Gives You IDEAS!, atrada savu izsaukto Assistant Greely, pieņēma 25123 un paņēma dvēseles akmeni no sākotnējās lādes 202574 ar parasto laupījuma darbību.
- Ar laboto būvi dzīvs Blastshadow un cita spēlētāja līķis atstāja akmeni somā un progresa skaitītāju uz nulles. Kad līķis pazuda pēc burvestības palaišanas, akmens palika somā un to varēja izmantot atkārtoti.
- Pēc peta pēdējā sitiena uz derīga līķa akmens pazuda no somas un ieskaite pieauga no nulles līdz vienam. Atsevišķā grupas pārbaudē otrs spēlētājs nogalināja Blastshadow, pirmais izmantoja akmeni, un abi tuvumā esošie grupas biedri saņēma ieskaiti. Assistant Greely pieņēma kvesta nodošanu.
- Sasaistītajā Release izpildfailā pārbaudīts gan mērķa skripts, gan patēriņš un grupas ieskaites izsaukums. Izgāja visas 53 kataloga pārbaudes. Kanoniskais serveris ielādēja migrāciju, sasniedza gatavību un korekti izslēdzās. Pārbaudēs neradās jaunas avārijas, brīdinājumi vai datubāzes kļūdas.
- Mapē `build-extractors/bin/Release/fixed/2026-12-21-lost-isles-soulstone` saglabāti 213 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. No vecajām un pabeigtajām pagaidu būvēm noņemti 29 faili, atbrīvojot 559 739 435 baitus. Saglabāti pašreizējās sasaistes objekti un divas jaunākās atkāpšanās kopijas.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda mērķa kļūdas teksts, lādes un burvestības vizuālie efekti, grupas pieredze un kvesta nodošana. Delicia cīņas un nāves uzvedība serverī pārbaudīta atsevišķā labojumā. [Blastshadow un Delicia audits](lost-isles-blastshadow-encounter-2026-12-21.md)

Turpinājuma pārbaudē spēlētājs ieguva akmeni arī no Blastshadow līķa un pēc abu dzīvo raktuvju kvestu nodošanas pieņēma 25125. [Light at the End of the Tunnel audits](lost-isles-light-at-the-end-of-the-tunnel-2026-12-21.md)
