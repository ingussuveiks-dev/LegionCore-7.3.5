-- Keep the accepted random-queue selection across a server restart.
SELECT IF(EXISTS (
    SELECT 1 FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='group_member' AND COLUMN_NAME='lfgRandomQueue'
), 'DO 0', 'ALTER TABLE group_member ADD COLUMN lfgRandomQueue SMALLINT UNSIGNED NOT NULL DEFAULT 0') INTO @numismatics_lfg_ddl;
PREPARE numismatics_lfg_stmt FROM @numismatics_lfg_ddl;
EXECUTE numismatics_lfg_stmt;
DEALLOCATE PREPARE numismatics_lfg_stmt;
