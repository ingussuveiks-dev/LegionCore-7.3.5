-- One active Revered daily from the retained Order of the Cloud Serpent rotation.
INSERT IGNORE INTO `pool_template` (`entry`,`max_limit`,`description`)
VALUES (603,1,'Order of the Cloud Serpent');

INSERT IGNORE INTO `pool_quest` (`entry`,`pool_entry`,`description`)
SELECT q.ID,603,q.LogTitle
FROM `quest_template` q
JOIN `creature_queststarter` s ON s.quest=q.ID AND s.id=IF(q.ID=30152,58420,58564)
WHERE (q.ID=30152 OR q.ID BETWEEN 31717 AND 31721) AND (q.Flags & 4096) <> 0;
