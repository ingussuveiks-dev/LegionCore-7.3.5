# Lighting The Darkness (35022)

Gar’rok 80864 Ancestral Grounds izsniedz Honour Torch 112396. Legion 7.3.5.26972 `ItemEffect.db2` saista lāpu ar Lighting Pyre 163349. Tās `Open Lock` efekts mērķē sākotnējo Ceremonial Pyre 231210 ar slēdzeni 2195. Darba MySQL ir septiņi šī objekta izvietojumi 1116 kartes 7072 apgabalā, un kvests prasa sešus. Abas frakcijas pēc sava *Spiritual Matters* posma runā ar Gar’rok. [Alliance ceļvedis](https://www.wow-pro.com/alliance-nagrand-source-code/) [Horde ceļvedis](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

Sākotnējais `PrevQuestID=35231` bloķēja Alliance piedāvājumu pēc `35393`. Datu migrācija piesaista katrai frakcijai savu atlīdzināto priekšnoteikumu. Sākotnējais tiešais `CMSG_GAME_OBJ_USE` arī ieskaitīja ugunskuru no 35 jardiem bez lāpas burvestības. Esošā kvesta rīka apstrāde tagad prasa spēlētāja somā esošo lāpu, aktīvu kvestu un sākotnējā tuvumā esošā objekta īstu `Open Lock` izpildi. Saglabāta parastā ugunskura mērķa ieskaite un vizuālā stāvokļa maiņa.

Izolētā servera zonde atkārtoja abas sākotnējās kļūdas. Ar labojumu tā abām frakcijām pārbaudīja agrīnu un otras frakcijas priekšnoteikuma noraidīšanu, izsniegto lāpu, tālu mijiedarbības pieprasījumu, sešu oriģinālo objektu ieskaiti no `CMSG_USE_ITEM` un nodošanu pie Gar’rok. Pēc atlīdzības lāpa bija izņemta no somas un atkārtota nodošana naudu neizmaksāja. Sekmīgi atkārtotas arī *Disrupting the Flow*, *Vile Defilers* un *Removing the Paper Trail* paplašinātās pārbaudes.

Pirmajā salīdzinājuma zondes mēģinājumā saīsinātais testspēlētāja iziešanas ceļš atstāja izsniegto lāpu pasaulē. Zondes tīrīšana tagad noņem atlikušo lāpu pirms spēlētāja noņemšanas. Atkārtotais salīdzinājums un labotā zonde beidzās bez šīs diagnostikas un ar izejas kodu 0.

Pārbaudītā `GameObject.obj` gala saite un kopētā izpildfaila SHA-256 sakrita. Kanoniskie `worldserver.exe` un `bnetserver.exe` sasniedza gatavību un korekti beidzās ar izejas kodu 0. Darba MySQL apliecināja migrāciju `2026_12_10_18_lighting_the_darkness.sql` un visus četrus jaunos nosacījumus. Pēc atkārtotajām pārbaudēm nebija jaunu vai mainītu avāriju, `DBErrors.log` ierakstu vai neizskaidrotu servera brīdinājumu un kļūdu. Diagnostikas arhīvs ir ignorētajā `build-extractors/bin/Release/fixed/2026-12-10-draenor-quest-batches/`.

Klientā vēl jāpārbauda ugunskuru animācija un Gar’rok dialogs.
