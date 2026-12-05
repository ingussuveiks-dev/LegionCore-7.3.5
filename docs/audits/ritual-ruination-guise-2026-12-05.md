# Ritual Ruination maskējums

7.3.5 servera kartes pārbaude noteica, ka gan 43254 īstais nolaišanās punkts, gan altāris atrodas Wrynnfall 8553. Tur atjaunoti aktīva Warlock kvesta vārti burvestībai 218545. Esošais mērķa nosacījums nevarēja aizkavēt atkārtotu pašburšanu pēc altāra. Pievienots buršanas nosacījums, kas Wrynnfall prasa, lai *Portal Overload* mērķis 110606 vēl būtu atvērts. Dzimtais 219923 joprojām pats dod šo ieskaiti un noņem maskējumu.

Izolētā serverī cilvēkam un orkam pārbaudīta pārvērtība pēc ierašanās, noņemšana, izejot no apgabala, un atjaunošanās pirms altāra. Neveiksmīgais mēģinājums bez priekšmeta saglabā maskējumu un mērķi. Īstais altāra izsaukums noņem masku un saglabā atsevišķu bēgšanas mērķi. Aktīvā uzdevuma atmešana noņem efektu, un tikko pieņemts mēģinājums var to atjaunot. Kontrolē piedzīvota sākotnēji bloķētā maska un starpposma konfigurācijas iespēja to atkal saņemt pēc ieskaites. Pārbaudītais gala variants novērš abus gadījumus. Pārlaižot *An Eye for a Scepter* testu, cilvēkam un orkam joprojām darbojas maska Tol Barad.

Iepriekšējās migrācijas pārbaude aptvēra priekšmeta laupījumu un piecus skriptu piesaistes punktus, kā arī fāžu pārejas. Saglabātie rituāla testi pārbaudīja lidojuma kontrolieri, ierašanos, izbēgšanu, mājdzīvnieka atjaunošanu un personīgā aktiera atgūšanu. Klientā jāpārbauda tēla modelis, pārlidojuma prezentācija un visas secības izspēle. [Rituāla uzdevuma gaita](https://warcraft.wiki.gg/wiki/Ritual_Ruination)

Darba MySQL reģistrēja migrāciju 23 kā `RELEASED`. Pēc darba servera starta apstiprināti abi maskējuma apgabali un Wrynnfall pašburšanas nosacījumi.
