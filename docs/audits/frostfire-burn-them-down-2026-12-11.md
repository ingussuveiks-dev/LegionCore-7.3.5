# Burn Them Down 34073

Izolēts Horde tēls pēc 34072 atlīdzības pieņēma kvestu pie Scout Ruk’Gan 77210/333405 un saņēma Sticky Tarbomb 109164. Pārbaudīti visi trīs sākotnējie būri. Priekšmeta lietošanas pakete raidīja 156101 tieši uz atbilstošā būra radījuma novietojumu. Arī pēc objekta lietošanas katrs kvesta mērķis palika pie 0/1. Kvests palika nepabeigts, tāpēc pārbaude līdz atlīdzībai nenonāca. [Vēsturiskā kvesta gaita](https://warcraft.wiki.gg/wiki/Burn_Them_Down)

| Būris | Radījums / GUID | Objekts / GUID | Ieskaites burvestība |
| --- | --- | --- | --- |
| North | 77539 / 333422 | 227288 / 124697 | 156372, uz kuru atsaucas 156378 |
| West | 77702 / 333431 | 227781 / 124706 | 156711 |
| South | 77703 / 333441 | 227782 / 124716 | 156712 |

26972 `ItemEffect` piesaista bumbai `156101`, kas izpilda `DUMMY` galamērķa zonā ar piecu jardu rādiusu. Visiem trim oriģinālajiem objektiem ir 157004, vēl viens `DUMMY` efekts. Darba datos šiem ceļiem neatradās atbilstoša `spell_script_names`, `spell_dummy_trigger`, `spell_linked_spell`, `spell_target_filter`, būra SmartAI vai burvestības mērķa nosacījuma rinda. Atsevišķajai 197069 *Destroy Incubator* ir `DUMMY` un auras efekts, bet neatradās saite no 156101 vai 157004. Trūkst oriģinālā trāpījuma apstrādātāja un būra iznīcināšanas stāvokļa pierādījuma. Vietējā uWoW vēsturē atrastais 197069 sakritīgais skaitlis ir krēsla objekta ID. [Tarbomb Burst definīcija](https://www.wowhead.com/spell=156101/tarbomb-burst)

Pārbaude (`burn-them-down-baseline`) izmantoja darba pasaules datus un izolētu tēlu. Nebija jaunu servera brīdinājumu, kļūdu vai avāriju. Zondes avots saglabāts `.codex/draenor-quest-resume-2026-12-11/NativeTarbombBaseline.cpp`. Darba spēles dati netika mainīti.
