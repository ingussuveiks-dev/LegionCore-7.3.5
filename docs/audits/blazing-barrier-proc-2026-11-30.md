# Blazing Barrier passive modifier

A Fire Mage in Nexus Vault triggered four `HandleModDamagePctTakenAuraProc` diagnostics for spell `235313` at 12:00:23–12:00:26 Europe/Riga on 2026-11-30. The stock live `spell_proc_event`, `spell_trigger` and `spell_script_names` tables have no entries for this barrier.

The extracted Legion 7.3.5.26972 DB2s identify effect 0 as the absorb, effect 1 as the retaliation proc with the real trigger `235314`, and effect 2 as a passive damage-taken modifier with no triggered spell. The legacy proc dispatcher otherwise admits all three through the native spell-wide hit mask 40 and sends the modifier through a damage-modifier proc handler that expects a secondary spell.

World23 registers the effect mask `3` for the original unoverridden spell. The core falls back to the native event mask and chance, preserves the absorb and retaliation proc, and leaves the modifier aura applied. Other aura types and other spells retain their existing dispatch and diagnostics.

The extracted effects and live input row absence were checked. The migration is in the live updater for the next normal worldserver start. The affected gameplay flow remains user-led, so independent automated and agent-owned startup checks were intentionally skipped. Retaliation, shielding and the post-fix client combat log remain to be confirmed.
