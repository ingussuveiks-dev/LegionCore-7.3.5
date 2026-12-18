# Crystals of Power 24720

Darba MySQL nolasījums apstiprināja J.D. Collie 9117 sākuma un nodošanas saites, četrus oriģinālos mērķus un visus četrus laupījuma ierakstus. Un’Goro ir 46 zilās, 54 zaļās, 48 sarkanās un 46 dzeltenās atradnes. Sākotnējā eksporta meklēšana izlaida abas saites rindu beigu formāta dēļ. Tiešais MySQL nolasījums un testa ielādēšana apstiprināja abas saites. [Izlaistā kvesta četru krāsu mērķis](https://warcraft.wiki.gg/wiki/Crystals_of_Power)

`NativeUnGoroPowerCrystals.cpp` pārbaudīja pieņemšanu no sākotnējās J.D. Collie, savākšanu no 26972 slēdzenes 43 atradnēm un atlīdzības izvēli. Līdz pēdējai krāsai kvests palika aktīvs. Nodošana patērēja tieši septiņus kristālus no katras krāsas, pat ja pēdējā atradnē bija vairāk. Spēlētājs testa laikā tika pārvietots starp atradnēm. Spēles klients netika izmantots.

Agrīnā zondes mēģinājumā kļūdainā sākotnējā hipotēze lika testa izlasē izslēgt abas oriģinālās saites. Tas radīja divus tukšu sasaistes tabulu ierakstus, kurus precizētajā zondē vairs neatkārtoja. Savākšanā lietota burvestība pēc tās 26972 slēdzenes atslēgas. Noslēdzošā pārbaude un izolētās MariaDB izslēgšana beidzās ar kodu 0 bez jaunām avārijām, brīdinājumiem vai `DBErrors.log` ierakstiem. Darba dati un izpildfails palika lietošanā ar esošo maršrutu. [Vietējā arhīva manifests un pagaidu būvju tīrīšana](ungoro-larkorwi-bait-2026-12-18.md)
