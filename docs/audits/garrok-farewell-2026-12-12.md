# The Debt We Share — Gar’rok atvadu ieskaite

Kvestā 34941 Gar’rok sarunas 16492 izvēle iedarbina 162645, kas izsauc personīgo 80547 un ieskaita iepriekšējo 80540 mērķi. Esošā 8054700 darbību virkne izspēlē atvadas, bet tajā trūka darbības 80658 mērķim. 7.3.5 spell efekts 162990 pieder šai ieskaitei. 80658 ir izvēles mērķis, tādēļ 34941 jau ir pabeigts pēc 80540. Parastā nāves ieskaites apstrāde tādā stāvoklī izvēles mērķi neieraksta.

## Pierādījumi un labojums

Pārbaudītajos WoD izspēles kadros ap 0:07 sākas atvadas, 0:13 pie otrās Gar’rok replikas redzama ieskaite, 0:28–1:07 turpinās Dahakas un Gar’rok aina, un ap 1:26 redzams Kalandrios nodošanas marķieris. Pārbaudīti kadri visā attiecīgajā secībā. [Izspēles ieraksts](https://www.youtube.com/watch?v=O8yP2-nfE2c) · [Kvesta apraksts](https://www.wowhead.com/quest%3D34941/the-debt-we-share)

8054700 virknei pie otrās replikas pievienota viena darbība. Personīgais Gar’rok izmanto 162990 tikai savam sākotnējam spēlētājam, kam ir tas pats pieņemtais mēģinājums, 80540 ieskaite un klātbūtne ainā. Serveris publicē dabīgo 80658 izvēles mērķi, kas joprojām izmanto sākotnējos karodziņus. Esošās ainas turpinājums un sākotnējā atlīdzības prasība saglabā savu darbību.

## Pārbaudes

- Ar sākotnējiem datiem abām frakcijām darbojas saruna un aina, bet 80658 paliek 0. Kandidāts, kas izsauca vienīgi 162990, atsevišķā zondē apstiprināja, ka burvestība tiek izpildīta un izvēles mērķis pabeigtajā žurnālā joprojām paliek 0.
- Ar gala labojumu Alliance un Horde zondē pieņēma kvestu pie Gar’rok, izvēlējās īsto atbildi, saņēma 80540 un pēc otrās replikas tieši vienu 80658. Ainas turpinājums nepārrakstīja ieskaiti. Abas frakcijas saņēma parasto atlīdzību pie Kalandrios.
- Atsevišķi pārbaudīta atmešana un atkārtota pieņemšana. Vecā personīgā aktiera signāls neieskaitīja jaunā mēģinājuma mērķi. Jaunais aktieris to ieskaitīja abām frakcijām.
- Klientā vēl jāpārbauda atvadu vizuālā norise, balsis un mērķa paziņojuma precīzais brīdis.
- Pēc SQL ielādes atkārtota parastā kvestu ieskaite un atlīdzība abām frakcijām ar kanoniskajiem datiem. Kanoniskie `worldserver` un `bnetserver` sasniedza gatavību un pabeidza korektu izslēgšanu ar kodu 0. Pārbaudēs nebija jaunu vai mainītu avāriju, jaunu `DBErrors` ierakstu vai neizskaidrotu servera brīdinājumu. Izvietotā `worldserver.exe` SHA-256 ir `FF4C3B3B459AA6579E64D2D4A3665A6756520076DBB0E1B5B0D2AFE56B862089`.
