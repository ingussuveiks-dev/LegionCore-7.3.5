# Quel’Dormir tempļa ieeja kvesta Rise from the Deep laikā

Alianses kvests 25626 un Ordas kvests 26135 saņem mērķi `41982` pēc fiziskas ieiešanas Quel’Dormir templī. Spēlētājam jābūt dzīvam un attiecīgajam kvestam jābūt aktīvam. Legion 7.3.5 `AreaTrigger.db2` ieraksts `5971` nosaka ieejas kasti kartē 0 pie `-7266.17, 5074.22, -271.605`. Redzējuma fokuss atrodas augstāk. Redzējuma mērķim `41222` ir sava secība.

Sākotnējā būve abām frakcijām sasniedza ieeju bez ieskaites. Salabotās būves pārbaudē abi Wavespeaker aktori pieņēma attiecīgās frakcijas kvestu un izsniedza asmeni `55171`. Pirms pieņemšanas, augšējā fokusā, zem tempļa un pēc no turienes nosūtītas ieejas paketes ieskaites nebija. Fiziskā ieeja deva vienu mērķi. Atkārtoti notikumi to nedublēja, un pēc kvesta pamešanas jauns mēģinājums saņēma savu ieskaiti. Atkārtotā *Gauging Success* pārbaude abām frakcijām iekļāva abas vietas un sekmīgu nodošanu.

Sākotnējā izolētā pārbaudē tika ielādētas nesaistītas Barrens reģistrācijas un klonam trūka trīs jau ieviestu *Quest Arrival* saišu. Pārbaudes sāknēšana tagad reģistrē konkrētajai pārbaudei vajadzīgos skriptus. Divas esošās migrācijas atjaunoja izolētā klona atbilstību darba datiem. Pēc atkārtošanas visiem trim scenārijiem bija izejas kods 0 un tukšs `stderr`. Iepriekšējo mēģinājumu diagnostika ir saglabāta.

Kanoniskā `worldserver.exe` SHA-256 ir `48061D510C4C56A93B56335991D43ADD5A491253320E514D13F82354EBB2F4FE`. Linkeris izmantoja `areatrigger_scripts.obj` no pārbaudītā `scripts.lib` ar SHA-256 `04110D8A77DF0558A978407A03FEEC825D5FCA344818096FF0F22FC285973971` kopā ar iepriekšējās būves `game.lib`. Tempļa ieejai nav datubāzes migrācijas.

Darba servera pārbaudes process `26572` sasniedza gatavību un pabeidza parasto izslēgšanu ar izejas kodu 0. `stderr` bija tukšs, jaunu `DBErrors.log` ierakstu un avāriju nebija, un diagnostikas pārbaude neatrada jaunus brīdinājumus vai kļūdas. Konfigurāciju, sertifikātu un DLL pārbaudes summas sakrita pirms un pēc.

`build-extractors/bin/Release/fixed/2026-12-04-vashjir-temple-infiltration/` saglabā 154 pierādījumu failus. Arhīva manifesta SHA-256 ir `1EDE933A8BF68B7941046ECDFC7D8A5E378F7299DEA3FCE56461A9A782C44D6B`. Noņemti 15 aizvietoti būvējumu faili ar 1 589 831 604 baitiem. Dzēšanas manifesta SHA-256 ir `61C4AB8DADB6B49C2B4EA0EC2FA8BC80BFFD2A2888E0576C2C95BC4EE51756B7`. Saglabāta jaunākā *vashjir-temple-infiltration-rollback* kopija.

Abu frakciju faktiskā iziešana spēles klientā un trīs Battlemaiden redzējumi paliek atsevišķas pārbaudes.
