# Piecu atvērto Draenor kvestu atkārtotā pārbaude

Atkārtoti izskatīti pieci atvērtie gadījumi no [10×10 pārbaudes](draenor-quest-batches-next-2026-12-11.md). Izolētie tēli izmantoja oriģinālos servera mijiedarbības un atlīdzības ceļus. Klienta izspēle šajā pārbaudē nav veikta.

| ID | Kvests | Pārbaudītais ceļš |
|---|---|---|
| 32991 | Into the Boneslag | Horde. Roknor klikšķis, Makar 149819 un Gana dialogs 15799 ar 145749. Gana 72772 ieskaitīja summonerim. Iegūtas visas trīs ieskaites un atlīdzība pie Lokra. |
| 35633 | Scout Forensics | Alliance. Pieci Dead Rangari 80809 klikšķi ar 166330 atvēra laupījumu un ļāva savākt 113243. Khaano izsniedza atlīdzību. |
| 35636 | All Due Respect | Abas frakcijas. Syth 161556 deva 111850. Grāmatplaukts 233073 ar 166395 un 166647 izsauca Reshad un Percy. Notika trīs pretinieku viļņi, Reshad izsniedza 111892 un abi priekšmeti tika nodoti par atlīdzību. |
| 36059 | A Worthy Vessel | Abas frakcijas. Effigy of Terokk 82813 dialogs 16737, opcija 3, izsauca 167934 un 167941. Pēc pārcelšanas apstiprinājuma Terokk bija sasniedzams fāzē 3886 ar masku 2. Pārbaudīts spēlētāja un peta izšķirošais sitiens, ieskaite, kaujas auras noņemšana un atlīdzība pie Shade of Terokk. |
| 34756 | A Charming Deception | Abas frakcijas. Katrs no pieciem oriģinālajiem piekariņiem deva vienu ieskaiti, uzlika Reshad ilūziju un izsauca vienu Harrier. Pārbaudīta ilūzijas laušana, sveša tēla noraidīšana, atkārtota klikšķa noraidīšana un atlīdzība pie Reshad. |

*Scout Forensics* iepriekšējā zondē trūka darba datos esošā 166330 pirmā efekta mērķēšanas nosacījuma uz 80809. *All Due Respect* zondē ielādētas oriģinālās burvestības laupījuma rindas, izsaukumu grupa, ceļi un izsaukto pretinieku laupījuma tabulas. *A Worthy Vessel* zondē ielādēta darba `spell_phase` rinda 167934 ar masku 2 un fāzi 3886. Pēdējās pārbaudēs šiem četriem kvestiem nebija jaunu avāriju, `DBErrors` ierakstu vai servera brīdinājumu. Darba dati šiem četriem kvestiem nebija jāmaina. [WoD Spires of Arak maršruts](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/), [WoD Into the Boneslag maršruts](https://warcraft.blizzplanet.com/into-the-boneslag-warlords-of-draenor/)

## A Charming Deception

Darba 7.3.5 dati un WoD kataloga pārbaude apstiprina 166203 izsaukumu uz 166298. Trūkstošā servera burvestības definīcija joprojām nav atrasta. Uzbrukuma atjaunošanai izmantota 7.3.5 burvestība 166297 ar tās izsaukuma īpašībām 64 un Harrier 82563. Šim tēlam darba dati satur ilūzijai paredzētās Harrier replikas, un WoD maršruts dokumentē uzbrukumu pēc piekariņa lietošanas un apdullināšanu pēc ilūzijas laušanas. [A Charming Deception apraksts](https://www.wowhead.com/quest%3D34756/a-charming-deception), [Adherent Harrier replikas](https://warcraft.wiki.gg/wiki/Adherent_Harrier), [WoD izspēles maršruts](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/)

Piekariņš 230714 lieto sākotnējo objekta ieskaiti un Reshad auru 166203. Papildu izsaukums ir piesaistīts lietotajam objektam un aktīvajam kvestam. Harrier ir saistīts ar konkrētā tēla kvestu un uzbrūk šim tēlam. Vietējā ilūzijas noņemšana 166212 izsauc 166211, kas atlasa tikai šim tēlam piesaistītos Harrier. Abu frakciju `LEGION_DRAENOR_CHARMING_DECEPTION=1` regresijā pārbaudītas piecas oriģinālās atvēršanas, ilūzijas laušana, sveša tēla noraidīšana, viena ieskaite katram objektam un viena atlīdzība. Pārbaudē nebija jaunu avāriju, `DBErrors` ierakstu vai servera brīdinājumu. Klienta ilūzijas attēlojums un skaņa vēl jāpārbauda.

## Darba būve un diagnostika

Pārbaudītā `worldserver.exe` SHA-256 ir `80942964E0E667EFB41B82336EF0D1D75DFDE35A0F36A3BF1B0B9F90F02311F9`. Tā uzlikta `build-extractors/bin/Release`. Worldserver un bnetserver sasniedza gatavību un korekti beidza darbu ar kodu 0. Pēc palaišanas pārbaudē nebija jaunu avāriju, `DBErrors` ierakstu, servera brīdinājumu vai kļūdu. Izolētais MariaDB arī korekti beidza darbu ar kodu 0.

Lokālajā `build-extractors/bin/Release/fixed/2026-12-11-draenor-five-repair/` arhīvā saglabāti 189 pārbaudīti diagnostikas faili un dzēšanas manifests. Izdzēsti 19 pagaidu būves faili, kopā 802 707 725 baiti. Jaunākā darba būves atjaunošanas kopija paliek lokālajā `release-rollback` mapē.
