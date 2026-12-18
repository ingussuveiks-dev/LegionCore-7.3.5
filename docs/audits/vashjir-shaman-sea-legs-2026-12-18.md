# Sea Legs Vashj’ir artefakta meklēšanai

Spēlētājs pēc 43644 pārcelšanas peldēja ar parasto ātrumu. Erunaka paredzētā saruna šajā kvestā pirmreizējam ceļotājam sola pagaidu Sea Legs. Legion 26972 burvestība 73701 nodrošina ūdens elpošanu, 60% pārvietošanās bonusu uz grīdas un saistīto 75966 peldēšanas bonusu. Darba `spell_area` tabulā šai aurai nebija rindu. [Erunaka norāde](https://warcraft.wiki.gg/wiki/To_the_Deeps) · [Sea Legs darbība](https://warcraft.wiki.gg/wiki/Sea_Legs)

Zona `Shimmering Expanse` 5144 un `Abyssal Depths` 5145 piemēro 73701 šamanim ar aktīvu vai nodotu 43644 līdz 40341 atlīdzībai. Zonas pārbaude attiecas arī uz spēlētāju, kas jau bija ieradies zem ūdens pirms labojuma. Tās pašas auras sākotnējiem 24432 un 25929 Sea Legs kvestiem paredzēti trīs Vashj’ir reģioni, ieskaitot Kelp’thar Forest 4815. Piemērošana un noņemšana izmanto servera esošos zonas un kvesta statusa noteikumus.

Worldserver bija apturēts, un darba datubāzē apstiprinātas visas astoņas rindas. Atkārtotā izpildē ievietotas nulle rindas. Dati tiks nolasīti nākamajā parastajā palaišanas reizē. Šajā būvē `LoadSpellAreas` pārlādes laikā saglabā vecās apgabala saites. Peldēšanas ātrums, elpošana un efekta noņemšana pie zonas maiņas vēl jāpārbauda klientā.
