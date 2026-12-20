SELECT IF(EXISTS (
    SELECT 1 FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME='characters' AND COLUMN_NAME='scenarioResume'
), 'DO 0', 'ALTER TABLE characters ADD COLUMN scenarioResume VARCHAR(255) NOT NULL DEFAULT ''''') INTO @scenario_resume_ddl;
PREPARE scenario_resume_stmt FROM @scenario_resume_ddl;
EXECUTE scenario_resume_stmt;
DEALLOCATE PREPARE scenario_resume_stmt;
