-- Creates a game account. Account and password: up to 10 characters each.
USE [MuOnline_GS09640];
GO
INSERT INTO MEMB_INFO (memb___id, memb__pwd, sno__numb, mail_addr, bloc_code)
VALUES ('test', 'test', '1111111', 'test@localhost', '0');
GO
