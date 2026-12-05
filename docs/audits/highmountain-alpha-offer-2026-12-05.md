# A Timely Opportunity un An Ancient Secret

Mayla 99153 piedāvāja gan Legion alfa uzdevumu *A Timely Opportunity* 40312, gan izlaisto *An Ancient Secret* 39577. Alfa maršrutā Wrathion tēloja Ebonhorn. Izlaistajā stāstā šo maršrutu aizstāja Ebonhorn atmiņu aina. Darba datos alfa kvesta četri sākuma skripti izsauca novecojušo pabeigšanas komandu uzdevumam ar trim īstiem mērķiem. [Alfa pieraksts](https://warcraft.blizzplanet.com/blog/comments/a-timely-opportunity-highmountain) [Izlaistā kvestu virkne](https://www.wow-pro.com/highmountain-neutral/)

Migrācija 27 noņem Mayla alfa piedāvājumu un četras ar to saistītās sākuma komandas. Saglabāti 40312 mērķi un abi nodošanas ieraksti iepriekš saņemtiem kvestiem. Saglabāts 39578 → 39577 → 39579 maršruts. Privātajā kopijā pirmā migrācija mainīja attiecīgi 1, 4 un 1 rindu, atkārtota piemērošana mainīja 0 rindu.

`NativeHighmountainAncientSecretOffer.cpp` pirms labojuma atrada abus piedāvājumus pie īstās Mayla un četras komandas. Pēc labojuma abām frakcijām alfa uzdevuma pieņemšanas pakete tika noraidīta. *An Ancient Secret* pieņemšana izdevās pēc *Titanic Showdown* atlīdzības. Pēc trim attiecīgām ieskaitēm serveris pieņēma parasto atlīdzības paketi un atbloķēja *The Backdoor*. Testā ieskaites tika ievadītas parastajos servera progresa izsaukumos. Atmiņu ainas un to fiziskie ieskaites avoti jāpārbauda klientā.

Pirmais testa mēģinājums izlaida objektu datu ielādi, bet nākamais mēģināja iestatīt atlīdzību, kamēr tas pats kvesta ieraksts palika aktīvs. Atkārtotajos testos ielādētas objektu veidnes un izmantota parastā atlīdzības pakete. Pirms un pēc migrācijas testi ar šo ielādi pabeigti bez jaunām servera kļūdām vai avārijām.

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `8DE60A7C1B8510EF116BD1151B5CDA1FBEF5F916`. No darba datiem nolasīti saglabātie nodošanas ieraksti un dzīvais kvestu atzars. Pēc migrācijas darba kontrolstarts sasniedza gatavību un noslēdzās ar kodu 0. `DBErrors.log` nesaņēma jaunus ierakstus, avāriju mapē nebija jaunu ziņojumu, un serveris neizvadīja jaunus brīdinājumus vai kļūdas.
