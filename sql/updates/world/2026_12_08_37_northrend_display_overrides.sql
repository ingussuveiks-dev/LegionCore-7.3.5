-- These ten old spawn overrides refer to displays absent from Legion 26972.
-- Let each placement use its existing 7.3.5 creature template display.
UPDATE creature
SET modelid = 0
WHERE map = 571 AND
      ((id = 27241 AND modelid = 24446 AND guid IN (73373,73374)) OR
       (id = 27661 AND modelid = 24472 AND guid IN (73318,73319,73320,73321)) OR
       (id = 24258 AND modelid = 26101 AND guid IN (58374,58381,58382,58383)));
