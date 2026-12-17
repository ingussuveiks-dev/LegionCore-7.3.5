-- Restore the Legion title page for the Maelstrom artifact book (gameobject 252823).
INSERT IGNORE INTO page_text (ID,Text,NextPageID,PlayerConditionID,Flags,VerifiedBuild)
VALUES (5793,'<HTML><BODY>\n<H1 align=\"center\">Words of Wind and Earth</H1>\n<IMG src=\"Interface\\Common\\spacer\" align=\"center\" width=\"1\" height=\"27\"/>\n<IMG src=\"Interface\\Pictures\\artifactbook-shaman-cover\" align=\"center\" width=\"230\" height=\"230\"/>\n<IMG src=\"Interface\\Common\\spacer\" align=\"center\" width=\"1\" height=\"27\"/>\n<p align=\"center\">As recorded by Gorma of the Earthen Ring.</p>\n</BODY></HTML>',6122,0,0,22624);

UPDATE page_text AS existing
JOIN (SELECT '<HTML><BODY>\n<H1 align=\"center\">Words of Wind and Earth</H1>\n<IMG src=\"Interface\\Common\\spacer\" align=\"center\" width=\"1\" height=\"27\"/>\n<IMG src=\"Interface\\Pictures\\artifactbook-shaman-cover\" align=\"center\" width=\"230\" height=\"230\"/>\n<IMG src=\"Interface\\Common\\spacer\" align=\"center\" width=\"1\" height=\"27\"/>\n<p align=\"center\">As recorded by Gorma of the Earthen Ring.</p>\n</BODY></HTML>' AS Cover) AS original
SET existing.Text=original.Cover, existing.NextPageID=6122, existing.VerifiedBuild=22624
WHERE existing.ID=5793 AND OCTET_LENGTH(existing.Text)=0
  AND existing.NextPageID=0 AND existing.PlayerConditionID=0 AND existing.Flags=0;
