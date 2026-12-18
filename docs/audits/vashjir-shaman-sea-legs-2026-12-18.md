# Sea Legs Vashj’ir artefakta meklēšanai

Spēlētājs pēc 43644 pārcelšanas peldēja ar parasto ātrumu. Erunaka paredzētā saruna šajā kvestā pirmreizējam ceļotājam sola pagaidu Sea Legs. Legion 26972 burvestība 73701 nodrošina ūdens elpošanu, 60% pārvietošanās bonusu uz grīdas un saistīto 75966 peldēšanas bonusu. Darba `spell_area` tabulā šai aurai nebija rindu. [Erunaka norāde](https://warcraft.wiki.gg/wiki/To_the_Deeps) · [Sea Legs darbība](https://warcraft.wiki.gg/wiki/Sea_Legs)

Zona `Shimmering Expanse` 5144 un `Abyssal Depths` 5145 piemēro 73701 šamanim ar aktīvu vai nodotu 43644 līdz 40341 atlīdzībai. Zonas pārbaude attiecas arī uz spēlētāju, kas jau bija ieradies zem ūdens pirms labojuma. Tās pašas auras sākotnējiem 24432 un 25929 Sea Legs kvestiem paredzēti trīs Vashj’ir reģioni, ieskaitot Kelp’thar Forest 4815. Piemērošana un noņemšana izmanto servera esošos zonas un kvesta statusa noteikumus.

Worldserver bija apturēts, un darba datubāzē apstiprinātas visas astoņas rindas. Atkārtotā izpildē ievietotas nulle rindas. Dati tiks nolasīti nākamajā parastajā palaišanas reizē. Šajā būvē `LoadSpellAreas` pārlādes laikā saglabā vecās apgabala saites. Peldēšanas ātrums, elpošana un efekta noņemšana pie zonas maiņas vēl jāpārbauda klientā.

## Spēlētāja poza

Pēc spēlētāja pārbaudes peldēšana kļuva ātrāka, bet Agrim palika horizontāli arī pie drupu grīdas. Legion 26972 datos saistītajai aurai 75966 ir peldēšanas ātrums, zemūdens iešana un `AnimReplacementSet` 66. Kodols šo pēdējo vērtību nosūtīja arī kā `AnimKit` 66, kas ir cits klienta ieraksts. Labojums izlaiž tikai šo papildu komandu aurai 75966. Klients joprojām saņem sākotnējo auru ar tās animāciju aizstāšanu un slēpto ikonu.

Release kompilācija izdevās. Saites karte apstiprināja, ka `HandleAnimReplacementSet` nāk no jaunā `SpellAuraEffects.obj`. Apturētā servera kanoniskā `worldserver.exe` SHA-256 sakrīt ar uzbūvēto failu `2221F5EF2B4C2B8266A2CA8F0D2826AB05350BFBB12EC3180A871C45380002F5`. Pirms klienta pārbaudes saglabāts žurnālu un avāriju failu stāvoklis. Atsevišķs pārbaudes serveris netika palaists.

Spēlētājs palaida serveri un apstiprināja pozu pie Rangalaga. Ekrānattēlā Agrim stāv kājās uz drupu kāpnēm, un Sea Legs ikona nav redzama. Pēc palaišanas un klienta pārbaudes worldserver žurnālā nebija jaunu brīdinājumu vai kļūdu, `DBErrors.log` izmērs nemainījās un avārijas failu nebija. Pāreja pie lielāka augstuma virs grīdas un auras noņemšana, izejot no zonas, atsevišķi netika pārbaudītas. Ar pārbaudītu kanonisko kopiju dzēsti 177 888 666 baiti lieko būves failu. Vietējā atkopšanas kopija un dzēsto failu saraksts saglabāti `.codex/vashjir-sea-legs-animation-2026-12-18/`.
