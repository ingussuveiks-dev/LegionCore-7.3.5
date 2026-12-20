-- CODE-COUPLED: keep outside the live updater until the matching Release is ready.
-- Complete the native26972 relationship field required by the enabled client store.
-- No visual rows are inserted; the guarded runtime correction changes only318611.
SELECT IF(EXISTS (
    SELECT 1 FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='spell_visual_kit_model_attach' AND COLUMN_NAME='SpellVisualKitID'
), 'DO 0', 'ALTER TABLE spell_visual_kit_model_attach ADD COLUMN SpellVisualKitID int(11) NOT NULL DEFAULT 0 AFTER StartDelay') INTO @stromkar_attach_ddl;
PREPARE stromkar_attach_stmt FROM @stromkar_attach_ddl;
EXECUTE stromkar_attach_stmt;
DEALLOCATE PREPARE stromkar_attach_stmt;
