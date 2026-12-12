# Back to Bladespire Citadel 33473

Wor’gol Windrider Pul 76782 (`346578`) ar 16276/1 izsauc 150340. 26972 datos tās pirmais efekts prasa 4038 lidojumu no 1386 uz 1387 un otrais dod personisko 24378 ieskaiti. Servera zondē ar nulles atlikumu brauciens par 11000 vara monētām tika noraidīts, bet vecais otrais efekts tik un tā pabeidza mērķi. [Kvesta maršruts](https://warcraft.wiki.gg/wiki/Quest:Back_to_Bladespire_Citadel)

Personiskā ieskaite pārcelta uz taksometra izsaukumu pēc parastajām maršruta un braukšanas maksas pārbaudēm. Ieskaiti saņem paša aktīvā 33473 dalībnieks pie Pul Draenor kartē, izmantojot tieši 150340 un 4038. Parastā maksa un lidojums saglabā savu uzvedību. Ieskaites vieta ir pirms abām vietējās taksometra konfigurācijas izbraukšanas izvēlēm.

Sākotnējā zonde atkārtoja noraidīto lidojumu ar ieskaiti. Pārbaudītajā būvē tas pats Pul dialogs ar nulles atlikumu atstāja 24378 pie 0. Atkārtots dialogs ar precīzu braukšanas maksu palaida 4038, atskaitīja 11000, piešķīra 24378 vienu reizi, sasniedza klienta ceļa beigu punktu un palaida spēlētāju no lidojuma. Durotan izsniedza atlīdzību vienu reizi. `Test-PulBladespireFlight.ps1` pārbaudīja strādājošās datubāzes iestatījumus un klienta 26972 burvestības efektus. Klienta kamera un lidojuma attēlojums paliek pārbaudāms spēlē.

Gala saitē atlasīti pārbūvētie `Player.obj` un `SpellEffects.obj`. Pārbaudīta ieskaites funkcija kanoniskā izpildfaila kartē un SHA-256 `06FEEAB89C9FBAB63BC458B862B60919EF613E9B5B211E5E7C129E3683E45B2F`. Kanoniskie `worldserver` un `bnetserver` sasniedza gatavību un izslēdzās ar kodu 0. Nebija jaunu vai mainītu avāriju, jaunu `DBErrors` ierakstu vai neizskaidrotu servera brīdinājumu.
