# Yrgrim padošanās pirms Griselda iesaistes

Spēlētājs ziņoja, ka Yrgrim padevās pēc dažiem sitieniem arī bez `Divine Storm`. 104. līmenī 26972 bāzes vērtības un darba veidņu reizinātāji dod Yrgrim 2 849 565 dzīvības punktus, Innai 9 325 860 un Shae 3 497 196. Yrgrim agrākais padošanās ceļš ļāva izbeigt cīņu uzreiz pēc letāla vai zem 10% sliekšņa saņemta sitiena, arī pirms Griselda pirmā gājiena. Atkārtotajā klienta pārbaudē spēlētājs sita tikai Griseldu un ledus veidojumus. Kaujas žurnālā līdz pirmajam Ice Block Orik ierakstīti 923 658 un Cato 193 412 bojājuma punkti pret Yrgrim. [Iepriekšējie pavadoņu un ledus mērījumi](truthguard-yrgrim-video-2026-12-08.md)

Piektajā posmā Yrgrim saglabā nedaudz vairāk par 10% dzīvības, līdz viņa izsauktā Griselda izveido pirmo `Razor Ice` lauku. Ierobežojums izmanto ienākošo bojājumu pēc līmeņa mērogošanas un mērķa relatīvo dzīvību. Tas attiecas arī uz peta, pavadoņa un vienu letālu sitienu. Pēc pirmā ledus lauka darbojas sākotnējā padošanās un tās turpinājums. Ja Griselda šo mehāniku nepaspēj izpildīt, 35 sekunžu robeža ļauj cīņu pabeigt un dod diagnostiku. Ja Griselda vairs nav dzīva vai nav instancē, ierobežojums beidzas. Jauna mēģinājuma atiestatīšana atjauno ierobežojumu.

Šim aktīvās izspēles labojumam izmantoju koda un saites ievades pārbaudi. Atsevišķu automatizētu kaujas testu nepalaidu. Spēlētāja augsta bojājuma, faktiskā Razor Ice un fināla ieskaites secība vēl jāapstiprina ar klientu.

## 9. decembra pārbaude bez klienta

Lietotājs apstiprināja ievada balsis. Pārbaudes avots tagad kompilē pašreizējo `Unit::DealDamage` izvilkumu, kurā ir arī no Yrgrim neatkarīgais Reth’hedron apstrādes zars. Kontrolētie padošanās gadījumi pārbaudīja līmeņa mērogošanu, letālu triecienu pirms un pēc Griselda vārtiem, beigtu vai pazudušu Griseldu un vienu padošanos. Izpildfaila pārbaude atrada Yrgrim aizsardzību un visas desmit scenārija pabeigšanas, iziešanas, atgriešanās un saglabāšanas saites. Pārbaudītā kanoniskā SHA-256 ir `B1AC712B5FBF2EE9F2F5EF9840EC546911D7F63D2F4AAC0F9A7B12C03D98D00B`. Servera diagnostikā nebija jaunu ierakstu. Kompilators saglabāja esošo brīdinājumu par neizmantoto `dmgType` testa izvilkumā.

Griselda faktiskā iesaistīšanās, Razor Ice klienta attēlojums un fināla ieskaite ar jaunāko bojājumu labojumu paliek atvērti. Pārbaudē nebija pieslēgts spēles klients. [Fināla mērogojums un iepriekšējais kaujas fragments](truthguard-finale-damage-2026-12-08.md)
