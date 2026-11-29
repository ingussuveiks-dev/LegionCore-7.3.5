# Gurubashi Challenge (26451 un 26452)

Abu oriģinālo karogu burvestības 80598 un 82594 izsauc pretinieku 43110. Tā veidnē 43120 ir ieskaites aizstājējs, ko izmanto abi kvesti. Karogu atrašanās vietu ierobežo Legion datu grupa 2670 ar Battle Ring apgabalu 2177.

Native servera pārbaudē Stone Guard Towhide izsniedza attiecīgo karogu pēc standarta kvestu pieņemšanas paketes. Uz balkona abi karogi atgrieza `SPELL_FAILED_INCORRECT_AREA`. Uz no 26972 kartes nolasītās arēnas grīdas abi karogi izsauca īstu pretinieku. Parastais spēlētāja trieciens pabeidza pirmo kvestu, un viņa vilka trieciens pabeidza dienas kvestu. Towhide pieņēma abas atlīdzības paketes. Dienas kvestu bloķēja līdz dienas atiestatei. Servera uzvedība paliek tāda pati. [Native pārbaude](../../tools/tests/GurubashiChallengeNative.cpp)

Attālums starp balkonu un arēnas grīdu tika veikts ar testa pārvietošanu. Citu spēlētāju cīņa, klienta attēlojums un reāla dienas atiestate nav izspēlēta. Gala pārbaudē procesa izejas kods bija 0. Jaunu avāriju, DB kļūdu un brīdinājumu nebija. Agrīnā testa atteici izraisīja neielādēta burvestību reakciju tabula, kad PvP noteikumi arēnā pirmo reizi tika ieslēgti.
