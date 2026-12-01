-- Creates the database and the SQL login the EMU uses (config.xml <User>/<Pass>).
-- Run as a sysadmin, then run schema.sql inside the new database. Change the password here and in
-- Server/EMU/config.xml (both say CHANGE_ME).
CREATE DATABASE [MuOnline_GS09640];
GO
CREATE LOGIN [gs09640] WITH PASSWORD = 'CHANGE_ME', CHECK_POLICY = OFF, DEFAULT_DATABASE = [MuOnline_GS09640];
GO
USE [MuOnline_GS09640];
GO
CREATE USER [gs09640] FOR LOGIN [gs09640];
EXEC sp_addrolemember 'db_owner', 'gs09640';
GO
