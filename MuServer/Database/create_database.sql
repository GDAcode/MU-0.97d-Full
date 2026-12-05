-- Creates the database and the SQL login the EMU uses (config.xml <User>/<Pass>).
-- Run as a sysadmin, then run schema.sql inside the new database. Change the password here and in
-- <Pass> of MuServer/EMU/config.xml. That config.xml then holds the real password: do not distribute it.
CREATE DATABASE [MuOnline_GS09640];
GO
CREATE LOGIN [gs09640] WITH PASSWORD = 'CHANGE_ME', CHECK_POLICY = OFF, DEFAULT_DATABASE = [MuOnline_GS09640];
GO
USE [MuOnline_GS09640];
GO
CREATE USER [gs09640] FOR LOGIN [gs09640];
-- (2026-12-03, N19) Least privilege, for new installs: the EMU (DataServer/JoinServer) and the ZoneEditor
-- only read and write rows and call the stored procedures; they run no CREATE/ALTER/DROP/TRUNCATE.
-- schema.sql and events.sql are run by a sysadmin (sqlcmd -E), not by this login. Before it was db_owner.
ALTER ROLE [db_datareader] ADD MEMBER [gs09640];
ALTER ROLE [db_datawriter] ADD MEMBER [gs09640];
GRANT EXECUTE ON SCHEMA::[dbo] TO [gs09640];
GO
