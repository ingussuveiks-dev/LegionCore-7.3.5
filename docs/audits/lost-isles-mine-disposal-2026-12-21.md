# Lost Isles — Mine Disposal, the Goblin Way (25058)

Sākotnējais kvests prasa ar Satchel of Grenades 52280 uzspridzināt desmit Land Mine objektus 202472. Serveris piešķīra ieskaiti gan pēc granātas trāpījuma, gan pēc tieša klikšķa uz mīnas.

Labojums atļauj mīnas iedarbināšanu no sākotnējā granātas trāpījuma 73425. Trāpījumam jābūt no spēlētāja somā esošā kvesta priekšmeta, kamēr kvests ir aktīvs un mīna ir gatava un atrodas tajā pašā fāzē. Derīgs trāpījums izmanto esošo objekta lietošanu, saistīto slazdu 202463 un parasto kvesta ieskaiti.

## Servera pārbaudes

- Pirms labojuma tiešs klikšķis piešķīra vienu ieskaiti. Ar kvesta priekšmetu izmesta granāta citai mīnai piešķīra vēl vienu.
- Pēc labojuma klikšķis nepiešķīra ieskaiti. Granāta iedarbināja mīnu un deva vienu ieskaiti. Atkārtots trāpījums vēl aktīvai mīnai skaitītāju nepalielināja.
- Pārbaude palaida granātu un atmeta kvestu, kamēr granāta vēl bija lidojumā. Pēc atkārtotas pieņemšanas vecais metiens nemainīja mīnas stāvokli un nepiešķīra ieskaiti.
- Desmit sākotnējos izvietojumos granātas deva desmit ieskaites. Sassy Hardwrench 38387/242457 pieņēma kvesta nodošanu.
- Izpildfaila pārbaude apstiprināja sasaistīto mīnu skriptu. World datubāzē pārbaudīta migrācija un visi 60 sākotnējie mīnu izvietojumi. Visas 53 kataloga pārbaudes izgāja. Kanoniskais serveris startēja un korekti izslēdzās bez jaunām avārijām, kļūdām vai brīdinājumiem.
- Mapē build-extractors/bin/Release/fixed/2026-12-21-lost-isles-lookout saglabāts SHA-256 pārbaudīts 299 diagnostikas failu arhīvs. Noņemti deviņi pagaidu būvju un vecākās atkāpšanās kopijas faili, atbrīvojot 491 837 227 baitus.

## Pāreja uz The Pride of Kezan

- Thrall 38935/242408 pieņēma desmit sākotnējo Alliance Paratrooper 39069 nāves. Mērķim 39042 katra deva vienu ieskaiti, tostarp nāve pēc spēlētāja peta pēdējā sitiena.
- Sassy piedāvāja The Pride of Kezan (25066) pēc Mine Disposal un Repel the Paratroopers faktiskās nodošanas un sagatavota The Heads of the SI:7 atlīdzības ieraksta. Izvēlne 11146 iesēdināja spēlētāju Pride of Kezan 39074.
- Pārbaude serverī novietoja lidaparātu šaušanas attālumā no desmit sākotnējiem Gnomeregan Stealth Fighter 39039 izvietojumiem. Wild Weasel Rockets 73477 lika katram mērķim iet bojā un piešķīra vienu ieskaiti. Sassy pieņēma kvesta nodošanu un piedāvāja The Warchief Wants You (25098).

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda granātas mērķēšanas aplis, trāpījuma animācija, mīnas atjaunošanās un kvesta nodošana. Pride of Kezan lidojuma vadība, Machine Gun 73456 un atgriešanās pie Sassy ir atsevišķas pārbaudes. Izpletņlēcēju mērķa servera pārbaudē izmantots parastais nāves ceļš sākotnējos izvietojumos, tāpēc izpletņu animācija paliek atvērta.
