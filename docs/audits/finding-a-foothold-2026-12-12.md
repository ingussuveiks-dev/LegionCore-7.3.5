# Finding a Foothold 34582

Pēc kvesta pieņemšanas Velen 79206 izsauc 160856. Tā sāk Velen 79635 un pavadoņu gājienu uz Lunarfall. Trešajā ceļa punktā Velen piešķir 79697 un vecā darbība 15 izmanto `AreaExploredOrEventHappens`. Tā dod `Deprecated function` kļūdu un var atzīmēt kvestu pabeigtu bez atsevišķas 79697 pārbaudes. WoD kvesta apraksts prasa pavadīt Velen līdz Lunarfall Ruins. [Kvesta mērķis un maršruts](https://warcraft.wiki.gg/wiki/Finding_a_Foothold)

Trešajā ceļa punktā pēc sākotnējās 79697 ieskaites tagad seko 26972 burvestība 178783. Tās 16. efekts paredz 34582 pabeigšanu, tādēļ kvesta izpētes un notikuma karogs joprojām ir vajadzīgs. Burvestība pabeidz aktīvo kvestu tikai pašam spēlētājam Draenor kartē pēc reālas 79697 ieskaites. Saglabāta Velen un pavadoņu izsaukšana, ceļš un atlīdzības saņēmējs.

Izolētā zonde atveidoja vecās darbības kļūdu. Atsevišķā pretpārbaudē bez karoga ielādētājs to atjaunoja, jo atrada 178783. Ar labojumu priekšlaicīga 178783 lietošana atstāja kvestu aktīvu un 79697 pie 0. Pēc faktiskā Velen ceļa punkta un 178783 apstrādes serveris pabeidza kvestu. Maraad izsniedza atlīdzību vienu reizi. Klienta gājiens, pavadoņu pozīcijas un balsis paliek pārbaudāmas spēlē.

Kanoniskajā gala saitē pārbaudīts pārbūvētais `SpellEffects.obj`. Uzstādītās būves SHA-256 ir `353B12678CFBD36B6FCCE6A5FD6F4CE7D0CF402C479EABD59234B5F1506FAE9D`. Abi darba serveri ar migrāciju sasniedza gatavību un izslēdzās ar kodu 0. Nebija jaunu vai mainītu avāriju, jaunu `DBErrors` ierakstu vai neizskaidrotu servera brīdinājumu. `Test-FindingAFootholdData.ps1` apstiprināja 79697 un 178783 secību, kā arī izpētes un notikuma karogu darba datos.
