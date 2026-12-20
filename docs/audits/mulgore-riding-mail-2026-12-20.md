# Learn to Ride in Mulgore 14087

Tauren tēls 20. līmenī saņem Kar Stormsinger vēstuli 229 ar brošūru 46884. Darba datos tas pats priekšmets uzsāk kvestu un ir vajadzīgs nodošanā. Iepriekš pieņemšana mēģināja ievietot somā vēl vienu brošūru un iznīcināja pašu vēstules pielikumu. Tādēļ ar pilnu somu kvestu nevarēja pieņemt pat tad, kad brošūra jau bija līdzi.

Pieņemšana tagad izmanto somā esošo Mulgore brošūru. Tā paliek pēc atmešanas un tiek noņemta pie Kar atlīdzības. Servera zonde pārbaudīja līmeņa maiņu, sākotnējo vēstuli, īsto Bloodhoof Village pastkasti, pielikuma saņemšanu, priekšmeta identitāti pēc pieņemšanas un atmešanas, atkārtotu pieņemšanu ar pilnu somu un atlīdzību. Pārējo rasu jāšanas vēstules un klienta pastkastes saskarne paliek atsevišķi pārbaudāmas. [Native zonde](../../tools/tests/NativeMulgoreRidingMail.cpp)

Kontroles zondē apstiprināta gan priekšmeta aizstāšana, gan pilnas somas atteikums. Labotā zonde un pārbaude pēc izvietošanas izgāja bez jauniem diagnostikas ierakstiem. Darba EXE SHA-256 ir `74050A3BCDAAD60F52B025E4FC64D110D432D925D07B859B2E12E8F8859B7041`. Pārbaudīti visi trīs pieņemšanas un priekšmeta ceļi saistītajā izpildfailā, darba servera starts un korekta izslēgšana ar kodu 0. [PE pārbaude](../../tools/tests/verify_mulgore_riding_mail_release.py)

Arhīvā `fixed/2026-12-20-mulgore-riding-mail` saglabātas 124 pārbaudītas datnes. Manifesta SHA-256 ir `CE5646F251FA112D9975EB7A427550CC79E08A8FE77A00BBD1D13E1229D6D20E`. Izņemtas deviņas pagaidu būves un vecākas atrites datnes ar 489 424 130 baitiem. Dzēšanas manifesta SHA-256 ir `A680598CAAD6C07BA0BFD8120ADF91679618B37DB880EE8BF580E70E5499BEDC`.
