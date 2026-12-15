# The Dreadblades kartes norādes

Scenārijā 1012 kvestam 40849 kartes objektu definīcijas bija pieejamas kartē 1545 ar 26972 `WorldMapArea` 1053 *AzsunaArtifact*. Sešām definīcijām `scenario_poi_points` tabulā trūka koordinātu. Tāds pats stāvoklis ir projekta pilnajā 26972 arhīvā. `LoadScenarioPOI` nolasa abas tabulas palaišanas laikā, un klienta vaicājums saņem attiecīgā kritērija punktus.

| Posms | Kritērija koks | Punkta avots un darbība |
|---|---:|---|
| 1 | 46640 | First Mate DeGauza, izvietojums 360372 uz *Horizon’s Edge*. Uzkāpt uz kuģa un cīnīties, līdz viņš atkāpjas. |
| 2 | 46656 | Eliza, izvietojums 360404. Doties uz templi pietiekami tuvu, lai sāktos saruna. |
| 3 | 46671 | Lord Brinebeard, izvietojums 360405. Uzvarēt viņa cīņā. |
| 4 | 46673 | Eliza, izvietojums 360545. Doties dziļāk templī, līdz sākas nākamā saruna. |
| 5 | 46707 | Eliza, izvietojums 360545. Uzvarēt viņu. |
| 5 | 46691 | Elizas nāves laikā izveidotais ierocis 254087. Paņemt *The Dreadblades*. |

Migrācija aizpilda tukšos punktus esošajā kartes laukā. Koordinātas no izvietojumiem un ieroča izveides noapaļotas līdz veselam skaitlim atbilstoši paketes formātam. Sešu kandidātu atlase pārbaudīta darba datubāzē tikai lasīšanas režīmā. Visi seši atbilst kartes, apgabala un kritērija definīcijām. Citu scenāriju punkti un progresijas izsaukumi šajā migrācijā nav ietverti.

Punktus ielādē nākamā darba servera palaišana. Automātiskās spēles zondes un atsevišķa servera palaišana lietotāja pašreizējam spēles mēģinājumam netika veiktas. Klientā vēl jāpārbauda pirmā norāde un tās pāreja starp posmiem, tostarp ieroča marķieris pēc Elizas sakāves.
