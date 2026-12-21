# Lost Isles — Let’s Ride (25100)

Pirms labojuma atteikšanās no Let’s Ride brauciena laikā noņēma kvestu no žurnāla, bet spēlētājs palika Bastia sēdvietā. Skripts beidza braucienu tikai 48. maršruta punktā.

Labojums piesaista Tranquil Coast izsaukto Bastia 39152 konkrētajam spēlētāja kvesta mēģinājumam. Pēc atteikšanās vai priekšlaicīgas izkāpšanas skripts aizvāc aktieri un atgriež dzīvu spēlētāju brauciena sākuma vietā. No turienes kvestu var pieņemt no jauna pie Kilag. Parastā braucienā joprojām darbojas sākotnējie 48 maršruta punkti un transportlīdzekļa izsēdināšana galapunktā.

## Servera pārbaudes

- Pirmslabojuma pārbaudē atteikšanās aptuveni 61 jardu no Kilag atstāja spēlētāju sēdvietā. Pēc labojuma tā pati darbība aizvāca izsaukto Bastia, atdeva vadību spēlētājam un atgrieza viņu pie Kilag.
- Pēc atkārtotas pieņemšanas parastais kvesta sākums izsauca citu Bastia. Pārbaude brauciena laikā izsēdināja spēlētāju pa parasto servera ceļu, un brauciens beidzās pie starta ar kvestu žurnālā.
- Pārbaude pieņēma The Warchief Wants You pie Sassy, nodeva to Thrall un nodeva Borrow Bastia pie Kilag. Sākotnējais Let’s Ride izsaukums 73532 iesēdināja spēlētāju, un Bastia dabiski izsēdināja viņu 48. punktā. Slinky pieņēma nodošanu un atvēra The Gallywix Labor Mine. Assistant Greely pieņēma šo ceļojuma kvestu un piedāvāja 25110.
- Atkārtoti pārbaudīts agrākais To the Cliffs (14240) brauciens. Bastia 36585 izsēdināja spēlētāju pie Scout Brax savā 20. punktā, un Brax pieņēma kvesta nodošanu.
- Pirmā agrākā maršruta pārbaude izmantoja veco fāzes masku privātajā datubāzē. Pēc maskas salāgošanas ar uzstādītajiem datiem agrākais brauciens izgāja gan ar pirmslabojuma, gan ar laboto būvi.
- Pārbaudījām sasaistīto Bastia skriptu kanoniskajā izpildfailā un izpildījām 53 kataloga pārbaudes. Kanoniskais serveris startēja un korekti izslēdzās bez jaunām avārijām, kļūdām vai brīdinājumiem.
- Mapē build-extractors/bin/Release/fixed/2026-12-21-lost-isles-bastia saglabāts SHA-256 pārbaudīts 208 diagnostikas failu arhīvs. Noņemti deviņi pagaidu būvju un vecākās atkāpšanās kopijas faili, atbrīvojot 492 004 417 baitus.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda kameras un vadības pārslēgšanās, atteikšanās un izkāpšana brauciena laikā, atkārtota pieslēgšanās un gājiens no galapunkta līdz Slinky. Servera pārbaude reģistrēja dabiski sasniegtu galapunktu un pēc tam novietoja pārbaudes spēlētāju pie sarunas tēla, lai pārbaudītu nodošanu.
