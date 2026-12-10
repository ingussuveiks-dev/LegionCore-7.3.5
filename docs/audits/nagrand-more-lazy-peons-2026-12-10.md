# More Lazy Peons Nagrand

*More Lazy Peons* 34808 izmanto Lazy Peon 79906 un esošo mijiedarbības burvestību 164552. Sākotnējā SmartAI ieskaitīja tuvākajam spēlētājam piecos jardos, bet atsevišķa darbība paslēpa strādnieku pēc jebkura klikšķa. Kontrolpārbaudē ar sākotnējiem datiem Horde apmeklētājs bez kvesta paslēpa strādnieku. Citā izvietojumā ieskaiti pēc dalībnieka klikšķa saņēma tuvāk stāvošs, ar viņu nesaistīts dalībnieks.

`2026_12_10_23_more_lazy_peons.sql` sasaista paslēpšanu ar vienu ieskaiti klikšķa veicējam. Ieskaiti var saņemt dzīvs, tuvu esošs spēlētājs ar aktīvu nepabeigtu kvestu. Saglabāta burvestības rinda, visi 13 izvietojumi, paslēpšanas aizkave un sākotnējā atjaunošanās mehānika.

Ar labojumu izolētajā servera zondē apmeklētāja klikšķis atstāja strādnieku pieejamu. Kad otrs spēlētājs stāvēja tuvāk, ieskaiti saņēma klikšķa veicējs. Otrs klikšķis uz tā paša strādnieka neko nepieskaitīja, un pēc derīgās ieskaites strādnieks paslēpās. Pēc *The Might of the Warsong* 34795 pārbaudīts Thrall piedāvājums, astoņi klikšķi uz dažādiem sākotnēji izvietotiem strādniekiem un viena izvēlētā atlīdzība pie Foreman Thazz’ril.

Darba MySQL migrācija nolasīta kā `RELEASED` ar abām saistītajām darbībām un četriem nosacījumiem. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, datubāzes kļūdām vai servera brīdinājumiem.

Spēles klientā vēl jāapstiprina klikšķa rādītājs, vizuālā reakcija un strādnieku atjaunošanās laiks.
