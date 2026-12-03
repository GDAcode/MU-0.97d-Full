-- Event Server: the Korean event procedures the EMU calls (DataServer, ESProtocol.cpp) and the tables
-- they use. Taken from the Webzen script that came with the source
-- (Source/MuServer/servers/spider-emu/EventServer Source/db_script.txt, 2004), with these changes:
--   - idempotent: tables only created if missing, procedures with CREATE OR ALTER (SQL Server 2016 SP1+),
--     so it can run on a database that already has schema.sql applied;
--   - SP_REG_HT_OFFLINE_GIFT and its two tables are NOT in the Webzen script; the EMU calls it
--     (EGAnsRegHTOfflineGift), so they were written by analogy with the CC / DL ones (same columns,
--     same result: ResultCode, GiftName);
--   - left out: Admin, T_BLOOD_PLAYCOUNT, T_FRIENDSHIP_*, T_Register_Info, T_RingAttackEvent_Gift,
--     T_RingEvent_GiftName, SP_REG_FRIEND_STONE and SP_REG_RINGGIFT_TEMP - nothing in the EMU uses them.
--
-- The procedures only give something away if the tables are filled by hand: serials in T_Serial_Bank,
-- prizes in T_RingEvent_OfflineGift (RegisterDate NULL) and in T_xx_OFFLINE_GIFT (Date_Give in the past,
-- RegCheck 0) with their names in T_xx_OFFLINE_GIFTNAME. Empty, they answer "no prize".
--
-- Run inside the game database, after schema.sql:
--   sqlcmd -S 127.0.0.1 -E -C -d MuOnline_GS09640 -i MuServer\Database\events.sql

SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO

---------------------------------------------------------------------------------------------------
-- Tables
---------------------------------------------------------------------------------------------------

-- Serial registration (SP_REG_SERIAL).
IF OBJECT_ID(N'[dbo].[T_Serial_Bank]', N'U') IS NULL
CREATE TABLE [dbo].[T_Serial_Bank](
	[F_Serial_Guid] [int] IDENTITY(1,1) NOT NULL,
	[P_Serial_1] [char](4) NOT NULL,
	[P_Serial_2] [char](4) NOT NULL,
	[P_Serial_3] [char](4) NOT NULL,
	[F_Serial_Section] [smallint] NOT NULL,
	[F_Member_Guid] [int] NULL,
	[F_Member_Id] [char](10) NULL,
	[F_Register_Section] [smallint] NULL,
	[F_Register_Date] [smalldatetime] NULL,
	[F_Create_Date] [smalldatetime] NOT NULL CONSTRAINT [DF_T_Serial_Bank_F_Create_Date] DEFAULT (getdate()),
	[F_RegisterCheck] [bit] NOT NULL CONSTRAINT [DF_T_Serial_Bank_F_RegisterCheck] DEFAULT ((0)),
 CONSTRAINT [PK_T_Serial_Bank] PRIMARY KEY CLUSTERED ([P_Serial_1] ASC, [P_Serial_2] ASC, [P_Serial_3] ASC)
)
GO

IF OBJECT_ID(N'[dbo].[T_RegCount_Check]', N'U') IS NULL
CREATE TABLE [dbo].[T_RegCount_Check](
	[AccountID] [varchar](10) NOT NULL,
	[RegCount] [int] NOT NULL CONSTRAINT [DF_T_RegCount_Check_RegCount] DEFAULT ((1)),
	[RegAlready] [bit] NOT NULL CONSTRAINT [DF_T_RegCount_Check_RegAlready] DEFAULT ((0)),
 CONSTRAINT [PK_T_RegCount_Check] PRIMARY KEY CLUSTERED ([AccountID] ASC)
)
GO

-- Ring event prizes (SP_REG_RINGGIFT). GiftSection 0 = Warrior's Ring drop, 1 = orc kill.
IF OBJECT_ID(N'[dbo].[T_RingEvent_OfflineGift]', N'U') IS NULL
CREATE TABLE [dbo].[T_RingEvent_OfflineGift](
	[GUID] [smallint] IDENTITY(1,1) NOT NULL,
	[AccountID] [varchar](10) NULL,
	[GiftSection] [tinyint] NOT NULL,
	[GiftKind] [tinyint] NOT NULL,
	[RegisterDate] [datetime] NULL,
 CONSTRAINT [PK_T_RingEvent_OfflineGift] PRIMARY KEY CLUSTERED ([GUID] ASC, [GiftSection] ASC)
)
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_RingEvent_OfflineGift')
CREATE INDEX [IX_T_RingEvent_OfflineGift] ON [dbo].[T_RingEvent_OfflineGift]([AccountID])
GO

-- Offline prizes: CC (Chaos Castle), DL and HT. Same layout for the three.
IF OBJECT_ID(N'[dbo].[T_CC_OFFLINE_GIFT]', N'U') IS NULL
CREATE TABLE [dbo].[T_CC_OFFLINE_GIFT](
	[Guid] [int] IDENTITY(1,1) NOT NULL,
	[Server] [int] NULL,
	[AccountID] [varchar](10) NULL,
	[CharName] [varchar](10) NULL,
	[GiftKind] [int] NOT NULL,
	[Date_Give] [smalldatetime] NOT NULL,
	[Date_Reg] [smalldatetime] NULL CONSTRAINT [DF_T_CC_OFFLINE_GIFT_Date_Reg] DEFAULT (getdate()),
	[RegCheck] [tinyint] NOT NULL CONSTRAINT [DF_T_CC_OFFLINE_GIFT_RegCheck] DEFAULT ((0)),
 CONSTRAINT [PK_T_CC_OFFLINE_GIFT] PRIMARY KEY NONCLUSTERED ([Guid] ASC)
)
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_CC_OFFLINE_GIFT')
CREATE CLUSTERED INDEX [IX_T_CC_OFFLINE_GIFT] ON [dbo].[T_CC_OFFLINE_GIFT]([Date_Give])
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_CC_OFFLINE_GIFT_1')
CREATE INDEX [IX_T_CC_OFFLINE_GIFT_1] ON [dbo].[T_CC_OFFLINE_GIFT]([AccountID])
GO
IF OBJECT_ID(N'[dbo].[T_CC_OFFLINE_GIFTNAME]', N'U') IS NULL
CREATE TABLE [dbo].[T_CC_OFFLINE_GIFTNAME](
	[GiftKind] [int] NOT NULL,
	[GiftName] [varchar](50) NOT NULL,
 CONSTRAINT [PK_T_CC_OFFLINE_GIFTNAME] PRIMARY KEY CLUSTERED ([GiftKind] ASC)
)
GO

IF OBJECT_ID(N'[dbo].[T_DL_OFFLINE_GIFT]', N'U') IS NULL
CREATE TABLE [dbo].[T_DL_OFFLINE_GIFT](
	[Guid] [int] IDENTITY(1,1) NOT NULL,
	[Server] [int] NULL,
	[AccountID] [varchar](10) NULL,
	[CharName] [varchar](10) NULL,
	[GiftKind] [int] NOT NULL,
	[Date_Give] [smalldatetime] NOT NULL,
	[Date_Reg] [smalldatetime] NULL CONSTRAINT [DF_T_DL_OFFLINE_GIFT_Date_Reg] DEFAULT (getdate()),
	[RegCheck] [tinyint] NOT NULL CONSTRAINT [DF_T_DL_OFFLINE_GIFT_RegCheck] DEFAULT ((0)),
 CONSTRAINT [PK_T_DL_OFFLINE_GIFT] PRIMARY KEY NONCLUSTERED ([Guid] ASC)
)
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_DL_OFFLINE_GIFT')
CREATE CLUSTERED INDEX [IX_T_DL_OFFLINE_GIFT] ON [dbo].[T_DL_OFFLINE_GIFT]([Date_Give])
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_DL_OFFLINE_GIFT_1')
CREATE INDEX [IX_T_DL_OFFLINE_GIFT_1] ON [dbo].[T_DL_OFFLINE_GIFT]([AccountID])
GO
IF OBJECT_ID(N'[dbo].[T_DL_OFFLINE_GIFTNAME]', N'U') IS NULL
CREATE TABLE [dbo].[T_DL_OFFLINE_GIFTNAME](
	[GiftKind] [int] NOT NULL,
	[GiftName] [varchar](50) NOT NULL,
 CONSTRAINT [PK_T_DL_OFFLINE_GIFTNAME] PRIMARY KEY CLUSTERED ([GiftKind] ASC)
)
GO

-- Not in the Webzen script: by analogy with CC / DL.
IF OBJECT_ID(N'[dbo].[T_HT_OFFLINE_GIFT]', N'U') IS NULL
CREATE TABLE [dbo].[T_HT_OFFLINE_GIFT](
	[Guid] [int] IDENTITY(1,1) NOT NULL,
	[Server] [int] NULL,
	[AccountID] [varchar](10) NULL,
	[CharName] [varchar](10) NULL,
	[GiftKind] [int] NOT NULL,
	[Date_Give] [smalldatetime] NOT NULL,
	[Date_Reg] [smalldatetime] NULL CONSTRAINT [DF_T_HT_OFFLINE_GIFT_Date_Reg] DEFAULT (getdate()),
	[RegCheck] [tinyint] NOT NULL CONSTRAINT [DF_T_HT_OFFLINE_GIFT_RegCheck] DEFAULT ((0)),
 CONSTRAINT [PK_T_HT_OFFLINE_GIFT] PRIMARY KEY NONCLUSTERED ([Guid] ASC)
)
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_HT_OFFLINE_GIFT')
CREATE CLUSTERED INDEX [IX_T_HT_OFFLINE_GIFT] ON [dbo].[T_HT_OFFLINE_GIFT]([Date_Give])
GO
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = N'IX_T_HT_OFFLINE_GIFT_1')
CREATE INDEX [IX_T_HT_OFFLINE_GIFT_1] ON [dbo].[T_HT_OFFLINE_GIFT]([AccountID])
GO
IF OBJECT_ID(N'[dbo].[T_HT_OFFLINE_GIFTNAME]', N'U') IS NULL
CREATE TABLE [dbo].[T_HT_OFFLINE_GIFTNAME](
	[GiftKind] [int] NOT NULL,
	[GiftName] [varchar](50) NOT NULL,
 CONSTRAINT [PK_T_HT_OFFLINE_GIFTNAME] PRIMARY KEY CLUSTERED ([GiftKind] ASC)
)
GO

---------------------------------------------------------------------------------------------------
-- Procedures (bodies as in the Webzen script; Korean comments translated)
---------------------------------------------------------------------------------------------------

-- EXEC SP_REG_SERIAL '<account>', '<memb_guid>', '<serial1>', '<serial2>', '<serial3>'
-- RegResult: 0 registered (F_Register_Section = prize), 1 serial already used, 2 too many tries (20),
-- 3 serial does not exist. ORIGINAL BEHAVIOR kept: with 2, a second result set follows (the EMU reads the first).
CREATE OR ALTER PROCEDURE [dbo].[SP_REG_SERIAL]
	@AccountID	varchar(10),
	@MembGUID	int,
	@SERIAL1	varchar(4),
	@SERIAL2	varchar(4),
	@SERIAL3	varchar(4)
AS
BEGIN
	BEGIN TRANSACTION

	SET NOCOUNT ON

	-- 1. Has this account already registered, or gone over the count?
	DECLARE @MAX_REGCOUNT	INT
	DECLARE @iREG_COUNT	INT
	DECLARE @iREG_ALREADY	BIT

	SET @MAX_REGCOUNT = 20
	SET @iREG_ALREADY = 0

	IF EXISTS (SELECT * FROM T_RegCount_Check WITH (READUNCOMMITTED) WHERE AccountID = @AccountID)
	BEGIN
		SELECT @iREG_ALREADY = RegAlready FROM T_RegCount_Check WHERE AccountID = @AccountID

		SELECT @iREG_COUNT = RegCount FROM T_RegCount_Check WHERE AccountID = @AccountID

		IF (@iREG_COUNT >= @MAX_REGCOUNT)
		BEGIN
			SET @iREG_ALREADY = 1
			SELECT 2 AS RegResult, 0 AS F_Register_Section
		END
		ELSE
		BEGIN
			UPDATE T_RegCount_Check SET RegCount = RegCount + 1 WHERE AccountID = @AccountID
		END
	END
	ELSE
	BEGIN
		INSERT INTO T_RegCount_Check VALUES (@AccountID, default, default)
	END

	-- 2. Register the serial in T_Serial_Bank.
	DECLARE @REG_CHECK BIT

	IF EXISTS (SELECT F_RegisterCheck FROM T_Serial_Bank WITH (READUNCOMMITTED)
		WHERE P_Serial_1 = @SERIAL1 AND P_Serial_2 = @SERIAL2 AND P_Serial_3 = @SERIAL3)
	BEGIN
		SELECT @REG_CHECK = F_RegisterCheck FROM T_Serial_Bank WITH (READUNCOMMITTED)
		WHERE P_Serial_1 = @SERIAL1 AND P_Serial_2 = @SERIAL2 AND P_Serial_3 = @SERIAL3

		IF (@REG_CHECK = 0)
		BEGIN
			UPDATE T_Serial_Bank
			SET F_Member_Guid = @MembGUID, F_Member_Id = @AccountID, F_RegisterCheck = 1, F_Register_Date = GetDate()
			WHERE P_Serial_1 = @SERIAL1 AND P_Serial_2 = @SERIAL2 AND P_Serial_3 = @SERIAL3

			UPDATE T_RegCount_Check SET RegAlready = 1 WHERE AccountID = @AccountID

			SELECT 0 AS RegResult, F_Register_Section
			FROM T_Serial_Bank
			WHERE P_Serial_1 = @SERIAL1 AND P_Serial_2 = @SERIAL2 AND P_Serial_3 = @SERIAL3
		END
		ELSE
		BEGIN	-- already registered
			SELECT 1 AS RegResult, 0 AS F_Register_Section
		END
	END
	ELSE
	BEGIN	-- the serial does not exist
		SELECT 3 AS RegResult, 0 AS F_Register_Section
	END

	IF (@@Error <> 0)
		ROLLBACK TRANSACTION
	ELSE
		COMMIT TRANSACTION

	SET NOCOUNT OFF
END
GO

-- EXEC SP_REG_RINGGIFT '<account>', '<section>'  (0 = Warrior's Ring drop, 1 = orc kill)
-- RegResult: 1 won (GiftKind), 2 account already won, 3 no prize left / today's limit reached.
CREATE OR ALTER PROCEDURE [dbo].[SP_REG_RINGGIFT]
	@AccountID	varchar(10),
	@GiftSection	tinyint
AS
BEGIN
	BEGIN TRANSACTION

	SET NOCOUNT ON

	DECLARE @ToDay			DATETIME
	DECLARE @strToDayStart		VARCHAR(32)
	DECLARE @strToDayEnd		VARCHAR(32)
	DECLARE @iToDayRegCount		INT
	DECLARE @iMaxAllGiftNum		INT	-- all prizes of this section
	DECLARE @iMaxTodayGiftNum	INT	-- prizes of this section per day
	DECLARE @iLeftGifts		INT
	DECLARE @iGUID			INT
	DECLARE @iGiftKind		INT

	IF @GiftSection = 0
	BEGIN
		SET @iMaxAllGiftNum = 80
		SET @iMaxTodayGiftNum = 2
	END
	ELSE
	BEGIN
		SET @iMaxAllGiftNum = 160
		SET @iMaxTodayGiftNum = 5
	END

	-- 1. Any prize of this section left?
	SELECT @iLeftGifts = COUNT(*) FROM T_RingEvent_OfflineGift WHERE RegisterDate IS NULL AND GiftSection = @GiftSection

	IF @iLeftGifts = 0
	BEGIN
		SELECT 3 AS RegResult, @AccountID, 0 AS GiftKind
	END
	ELSE
	BEGIN
		-- 2. Today's limit.
		SET @ToDay = GetDate()

		SET @strToDayStart = CONVERT(char(4), YEAR(@ToDay)) + '-' + CONVERT(char(2), MONTH(@ToDay)) + '-' + CONVERT(char(2), DAY(@ToDay)) + ' 00:00:00'
		SET @strToDayEnd = CONVERT(char(4), YEAR(@ToDay)) + '-' + CONVERT(char(2), MONTH(@ToDay)) + '-' + CONVERT(char(2), DAY(@ToDay)) + ' 23:59:59'

		SELECT @iToDayRegCount = COUNT(*)
		FROM T_RingEvent_OfflineGift
		WHERE RegisterDate BETWEEN @strToDayStart AND @strToDayEnd AND @GiftSection = GiftSection

		IF @iToDayRegCount >= @iMaxTodayGiftNum
		BEGIN
			SELECT 3 AS RegResult, @AccountID, 0 AS GiftKind
		END
		ELSE
		BEGIN
			-- 3. Account already registered?
			IF EXISTS (SELECT * FROM T_RingEvent_OfflineGift WITH (READUNCOMMITTED) WHERE AccountID = @AccountID)
			BEGIN
				SELECT 2 AS RegResult, @AccountID, 0 AS GiftKind
			END
			ELSE
			BEGIN
				SELECT TOP 1 @iGUID = GUID, @iGiftKind = GiftKind
				FROM T_RingEvent_OfflineGift
				WHERE @GiftSection = GiftSection AND RegisterDate IS NULL
				ORDER BY GUID

				UPDATE T_RingEvent_OfflineGift
				SET AccountID = @AccountID, RegisterDate = GetDate()
				WHERE @iGUID = GUID

				SELECT 1 AS RegResult, @AccountID, @iGiftKind AS GiftKind
			END
		END
	END

	IF (@@Error <> 0)
		ROLLBACK TRANSACTION
	ELSE
		COMMIT TRANSACTION

	SET NOCOUNT OFF
END
GO

-- EXEC SP_REG_CC_OFFLINE_GIFT '<account>', '<character>', <server code>
-- ResultCode: 1 won (GiftName from T_CC_OFFLINE_GIFTNAME), 0 already won or no prize for today.
CREATE OR ALTER PROCEDURE [dbo].[SP_REG_CC_OFFLINE_GIFT]
	@AccountID	varchar(10),
	@CharName	varchar(10),
	@ServerCode	int
AS
BEGIN
	BEGIN TRANSACTION

	DECLARE @iGIFT_GUID	INT
	DECLARE @iGIFT_KIND	INT
	DECLARE @iGIFT_NAME	VARCHAR(50)

	SET NOCOUNT ON

	IF EXISTS (SELECT AccountID FROM T_CC_OFFLINE_GIFT WHERE AccountID = @AccountID)
	BEGIN
		-- already won once
		SELECT 0 AS ResultCode, '' AS GiftName
	END
	ELSE
	BEGIN
		IF EXISTS (SELECT TOP 1 Guid FROM T_CC_OFFLINE_GIFT WHERE Date_Give < GetDate() AND RegCheck = 0 ORDER BY Guid ASC)
		BEGIN
			SELECT TOP 1 @iGIFT_GUID = Guid, @iGIFT_KIND = GiftKind FROM T_CC_OFFLINE_GIFT WHERE Date_Give < GetDate() AND RegCheck = 0 ORDER BY Guid ASC

			UPDATE T_CC_OFFLINE_GIFT SET Server = @ServerCode, AccountID = @AccountID, CharName = @CharName, Date_Reg = GetDate(), RegCheck = 1 WHERE Guid = @iGIFT_GUID

			SELECT @iGIFT_NAME = GiftName FROM T_CC_OFFLINE_GIFTNAME WHERE GiftKind = @iGIFT_KIND

			SELECT 1 AS ResultCode, @iGIFT_NAME AS GiftName
		END
		ELSE
		BEGIN
			-- no prize left for today
			SELECT 0 AS ResultCode, '' AS GiftName
		END
	END

	IF (@@Error <> 0)
		ROLLBACK TRANSACTION
	ELSE
		COMMIT TRANSACTION

	SET NOCOUNT OFF
END
GO

-- EXEC SP_REG_DL_OFFLINE_GIFT '<account>', '<character>', <server code> - same as CC.
CREATE OR ALTER PROCEDURE [dbo].[SP_REG_DL_OFFLINE_GIFT]
	@AccountID	varchar(10),
	@CharName	varchar(10),
	@ServerCode	int
AS
BEGIN
	BEGIN TRANSACTION

	DECLARE @iGIFT_GUID	INT
	DECLARE @iGIFT_KIND	INT
	DECLARE @iGIFT_NAME	VARCHAR(50)

	SET NOCOUNT ON

	IF EXISTS (SELECT AccountID FROM T_DL_OFFLINE_GIFT WHERE AccountID = @AccountID)
	BEGIN
		SELECT 0 AS ResultCode, '' AS GiftName
	END
	ELSE
	BEGIN
		IF EXISTS (SELECT TOP 1 Guid FROM T_DL_OFFLINE_GIFT WHERE Date_Give < GetDate() AND RegCheck = CAST(0 AS BIT) ORDER BY Guid ASC)
		BEGIN
			SELECT TOP 1 @iGIFT_GUID = Guid, @iGIFT_KIND = GiftKind FROM T_DL_OFFLINE_GIFT WHERE Date_Give < GetDate() AND RegCheck = CAST(0 AS BIT) ORDER BY Guid ASC

			UPDATE T_DL_OFFLINE_GIFT SET Server = @ServerCode, AccountID = @AccountID, CharName = @CharName, Date_Reg = GetDate(), RegCheck = CAST(1 AS BIT) WHERE Guid = @iGIFT_GUID

			SELECT @iGIFT_NAME = GiftName FROM T_DL_OFFLINE_GIFTNAME WHERE GiftKind = @iGIFT_KIND

			SELECT 1 AS ResultCode, @iGIFT_NAME AS GiftName
		END
		ELSE
		BEGIN
			SELECT 0 AS ResultCode, '' AS GiftName
		END
	END

	IF (@@Error <> 0)
		ROLLBACK TRANSACTION
	ELSE
		COMMIT TRANSACTION

	SET NOCOUNT OFF
END
GO

-- EXEC SP_REG_HT_OFFLINE_GIFT '<account>', '<character>', <server code>
-- Not in the Webzen script: written by analogy with SP_REG_CC_OFFLINE_GIFT (the EMU reads the same
-- ResultCode / GiftName). Replace it if the original turns up.
CREATE OR ALTER PROCEDURE [dbo].[SP_REG_HT_OFFLINE_GIFT]
	@AccountID	varchar(10),
	@CharName	varchar(10),
	@ServerCode	int
AS
BEGIN
	BEGIN TRANSACTION

	DECLARE @iGIFT_GUID	INT
	DECLARE @iGIFT_KIND	INT
	DECLARE @iGIFT_NAME	VARCHAR(50)

	SET NOCOUNT ON

	IF EXISTS (SELECT AccountID FROM T_HT_OFFLINE_GIFT WHERE AccountID = @AccountID)
	BEGIN
		SELECT 0 AS ResultCode, '' AS GiftName
	END
	ELSE
	BEGIN
		IF EXISTS (SELECT TOP 1 Guid FROM T_HT_OFFLINE_GIFT WHERE Date_Give < GetDate() AND RegCheck = 0 ORDER BY Guid ASC)
		BEGIN
			SELECT TOP 1 @iGIFT_GUID = Guid, @iGIFT_KIND = GiftKind FROM T_HT_OFFLINE_GIFT WHERE Date_Give < GetDate() AND RegCheck = 0 ORDER BY Guid ASC

			UPDATE T_HT_OFFLINE_GIFT SET Server = @ServerCode, AccountID = @AccountID, CharName = @CharName, Date_Reg = GetDate(), RegCheck = 1 WHERE Guid = @iGIFT_GUID

			SELECT @iGIFT_NAME = GiftName FROM T_HT_OFFLINE_GIFTNAME WHERE GiftKind = @iGIFT_KIND

			SELECT 1 AS ResultCode, @iGIFT_NAME AS GiftName
		END
		ELSE
		BEGIN
			SELECT 0 AS ResultCode, '' AS GiftName
		END
	END

	IF (@@Error <> 0)
		ROLLBACK TRANSACTION
	ELSE
		COMMIT TRANSACTION

	SET NOCOUNT OFF
END
GO
