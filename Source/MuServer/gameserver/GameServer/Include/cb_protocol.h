#ifndef __CB_PROTOCOL_H__
#define __CB_PROTOCOL_H__

#define MAX_PRESENTNAME		50

//----------------------------------------------------------------------------
// [0x01] 경품 요청
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	
	char		AccountId[MAX_IDSTRING];		// 계정 아이디
	char		GameId[MAX_IDSTRING];			// 캐릭터 이름
	int			Sequence;						// 게임서버 확인용 숫자

} CB_PMSG_REQ_PRESENT, * LPCB_PMSG_REQ_PRESENT;

//----------------------------------------------------------------------------
// [0x01] 경품 요청 결과
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;	

	char		AccountId[MAX_IDSTRING];		// 계정 아이디
	char		GameId[MAX_IDSTRING];			// 캐릭터 이름
	int			Sequence;						// 게임서버 확인용 숫자
	
	char		present;		// 이벤트 상품 번호 
								// 0 : 히딩크 고향 여행권
								// 1 : 펜티엄 4
								// 2 : 디지털 카메라
								// 3 : 휠마우스 + 키보드
								// 4 : 256램
								// 5 : 게임 잡지 6개월 무료 구독권
								// 6 : 문화상품권
								// 7 : 뮤 머그컵
								// 8 : 뮤 T 셔츠
								// 9 : 뮤 10시간 무료 이용권
								// -1 : 꽝 -_-;;

	char		presentname[MAX_PRESENTNAME];	// 0.96.40 (0x00447E80): +0x1D, prize name
	int			Seq_present;	// 경품 인덱스

} CB_PMSG_REQ_PRESENT_RESULT, * LPCB_PMSG_REQ_PRESENT_RESULT;

//----------------------------------------------------------------------------
// [0x02] 경품 당청자 정보
typedef struct
{
	PBMSG_HEAD	h;

	char		AccountID[MAX_IDSTRING];
	char		GameID[MAX_IDSTRING];
	int			servernumber;

	char		present;		// 이벤트 상품 번호
	int			Seq_present;	// 경품 인덱스
} PMSG_PRIZE_INFO, * LPPMSG_PRIZE_INFO;


//----------------------------------------------------------------------------
// [0x03] 경품 상자 테이블 초기화
typedef struct
{
	PBMSG_HEAD	h;
	int			MaxBoxSize;		// 경품상자의 최대 크기
} PMSG_RESET_PRESENTBOX, * LPPMSG_RESET_PRESENTBOX;

//----------------------------------------------------------------------------
// [0x04] 경품 현황 보기
typedef struct
{
	PBMSG_HEAD	h;
	char		present;		// 경품 번호
} PMSG_REQ_PRESENTCOUNT, * LPPMSG_REQ_PRESENTCOUNT;


//----------------------------------------------------------------------------
// [0x04] 경품 현황 결과
typedef struct
{
	PBMSG_HEAD	h;
	char		present;		// 경품 번호
	int			pcount;			// 경품 수량
} PMSG_PRESENTCOUNT_INFO, * LPPMSG_PRESENTCOUNT_INFO;

//----------------------------------------------------------------------------
// [0x05] 경품 현황 수정
typedef struct
{
	PBMSG_HEAD	h;
	char		present;		// 경품 번호
	int			pcount;			// 경품 수량
} PMSG_EDIT_PRESENTCOUNT, * LPPMSG_EDIT_PRESENTCOUNT;

//----------------------------------------------------------------------------
// [0x05] 경품 현황 수정결과
typedef struct
{
	PBMSG_HEAD	h;
	char		present;		// 경품 번호
	int			pcount;			// 경품 수량
} PMSG_EDIT_PRESENTCOUNT_RESULT, * LPPMSG_EDIT_PRESENTCOUNT_RESULT;


#endif