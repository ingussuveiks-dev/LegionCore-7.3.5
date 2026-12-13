-- Khadgar reoffers Onslaught's End if the original automatic area offer was abandoned.
INSERT INTO creature_queststarter (id,quest) VALUES (78558,34392);

-- Preserve the two authored credit spells and limit each relic to the active quest.
UPDATE gameobject_template SET data1=34392 WHERE entry=233056 AND type=10 AND data1=0 AND data10=166392;
UPDATE gameobject_template SET data1=34392 WHERE entry=233057 AND type=10 AND data1=0 AND data10=166393;
