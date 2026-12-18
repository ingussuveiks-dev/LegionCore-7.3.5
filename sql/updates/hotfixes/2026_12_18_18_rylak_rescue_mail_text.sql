-- Server-side mail text read and serialized by MailDraft.
INSERT INTO `mail_template` (`ID`, `Body`, `VerifiedBuild`) VALUES
  (34450, 'Nisha and the others have had enough of these goblin machines. Take the scrap from Darktide Roost and put it to work at your garrison.', 0)
ON DUPLICATE KEY UPDATE `ID` = `mail_template`.`ID`;
