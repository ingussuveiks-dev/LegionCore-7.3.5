# Gunk in the Trunk 14209

Custer Clubnik 35088 piedāvā *Gunk in the Trunk* pēc *Survey the Lakeshore* 14202. Iesākto kvestu turpina Clubnik’s Dozer 35526 izvietojumā 260725. Klikšķis lieto sākotnējo 67689, kas ar 67687 izsauc Ectosplatter 35558. Paraugs *Ectosplatter Sample* 48780 jau bija ielikts līķa kvestu laupījumā. Papildu SmartAI nāves rinda iedeva paraugu tieši pēdējā sitiena veicējam, arī spēlētājam bez kvesta.

Migrācija noņem tiešo piešķiršanu un reģistrē vienu 48780 kā noņemamu kvesta priekšmetu. Saglabāta sākotnējā uzbrukuma burvestība, dozera klikšķa kvesta nosacījums, esošais 30 jardu ierobežojums atkārtotam izsaukumam un parastā kvestu laupījuma tabula.

## Servera pārbaudes

Kontrolpārbaudē spēlētājs bez kvesta nosita Ectosplatter un pa tiešo saņēma paraugu. Labotajā privātajā pārbaudē izsaukumu izraisīja tiesīga spēlētāja īstā klikšķa pakete. Spēlētājs bez kvesta nespēja izsaukt pretinieku un nesaņēma paraugu pēc pēdējā sitiena. Atkārtots klikšķis neizsauca otru dzīvu pretinieku. Testā paraugu varēja iegūt no līķa pēc spēlētāja, mājdzīvnieka vai īsta izsaukta aizbildņa pēdējā sitiena. Aizbildņa gadījumā paraugu savāca tiesīgs tuvumā esošs grupas biedrs ar brīvas sadales iestatījumu. Kvesta atmešana izņēma paraugu, atkārtota pieņemšana ļāva to iegūt vēlreiz, un Custer nodošanā paraugu patērēja.

Darba serveris ielādēja migrāciju ar statusu `RELEASED` un SHA-1 `8BE1379585C7666BBC43D5AB75695C4F1C791996`, sasniedza gatavību un pabeidza darbu ar kodu 0. Darba `worldserver.exe` SHA-256 ir `30970040867DCBC22EA6B0A89182F289C39E28E767D886A662A5C218FD20921D`. Zondē un darba palaišanā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Privātās pārbaudes tēlu ieraksti izņemti. Atjaunotā 1.–100. līmeņa kataloga 54 pārbaudes izgāja, un tas vairs neatzīmē 14209 parauga atmešanas apstrādi kā atvērtu.

94 diagnostikas datnes glabājas `build-extractors/bin/Release/fixed/2026-12-21-azshara-ectosplatter/`. Manifesta SHA-256 ir `F3ABE0390016E7D5DBBAA751D776F996E4B233BB1E4BD922F4263BAE72F58142`. Dzēstas trīs atjaunojamas testa būves datnes, kopā 66 525 657 baiti. Dzēsto failu manifesta SHA-256 ir `015E902B4031664CF395F1B946E425BEE96B3723C00EA719B3B7067886C2AAA6`.

## Klienta pārbaudes

Atvērta dozera klikšķa ikona, izsaukuma attēlojums, pilna kaujas norise, atkārtota izsaukuma gaidīšana un Custer atlīdzības logs.
