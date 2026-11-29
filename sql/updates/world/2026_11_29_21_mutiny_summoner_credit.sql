-- Alicia's death sends DATA(1, 1) to Tony without an action invoker.
-- Cast the native group credit once from the summoned Tony to his real summoner.
START TRANSACTION;

UPDATE `smart_scripts`
SET `action_param2`=2, `target_type`=23,
    `comment`='Mutiny victory - cast group credit on Tony\'s actual summoner'
WHERE `entryorguid`=34749 AND `source_type`=0 AND `id`=6 AND `link`=7
    AND `event_type`=61 AND `action_type`=11 AND `action_param1`=66226
    AND `action_param2`=0 AND `target_type`=16;

-- 66226 selects a source area even when the explicit cast target is its summoner.
-- Let its normal group-credit effect run once, with the summoner as the only area hit.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,66226,0,33,1,0,6,'Mutiny - target must have summoned the caster'),
(13,1,66226,0,9,0,14063,0,'Mutiny - the summoner has the accepted quest'),
(13,1,66226,1,33,1,0,6,'Mutiny - target must have summoned the caster'),
(13,1,66226,1,28,0,14063,0,'Mutiny - keep a completed quest for existing eligible party members');

COMMIT;
