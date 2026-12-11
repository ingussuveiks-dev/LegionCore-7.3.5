# They Who Held Fast frakcijas pieejamība

Frostfire Ridge kvesta 32990 uzdevējs ir Lokra un priekšnoteikums ir Horde kvests *Securing the South* 32989. Ar šo priekšvēsturi testa Alliance tēls varēja pieņemt 32990 no sākotnējā uzdevēja, jo paša kvesta rasu maska pieļāva abas frakcijas. Migrācija `2026_12_11_21_frostfire_held_fast_faction.sql` atjauno Horde rasu masku. [WoD Horde Frostfire maršruts](https://www.wow-pro.com/horde-frostfire-ridge/)

Pēc migrācijas tā paša Alliance ceļa pieņemšana tika noraidīta. Horde tēls pie oriģinālā uzdevēja pieņēma kvestu, izmantoja Frostwolf Warrior, Matron Suma, Rota Surehide un Dungar Frostmane sākotnējās klikšķa darbības un saņēma atlīdzību pie Lokra. Izspēle klientā vēl jāapstiprina. [Kvesta mērķi un norise](https://www.wowhead.com/quest%3D32990/they-who-held-fast)

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `64238127D1279557A9855735A05E41B1EB9B36D4`. 32990 maska ir 234881970. Abi kanoniskie serveri palaidās un korekti beidza darbu ar kodu 0 bez jaunām kļūdām vai avāriju ziņojumiem. Zondes saglabātas mapēs `held-fast-baseline` un `held-fast-verified` zem `.codex/draenor-remaining26-2026-12-11/`.
