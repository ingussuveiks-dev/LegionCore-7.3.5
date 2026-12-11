# Shadowmoon Valley kvestu atlīdzības

## The Southern Wilds 35444

Ar īsto pieņemšanas pieprasījumu izolēts Alliance tēls saņēma kvestu no Farmer Gehaar 82256/314800 pēc 90. līmeņa sasniegšanas. Prelate Reenu 76200/312116 izsniedza naudas atlīdzību vienreiz. Pirms nodošanas *Crippled Caravan* 33786 pie Reenu nevarēja pieņemt. Pēc atlīdzības ar to pašu pieņemšanas paketi kvestu izdevās saņemt. Darba MySQL 2026-12-06-04 migrācijas SHA-1 ir `B5488DFB3ADC3E9300036A2D3549EFB8792CBBAE`. [Vēsturiskais kvesta maršruts](https://wowpedia.fandom.com/wiki/The_Southern_Wilds)

## Ancestor’s Memory 33082

Rulkan 75884/309860 piedāvāja kvestu pēc *Chasing Shadows* 33586 atlīdzības. Kvesta mērķa 76224 avots ir Ancestor’s Totem 225918/118731. Testa tēls atvēra oriģinālo slēdzeni 93 ar 6477. Totems izpildīja 153947. Serveris publicēja ainu 424/685 un reģistrēja vienu 76224 ieskaiti. Tēls nodeva kvestu Rulkan 75884/356729 fāzē 4988 un saņēma naudas atlīdzību vienreiz. Klienta ainas attēls un audio paliek jāpārbauda. [Sākotnējais kvestu maršruts](https://www.wowhead.com/ptr-2/quest=33082/ancestors-memory)

## Pārbaudes

`NativeDraenorLevelingCombat.cpp` režīms `LEGION_DRAENOR_RESUMED_STORY_ROUTES` iziet abus ceļus ar īstajiem aktieriem un servera pakešu apstrādi. Pārbaudīti darba pasaules dati ar privātiem testa tēliem un privātā pasaules kopija ar piemēroto 35444 migrāciju. Pirmais izolētais mēģinājums pārtrūka, jo testa SQL lasītājs sadalīja komentāru pie semikola. Kad komentārus pirms sadalīšanas izlaida, abi ceļi pabeidzās bez jauniem brīdinājumiem, kļūdām vai avāriju ziņojumiem. Spēles kods un darba kvestu dati šiem diviem ceļiem netika mainīti.
