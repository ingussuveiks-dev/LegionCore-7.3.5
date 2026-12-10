# Echoes of the Past (35023)

Dahaka 80866 pie Ancestral Grounds piedāvā un pieņem kvestu abām frakcijām. Darba datos agrāk bija viens `PrevQuestID=35231`, kas atbilst Horde *Spiritual Matters*. Alliance stāstā šo posmu pabeidz ar 35393. Migrācija saglabā nepieciešamo iepriekšējā kvesta atlīdzību, piesaistot katrai frakcijai savu versiju. [Kvesta mērķis un NPC](https://warcraft.wiki.gg/wiki/Echoes_of_the_Past) [Nagrand Alliance maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/) [Nagrand Horde maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

`80905` ir ieskaites ID. Darba datos tam piesaistītas četras novietotas pretinieku veidnes `80748`, `80749`, `88720` un `88721`. Saglabāta esošā ieskaites piesaiste, grupa un atlīdzības ceļš. Arī `35024` joprojām prasa atlīdzību gan par `35022`, gan par `35023`.

Izolētā servera zondē sākotnēji atkārtota Alliance piedāvājuma kļūda un pārbaudīts saglabātais Horde atlīdzības ceļš. Ar migrāciju pārbaudīts, ka Dahaka nepieņem otras frakcijas priekšnoteikumu. Pēc atbilstošā priekšnoteikuma abas frakcijas saņēma ieskaiti par astoņiem oriģinālajiem pretiniekiem un atlīdzību, ieskaitot spēlētāja, mājdzīvnieka un spēlētāja aizbildņa pēdējo sitienu. Atkārtots atlīdzības pieprasījums naudu neizmaksāja.

Pirmajai zondei trūka izolēti ielādētas pretinieku laupījuma tabulas. Zondes aizbildņa konstruktoram arī trūka spēlētāja kontroles statusa, ko parasti iestata `SetMinion`. Pēc zondes labojumiem gan salīdzinājums ar sākotnējiem datiem, gan migrētā zonde beidzās bez jauniem avāriju, `DBErrors.log` vai servera diagnostikas ierakstiem.

Kanoniskie `bnetserver.exe` un `worldserver.exe` sasniedza gatavību un korekti beidzās ar izejas kodu 0. Darba MySQL apstiprināja migrāciju `2026_12_10_19_echoes_of_the_past.sql` un visus četrus jaunos nosacījumus. Klientā vēl jāpārbauda Dahaka piedāvājuma marķieris un dialogs.
