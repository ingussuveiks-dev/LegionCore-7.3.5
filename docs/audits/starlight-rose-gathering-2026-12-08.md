# Starlight Rose Sample 40034 un Starlight Rose Study 40035

Starlight Rose mezgli 244778 izmanto Treasure 62237. Šī laupījuma atslēga bija tukša. Zem objekta numura bija astoņas sākotnējās rindas. Migrācija atjauno tās zem 62237 ar sākotnējām izkrišanas iespējām un daudzumiem. Rindās ir gan augi un kvesta paraugi, gan Ancient Mana 1155.

Izolētais serveris ar sākotnējiem datiem atrada tukšu 62237 un astoņus ierakstus zem objekta numura. Divkārša migrācija atkārtoti deva astoņus ierakstus. Pēc tās Alliance un Horde testa tēli izmantoja Herbalism uz oriģinālajiem Suramar augiem. Parauga saņemšana sāka 40034, Kuhuine pieņēma paraugu un piedāvāja 40035. Katrs no 15 atsevišķiem ievāktajiem augiem deva vienu oriģinālo 98202 ieskaiti, pēc kuras Kuhuine iemācīja attiecīgo Herbalism pakāpi. Testā izmantots izkrišanas reizinātājs, lai pārbaudītu pašu laupījuma un kvesta ceļu. Vēlākie Starlight Rose uzdevumi un klienta izspēle ar parastajām iespējām paliek jāpārbauda.

Pirmā izolētā pārbaude palaida nosacījumu ielādētāju ar apzināti tukšu testa tabulu. Otrajā pārbaudē testa objektīva skaitītājam bija padots mērķa rindas ID. Pēc testa labojumiem pareizā sākotnējā un salabotā pārbaude neziņoja par jaunām avārijām, `DBErrors.log` ierakstiem, kļūdām vai brīdinājumiem. Izolētajā datubāzē noņemti četri testa atlīdzību ieraksti, un 62237 atjaunots sākotnējā tukšajā stāvoklī. Privātais MariaDB process noslēdzās ar kodu 0.

Pēc spēlētāja nākamās darba servera palaišanas apstiprināju migrācijas statusu `RELEASED` un SHA-1 `58BF2AFB8C2E9AF3CDF0267D2A341FE3C0FA4468`. Dzīvajos datos ir astoņi ieraksti gan zem 62237, gan zem 244778. Darba `worldserver` sasniedza gatavību plkst. 16.35.42, un `Crashes` direktorijā nebija jaunu failu.
