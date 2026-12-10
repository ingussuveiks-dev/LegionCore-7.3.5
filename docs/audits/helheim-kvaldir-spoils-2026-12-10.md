# Raze Hel 38343

## Kvaldir Spoils

Astoņi Kvaldir Spoils 244565 izvietoti Helheim kartē 1463, apgabalā 7588. Darba veidnes karodziņos sākotnēji bija ieslēgts `IN_USE`, tāpēc kodols noraidīja pat spēlētāju ar aktīvu kvestu. Migrācija `2026_12_10_02` noņem šo vienu bitu. Veidnes slēdzene 1691, 192433 burvestība un izvietojumi saglabāti. Native 26972 otrais efekts dod 91926 grupas ieskaiti, kas *Raze Hel* dod divus punktus. Serveris pārbauda attālumu, fāzi, objekta stāvokli un spēlētājam vēl vajadzīgo 91926 mērķi. Tas pieņem arī 41925 *Razing Hel*, kur šai ieskaitei ir savs svars. [Raze Hel izvēles mērķis](https://warcraft.wiki.gg/wiki/Raze_Hel)

## Pārbaudes līdz atlīdzībai

Pirmslabojuma zonde abām frakcijām atkārtoja atteikumu ar vajadzīgo aktīvo kvestu. Pārbaudīti *The Final Judgment* 38818 un *An Unworthy Task* 39837 priekšnoteikumi, atteikums bez bonusa uzdevuma un attālinātas paketes atteikums. Labotais ceļš izmantoja sākotnējo *Open* 3365 un reālās objekta lietošanas paketes. Astoņi kastes izvietojumi un 42 īsti pretinieki abām frakcijām deva tieši vienu 200 Order Resources atlīdzību. Horde izmantoja mājdzīvnieka nāvējošo sitienu. Pārbaudīta arī atsevišķa 41925 ieskaite ar tikai šo kvestu žurnālā. Tā rotācija un atlīdzība pagaidām nav pārbaudīta. [Servera zonde](../../tools/tests/NativeLegionBonusObjectiveResources.cpp)

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `A10ED56B93785470C7C24601918C7D1001E86583`. Pārlinkotais `worldserver.exe` ar SHA-256 `7222DF1F0F664BA18212B4173034BE0056C20D4ED0FF2A4D73A44BC5F0726DD5` un darba `bnetserver.exe` sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem.

Klientā jāapstiprina objektu mirdzums, iznīcināšanas efekts un atjaunošanās. Četriem esošajiem *Unworthy Soul* 91818 izvietojumiem vajadzīga pierādāma saite ar katru atbilstošo būri vai siekstu, atbrīvošanas darbību un ieskaiti. Atsevišķais Colborn būris 241778 atsaucas uz 39837. 192433 sasaistīts ar Kvaldir Spoils. [Vēsturiskais gūstekņu maršruts](https://www.wow-pro.com/stormheim-horde/)

Vēlāk atrasta un pārbaudīta sākotnējā *Free Soul* mijiedarbība trim parastajiem gūstekņiem. Būru un siekstu pilnais maršruts joprojām ir atvērts. [Free Soul audits](helheim-free-soul-2026-12-10.md)
