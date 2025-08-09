#if !defined(asasasadasdasdasasassasdasdadadasdasdasasdasdas)
#define asasasadasdasdasasassasdasdadadasdasdasasdasdas

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

int LoadFile(char* lpFile);
void CloseFile();
void GVM1Init();//{//xxxxx
void GVMFree();
//void pRun();
//int pStep();
void AsyncRun();
void AsyncAbort();

extern int bRun,bBreak;

extern char KeyStVB[128],KeySt[128];
extern int KeyPr;
extern cDibSection bm,bmbuf,bmTmp,bmTmp2;
extern APP_VB App;
extern int redrawDirty,redrawTimeOut;
extern HANDLE hThreadRun;

#pragma pack(1)
//screen type
struct typeScreen{
	int nBufferSize;//0=don't use buffer
	char ColorDepth;
	char ScreenType;
	int Width;
	int Height;
};
extern typeScreen tscrNow;

//point
struct wqxPOINTAPI{//4 bytes
	short x,y;
};

extern wqxPOINTAPI tCursorPos;
extern int MouseSt;

// 金山游调
struct typeJSYTSearch{//32 bytes
	unsigned char type;//1=byte 2=int 4=long 8=float (16=string????)
	char sName[19];
	unsigned int Count;
	unsigned char* gdPrev;//gdPrev() As Byte
	unsigned char* searchRet;//searchRet() As Byte
};

struct typeJSYTLockItem{//32 bytes
	unsigned char type;//1=byte 2=int 3=long 4=float
	unsigned char enabled;
	char sName[22];
	int address;
	int value;
};

struct typeJSYTLock{//8 bytes
	int Count;
	typeJSYTLockItem* item;//item() As typeJSYTLockItem
};

extern typeJSYTLock tJSYT;
extern int lpSearchCount;
extern typeJSYTSearch* lpSearch;

int JSYTAddSearch(int type,char* name);
int JSYTDeleteSearch(int index);
void JSYTSearch(int index,char* sValue);
void JSYTSearchClear(int index);
void JSYTGetValue(int lp,int type,char* sRet);
void JSYTGetValueEx(void* lp,int type,char* sRet);
int JSYTAddLock(int lp,int type,int value,char* name);
int JSYTDeleteLock(int index);
void JSYTClearLock();
void JSYTLoadLock(char* FileName);
void JSYTAppendLock(char* FileName);
void JSYTSaveLock(char* FileName);

#pragma pack()

//file version
extern int nGVMVersion;

#endif
