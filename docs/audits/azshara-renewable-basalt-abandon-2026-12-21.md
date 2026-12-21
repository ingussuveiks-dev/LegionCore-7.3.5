# Renewable Resource (14250)

Pēc kvesta atmešanas serveris izņēma Arcane Charge komplektu `49038` un aizvāca spēlētāja bazalta objektus. Jau savāktais Animate Basalt `49036` palika somā. Migrācija reģistrē piecus bazalta gabalus kvesta laupījuma laukos, lai parastā atmešanas apstrāde izņemtu arī savākto bazaltu. Atkārtoti pieņemot kvestu, jāsaņem jauns komplekts un atkal jāsavāc pieci gabali.

## Servera pārbaudes

- Paplašinātā `BalboaBasaltNative.cpp` zonde atkārtoti izmantoja esošo lādiņu, Balboa maršruta punktu, abus neatkarīgos spēlētāju mēģinājumus un īstās laupījuma paketes. Esošie pārbaudes nosacījumi attiecas uz pieciem privātiem gabaliem no katra lādiņa, sadursmes un laupīšanas atteikumu citam spēlētājam, un parasto nodošanu pie `35755/99375`. [Sākotnējais Balboa audits](balboa-basalt-2026-11-22.md)
- Ar sākotnējiem darba datiem otrais spēlētājs pēc viena gabala paņemšanas un kvesta atmešanas to paturēja. Pēc migrācijas divkāršas izpildes pagaidu tabulā gabala vairs nebija. Atkārtota pieņemšana izsniedza vienu jaunu komplektu, un mērķis palika nepabeigts ar nulli gabalu. Pirmais spēlētājs saglabāja savus piecus īstos gabalus, nodeva kvestu un atdeva gan gabalus, gan komplektu.
- Pirmajā atkārtojumā privātā pasaules datu momentkopija atdeva piecus gabalus no diviem lādiņiem. Abās turpmākajās zondēs pasaules un hotfix dati tika nolasīti no darba datubāzes, izmantojot pagaidu tabulas un atsevišķu testa tēlu shēmu. Abās zondēs abi lādiņi deva piecus gabalus katram, procesi beidza darbu ar kodu `0`, un testa tēlu atlikumu nebija. Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu.
- Darba serveris ielādēja migrāciju `2026_12_21_96` ar statusu `RELEASED` un SHA-1 `B0C6EAB273B4BD808FE90FFDDFDE49C679FCD54A`. Serveris sasniedza gatavību un pabeidza darbu ar kodu `0` bez jaunas kļūdu diagnostikas. Darba binārā datne pirms un pēc datu migrācijas bija identiska.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda Balboa noietais maršruts, lādiņa un sprādziena attēlojums, privāto gabalu redzamība diviem klientiem un faktiskā atkārtotā pieņemšana.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-basalt/` glabā 76 pārbaudītus failus. Manifesta SHA-256 ir `E43D972A3A0A2552F875A55832B2E1DEFF618735BC1CC8A66D3C53516D67B8FF`. Izdzēsti trīs zondes būves faili, kas aizņēma 65 675 965 baitus. Dzēsto failu kontrolsummas glabājas līdzās manifestam.
