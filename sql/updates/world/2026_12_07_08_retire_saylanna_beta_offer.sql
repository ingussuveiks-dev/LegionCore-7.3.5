-- The Lorlathil introduction was removed before Legion shipped.
-- Saylanna's historical turn-in and the released Lunarwing Shallows quests remain available to their existing callers.
DELETE FROM `creature_queststarter` WHERE `id`=93512 AND `quest`=39032;
