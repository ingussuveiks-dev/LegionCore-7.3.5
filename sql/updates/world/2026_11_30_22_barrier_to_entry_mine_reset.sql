-- Reset the placed disarmed button when the native 60-second armed trap expires.
UPDATE gameobject_template AS mine
SET mine.Data2=60000
WHERE mine.entry=203413 AND mine.type=1 AND mine.Data0=1 AND mine.Data1=1913 AND mine.Data2=0 AND mine.Data3=0
  AND EXISTS (SELECT 1 FROM gameobject AS g WHERE g.guid=41361 AND g.id=mine.entry AND g.map=1 AND g.zoneId=406 AND g.areaId=4928)
  AND EXISTS (SELECT 1 FROM gameobject_template AS armed WHERE armed.entry=203414 AND armed.type=6 AND armed.Data3=77979);
