# Veil Akraz un Blades in the Dark

*Behind the Veil* 34830 izsniedz Major Elixir of Shadows 112099. Eliksīra burvestība 162565 piešķir 80507 ieskaiti, un saistītā 162563 rāda ēnu valstības efektu. Sākotnējā pārbaudē atlīdzību varēja saņemt pie Zellek, bet maska palika 1. Malrok 80509/343461 un Zellek ēnu versija 343495 jau bija izvietoti ar masku 2. *Back from Beyond* 34942 sākas pie Zellek ēnu valstībā. [Vēsturiskais Spires of Arak maršruts](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/), [34942 kvesta apraksts](https://www.youtube.com/watch?v=sq8ayYTEIjw)

Migrācija `2026_12_11_11_veil_akraz_shadow_realm.sql` atļauj dzert eliksīru pie Zellek būdas ar aktīvu 34830. Būdā 7400 un Veil Akraz 7127 izmanto esošo aktieru masku 2, kad 34830 ir izpildīts vai nodots un 34942 vēl nav sākts. Atkārtoti ienākot šajās zonās, serveris atjauno esošo ekrāna auru.

Alliance un Horde servera pārbaudē burvestība ārpus būdas neieskaitījās. Īstā eliksīra lietošanas pieprasījums pie būdas deva vienu ieskaiti un uzlika auru. Zellek ēnu versija izsniedza 34830 atlīdzību. Iziet ārā un atgriezties varēja ar atbilstošu maskas un auras maiņu. Malrok nāve ieskaitījās, Zellek izsniedza 34882 atlīdzību vienreiz, un 34942 pieņemšana atjaunoja parasto valstību. Klientā vēl jāpārbauda ekrāna efekts, aktieru redzamība un pāriešana starp zonām bez pārbaudes vides pozīciju maiņas.

Pirmajā pārbaudē pagaidu `spell_area` izveide atgrieza MySQL 1066. Divas rindas nonāca darba tabulā. Abas precīzās rindas tika izņemtas un sākotnējais stāvoklis pārbaudīts pret audita readback. Atkārtotā pārbaude pirms migrācijas izpildes apstiprināja, ka visas trīs mērķa tabulas patiešām ir pagaidu tabulas. Abām frakcijām tā beidzās bez jauniem servera brīdinājumiem, kļūdām vai avārijām.

Pēc migrācijas abi darba serveri sasniedza gatavību un aizvērās ar kodu 0. Darba datubāzē pārbaudītas abas auras rindas, maska 2 un visas 12 fāzes nosacījumu rindas.
