# Tiešā ierašanās Valormok

Sākotnējais `2f82fe438` labojums interpretēja aprakstīto *Airborne Again* maršrutu kā obligātu. Agrākie spēlētāju ziņojumi apraksta arī Valormok kvestu izpildi pēc ierašanās kājām, nesaņemot lidojuma kvestu. Noņemtas tieši trīs pievienotās prasības. Chawg un Andorel piedāvājumi tagad atkal darbojas abos ierašanās veidos. *Blacken the Skies* joprojām prasa *Push the Button!* un *Let Them Feast on Fear* faktiskās atlīdzības. [Agrākie Azshara kvestu komentāri](https://www.wowhead.com/ptr/achievement=4927/azshara-quests) · [Airborne Again maršruts](https://www.wowhead.com/quest=24497/airborne-again)

## Servera pārbaudes

- Kontrolpārbaudē ar stingro nosacījumu tiešā ierašanās bloķēja visus trīs piedāvājumus. Labotajā zondē ar darba pasaules datiem un atsevišķām testa tēlu shēmām viens tēls pieņēma Chawg un Andorel piedāvājumus bez *Airborne Again*. Otrs tēls izmantoja Gurlorn pieņemšanas un Chawg atlīdzības pieprasījumus. Pēc atmešanas un atkārtotas pieņemšanas abu tēlu ieskaite nāca no īstām Talrendis pretinieku nāvēm, ieskaitot mājdzīvnieka pēdējo sitienu un tuvumā esošo grupas biedru. Abi nodeva *Let Them Feast on Fear*, un tiešā ierašanās neizveidoja *Airborne Again* atlīdzību. Hackel joprojām gaidīja Chawg faktisko atlīdzību.
- Darba serveris ielādēja `2026_12_21_99c_azshara_valormok_direct_arrival.sql` ar statusu `RELEASED` un SHA-1 `F1237129F0244F7DBCD722DAD59F8786F74398CF`. Darba datos nolasīti saglabātie Hackel nosacījumi un abi `24433` kaujas mērķi. Kontrolpārbaude, labotā zonde un darba starts pabeidzās bez jaunām avārijām, kļūdām vai brīdinājumiem. Darba serveris un testa datubāzes izslēdzās ar kodu `0`.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-21-azshara-valormok-direct/` pārbaudīta 61 diagnostikas kopija. Manifesta SHA-256 ir `D5EE1745B47A807DA5F50B960C58EA004BF691C5EF6A5ABC64007A94C4E6690F`. Izdzēsti trīs pagaidu būvju faili ar kopā 66 306 931 baitu.

## Spēles klients

Spēles klientā vēl jāpārbauda piedāvājumu marķieri abos ierašanās veidos, kaujas skaitītāji un Hackel piedāvājums. Wings of Steel lidojuma atveide paliek atsevišķa pārbaude. [Wings of Steel pārbaude](wings-of-steel-2026-11-29.md)
