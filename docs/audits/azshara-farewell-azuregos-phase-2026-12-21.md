# Azuregos fāze Bitter Reaches

Pie Ziemeļu raķešceļa termināļa serveris vienlaikus rādīja gaisā novietoto Azuregos `36676/388321` un zemes variantu `366760/146769857`. Abi bija reģistrēti kā *Farewell, Minnow* devēji. Vēsturiskie spēlētāju ziņojumi apraksta pāreju uz zemes variantu pēc *Fade to Black* nodošanas un ierašanās Bitter Reaches. [Vēsturiskie klienta novērojumi](https://www.wowhead.com/cata/quest=14392/farewell-minnow)

Saglabātas abas esošās koordinātas un Sorata nodošanas saites. Bitter Reaches `2497` servera fāze rāda gaisa variantu pirms `24467` atlīdzības un zemes variantu pēc tās. Pirms ieviešanas pārbaudīts, ka abi izmantotie servera fāzes biti kartes `1` izvietojumos, fāžu definīcijās un burvestību fāžu tabulā bija brīvi. Noklusējuma bits `1` ir abās spēlētāju fāzēs, lai tuvumā esošie kopīgie aktieri paliktu redzami. Kvestu piedāvā zemes variants. Gaisa varianta piedāvājuma saite tiek noņemta tikai tad, kad abi izvietojumi ir gaidītajās fāzēs un zemes variantam ir saglabāta piedāvājuma saite.

## Servera pārbaudes

Zondē `NativeAzsharaFarewellMinnow.cpp` sākotnēji abi izvietojumi dalīja vienu fāzi. Ar fāzes migrāciju vien sākotnējā stāvoklī bija pieejams gaisa variants un zemes varianta pieņemšanas pieprasījums tika noraidīts. Zonde sakāva abus *Fade to Black* pretiniekus un nodeva kvestu Kalec. Faktiskās atlīdzības aizkavētais fāzes atjauninājums pārslēdza Azuregos variantus. Otram tēlam tajā pašā vietā palika iepriekšējā fāze, un Kalec palika pieejams. Izbraucot uz Bilgewater Harbor, abi vietējie fāzes biti pazuda un Sorata palika pieejama. Kontrolpārbaudē un salabotajās zondēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju.

Darba serveris ielādēja `2026_12_21_99e_azshara_farewell_azuregos_phase.sql` ar statusu `RELEASED` un SHA-1 `3718ACC1717C208AB2061161F2F84E0D6F25F3C7`. Nolasīti abi precīzie izvietojumi un fāžu nosacījumi. Kopīgais kontrolstarts, atkārtotā zonde ar darba datiem un diagnostikas arhīvs dokumentēti piedāvājuma auditā. [Farewell, Minnow piedāvājuma audits](azshara-farewell-admission-2026-12-21.md)

## Spēles klients

Klientā vēl jāpārbauda abu Azuregos tēlu attēlojums un fāzes pārslēgšanās pēc Kalec atlīdzības. Servera zonde pārbauda abu novietojumu redzamību katram spēlētājam atsevišķi.
