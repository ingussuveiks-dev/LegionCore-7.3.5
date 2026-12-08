-- Native Legion 26972 ConversationLine chains 390--393 and 400--403.
-- The textId field stores the line start in milliseconds for this protocol.
-- The chosen start times leave room for the original Grommash scene audio.
INSERT IGNORE INTO `conversation_data` (`entry`,`id`,`idx`,`textId`,`unk1`,`unk2`) VALUES
    (102,390,0,0,0,0), (102,391,1,26000,0,0),
    (102,392,2,78000,0,0), (102,393,3,85000,0,0),
    (104,400,0,0,0,0), (104,401,1,26000,0,0),
    (104,402,2,78000,0,0), (104,403,3,85000,0,0);

-- Exarch Yrel and Durotan use their original Legion creature and display IDs.
INSERT IGNORE INTO `conversation_actor`
    (`entry`,`id`,`actorId`,`creatureId`,`displayId`,`unk1`,`unk2`,`unk3`,`duration`)
VALUES
    (102,0,0,77856,54119,0,1,0,92000),
    (104,0,0,85332,51837,0,1,0,92000);
