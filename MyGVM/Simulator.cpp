#include "stdafx.h"
#include "Simulator.h"

//disable dword align
#pragma pack(1)

//structures
struct typeLavaXFileHeader{//'16 bytes
	char Signature[4];//LAV<x>
	//0x12=160x80 (default)
	//0x23=240x160
	//0x34=320x240
	//0x45=176x208
	/* old version doesn't support following fields */
	char Reserved1;
	//0:2 colors 1:>2 colors ??
	unsigned short Width;
	unsigned char Height;
	char Reserved2;
	//LavaX1 =0 ??
	//Not Lava1 <>0??
	char ColorDepth;
	//old version=0 ??
	char Reserved3[6];
};

struct typeGVM2FileHeader{//'48 bytes
	char Signature[4];//GVM<20>
	unsigned int FileSize;//'not include Signature and FileSize
	unsigned char CompilerVersionMinor, CompilerVersionMajor;
	unsigned short Width,Height;
	short ColorDepth;
	short ColorType;
	//0:2 colors 1:>2 colors ??
	short ScreenType;
	//0x12=160x80
	//0x23=240x160
	//0x34=320x240
	//0x45=176x208
	short IsCHT;// 'traditional chinese
	unsigned short ResCount;
	unsigned int CodeSize;//'include Signature and FileSize
	char Reserved3[20];
};

struct typeGVM2ResourceHeader{//10 bytes
	char Signature[4];//RES<20>
	unsigned int Size;
	unsigned short ResCount;
};

struct typeGVM2Resource{//16 bytes
	unsigned short ResID;
	short ResType;
	//&h1=string
	//&h2=bitmap
	//&h15&=sound
	//&h1f&=custom
	unsigned short Width,Height;
	unsigned int Offset,Size;
};

//time
struct wqxTIME
{
	int year;
	char month;
	char day;
	char hour;
	char minute;
	char second;
	char week;
};

//enable dword align
#pragma pack()

//file type
int nGVMVersion=0;
//0=undefined!!!
//1=gvm1 or gvm1.1
//2=gvm2
//3=lavaX3

//screen type
typeScreen tscrNow={1600,1,0x12,160,80};
typeScreen tscrFileDef={1600,1,0x12,160,80};

//gvm1.0 file data
unsigned char *fd=NULL;
int fm=0,eip;

//runtime data
unsigned char gd[70000];
int ebp,ebp2,lpStrBuf;
int stk[16384],esp;

int bRun=0,bAbort=0,bBreak=0;

int redrawDirty=0,redrawTimeOut=0 /* fix the bug method 2 ! */;

int RndSeed=0;

int ScrType=0;//0=big 1=small or GVM2->FontSize
int lpScrText=0;//text mode screen type (160x80 only)


char CPath[256];
char RPath[256];

//lavaX3 and gvm2 runtime data;
int nBkColor,nFgColor,nFillColor/* undocumented!! */;
int nBkMode;//0 transparent <>0 opaque
int nLCDMode;//0 ->bmbuf <>0 ->bm

unsigned int nTickCount0;

#define MAXRGN 20

cDibSection *lpbmSaveScr[MAXRGN+1];//SaveScreen,SaveRgn

wqxPOINTAPI tCursorPos;
int MouseSt;
//0=mouseup
//1=mousedown
//2=mousemove

clsFMOD *mus=NULL;

//gvm2 resource data
typeGVM2ResourceHeader* lpReshdr=NULL;
typeGVM2Resource* lpRes=NULL;

#define wqxRT_STRING 0x1
#define wqxRT_BITMAP 0x2
#define wqxRT_MP3 0x15
#define wqxRT_CUSTOM 0x1F

struct typeGVM2ResourceInternal{
	typeGVM2Resource* lpRes;
	cDibSection* lpbm;
}tRes[65536];

//files!!
FILE *wqxf[256];

//string buffer
char sbuf[1024];

//VB6 :-3
APP_VB App;

//some table!!
int TheSin[360];
unsigned short CrcT[256];

//some constant!!
#define GRAPH 34400 //max=12800 bytes!! invalid in GVM2
#define GBUF 47200
#define TBUF 64000 //160x80 only!!!
#define STRBUF 60000
#define STRBUFE 64000

//fonts
LOGFONT tFntSmall={-12,0,0,0,0,0,0,0,GB2312_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,PROOF_QUALITY,0,"SimSun"};
LOGFONT tFntBig={-16,0,0,0,0,0,0,0,GB2312_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,PROOF_QUALITY,0,"Fixedsys"};

HFONT hFnt[2];

//thread!!
HANDLE hThreadRun=NULL;

//time
SYSTEMTIME tTime;

// 金山游调
typeJSYTLock tJSYT={0,NULL};
int lpSearchCount=0;
typeJSYTSearch* lpSearch=NULL;

//default palette
int DefPal1[2]={0xFFFFFF,0x0};
int DefPal4[16]={0xFFFFFF,0xEEEEEE,0xDDDDDD,0xCCCCCC,0xBBBBBB,0xAAAAAA,0x999999,0x888888,
0x777777,0x666666,0x555555,0x444444,0x333333,0x222222,0x111111,0x0};
//lavaX3 palette
int DefPal8_1[256]={0x0,0xEEEEEE,0xDDDDDD,0xCCCCCC,0xBBBBBB,0xAAAAAA,0x999999,0x888888,
0x777777,0x666666,0x555555,0x444444,0x333333,0x222222,0x111111,0x0,
0x0,0x400000,0x800000,0xC00000,0xFF0000,0x40,0x400040,0x800040,
0xC00040,0xFF0040,0x80,0x400080,0x800080,0xC00080,0xFF0080,0xC0,
0x4000C0,0x8000C0,0xC000C0,0xFF00C0,0xFF,0x4000FF,0x8000FF,0xC000FF,
0xFF00FF,0x2000,0x402000,0x802000,0xC02000,0xFF2000,0x2040,0x402040,
0x802040,0xC02040,0xFF2040,0x2080,0x402080,0x802080,0xC02080,0xFF2080,
0x20C0,0x4020C0,0x8020C0,0xC020C0,0xFF20C0,0x20FF,0x4020FF,0x8020FF,
0xC020FF,0xFF20FF,0x4000,0x404000,0x804000,0xC04000,0xFF4000,0x4040,
0x404040,0x804040,0xC04040,0xFF4040,0x4080,0x404080,0x804080,0xC04080,
0xFF4080,0x40C0,0x4040C0,0x8040C0,0xC040C0,0xFF40C0,0x40FF,0x4040FF,
0x8040FF,0xC040FF,0xFF40FF,0x6000,0x406000,0x806000,0xC06000,0xFF6000,
0x6040,0x406040,0x806040,0xC06040,0xFF6040,0x6080,0x406080,0x806080,
0xC06080,0xFF6080,0x60C0,0x4060C0,0x8060C0,0xC060C0,0xFF60C0,0x60FF,
0x4060FF,0x8060FF,0xC060FF,0xFF60FF,0x8000,0x408000,0x808000,0xC08000,
0xFF8000,0x8040,0x408040,0x808040,0xC08040,0xFF8040,0x8080,0x408080,
0x808080,0xC08080,0xFF8080,0x80C0,0x4080C0,0x8080C0,0xC080C0,0xFF80C0,
0x80FF,0x4080FF,0x8080FF,0xC080FF,0xFF80FF,0xA000,0x40A000,0x80A000,
0xC0A000,0xFFA000,0xA040,0x40A040,0x80A040,0xC0A040,0xFFA040,0xA080,
0x40A080,0x80A080,0xC0A080,0xFFA080,0xA0C0,0x40A0C0,0x80A0C0,0xC0A0C0,
0xFFA0C0,0xA0FF,0x40A0FF,0x80A0FF,0xC0A0FF,0xFFA0FF,0xC000,0x40C000,
0x80C000,0xC0C000,0xFFC000,0xC040,0x40C040,0x80C040,0xC0C040,0xFFC040,
0xC080,0x40C080,0x80C080,0xC0C080,0xFFC080,0xC0C0,0x40C0C0,0x80C0C0,
0xC0C0C0,0xFFC0C0,0xC0FF,0x40C0FF,0x80C0FF,0xC0C0FF,0xFFC0FF,0xE000,
0x40E000,0x80E000,0xC0E000,0xFFE000,0xE040,0x40E040,0x80E040,0xC0E040,
0xFFE040,0xE080,0x40E080,0x80E080,0xC0E080,0xFFE080,0xE0C0,0x40E0C0,
0x80E0C0,0xC0E0C0,0xFFE0C0,0xE0FF,0x40E0FF,0x80E0FF,0xC0E0FF,0xFFE0FF,
0xFF00,0x40FF00,0x80FF00,0xC0FF00,0xFFFF00,0xFF40,0x40FF40,0x80FF40,
0xC0FF40,0xFFFF40,0xFF80,0x40FF80,0x80FF80,0xC0FF80,0xFFFF80,0xFFC0,
0x40FFC0,0x80FFC0,0xC0FFC0,0xFFFFC0,0xFFFF,0x40FFFF,0x80FFFF,0xC0FFFF,
0xFFFFFF,0x0,0x0,0x0,0x0,0x0,0x0,0x0,
0x0,0x0,0x0,0x0,0x0,0x0,0x0,0xFFFFFF};
//gvm2 palette
int DefPal8_2[256]={0x0,0xFFFFFF,0xFF3F55,0xFF9FAA,0xD43F55,0xAA3F55,0xD49FAA,0xFF1F55,
0xD41F55,0xFF0055,0x7F3F55,0xFF7FAA,0xAA1F55,0xD40055,0xFF5FAA,0xAA0055,
0xD47FAA,0xFF3FAA,0x7F1F55,0xFF1FAA,0xD45FAA,0xFF00AA,0x7F0055,0xD43FAA,
0xD41FAA,0xD400AA,0xFF00FF,0xAA00AA,0x800080,0x550055,0xFF1FFF,0xAA1FAA,
0xFF3FFF,0x551F55,0xAA3FAA,0xFF5FFF,0xFF7FFF,0xAA5FAA,0xFF9FFF,0x553F55,
0xFFBFFF,0xAA7FAA,0xFFCCFF,0xFFDFFF,0xAA9FAA,0xD400FF,0xD41FFF,0xD43FFF,
0x7F00AA,0xD45FFF,0x7F1FAA,0xAA00FF,0xD47FFF,0xAA1FFF,0x7F3FAA,0xAA3FFF,
0xD49FFF,0x7F00FF,0x5500AA,0x2A0055,0xAA5FFF,0x7F1FFF,0x7F5FAA,0x551FAA,
0x5500FF,0x7F3FFF,0xAA7FFF,0xD4BFFF,0x2A00AA,0x551FFF,0x2A1F55,0x553FAA,
0x7F5FFF,0x2A00FF,0x553FFF,0xAA9FFF,0x2A1FAA,0x2A1FFF,0xFF,0x80,
0x7F7FFF,0x7F7FAA,0xCCCCFF,0xA0A0A4,0x555FFF,0x2A3FFF,0x555FAA,0x2A3FAA,
0x2A5FFF,0x557FFF,0xAABFFF,0x7F9FFF,0xD4DFFF,0x2A7FFF,0x2A5FAA,0x559FFF,
0x7FFF,0x2A3F55,0x7FBFFF,0x557FAA,0xA6CAF0,0x2A9FFF,0x9FFF,0x55BFFF,
0xAADFFF,0x2A7FAA,0x2ABFFF,0xBFFF,0x7FAA,0x7FDFFF,0x7F9FAA,0x55DFFF,
0x2ADFFF,0xDFFF,0x559FAA,0x2A9FAA,0x9FAA,0xFFFF,0x8080,0x2AFFFF,
0x33FFFF,0x55FFFF,0x66FFFF,0x7FFFFF,0x99FFFF,0xAAFFFF,0xCCFFFF,0xD4FFFF,
0xBFAA,0x2ABFAA,0x55BFAA,0x2A5F55,0xDFAA,0x2ADFAA,0xFFAA,0x7F55,
0x7FBFAA,0x55DFAA,0x2AFFAA,0x9F55,0x2A7F55,0x55FFAA,0xBF55,0x7FDFAA,
0xDF55,0x2A9F55,0xFF55,0x7FFFAA,0x2ABF55,0x2ADF55,0x2AFF55,0xFF00,
0xDF00,0xBF00,0x9F00,0x8000,0x7F00,0x55FF55,0x55DF55,0x55BF55,
0x559F55,0xAAFFAA,0x557F55,0xAADFAA,0xC0DCC0,0xAABFAA,0x555F55,0x2AFF00,
0x2ADF00,0x2ABF00,0x2A9F00,0x7FFF55,0x7FDF55,0x55FF00,0x2A7F00,0x55DF00,
0x7FBF55,0x55BF00,0x2A5F00,0x7FFF00,0xD4FFAA,0xAAFF55,0x559F00,0x7FDF00,
0x7F9F55,0xAADF55,0xAAFF00,0x7FBF00,0x557F00,0x2A3F00,0xD4FF55,0xAADF00,
0x7F9F00,0xAABF55,0xD4DFAA,0xD4FF00,0xAABF00,0x555F00,0xD4DF55,0xD4DF00,
0xFFFF00,0x808000,0x7F7F00,0xFFFF55,0xFFFFAA,0x7F7F55,0xAA9F00,0xD4BF00,
0xFFDF00,0xAA9F55,0xD4BF55,0xFFDF55,0xFFBF00,0xD49F00,0xAA7F00,0x7F5F00,
0x553F00,0x2A1F00,0xFFFBF0,0xFF9F00,0xFFBF55,0xFFDFAA,0xD47F00,0xD49F55,
0xAA5F00,0xFF7F00,0x7F3F00,0xAA7F55,0xD4BFAA,0xD45F00,0xFF9F55,0xFF5F00,
0xAA3F00,0x551F00,0xD47F55,0xD43F00,0xFF3F00,0x7F1F00,0xFF7F55,0xFFBFAA,
0x7F5F55,0xAA1F00,0xD41F00,0xFF1F00,0xAA5F55,0xD45F55,0xFF5F55,0xFF0000,
0xD40000,0xAA0000,0x800000,0x7F0000,0x550000,0x2A0000,0x808080,0xD9D9D9};

//16-bit color to 24-bit color
unsigned char clr_5bit[32]={0,8,16,25,33,41,49,58,66,74,82,90,99,107,115,123,
132,140,148,156,165,173,181,189,197,206,214,222,230,239,247,255};
unsigned char clr_6bit[64]={0,4,8,12,16,20,24,28,32,36,40,45,49,53,57,61,
65,69,73,77,81,85,89,93,97,101,105,109,113,117,121,125,
130,134,138,142,146,150,154,158,162,166,170,174,178,182,186,190,
194,198,202,206,210,215,219,223,227,231,235,239,243,247,251,255};

//24-bit color to 16-bit color
unsigned char RGB_5bit[256]={0,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,
2,2,2,2,2,3,3,3,3,3,3,3,3,4,4,4,
4,4,4,4,4,4,5,5,5,5,5,5,5,5,6,6,
6,6,6,6,6,6,7,7,7,7,7,7,7,7,8,8,
8,8,8,8,8,8,9,9,9,9,9,9,9,9,9,10,
10,10,10,10,10,10,10,11,11,11,11,11,11,11,11,12,
12,12,12,12,12,12,12,13,13,13,13,13,13,13,13,13,
14,14,14,14,14,14,14,14,15,15,15,15,15,15,15,15,
16,16,16,16,16,16,16,16,17,17,17,17,17,17,17,17,
18,18,18,18,18,18,18,18,18,19,19,19,19,19,19,19,
19,20,20,20,20,20,20,20,20,21,21,21,21,21,21,21,
21,22,22,22,22,22,22,22,22,22,23,23,23,23,23,23,
23,23,24,24,24,24,24,24,24,24,25,25,25,25,25,25,
25,25,26,26,26,26,26,26,26,26,27,27,27,27,27,27,
27,27,27,28,28,28,28,28,28,28,28,29,29,29,29,29,
29,29,29,30,30,30,30,30,30,30,30,31,31,31,31,31};
unsigned char RGB_6bit[256]={0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,
4,4,4,5,5,5,5,6,6,6,6,7,7,7,7,8,
8,8,8,9,9,9,9,10,10,10,10,11,11,11,11,12,
12,12,12,13,13,13,13,14,14,14,14,15,15,15,15,16,
16,16,16,17,17,17,17,18,18,18,18,19,19,19,19,20,
20,20,20,21,21,21,21,21,22,22,22,22,23,23,23,23,
24,24,24,24,25,25,25,25,26,26,26,26,27,27,27,27,
28,28,28,28,29,29,29,29,30,30,30,30,31,31,31,31,
32,32,32,32,33,33,33,33,34,34,34,34,35,35,35,35,
36,36,36,36,37,37,37,37,38,38,38,38,39,39,39,39,
40,40,40,40,41,41,41,41,42,42,42,42,42,43,43,43,
43,44,44,44,44,45,45,45,45,46,46,46,46,47,47,47,
47,48,48,48,48,49,49,49,49,50,50,50,50,51,51,51,
51,52,52,52,52,53,53,53,53,54,54,54,54,55,55,55,
55,56,56,56,56,57,57,57,57,58,58,58,58,59,59,59,
59,60,60,60,60,61,61,61,61,62,62,62,62,63,63,63};

//declare
void pRefresh();
void pUpdateLCDX(int n1,int n2);
void pRun();
int pStep();
DWORD WINAPI pRunThread(LPVOID lpParameter);
inline void pUpdateG();
inline void pUpdateGBuf();
inline int pColor(int clr);
int pCreateBmp2(cDibSection& bm,int w,int h);

// 金山游调
int JSYTAddSearch(int type,char* name){
	//create item
	typeJSYTSearch tNewSearch;
	tNewSearch.type=type;
	tNewSearch.Count=0;
	tNewSearch.gdPrev=new unsigned char[140000];//hehe!!
	if(tNewSearch.gdPrev==NULL){//error!!!
		return 0;
	}
	memset(tNewSearch.gdPrev,0,140000);
	tNewSearch.searchRet=tNewSearch.gdPrev+70000;
	if(name!=NULL && *name!=0){
		strncpy(tNewSearch.sName,name,18);
		tNewSearch.sName[18]=0;
	}else{
		sprintf(tNewSearch.sName,"Search %d",lpSearchCount+1);
	}
	//add item
	if(lpSearchCount==0 || lpSearch==NULL){//is empty!!
		if(lpSearch){
			delete[] lpSearch;
			lpSearch=NULL;
		}
		lpSearchCount=1;
		lpSearch=new typeJSYTSearch[1];
		if(lpSearch!=NULL){
			memcpy(lpSearch,&tNewSearch,sizeof(typeJSYTSearch));
			return 1;
		}
	}else{//not empty
		lpSearchCount++;
		//Redim Preserve lpSearch(lpSearchCount - 1)
		typeJSYTSearch* lpTemp=new typeJSYTSearch[lpSearchCount];
		if(lpTemp!=NULL){
			memcpy(lpTemp,lpSearch,(lpSearchCount-1)*sizeof(typeJSYTSearch));
			memcpy(&lpTemp[lpSearchCount-1],&tNewSearch,sizeof(typeJSYTSearch));
			delete[] lpSearch;
			lpSearch=lpTemp;
			return 1;
		}
	}
	//error!!
	delete[] tNewSearch.gdPrev;
	lpSearchCount--;
	return 0;
}

int JSYTDeleteSearch(int index){
	if(lpSearchCount<=1 || index<0 || index>=lpSearchCount) return 0;
	lpSearchCount--;
	//Redim Preserve lpSearch(lpSearchCount - 1)
	typeJSYTSearch* lpTemp=new typeJSYTSearch[lpSearchCount];
	if(lpTemp==NULL){//error!!!
		lpSearchCount++;
		return 0;
	}
	//delete item
	if(lpSearch[index].gdPrev){
		delete[] lpSearch[index].gdPrev;
		lpSearch[index].gdPrev=NULL;
		lpSearch[index].searchRet=NULL;
	}
	if(index>0){
		memcpy(lpTemp,lpSearch,index*sizeof(typeJSYTSearch));
	}
	if(index<lpSearchCount){
		memcpy(&lpTemp[index],&lpSearch[index+1],(lpSearchCount-index)*sizeof(typeJSYTSearch));
	}
	delete[] lpSearch;
	lpSearch=lpTemp;
	return 1;
}

template <class T>
int pJSYTCheckValue(T value,T oldvalue,T start,T end,int nMHSearch){
	switch(nMHSearch){
	case 0:
		if(value==start) return 1;
		break;
	case 1:
		if(value>start) return 1;
		break;
	case 2:
		if(value<start) return 1;
		break;
	case 3:
		if(value>=start) return 1;
		break;
	case 4:
		if(value<=start) return 1;
		break;
	case 5:
		if(value!=start) return 1;
		break;
	case 6:
		if(value>=start && value<=end) return 1;
		break;
	case 0x10://do nothing
		return 1;
	case 0x11:
		if(value>oldvalue) return 1;
		break;
	case 0x12:
		if(value<oldvalue) return 1;
		break;
	case 0x13:
		if(value>=oldvalue) return 1;
		break;
	case 0x14:
		if(value<=oldvalue) return 1;
		break;
	case 0x15:
		if(value!=oldvalue) return 1;
		break;
	case 0x16:
		if(value==oldvalue+start) return 1;
		break;
	}
	return 0;
}

void JSYTSearch(int index,char* sValue){
	if(index<0 || index>=lpSearchCount) return;
	unsigned char* gdPrev=lpSearch[index].gdPrev;
	unsigned char* searchRet=lpSearch[index].searchRet;
	if(gdPrev==NULL || searchRet==NULL) return;
	//init
	int istart=0,iend=0;
	float fstart=0.0,fend=0.0;
	char* sValue2;
	int i;
	//check search type
	int nMHSearch;
	//---no---
	//0 ==num
	//1 >num
	//2 <num
	//3 >=num
	//4 <=num
	//5 !=num
	//6 num to num
	//---yes---
	//0x10 all
	//0x11 +
	//0x12 -
	//0x13 +=
	//0x14 -=
	//0x15 !=
	//0x16 +=num
	//0x17 ==
	if(!strcmp(sValue,"?")){
		nMHSearch=0x10;
	}else if(!strcmp(sValue,"+") || !strcmp(sValue,">")){
		nMHSearch=0x11;
	}else if(!strcmp(sValue,"-") || !strcmp(sValue,"<")){
		nMHSearch=0x12;
	}else if(!strcmp(sValue,"+=") || !strcmp(sValue,">=")){
		nMHSearch=0x13;
	}else if(!strcmp(sValue,"-=") || !strcmp(sValue,"<=")){
		nMHSearch=0x14;
	}else if(!strcmp(sValue,"!=") || !strcmp(sValue,"<>")){
		nMHSearch=0x15;
	}else if(!strcmp(sValue,"=") || !strcmp(sValue,"==")){
		nMHSearch=0x16;
	}else if(sValue[0]=='+' && sValue[1]=='='){
		istart=atoi(sValue+2);
		fstart=(float)atof(sValue+2);
		nMHSearch=0x16;
	}else if(sValue[0]=='-' && sValue[1]=='='){
		istart=-atoi(sValue+2);
		fstart=(float)(-atof(sValue+2));
		nMHSearch=0x16;
	}else if((sValue[0]=='<' && sValue[1]=='>')||(sValue[0]=='!' && sValue[1]=='=')){
		istart=atoi(sValue+2);
		fstart=(float)atof(sValue+2);
		nMHSearch=5;
	}else if(sValue[0]=='>'){
		istart=atoi(sValue+1);
		fstart=(float)atof(sValue+1);
		nMHSearch=1;
	}else if(sValue[0]=='<'){
		istart=atoi(sValue+1);
		fstart=(float)atof(sValue+1);
		nMHSearch=2;
	}else if(sValue[0]=='>' && sValue[1]=='='){
		istart=atoi(sValue+2);
		fstart=(float)atof(sValue+2);
		nMHSearch=3;
	}else if(sValue[0]=='<' && sValue[1]=='='){
		istart=atoi(sValue+2);
		fstart=(float)atof(sValue+2);
		nMHSearch=4;
	}else if((sValue2=strchr(sValue,'~'))!=NULL){
		*(sValue2++)=0;
		istart=atoi(sValue);
		fstart=(float)atof(sValue);
		iend=atoi(sValue2);
		fend=(float)atof(sValue2);
		nMHSearch=6;
	}else{
		istart=atoi(sValue);
		fstart=(float)atof(sValue);
		nMHSearch=0;
	}
	if(lpSearch[index].Count==0 || nMHSearch==0x10){
		//empty search!!!
		memcpy(gdPrev,gd,70000);
		memset(searchRet,lpSearch[index].type,65536);
		lpSearch[index].Count=65536;
		if(nMHSearch & 0x10)
			return;
	}else{
		//fix the type
		for(i=0;i<65536;i++)
			searchRet[i] &= lpSearch[index].type;
	}
	//search char!!!
	if(lpSearch[index].type & 1){
		for(i=0;i<65536;i++){
			if(searchRet[i] & 1){
				if(!pJSYTCheckValue((int)gd[i],(int)gdPrev[i],istart,iend,nMHSearch))
					searchRet[i] &= ~1;
			}
		}
	}
	//search int!!!
	if(lpSearch[index].type & 2){
		for(i=0;i<65536;i++){
			if(searchRet[i] & 2){
				if(!pJSYTCheckValue((int)*(short*)&gd[i],(int)*(short*)&gdPrev[i],istart,iend,nMHSearch))
					searchRet[i] &= ~2;
			}
		}
	}
	//search long!!!
	if(lpSearch[index].type & 4){
		for(i=0;i<65536;i++){
			if(searchRet[i] & 4){
				if(!pJSYTCheckValue(*(int*)&gd[i],*(int*)&gdPrev[i],istart,iend,nMHSearch))
					searchRet[i] &= ~4;
			}
		}
	}
	//search float!!!
	if(lpSearch[index].type & 8){
		for(i=0;i<65536;i++){
			if(searchRet[i] & 8){
				if(!pJSYTCheckValue(*(float*)&gd[i],*(float*)&gdPrev[i],fstart,fend,nMHSearch))
					searchRet[i] &= ~8;
			}
		}
	}
	//calc count
	lpSearch[index].Count=0;
	for(i=0;i<65536;i++){
		if(searchRet[i]) lpSearch[index].Count++;
	}
	//update data
	memcpy(gdPrev,gd,70000);
	//over!!!
}

void JSYTSearchClear(int index){
	if(index<0 || index>=lpSearchCount) return;
	lpSearch[index].Count=0;
	memset(lpSearch[index].gdPrev,0,140000);
}

void JSYTGetValue(int lp,int type,char* sRet){
	if(lp<0 || lp>=70000) return;
	JSYTGetValueEx(&gd[lp],type,sRet);
}

void JSYTGetValueEx(void* lp,int type,char* sRet){
	switch(type){
	case 1://byte
		sprintf(sRet,"%d",*(unsigned char*)lp);
		break;
	case 2://integer
		sprintf(sRet,"%d",*(short*)lp);
		break;
	case 3://long
		sprintf(sRet,"%d",*(int*)lp);
		break;
	case 4://float
		sprintf(sRet,"%G",*(float*)lp);
		break;
	}
}

int JSYTAddLock(int lp,int type,int value,char* name){
	if(tJSYT.Count==0 || tJSYT.item==NULL){//is empty!!!
		tJSYT.Count=0;
		if(tJSYT.item){
			delete[] tJSYT.item;
			tJSYT.item=NULL;
		}
	}
	tJSYT.Count++;
	typeJSYTLockItem *lpItem=new typeJSYTLockItem[tJSYT.Count];
	if(lpItem==NULL){//error!!!
		tJSYT.Count--;
		return 0;
	}
	if(tJSYT.Count>1 && tJSYT.item){
		memcpy(lpItem,tJSYT.item,(tJSYT.Count-1)*sizeof(typeJSYTLockItem));
	}
	if(tJSYT.item) delete[] tJSYT.item;
	tJSYT.item=lpItem;
	lpItem+=(tJSYT.Count-1);
	lpItem->address=lp;
	lpItem->type=type;
	lpItem->value=value;
	lpItem->enabled=1;
	strncpy(lpItem->sName,name,21);
	lpItem->sName[21]=0;
	return 1;
}

int JSYTDeleteLock(int index){
	if(index<0 || index>=tJSYT.Count || tJSYT.item==NULL) return 0;
	tJSYT.Count--;
	typeJSYTLockItem* lpTemp=new typeJSYTLockItem[tJSYT.Count];
	if(lpTemp==NULL){//error!!!
		tJSYT.Count++;
		return 0;
	}
	if(index>0){
		memcpy(lpTemp,tJSYT.item,index*sizeof(typeJSYTLockItem));
	}
	if(index<tJSYT.Count){
		memcpy(&lpTemp[index],&tJSYT.item[index+1],(tJSYT.Count-index)*sizeof(typeJSYTLockItem));
	}
	delete[] tJSYT.item;
	tJSYT.item=lpTemp;
	return 1;
}

void JSYTClearLock(){
	tJSYT.Count=0;
	if(tJSYT.item){
		delete[] tJSYT.item;
		tJSYT.item=NULL;
	}
}

void JSYTLoadLock(char* FileName){
	int count=0;
	FILE *f;
	if((f=fopen(FileName,"rb"))==NULL) return;
	fread(&count,4,1,f);
	if(count<=0){
		JSYTClearLock();
	}else{
		typeJSYTLockItem* lpTemp=new typeJSYTLockItem[count];
		if(lpTemp!=NULL){
			fread(lpTemp,sizeof(typeJSYTLockItem),count,f);
			tJSYT.Count=count;
			if(tJSYT.item) delete[] tJSYT.item;
			tJSYT.item=lpTemp;
		}
	}
	fclose(f);
}

void JSYTAppendLock(char* FileName){
	int count=0;
	FILE *f;
	if((f=fopen(FileName,"rb"))==NULL) return;
	fread(&count,4,1,f);
	if(count>0){
		typeJSYTLockItem* lpTemp=new typeJSYTLockItem[count+tJSYT.Count];
		if(lpTemp!=NULL){
			typeJSYTLockItem tItem;
			int i,j;
			if(tJSYT.Count>0) memcpy(lpTemp,tJSYT.item,tJSYT.Count*sizeof(typeJSYTLockItem));
			//check the same
			for(i=0;i<count;i++){
				fread(&tItem,sizeof(typeJSYTLockItem),1,f);
				for(j=0;j<tJSYT.Count;j++){
					if(tItem.address==lpTemp[j].address) goto _label_appendlock_skip;
				}
				//add it!
				memcpy(&lpTemp[tJSYT.Count++],&tItem,sizeof(typeJSYTLockItem));
_label_appendlock_skip:
				;
			}
			typeJSYTLockItem* lpTemp2=new typeJSYTLockItem[tJSYT.Count];
			if(lpTemp2!=NULL){
				memcpy(lpTemp2,lpTemp,tJSYT.Count*sizeof(typeJSYTLockItem));
				if(tJSYT.item) delete[] tJSYT.item;
				tJSYT.item=lpTemp2;
			}
			delete[] lpTemp;
		}
	}
	fclose(f);
}

void JSYTSaveLock(char* FileName){
	FILE *f;
	if((f=fopen(FileName,"wb"))==NULL) return;
	fwrite(&tJSYT.Count,4,1,f);
	if(tJSYT.Count>0){
		fwrite(tJSYT.item,sizeof(typeJSYTLockItem),tJSYT.Count,f);
	}
	fclose(f);
}

//start interpreter
void AsyncRun(){
	//check
	if(bRun){
		AsyncAbort();
		return;
	}
	if(fd==NULL || fm<=16) return;
	//run
	hThreadRun=CreateThread(NULL,0,pRunThread,NULL,0,NULL);
}

//stop interpreter
void AsyncAbort(){
	if(hThreadRun){
		bAbort=1;
		WaitForSingleObject(hThreadRun,INFINITE);
		if(hThreadRun){
			CloseHandle(hThreadRun);
			hThreadRun=NULL;
		}
	}
}

//start thread
DWORD WINAPI pRunThread(LPVOID lpParameter){
	pRun();
	return 0;
}

void pCloseAll(){
	_fcloseall();
	memset(wqxf,0,1024);
}

//get free file index
int pFreeFile(){
	int i;
	for(i=1;i<256;i++){
		if(wqxf[i]==NULL) return i;
	}
	return 0;
}

//init interpreter
void GVM1Init(){
	//create font
	HDC hDC;
	hDC=GetDC(0);
	//tFntSmall.lfHeight = -MulDiv(9, GetDeviceCaps(hDC, LOGPIXELSY), 72); //height=pixels?? 12??
	hFnt[1]=CreateFontIndirect(&tFntSmall);
	//tFntBig.lfHeight = -MulDiv(12, GetDeviceCaps(hDC, LOGPIXELSY), 72); //height=pixels?? 16??
	hFnt[0]=CreateFontIndirect(&tFntBig);
	ReleaseDC(0,hDC);
	//init table
	int i,j,k,l;
	for(i=0;i<360;i++){
		TheSin[i]=(int)floor(0.5+1024.0*sin(i*1.74532925199433E-02));
	}
	//'crc16 dwPolymonial=4129=&h1021&
	for(i=0;i<256;i++){
		j=i<<16;
		k=0x881080;
		l=0x800000;
		do{
			if(j&l) j^=k;
			k>>=1;
			l>>=1;
		}while(k>0x10000);
		CrcT[i]=j;
	}
	//init VM path
	strcpy(RPath,App.Path);
	strcat(RPath,"VM");
	//MkDir
	CreateDirectory(RPath,NULL);
	//init file
	pCloseAll();
	//init bitmap
	bm.CreateIndexed(160,80,1,TRUE,DefPal1);
	bmbuf.CreateIndexed(160,80,1,TRUE,DefPal1);
	bmTmp.CreateIndexed(512,512,1,TRUE,DefPal1);
	bmTmp2.Create(1024,512,24);
	//init GVM2 data
	memset(tRes,0,65536*sizeof(typeGVM2ResourceInternal));
	memset(lpbmSaveScr,0,(MAXRGN+1)*4);
	//init fmod
	mus=new clsFMOD();
	if(mus==NULL || !mus->Init(44100,32)){
		MessageBox(0,"Couldn't initalize FMOD!","Error",MB_ICONHAND);
		if(mus!=NULL){
			mus->ClearUp();
			delete mus;
			mus=NULL;
		}
	}
	//init JSYT
	JSYTAddSearch(7,NULL);
}

//close interpreter
void GVMFree(){
	if(mus!=NULL){
		mus->ClearUp();
		delete mus;
		mus=NULL;
	}
	AsyncAbort();
	CloseFile();
	DeleteObject(hFnt[0]);
	DeleteObject(hFnt[1]);
	pCloseAll();
	//clear JSYT
	int i;
	for(i=0;i<lpSearchCount;i++){
		if(lpSearch[i].gdPrev)
			delete[] lpSearch[i].gdPrev;
		lpSearch[i].gdPrev=NULL;
		lpSearch[i].searchRet=NULL;
	}
	lpSearchCount=0;
	if(lpSearch){
		delete[] lpSearch;
		lpSearch=NULL;
	}
	tJSYT.Count=0;
	if(tJSYT.item){
		delete[] tJSYT.item;
		tJSYT.item=NULL;
	}
}

int pCalcCRC(unsigned char* lp,int m){
	int i;
	unsigned int a,d;
	a=0;
	if(m<0) return 0;
	for(i=0;i<=m+1;i++){
		d=(i<m)?lp[i]:0;
		a=(a<<8) ^ CrcT[(unsigned char)(a>>8)] ^ d;
	}
	return (unsigned short)a;
}

void pWQXSecret(unsigned char* lp,int m,unsigned char* lps){
	int i;
	unsigned char* lpStr;
	if(!(*lps)) return;
	lpStr=lps;
	for(i=0;i<m;i++){
		if(!(*lpStr)) lpStr=lps;
		*(lp++) ^= *(lpStr++);
	}
}

inline int pCheckKey(){
	int i;
	for(i=1;i<128;i++){
		if(KeySt[i]) return i;
	}
	return 0;
}

void DoEvents(HACCEL hAccelTable){
	//VB6 :-/
	MSG msg;
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) 
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) 
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
}

void DoEvents(){
	MSG msg;
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) 
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

//free data
void CloseFile(){
	int i;
	AsyncAbort();
	fm=0;
	//free resource
	for(i=0;i<65536;i++){
		tRes[i].lpRes=NULL;
		if(tRes[i].lpbm){
			tRes[i].lpbm->ClearUp();
			delete tRes[i].lpbm;
			tRes[i].lpbm=NULL;
		}
	}
	//clear JSYT search
	for(i=0;i<lpSearchCount;i++){
		lpSearch[i].Count=0;
		memset(lpSearch[i].gdPrev,0,140000);
	}
	tJSYT.Count=0;
	if(tJSYT.item){
		delete[] tJSYT.item;
		tJSYT.item=NULL;
	}
	//free file buffer
	if(fd){
		free(fd);
		fd=NULL;
	}
	lpReshdr=NULL;
	lpRes=NULL;
	nGVMVersion=0;
}

//create bitmap
void pCreateBmp(int w,int h,int depth,void *lppal){
	if(depth<=8){
		bm.CreateIndexed(w,h,depth,TRUE,lppal);
		bmbuf.CreateIndexed(w,h,depth,TRUE,lppal);
		bmTmp.CreateIndexed(512,512,depth,TRUE,lppal);
	}else{//depth==16 !!
		bm.Create(w,h,16,TRUE,TRUE);
		bmbuf.Create(w,h,16,TRUE,TRUE);
		bmTmp.Create(512,512,16,TRUE,TRUE);
	}
}

void pApplyClrDepth(){
	void *lppal=NULL;
	switch(tscrNow.ColorDepth){
	case 4://grayscale
		lppal=DefPal4;
		nBkColor=0;
		nFgColor=15;
		break;
	case 8:
		if(nGVMVersion==3){//lavaX3
			lppal=DefPal8_1;
			nBkColor=0;
			nFgColor=255;
		}else{
			lppal=DefPal8_2;
			nBkColor=1;
			nFgColor=0;
		}
		break;
	case 16:
		nBkColor=65535;
		nFgColor=0;
		break;
	default:
		nBkColor=0;
		nFgColor=1;
		tscrNow.ColorDepth=1;
		lppal=DefPal1;
	}
	tscrNow.nBufferSize=(nGVMVersion==2)?0:((tscrNow.Width*tscrNow.Height*tscrNow.ColorDepth)>>3);
	if(tscrFileDef.nBufferSize>12800) tscrFileDef.nBufferSize=0;
	pCreateBmp(tscrNow.Width,tscrNow.Height,tscrNow.ColorDepth,lppal);
	//clear screen!!
	HBRUSH hbr=CreateSolidBrush(pColor(nBkColor));
	RECT r;
	r.left=0;
	r.top=0;
	r.right=tscrNow.Width;
	r.bottom=tscrNow.Height;
	FillRect(bm.hDC,&r,hbr);
	FillRect(bmbuf.hDC,&r,hbr);
	DeleteObject(hbr);
	//update buffer
	pUpdateG();
	pUpdateGBuf();
}

//create bitmap 2 (GVM2 only!!)
int pCreateBmp2(cDibSection& bm,int w,int h){
	void *lppal=NULL;
	switch(tscrNow.ColorDepth){
	case 4://grayscale
		lppal=DefPal4;
		break;
	case 8:
		lppal=DefPal8_2;
		break;
	case 16:
		break;
	default:
		lppal=DefPal1;
	}
	if(tscrNow.ColorDepth<=8){
		return bm.CreateIndexed(w,h,tscrNow.ColorDepth,TRUE,lppal);
	}else{//depth==16 !!
		return bm.Create(w,h,16,TRUE,TRUE);
	}
}

int pApplyPalette(int start,int num,unsigned char* lp){
	int i;
	RGBQUAD *lppal;
	if(num<=0) return 0;
	if(num>256) num=256;
	lppal=(RGBQUAD*)malloc(num<<2);
	if(lppal){
		for(i=0;i<num;i++){
			lppal[i].rgbRed=lp[i<<2];
			lppal[i].rgbGreen=lp[(i<<2)+1];
			lppal[i].rgbBlue=lp[(i<<2)+2];
			lppal[i].rgbReserved=0;
		}
		i=bm.SetColors(start,num,lppal);
		bmbuf.SetColors(start,num,lppal);
		bmTmp.SetColors(start,num,lppal);
		redrawDirty=1;
		free(lppal);
		return i;
	}
	return 0;
}

//load file
int LoadFile(char* lpFile){
	FILE *f;
	char depth;
	void *lppal=NULL;
	//
	CloseFile();
	if((f=fopen(lpFile,"rb"))==NULL) return 0;
	fseek(f,0,SEEK_END);
	fm=ftell(f);
	rewind(f);
	if(fm>16){
		fd=(unsigned char *)malloc(fm);
		if(fd!=NULL){
			fread(fd,1,fm,f);
			//check file type
			if((*(int*)fd & 0xffffff) == 0x56414C){/////////////////////////////////////////////gvm
				//get version
				if(fd[3]==0x12 && ((typeLavaXFileHeader*)fd)->Width==0){//lavaX3 (default??)
					nGVMVersion=3;
				}else{
					nGVMVersion=1;
				}
				//get color depth
				switch(((typeLavaXFileHeader*)fd)->ColorDepth){
				case 4:
					lppal=DefPal4;
					depth=4;
					break;
				case 8:
					lppal=(nGVMVersion==3)?DefPal8_1:DefPal8_2/* ???? */;
					depth=8;
					break;
				default:
					lppal=DefPal1;
					depth=1;
				}
				//get screen size
				switch(fd[3]){//0x23 and 0x45 are unsupported!!
				case 0x12://160x80
					tscrFileDef.ScreenType=0x12;
					tscrFileDef.Width=160;
					tscrFileDef.Height=80;
					break;
				case 0x34://320x240
					tscrFileDef.ScreenType=0x34;
					tscrFileDef.Width=320;
					tscrFileDef.Height=240;
					break;
				default://error
					nGVMVersion=0;
				}
				if(nGVMVersion){
					tscrFileDef.ColorDepth=depth;
					tscrFileDef.nBufferSize=(tscrFileDef.Width*tscrFileDef.Height*depth)>>3;
					if(tscrFileDef.nBufferSize>12800) tscrFileDef.nBufferSize=0;//overflow??
					//create bitmap
					pCreateBmp(tscrFileDef.Width,tscrFileDef.Height,depth,lppal);
					memcpy(&tscrNow,&tscrFileDef,sizeof(typeScreen));
				}
			}else if(*(int*)fd == 0x204D5647){//////////////////////////////////////////////////gvm2
				nGVMVersion=2;
				//get color depth
				switch(((typeGVM2FileHeader*)fd)->ColorDepth){
				case 4:
					lppal=DefPal4;
					depth=4;
					break;
				case 8:
					lppal=DefPal8_2;
					depth=8;
					break;
				case 16:
					//no palette
					depth=16;
					break;
				default:
					lppal=DefPal1;
					depth=1;
				}
				//get screen size
				switch(((typeGVM2FileHeader*)fd)->ScreenType){
				case 0x12://160x80
					tscrFileDef.ScreenType=0x12;
					tscrFileDef.Width=160;
					tscrFileDef.Height=80;
					break;
				case 0x23://240x160
					tscrFileDef.ScreenType=0x23;
					tscrFileDef.Width=240;
					tscrFileDef.Height=160;
					break;
				case 0x34://320x240
					tscrFileDef.ScreenType=0x34;
					tscrFileDef.Width=320;
					tscrFileDef.Height=240;
					break;
				case 0x45://176x208
					tscrFileDef.ScreenType=0x45;
					tscrFileDef.Width=176;
					tscrFileDef.Height=208;
					break;
				default://error
					nGVMVersion=0;
				}
				if(nGVMVersion){
					tscrFileDef.ColorDepth=depth;
					tscrFileDef.nBufferSize=0;//gvm2 doesn't support
					//create bitmap
					pCreateBmp(tscrFileDef.Width,tscrFileDef.Height,depth,lppal);
					memcpy(&tscrNow,&tscrFileDef,sizeof(typeScreen));
					//load gvm2 resources
					if(((typeGVM2FileHeader*)fd)->ResCount){
						lpReshdr=(typeGVM2ResourceHeader*)&fd[((typeGVM2FileHeader*)fd)->CodeSize];
						if(*(int*)&(lpReshdr->Signature) == 0x20534552 && ((typeGVM2FileHeader*)fd)->ResCount == lpReshdr->ResCount){
							//has resource!!
							int id;
							int i,j,m;
							int bmscan,bmscanMENG;
							unsigned short *k;
							lpRes=(typeGVM2Resource*)((char*)lpReshdr + sizeof(typeGVM2ResourceHeader));
							for(id=0;id<lpReshdr->ResCount;id++){
								j=lpRes[id].ResID;
								tRes[j].lpRes = &lpRes[id];
								if(lpRes[id].ResType == wqxRT_BITMAP){
									//load bitmap!!!
									if(tRes[j].lpbm==NULL){
										tRes[j].lpbm=new cDibSection;
									}
									pCreateBmp2(*tRes[j].lpbm,lpRes[id].Width,lpRes[id].Height);
									//load data!!!
									bmscan=tRes[j].lpbm->BytesPerScanLine;
									bmscanMENG=((((unsigned int)lpRes[id].Width*tscrNow.ColorDepth+7)>>3)+1) & 0xfffffffe;//GVM2=WORD align???
									for(i=0;i<lpRes[id].Height;i++){
										memcpy((char*)tRes[j].lpbm->DIBSectionBitsPtr + i*bmscan,&fd[lpRes[id].Offset +i*bmscanMENG],bmscanMENG);
									}
									if(tscrNow.ColorDepth<=8){
										//swap hibyte/lobyte??
										m=bmscan*lpRes[id].Height;
										for(i=0;i<m;i+=2){
											k=(unsigned short*)((char*)tRes[j].lpbm->DIBSectionBitsPtr + i);
											*k = (*k<<8) | (*k>>8);
										}
									}
								}
							}
						}else{
							lpReshdr=NULL;//err!!
						}
					}
				}
			}else{//wrong file!!
				nGVMVersion=0;
			}
		}
	}
	fclose(f);
	if(!nGVMVersion) CloseFile();
	return nGVMVersion;
}

inline void pValueChanged(int lps,int m){
	if(tscrNow.nBufferSize){
		if(lps<GRAPH+tscrNow.nBufferSize && lps+m>GRAPH){
			memcpy(bm.DIBSectionBitsPtr,&gd[GRAPH],tscrNow.nBufferSize);
			redrawDirty=1;
		}
		else if(lps<GBUF+tscrNow.nBufferSize && lps+m>GBUF){
			memcpy(bmbuf.DIBSectionBitsPtr,&gd[GBUF],tscrNow.nBufferSize);
		}
	}
}

inline void pUpdateG(){
	if(tscrNow.nBufferSize)
		memcpy(&gd[GRAPH],bm.DIBSectionBitsPtr,tscrNow.nBufferSize);
}

inline void pUpdateGBuf(){
	if(tscrNow.nBufferSize)
		memcpy(&gd[GBUF],bm.DIBSectionBitsPtr,tscrNow.nBufferSize);
}

inline int pGetAbsoluteAddr(int lp){
	if(lp&0x800000) lp+=ebp;
	return lp&0xffff;
}

inline void pSetValue(int lp,int n){
	int m;
	switch(lp&0x70000){
	case 0x10000:m=1;break;
	case 0x20000:m=2;break;
	case 0x40000:m=4;break;
	default:return;
	}
	lp=pGetAbsoluteAddr(lp);
	memcpy(&gd[lp],&n,m);
	pValueChanged(lp,m);
}

//must be in another thread;
void pDoSomething(){
	if(bBreak){
		lpCaption="[Break]";
		while((!bAbort)&&bBreak){
			Sleep(10);
		}
		lpCaption="[Run]";
		memset(KeySt,0,128);
		KeyPr=0;
	}
	//redraw?
	/*
	// fix the bug method 2 !
	if(redrawDirty && redrawTimeOut){
		fRedraw();
		redrawDirty=0;
		redrawTimeOut=0;
	}
	*/
}

inline int pColor(int clr){
	if(nGVMVersion==2 && (clr>255 || tscrNow.ColorDepth>8)){//actual color ??? error???
		return clr_5bit[(clr&63488)>>11] //red
			| (clr_6bit[(clr&2016)>>5]<<8) //green
			| (clr_5bit[clr&31]<<16); //blue
/*	}else if(tscrNow.ColorDepth>8){//predefined palette
		clr=DefPal8_2[(unsigned char)clr];
		return (clr&0xff00) | ((clr&0xff)<<16) | ((clr&0xff0000)>>16);
*/	}else{
		return bm.GetColor(clr&((1<<tscrNow.ColorDepth)-1));
	}
}

void pCls(HDC hdc,int x,int y,int w,int h){
	if(tscrNow.ColorDepth==1){//use white
		BitBlt(hdc,x,y,w,h,0,0,0,BLACKNESS);
	}else{//use background color
		RECT r;
		HBRUSH hbr;
		r.left=x;
		r.top=y;
		r.right=x+w;
		r.bottom=y+h;
		hbr=CreateSolidBrush(pColor(nBkColor));
		FillRect(hdc,&r,hbr);
		DeleteObject(hbr);
	}
}

void pCls(HDC hdc){
	pCls(hdc,0,0,tscrNow.Width,tscrNow.Height);
}

void mysprintf(char* s, int lpStart, int Count, char* sRet){
	int i=lpStart;
	do{
		if(*s == '%'){
			switch(*(s+1)){
			case 'c':
				if(i<lpStart+Count) *(sRet++)=stk[i++];
				s++;
				break;
			case 'd':
				if(i<lpStart+Count){
					_itoa(stk[i++],sRet,10);
					sRet+=strlen(sRet);
				}
				s++;
				break;
			case 'f'://lavaX3
				if(i<lpStart+Count){
					//_gcvt(*(float*)(&stk[i++]),7,sRet);//single=7 double=15
					sprintf(sRet,"%G",*(float*)(&stk[i++]));
					sRet+=strlen(sRet);
				}
				s++;
				break;
			case 's':
				if(i<lpStart+Count){
					strcpy(sRet,(char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[i++])]);
					sRet+=strlen(sRet);
				}
				s++;
				break;
			case '%':
				*(sRet++)='%';
				s++;
				break;
			}
		}else{
			*(sRet++) = *s;
		}
	}while(*(s++));
}

void pTextOverflow(int i){
	int m,n;
	if(!ScrType){
		m=99;
		n=20;
	}else{
		m=155;
		n=26;
	}
	if(lpScrText + i >= m){
		memmove(&gd[TBUF],&gd[TBUF+n],m-n+1);
		memset(&gd[TBUF + m - n + 1],0,n);
		i-=n;
		m=ScrType?13:16;
		bm.PaintPicture(bm.hDC, 0, 0, 160, 80 - m, 0, m);
		bm.PaintPicture(bm.hDC, 0, 80 - m, 160, m, 0, 0, BLACKNESS);
		redrawDirty=1;
	}
}

void pUpdateLCDX(int n1,int n2){
	int i,x,y,w,c;
	RECT r;
	if(!n2) n2=ScrType?155:99;
	w=ScrType?26:20;
	SelectObject(bm.hDC,hFnt[ScrType]);
	SetBkMode(bm.hDC,OPAQUE);//ignore nBkMode
	//modified!!!
	if(tscrNow.ColorDepth==1){
		SetBkColor(bm.hDC,0xffffff);
		SetTextColor(bm.hDC,0);
	}else{
		SetBkColor(bm.hDC,pColor(nBkColor));
		SetTextColor(bm.hDC,pColor(nFgColor));
	}
	for(i=n1;i<=n2;i++){
		c=gd[TBUF+i];
		if(c){
			//sbuf[0]=c;
			//sbuf[1]=0;
			if(!ScrType){
				r.right=8;
				r.bottom=16;
			}else{
				r.right=6;
				r.bottom=13;
			}
			x=i%w;
			y=i/w;
			r.top=y*r.bottom;
			//r.top=65;//test!!!
			r.left=x*r.right;
			if(c>128&&x<w){//chs
				c |= gd[TBUF+(++i)]<<8;
				//sbuf[1]=gd[TBUF+(++i)];
				//sbuf[2]=0;
				r.right<<=1;
			}
			r.right+=r.left;
			r.bottom+=r.top;
			//test!!!
			//ExtTextOut(bm.hDC,r.left,r.top,0,NULL,(LPCTSTR)&c,-1,NULL);
			DrawText(bm.hDC,(LPCTSTR)&c,-1,&r,DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);//unknown bug!!!!!!!!!
			/*//debug!!
			sprintf(sbuf,"(%d,%d)-(%d,%d)\n\nSee!!",r.left,r.top,r.right,r.bottom);
			pRefresh();
			MessageBox(0,sbuf,"test",0);*/
			//DrawText(bm.hDC,sbuf,-1,&r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		}
	}
}

void pUpdateLCD(int n){
	int i,j;
	j=128;
	if(!ScrType){
		for(i=0;i<=80;i+=20){
			if(!(n&j)) pUpdateLCDX(i,i+19);
			j>>=1;
		}
	}else{
		for(i=0;i<=130;i+=26){
			if(!(n&j)) pUpdateLCDX(i,i+25);
			j>>=1;
		}
	}
	pUpdateG();
	redrawDirty=1;
}

/*
void pTest(){
	int i,j;
	char ssss[160];
	char *ss,*s;
	s=ssss;
	ss=(char*)&gd[TBUF];
	if(ScrType){
		for(i=0;i<6;i++){
			for(j=0;j<26;j++){
				if(*ss)
					*(s++)=*ss;
				else
					*(s++)=' ';
				ss++;
			}
			*(s++)='\n';
		}
		*s=0;
	}else{
		for(i=0;i<5;i++){
			for(j=0;j<20;j++){
				if(*ss)
					*(s++)=*(ss++);
				else
					*(s++)=' ';
			}
			*(s++)='\n';
		}
		*s=0;
	}
	MessageBox(0,ssss,"test",0);
}
*/

void PrintString(char* s){
	int w;
	w=ScrType?26:20;
	for(;*s;s++){
		if(*s=='\n'){
			lpScrText = (1 + (lpScrText / w)) * w;
			pTextOverflow(0);//1??
		}else if(*s>-128 && *s<0){//chs
			if((lpScrText + 1)%w==0) lpScrText++;
			pTextOverflow(0);//2??
			gd[TBUF+(lpScrText++)]=*(s++);
			gd[TBUF+(lpScrText++)]=*s;
		}else{
			pTextOverflow(0);//1??
			gd[TBUF+(lpScrText++)]=*s;
		}
	}
	//test!!!
	//strcpy((char*)&gd[TBUF],"123\n456\n啊啊啊啊啊啊");
	//
	pUpdateLCDX(0,0);
	pUpdateG();
	redrawDirty=1;
	//test!!!
	//pTest();
}


void pWriteBlockTmp2(int x,int y,int w,int h,int t){
	DWORD op;
	HDC hdc;
	int trans=0;
	hdc=(t&64)?bm.hDC:bmbuf.hDC;
	if( ((t&8)?1:0) ^ ((t&7)==2?1:0) )
		BitBlt(bmTmp2.hDC,0,0,w,h,0,0,0,DSTINVERT);
	BitBlt(bmTmp2.hDC, w, 0, w, h, hdc, x, y, SRCCOPY);
	switch(t&7){
	case 3:
		op=(tscrNow.ColorDepth<8)?SRCAND:SRCPAINT;//????
		break;
	case 4:
		op=(tscrNow.ColorDepth<8)?SRCPAINT:SRCAND;//????
		break;
	case 5:
		op=SRCERASE;
		break;
	case 6://6=transparentblt???
		if(nGVMVersion==3 && tscrNow.ColorDepth==8) trans=1;
	default:op=SRCCOPY;
	}
	if(t&32)
		StretchBlt(bmTmp2.hDC, w, 0, w, h, bmTmp2.hDC, w - 1, 0, -w, h, op); //'w-1???
	else
		BitBlt(bmTmp2.hDC, w, 0, w, h, bmTmp2.hDC, 0, 0, op);
	if(trans)
		TransparentBlt(hdc,x,y,w,h,bmTmp2.hDC,w,0,w,h,pColor(nBkColor));//????
	else
		BitBlt(hdc, x, y, w, h, bmTmp2.hDC, w, 0, SRCCOPY);
	if(t&64){
		pUpdateG();
		redrawDirty=1;
	}else{
		pUpdateGBuf();
	}
}

void pWriteBlock(int x,int y,int w,int h,int t,unsigned char* lp){//4-color???
	int i,ww;
	int bmscan;
	if(w<=0||h<=0) return;
	if(w>512) w=512;
	if(h>512) h=512;
	if(tscrNow.ColorDepth==16){//GVM2 fix the bug???
		unsigned char *lpbm=(unsigned char *)bmTmp.DIBSectionBitsPtr;
		int j;
		bmscan=bmTmp.BytesPerScanLine;
		for(i=0;i<h;i++){
			for(j=0;j<w;j++){
				//swap hibyte/lobyte???
				lpbm[j<<1]=*(lp++);
				lpbm[(j<<1)+1]=*(lp++);
			}
			lpbm+=bmscan;
		}
	}else{
		ww=(w*tscrNow.ColorDepth+7)>>3;//lavaX3
		bmscan=bmTmp.BytesPerScanLine;
		for(i=0;i<h;i++){
			memcpy((unsigned char*)bmTmp.DIBSectionBitsPtr+i*bmscan,lp+i*ww,ww);
		}
	}
	bmTmp.PaintPicture(bmTmp2.hDC,0,0);
	pWriteBlockTmp2(x,y,w,h,t);
}

void pGetBlock(int x,int y,int w,int h,int t,unsigned char* lp){//4-color???
	int i,ww;
	int bmscan;
	if(w<=0||h<=0) return;
	x&=0xfffffff8;
	w&=0xfffffff8;
	if(t&0x40)
		bm.PaintPicture(bmTmp.hDC, 0, 0, w, h, x, y);
	else
		bmbuf.PaintPicture(bmTmp.hDC, 0, 0, w, h, x, y);
	ww=(w*tscrNow.ColorDepth+7)>>3;//lavaX3
	bmscan=bmTmp.BytesPerScanLine;
	for(i=0;i<h;i++){
		memcpy(lp+i*ww,(unsigned char*)bmTmp.DIBSectionBitsPtr+i*bmscan,ww);
	}
}

void pWQXTextOut(int x,int y,unsigned char* lp,int t){
	int w,h;
	int sz;
	RECT r;
	r.left=0;
	r.top=0;
	sz=(t&128)?0:1;
	SelectObject(bmTmp2.hDC,hFnt[sz]);
	DrawText(bmTmp2.hDC,(LPCTSTR)lp,-1,&r,DT_SINGLELINE | DT_CALCRECT | DT_NOPREFIX);
	w=r.right-r.left;
	h=r.bottom-r.top;
	if(w<=0||h<=0) return;
	if(w>512) w=512;
	if(h>512) h=512;
	r.left=0;
	r.top=0;
	r.right=w;
	r.bottom=h;
	if(nGVMVersion!=3 && nBkMode==0){//transparent
		HDC hdc;
		hdc=(t&64)?bm.hDC:bmbuf.hDC;
		SetBkMode(hdc,TRANSPARENT);
		if(tscrNow.ColorDepth==1)
			SetTextColor(hdc,0);
		else
			SetTextColor(hdc,pColor(nFgColor));
		SelectObject(hdc,hFnt[sz]);
		r.left=x;
		r.top=y;
		r.right+=x;
		r.bottom+=y;
		DrawText(hdc,(LPCTSTR)lp,-1,&r,DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
		if(t&64){
			pUpdateG();
			redrawDirty=1;
		}else{
			pUpdateGBuf();
		}
	}else{//opaque
		SetBkMode(bmTmp2.hDC,OPAQUE);
		if(tscrNow.ColorDepth==1){
			SetBkColor(bmTmp2.hDC,0xffffff);
			SetTextColor(bmTmp2.hDC,0);
		}else{
			SetBkColor(bmTmp2.hDC,pColor(nBkColor));
			SetTextColor(bmTmp2.hDC,pColor(nFgColor));
		}
		DrawText(bmTmp2.hDC,(LPCTSTR)lp,-1,&r,DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
		pWriteBlockTmp2(x,y,w,h,t);
	}
}

//modified!!
void pDrawLine(int x,int y,int x2,int y2,int t){
	HDC hdc;
	HPEN hpn;
	hdc=(t&64)?bmbuf.hDC:bm.hDC;
	switch(t&3){
	case 0://white
		if(tscrNow.ColorDepth==1)
			hpn=CreatePen(0,1,0xffffff);
		else
			hpn=CreatePen(0,1,pColor(nBkColor));
		hpn=(HPEN)SelectObject(hdc,hpn);
		MoveToEx(hdc, x, y, NULL);
		LineTo(hdc, x2, y2);
		LineTo(hdc, x2+1, y2+1);//new!!
		DeleteObject(SelectObject(hdc,hpn));
		break;
	case 1://black
		if(tscrNow.ColorDepth==1 && nGVMVersion!=2)
			hpn=CreatePen(0,1,0);
		else
			hpn=CreatePen(0,1,pColor(nFgColor));
		hpn=(HPEN)SelectObject(hdc,hpn);
		MoveToEx(hdc, x, y, NULL);
		LineTo(hdc, x2, y2);
		LineTo(hdc, x2+1, y2+1);//new!!
		DeleteObject(SelectObject(hdc,hpn));
		break;
	case 2://white
		SetROP2(hdc,R2_NOT);
		MoveToEx(hdc, x, y, NULL);
		LineTo(hdc, x2, y2);
		LineTo(hdc, x2+1, y2+1);//new!!
		SetROP2(hdc,R2_COPYPEN);
		break;
	}
	if(t&64){
		pUpdateGBuf();
	}else{
		pUpdateG();
		redrawDirty=1;
	}
}

void pDrawRect(int x,int y,int x2,int y2,int f,int t){
	HDC hdc;
	HBRUSH hbr;
	RECT r;
	int i;
	hdc=(t&64)?bmbuf.hDC:bm.hDC;
	//calc size
	if(x>x2){
		i=x;x=x2;x2=i;
	}
	if(y>y2){
		i=y;y=y2;y2=i;
	}
	switch(t&3){
	case 0:
	case 1:
		if(t&3){
			if(tscrNow.ColorDepth==1 && nGVMVersion!=2)
				hbr=CreateSolidBrush(0);
			else
				hbr=CreateSolidBrush(pColor(nFgColor));
		}else{
			if(tscrNow.ColorDepth==1)
				hbr=CreateSolidBrush(0xffffff);
			else
				hbr=CreateSolidBrush(pColor(nBkColor));
		}
		r.left=x;
		r.top=y;
		r.right=x2+1;
		r.bottom=y2+1;
		if(f&1)//fill
			FillRect(hdc,&r,hbr);
		else
			FrameRect(hdc,&r,hbr);
		DeleteObject(hbr);
		break;
	case 2:
		if(f&1){//fill
			BitBlt(hdc,x,y,x2-x+1,y2-y+1,0,0,0,DSTINVERT);
		}else{
			BitBlt(hdc, x + 1, y, x2 - x - 1, 1, 0, 0, 0, DSTINVERT);
			BitBlt(hdc, x, y + 1, 1, y2 - y - 1, 0, 0, 0, DSTINVERT);
			BitBlt(hdc, x + 1, y2, x2 - x - 1, 1,0, 0, 0, DSTINVERT);
			BitBlt(hdc, x2, y + 1, 1, y2 - y - 1,0, 0, 0, DSTINVERT);
		}
		break;
	default://error!
		return;
	}
	if(t&64){
		pUpdateGBuf();
	}else{
		pUpdateG();
		redrawDirty=1;
	}
}

void pDrawEllipse(int x,int y,int a,int b,int f,int t){
	HDC hdc;
	HBRUSH hbr;
	HPEN hpn;
	int clr;
	hdc=(t&64)?bmbuf.hDC:bm.hDC;
	if(f&1){//fill
		switch(t&3){
		case 0://white
			clr=(tscrNow.ColorDepth==1)?0xffffff:pColor(nBkColor);
			hbr=CreateSolidBrush(clr);
			hpn=CreatePen(0,1,clr);
			break;
		case 2://invert
			SetROP2(hdc,R2_NOT);
		case 1://black
			clr=(tscrNow.ColorDepth==1 && nGVMVersion!=2)?0:pColor(nFgColor);
			hbr=CreateSolidBrush(clr);
			hpn=CreatePen(0,1,clr);
			break;
		default:return;//error!
		}
	}else{//border
		switch(t&3){
		case 0://white
			clr=(tscrNow.ColorDepth==1)?0xffffff:pColor(nBkColor);
			hpn=CreatePen(0,1,clr);
			break;
		case 2://invert
			SetROP2(hdc,R2_NOT);
		case 1://black
			clr=(tscrNow.ColorDepth==1 && nGVMVersion!=2)?0:pColor(nFgColor);
			hpn=CreatePen(0,1,clr);
			break;
		default:return;//error!
		}
		hbr=(HBRUSH)GetStockObject(NULL_BRUSH);
	}
	hbr=(HBRUSH)SelectObject(hdc,hbr);
	hpn=(HPEN)SelectObject(hdc,hpn);
	Ellipse(hdc, x - a, y - b, x + a, y + b);
	DeleteObject(SelectObject(hdc,hbr));
	DeleteObject(SelectObject(hdc,hpn));
	SetROP2(hdc,R2_COPYPEN);
	if(t&64){
		pUpdateGBuf();
	}else{
		pUpdateG();
		redrawDirty=1;
	}
}

void pFillArea(HDC hdc,int x,int y){
	//winCE doesn't have this function!!
	HBRUSH k;
	int clr;
	clr=GetPixel(hdc,x,y);
	k = CreateSolidBrush((tscrNow.ColorDepth==1 && nGVMVersion!=2)?0:pColor(nFgColor));
	k = (HBRUSH)SelectObject(hdc, k);
	ExtFloodFill (hdc, x, y, clr, FLOODFILLSURFACE);
	k = (HBRUSH)SelectObject(hdc, k);
	DeleteObject(k);
}

int pWQXGetPixel(cDibSection& bm,int i,int j){
	if(tscrNow.ColorDepth==1){
		return GetPixel(bm.hDC,i,j)?0:1;
	}else{
		//check pt is in region
		if(i>=0&&j>=0&&i<tscrNow.Width&&j<tscrNow.Height){
			j *= bm.BytesPerScanLine;
			switch(tscrNow.ColorDepth){
			case 4:
				j+=(i>>1);
				j=*((unsigned char*)bm.DIBSectionBitsPtr + j);
				if(i&1)
					i=j&0xf;
				else
					i=(j&0xf0)>>4;
				break;
			case 8:
				i=*((unsigned char*)bm.DIBSectionBitsPtr + (j+i));
				break;
			case 16:
				i=*((unsigned short*)((unsigned char*)bm.DIBSectionBitsPtr + j) + i);
				break;
			default:
				i=0;
			}
		}else{
			i=0;
		}
		return i;
	}
}

//GVM2 only:savescreen/savergn
int pWQXSaveScreen(int id,int x,int y,int w,int h){
	HDC hdc;
	if(id<0 || id>MAXRGN) return 0;
	if(lpbmSaveScr[id]!=NULL){
		if(lpbmSaveScr[id]->Width()!=w || lpbmSaveScr[id]->Height()!=h){
			if(!pCreateBmp2(*lpbmSaveScr[id],w,h)) return 0;
		}
	}else{
		lpbmSaveScr[id]=new cDibSection;
		if(lpbmSaveScr[id]==NULL) return 0;
		if(!pCreateBmp2(*lpbmSaveScr[id],w,h)) return 0;
	}
	hdc=nLCDMode?bm.hDC:bmbuf.hDC;
	BitBlt(lpbmSaveScr[id]->hDC,0,0,w,h,hdc,x,y,SRCCOPY);
	return 1;
}

//GVM2 only:showscreen/showrgn
int pWQXShowScreen(int id,int x,int y,int w,int h,int bCheckSize){
	HDC hdc;
	if(id<0 || id>MAXRGN) return 0;
	if(lpbmSaveScr[id]==NULL) return 0;
	if(bCheckSize){
		if(lpbmSaveScr[id]->Width()!=w || lpbmSaveScr[id]->Height()!=h) return 0;
	}else{
		w=lpbmSaveScr[id]->Width();
		h=lpbmSaveScr[id]->Height();
	}
	hdc=nLCDMode?bm.hDC:bmbuf.hDC;
	BitBlt(hdc,x,y,w,h,lpbmSaveScr[id]->hDC,0,0,SRCCOPY);
	if(nLCDMode) redrawDirty=1;
	return 1;
}

//GVM2 only:freergn
void pWQXFreeScreen(int id){
	if(id<0 || id>MAXRGN) return;
	if(id){
		if(lpbmSaveScr[id]){
			lpbmSaveScr[id]->ClearUp();
			delete lpbmSaveScr[id];
			lpbmSaveScr[id]=NULL;
		}
	}else{
		for(id=1;id<=MAXRGN;id++){
			if(lpbmSaveScr[id]){
				lpbmSaveScr[id]->ClearUp();
				delete lpbmSaveScr[id];
				lpbmSaveScr[id]=NULL;
			}
		}
	}
}

//fix the bug!!!
void pReplacePath(char* s){
	for(;*s;s++){
		if(*s == '/') *s = '\\';
	}
}

//WQX:check if it's out of VM directory
int pCheckPath(char* s){
	char *s1;
	int bIsDirStart=1;
	if(*s == '/' || *s == '\\'){//absolute path
		sbuf[0]='/';
		s1=sbuf+1;
		s++;
	}else{
		strcpy(sbuf,CPath);
		s1=sbuf+strlen(sbuf);
	}
	//start check
	while(*s){
		if(bIsDirStart && *s == '.'){//change directory
				if(*(s+1) == '.'){//up one level
					if(*(s1-1)=='/') s1--;
					for(;;){
						s1--;
						if((unsigned int)s1 < (unsigned int)sbuf)
							return 0; //exploit!!
						if(*s1 == '/'){
							//s1++;
							break;
						}
					}
				}//else{
				//current directory,do nothing
				//}
				//ignore following text
				for(;;s++){
					if(*s == '/' || *s == '\\') break;
					else if(!(*s)){//EOF
						s--;
						break;
					}
				}
				bIsDirStart=1;
		}else{
			if(*s == '/' || *s == '\\'){
				*(s1++) = '/';
				bIsDirStart=1;
			}else{
				*(s1++) = *s;
				bIsDirStart=0;
			}
		}
		s++;
	}
	*s1=0;
	return 1;
}

//WQX:change directory
int pChDir(char *s){
	int i;
	char sTemp[256];
	if(!pCheckPath(s)) return 0;
	i=strlen(sbuf);
	if(!i || sbuf[i-1]!='/'){
		sbuf[i]='/';
		sbuf[i+1]=0;
	}
	strcpy(sTemp,RPath);
	strcat(sTemp,sbuf);
	pReplacePath(sTemp);
	i=GetFileAttributes(sTemp);
	if(i==-1 || !(i&FILE_ATTRIBUTE_DIRECTORY)) return 0;
	//ok!
	strcpy(CPath,sbuf);
	return 1;
}

//WQX:get file name (private function)
int pGetFileName(char *s){
	char sTemp[256];
	if(!pCheckPath(s)) return 0;
	strcpy(sTemp,RPath);
	strcat(sTemp,sbuf);
	pReplacePath(sTemp);
	strcpy(sbuf,sTemp);
	return 1;
}

//WQX:file list !!!!
//TODO:GVM2 Version Error !!!!
int pFileList(char* sDir,char* s,char* sFilter){
	int i,ii;
	//convert current path
	if(!pGetFileName(sDir)) return 0;
	//add backslash
	i=strlen(sbuf);
	if(!i || sbuf[i-1]!='\\'){
		sbuf[i++]='\\';
		sbuf[i]=0;//error!!
	}
	//add string
	strcat(sbuf,sFilter);
	//get file count
	int m=0;
	int IsRoot=!strcmp(sDir,"/");
	WIN32_FIND_DATA tFindData;
	HANDLE hFind;
	if((hFind=FindFirstFile(sbuf,&tFindData))==NULL)//error!!
		return 0;
	do{
		if(strlen(tFindData.cFileName)<=20 &&
			strcmp(tFindData.cFileName,".") &&
			(!IsRoot || strcmp(tFindData.cFileName,"..")))
			m++;
	}while(FindNextFile(hFind,&tFindData));
	FindClose(hFind);
	if(!m) return 0;//no files!?
	//allocate memory
	char (*fs)[][32]=(char (*)[][32])malloc(m<<5);//MAX_PATH
	i=0;
	hFind=FindFirstFile(sbuf,&tFindData);
	do{
		if(strlen(tFindData.cFileName)<=20 &&
			strcmp(tFindData.cFileName,".") &&
			(!IsRoot || strcmp(tFindData.cFileName,"..")))
			strcpy((*fs)[i++],tFindData.cFileName);
	}while(FindNextFile(hFind,&tFindData));
	FindClose(hFind);
	//show list!!!
	int oldtop=0,oldi=0;
	int top=1;
	int nScrTypeOld=ScrType;
	ScrType=0;
	i=1;
	while(!bAbort){
		//getchar
		if(KeyPr){
			ii=KeyPr;
			KeySt[KeyPr]=2;
			KeyPr=0;
			//check
			if(ii==27){//esc
				i=0;
				*s=0;
				break;
			}else if(ii==13){//enter
				strcpy(s,(*fs)[i-1]);
				break;
			}else if(ii==((nGVMVersion==2)?0x15:20)){//up
				if(i>1){
					i--;
					if(top>i) top=i;
				}
			}else if(ii==((nGVMVersion==2)?0x17:21)){//down
				if(i<m){
					i++;
					if(top<i-4) top=i-4;
				}
			}else if(ii==((nGVMVersion==2)?0x18:19)){//pgup
				i-=5;
				if(i<1) i=1;
				top-=5;
				if(top<1) top=1;
			}else if(ii==((nGVMVersion==2)?0x19:14)){//pgdn
				i+=5;
				if(i>m) i=m;
				if(top<i-4) top+=5;
			}
		}
		//redraw
		if(oldtop!=top || oldi!=i){
			oldtop=top;
			oldi=i;
			//draw string
			memset(&gd[TBUF],0,100);
			for(ii=0;ii<5;ii++){
				if(ii+top>m) break;//out of range
				strcpy((char*)&gd[TBUF+20*ii],(*fs)[ii+top-1]);
			}
			pCls(bm.hDC);
			pUpdateLCDX(0,0);
			//draw select
			BitBlt(bm.hDC,0,(i-top)<<4,160,16,0,0,0,DSTINVERT);
			//redraw!!
			redrawDirty=1;
		}
		Sleep(10);
		pDoSomething();
	}
	ScrType=nScrTypeOld;
	//free memory
	free(fs);
	return i;
}

int pWQXPtInRect(int x,int y,int x2,int y2,int xx,int yy){
	int i;
	if(x>x2){
		i=x;x=x2;x2=i;
	}
	if(y>y2){
		i=y;y=y2;y2=i;
	}
	return (xx>=x&&xx<=x2&&yy>=y&&yy<=y2)?1:0;
}

//unknown system function!!!
void pSystemFuncErr(int lp,int len,int flags){
	int i;
	unsigned int j=0;
	if(len>4) len=4;
	for(i=0;i<len;i++){
		j<<=8;
		j+=fd[lp+i];
	}
	//error message!!!
	sprintf(sbuf,"Unknown P-Code &H%X (len=%d) at %d (&H%X), flags=%d (&H%X)",j,len,lp,lp,flags,flags);
	GVM1Err(sbuf);
	bAbort=1;
}

//must be in another thread;
void pRun(){
	int i;
	//check
	if(bRun) return;
	if(fd==NULL || fm<=16) return;
	//init
	bRun=1;
	bAbort=0;
	bBreak=0;
	//init
	eip=(nGVMVersion==2)?0x30:0x10;
	esp=0;
	ebp=0;
	ebp2=0;
	memset(gd,0,70000);
	memset(stk,0,65536);
	strcpy(CPath,"/");
	lpStrBuf=STRBUF;
	RndSeed=0;
	ScrType = 0;
	lpScrText = 0;
	nTickCount0=timeGetTime();//GetTickCount();
	//init key
	memset(KeySt,0,128);
	KeyPr=0;
	*(int*)&tCursorPos=0;
	MouseSt=0;
	//init file
	pCloseAll();
	//reset bitmap
	memcpy(&tscrNow,&tscrFileDef,sizeof(typeScreen));
	pApplyClrDepth();
	redrawDirty=1;
	//init mode (GVM2)
	nBkMode=1;//opaque
	nLCDMode=1;//draw to screen
	//'start!
	lpCaption="[Run]";
	while(!bAbort){
		if(!pStep()) break;
		pDoSomething();
		// 金山游调
		if(tJSYT.Count>0 && tJSYT.item){
			for(i=0;i<tJSYT.Count;i++){
				if(tJSYT.item[i].enabled){
					switch(tJSYT.item[i].type){
					case 1://byte
						gd[tJSYT.item[i].address]=(unsigned char)tJSYT.item[i].value;
						break;
					case 2://int
						*(short*)&gd[tJSYT.item[i].address]=(short)tJSYT.item[i].value;
						break;
					default:
						*(int*)&gd[tJSYT.item[i].address]=tJSYT.item[i].value;
					}
				}
			}
		}
	}
	//'stop!
	fRedraw();
	//clear up file
	pCloseAll();
	//FreeRgn();
	for(i=0;i<=MAXRGN;i++){
		if(lpbmSaveScr[i]){
			lpbmSaveScr[i]->ClearUp();
			delete lpbmSaveScr[i];
			lpbmSaveScr[i]=NULL;
		}
	}
	//stop sound
	if(mus!=NULL)
		mus->CloseSong();
	//over
	bRun=0;
	lpCaption="[Terminated]";
	if(hThreadRun){
		CloseHandle(hThreadRun);
		hThreadRun=NULL;
	}
}

//must be in another thread;
int pSystemFunc(unsigned char op){
	int i=0,j=0;
	switch(op){
	case 128://putchar
		if(nGVMVersion!=2 && tscrNow.ScreenType==0x12){
			pTextOverflow(1);
			gd[TBUF+(lpScrText++)]=stk[--esp];
			pUpdateLCDX(0,0);
			pUpdateG();
			redrawDirty=1;
		}else{
			esp--;
		}
		break;
	case 196://getword
		//TODO:
		esp--;
	case 129://getchar
		while((!KeyPr)&&(!bAbort)){
			Sleep(10);
			pDoSomething();
		}
		stk[esp++]=KeyPr;
		KeySt[KeyPr]=2;
		KeyPr=0;
		break;
	case 130://printf
		i=(unsigned char)stk[esp-1];//argument count!
		j=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-i-1]);
		mysprintf((char*)&gd[j],esp-i,i-1,sbuf);
		if(nGVMVersion!=2 && tscrNow.ScreenType==0x12)
			PrintString(sbuf);
		esp-=i+1;
		break;
	case 131://strcpy
		j=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		strcpy((char*)&gd[i],(char*)&gd[j]);
		break;
	case 132://strlen
		stk[esp-1]=strlen((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])]);
		break;
	case 133://SetScreen
		i=stk[--esp]&1;
		lpScrText=0;
		ScrType=i;
		memset(&gd[TBUF],0,156);
		pCls(bm.hDC);//modified!
		pUpdateG();
		redrawDirty=1;
		break;
	case 134://updatelcd
		i=stk[--esp];
		if(nGVMVersion!=2 && tscrNow.ScreenType==0x12)
			pUpdateLCD(i);
		break;
	case 135://delay
		i=(unsigned short)stk[--esp];
		if(tSet.nDelayTime>0){//no delay?
			if(tSet.nDelayTime!=1000)
				i=(((unsigned int)i)*((unsigned int)tSet.nDelayTime))/1000;
			j=timeGetTime();//GetTickCount();
			while((unsigned int)(timeGetTime()/*GetTickCount()*/-j)<(unsigned int)i && !bAbort){
				Sleep(1);
				pDoSomething();
			}
		}
		break;
	case 136://writeblock
		pWriteBlock(stk[esp - 6], stk[esp - 5], stk[esp - 4], stk[esp - 3], stk[esp - 2],gd+(unsigned short)/*pGetAbsoluteAddr*/(stk[esp - 1]));
		esp-=6;
		break;
	case 137://refresh
		bmbuf.PaintPicture(bm.hDC,0,0);
		pUpdateG();
		redrawDirty=1;
		break;
	case 138://textout
		pWQXTextOut(stk[esp - 4], stk[esp - 3],gd+(unsigned short)/*pGetAbsoluteAddr*/(stk[esp - 2]),stk[esp-1]);
		esp-=4;
		break;
	case 139://block
	case 140://rectangle
		pDrawRect(stk[esp - 5], stk[esp - 4], stk[esp - 3], stk[esp - 2],140-op,stk[esp - 1] ^ 64);//| 64); //????
		esp-=5;
		break;
	case 141://exit
		esp--;
		return 0;
	case 142://clearscreen
		pCls(bmbuf.hDC);//modified!!
		pUpdateGBuf();
		break;
	case 143://abs
		if (stk[esp - 1] < 0)  stk[esp - 1] = -stk[esp - 1];
		break;
	case 144://rand
		RndSeed = RndSeed * 22695477 +1;
		stk[esp++]=(RndSeed>>16)&0x7fff;
		break;
	case 145://srand
		RndSeed=stk[--esp];
		break;
	case 146://locate
		j=(unsigned char)stk[--esp];
		i=(unsigned char)stk[--esp];
		lpScrText=j+i*(ScrType?26:20);
		break;
	case 147://inkey
		stk[esp++] = KeyPr;
		if (KeyPr) {
			KeySt[KeyPr] = 2;
			KeyPr = 0;
		}
		break;
	case 148://point
		j=stk[esp-1];
		esp-=3;
		if(tscrNow.ColorDepth==1){
			switch(j&3){
			case 0:
				i=BLACKNESS;
				break;
			case 1:
				i=WHITENESS;
				break;
			case 2:
_label_Point_Invert:
				i=DSTINVERT;
				break;
			default://wrong arguments!!!
_label_Point_Wrong:
				eip++;
				return 1;
			}
			if(j&64){
				BitBlt(bmbuf.hDC,stk[esp],stk[esp+1],1,1,0,0,0,i);
				pUpdateGBuf();
			}else{
				BitBlt(bm.hDC,stk[esp],stk[esp+1],1,1,0,0,0,i);
				pUpdateG();
				redrawDirty=1;
			}
		}else{
			switch(j&3){
			case 0:
				i=pColor(nBkColor);
				break;
			case 1:
				i=pColor(nFgColor);
				break;
			case 2:
				goto _label_Point_Invert;
			default://wrong arguments!!!
				goto _label_Point_Wrong;
			}
			if(j&64){
				SetPixelV(bmbuf.hDC,stk[esp],stk[esp+1],i);
				pUpdateGBuf();
			}else{
				SetPixelV(bm.hDC,stk[esp],stk[esp+1],i);
				pUpdateG();
				redrawDirty=1;
			}			
		}
		break;
	case 149://getpoint
		j=stk[--esp];//y
		i=stk[esp-1];//x
		stk[esp-1]=pWQXGetPixel(bm,i,j);
		break;
	case 150://line
		pDrawLine(stk[esp - 5], stk[esp - 4], stk[esp - 3], stk[esp - 2], stk[esp - 1]);
		esp-=5;
		break;
	case 151://box
		pDrawRect(stk[esp-6],stk[esp - 5], stk[esp - 4], stk[esp - 3], stk[esp - 2], stk[esp - 1]);
		esp-=6;
		break;
	case 152://circle
		pDrawEllipse(stk[esp-5],stk[esp - 4], stk[esp - 3], stk[esp - 3], stk[esp - 2], stk[esp - 1]);
		esp-=5;
		break;
	case 153://ellipse
		pDrawEllipse(stk[esp-6],stk[esp - 5], stk[esp - 4], stk[esp - 3], stk[esp - 2], stk[esp - 1]);
		esp-=6;
		break;
	case 154://beep :-3
		//VB beep !!
		MessageBeep(MB_OK);
		break;
	case 155:stk[esp-1]=isalnum(stk[esp-1]);break;
	case 156:stk[esp-1]=isalpha(stk[esp-1]);break;
	case 157:stk[esp-1]=iscntrl(stk[esp-1]);break;
	case 158:stk[esp-1]=isdigit(stk[esp-1]);break;
	case 159:stk[esp-1]=isgraph(stk[esp-1]);break;
	case 160:stk[esp-1]=islower(stk[esp-1]);break;
	case 161:stk[esp-1]=isprint(stk[esp-1]);break;
	case 162:stk[esp-1]=ispunct(stk[esp-1]);break;
	case 163:stk[esp-1]=isspace(stk[esp-1]);break;
	case 164:stk[esp-1]=isupper(stk[esp-1]);break;
	case 165:stk[esp-1]=isxdigit(stk[esp-1]);break;
	case 166://strcat
		j=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		strcat((char*)&gd[i],(char*)&gd[j]);
		break;
	case 167://strchr
		j=stk[--esp];
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
		j=(int)strchr((char*)&gd[i],j);
		if(j) j-=(int)gd;
		stk[esp-1]=j;
		break;
	case 168://strcmp
		j=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
		stk[esp-1]=strcmp((char*)&gd[i],(char*)&gd[j]);
		break;
	case 169://strstr
		j=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
		j=(int)strstr((char*)&gd[i],(char*)&gd[j]);
		if(j) j-=(int)gd;
		stk[esp-1]=j;
		break;
	case 170:stk[esp-1]=tolower(stk[esp-1]);break;
	case 171:stk[esp-1]=toupper(stk[esp-1]);break;
	case 172://memset
		memset(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-3])],(unsigned char)stk[esp-2],(unsigned short)stk[esp-1]);
		esp-=3;
		break;
	case 173://memcpy
		memcpy(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-3])],&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-2])],(unsigned short)stk[esp-1]);
		esp-=3;
		break;
	case 189://memmove
		memmove(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-3])],&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-2])],(unsigned short)stk[esp-1]);
		esp-=3;
		break;
	case 174://fopen
		j=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
		if(!pGetFileName((char*)&gd[i])) i=0;
		else{
			i=pFreeFile();
			if(i){
				switch((char)gd[j]){
				case 'r':
					if(strchr((char*)&gd[j],'+'))
						wqxf[i]=fopen(sbuf,"rb+");
					else
						wqxf[i]=fopen(sbuf,"rb");
					if(wqxf[i]==NULL) i=0;
					break;
				case 'w':
					if(strchr((char*)&gd[j],'+'))
						wqxf[i]=fopen(sbuf,"wb+");
					else
						wqxf[i]=fopen(sbuf,"wb");
					if(wqxf[i]==NULL) i=0;
					break;
				case 'a':
					if(strchr((char*)&gd[j],'+'))
						wqxf[i]=fopen(sbuf,"ab+");
					else
						wqxf[i]=fopen(sbuf,"ab");
					if(wqxf[i]==NULL) i=0;
					break;
				default:
					i=0;
					break;
				}
			}
		}
		stk[esp-1]=i;
		break;
	case 175://fclose
		i=(unsigned char)stk[--esp];
		if(wqxf[i]){
			fclose(wqxf[i]);
			wqxf[i]=NULL;
		}
		break;
	case 176://fread
		i=(unsigned char)stk[--esp];//fileid
		j=(unsigned short)stk[--esp];//count
		esp--;
		if(wqxf[i]) i=fread(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])],1,j,wqxf[i]);
		else i=0;
		stk[esp-1]=i;
		break;
	case 177://fwrite
		i=(unsigned char)stk[--esp];//fileid
		j=(unsigned short)stk[--esp];//count
		esp--;
		if(wqxf[i]) i=fwrite(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])],1,j,wqxf[i]);
		else i=0;
		stk[esp-1]=i;
		break;
	case 178://fseek
		//VC6:
		//If successful, fseek returns 0. Otherwise, it returns a nonzero value.
		i=stk[--esp]&3;//base
		esp--;
		j=(unsigned char)stk[esp-1];//fileid
		if(wqxf[j]){
			stk[esp-1]=ftell(wqxf[j]);
			if(fseek(wqxf[j],stk[esp],i))
				stk[esp-1]=-1;//error!!
		}else{
			stk[esp-1]=-1;
		}
		break;
	case 179://ftell
		i=(unsigned char)stk[esp-1];//fileid
		if(wqxf[i]) i=ftell(wqxf[i]);
		else i=0;
		stk[esp-1]=i;
		break;
	case 180://feof
		i=(unsigned char)stk[esp-1];//fileid
		if(wqxf[i]) i=feof(wqxf[i]);
		else i=0;
		stk[esp-1]=i;
		break;
	case 181://rewind
		i=(unsigned char)stk[--esp];//fileid
		if(wqxf[i]) rewind(wqxf[i]);
		break;
	case 182://getc-fgetc
		i=(unsigned char)stk[esp-1];//fileid
		if(wqxf[i]) i=fgetc(wqxf[i]);
		else i=-1;
		stk[esp-1]=i;
		break;
	case 183://putc-fputc
		i=(unsigned char)stk[--esp];//fileid
		if(wqxf[i]) i=fputc((unsigned char)stk[esp-1],wqxf[i]);
		else i=-1;
		stk[esp-1]=i;
		break;
	case 184://sprintf
		i=(unsigned char)stk[esp-1];//argument count!
		//err??
		mysprintf((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-i])],esp-i+1,i-2,sbuf);
		strcpy((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-i-1])],sbuf);
		esp-=i+1;
		break;
	case 185://MkDir
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
		if(!pGetFileName((char*)&gd[i])) i=0;
		else{
			i=CreateDirectory(sbuf,NULL);
		}
		stk[esp-1]=i;
		break;
	case 186://Kill
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
		if(!pGetFileName((char*)&gd[i])) i=0;
		else{
			i=DeleteFile(sbuf);
		}
		stk[esp-1]=i;
		break;
	case 187://getms
		//TODO:virtual time
		GetLocalTime(&tTime);
		stk[esp++]=(((unsigned int)tTime.wMilliseconds)<<8)/1000;
		break;
	case 188://checkkey
		stk[esp-1]=(stk[esp-1]&0x80)?pCheckKey():KeySt[(unsigned char)stk[esp-1]];
		break;
	case 190://crc16
		esp--;
		stk[esp-1]=pCalcCRC(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])],(unsigned short)stk[esp]);
		break;
	case 191://secret
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);//lpStr
		j=(unsigned short)stk[--esp];//count
		pWQXSecret(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp])],j,&gd[i]);
		break;
	case 192://chdir
		stk[esp-1]=pChDir((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])]);
		break;
	case 193://filelist
		stk[esp-1]=pFileList(CPath,(char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])],(char*)"*");
		break;
	case 194://gettime
		//TODO:virtual time
		GetLocalTime(&tTime);
		i=(unsigned short)/*pGetAbsoluteAddr*/(stk[--esp]);//lp
		*(unsigned short*)&gd[i] = tTime.wYear;
		gd[i+2] = (unsigned char)tTime.wMonth;
		gd[i+3] = (unsigned char)tTime.wDay;
		gd[i+4] = (unsigned char)tTime.wHour;
		gd[i+5] = (unsigned char)tTime.wMinute;
		gd[i+6] = (unsigned char)tTime.wSecond;
		gd[i+7] = (unsigned char)tTime.wDayOfWeek;
		break;
	case 195://settime
		//TODO:virtual time
		esp--;
		break;
	case 197://xdraw
		i=(unsigned char)stk[--esp];
		switch(i){
			case 0:
				BitBlt(bmbuf.hDC, 0, 0, tscrNow.Width-1, tscrNow.Height, bmbuf.hDC, 1, 0, SRCCOPY);
				//clear
				pCls(bmbuf.hDC,tscrNow.Width-1,0,1,tscrNow.Height);
				break;
			case 1:
				BitBlt(bmbuf.hDC, 1, 0, tscrNow.Width-1, tscrNow.Height, bmbuf.hDC, 0, 0, SRCCOPY);
				//clear
				pCls(bmbuf.hDC,0,0,1,tscrNow.Height);
				break;
			case 2:
				BitBlt(bmbuf.hDC, 0, 0, tscrNow.Width, tscrNow.Height-1, bmbuf.hDC, 0, 1, SRCCOPY);
				//clear
				pCls(bmbuf.hDC,0,tscrNow.Height-1,tscrNow.Width,1);
				break;
			case 3:
				BitBlt(bmbuf.hDC, 0, 1, tscrNow.Width, tscrNow.Height-1, bmbuf.hDC, 0, 0, SRCCOPY);
				//clear
				pCls(bmbuf.hDC,0,0,tscrNow.Width,1);
				break;
			case 4:StretchBlt(bmbuf.hDC, 0, 0, tscrNow.Width, tscrNow.Height, bmbuf.hDC, 0, 0, -tscrNow.Width, tscrNow.Height, SRCCOPY);break;
			case 5:StretchBlt(bmbuf.hDC, 0, 0, tscrNow.Width, tscrNow.Height, bmbuf.hDC, 0, 0, tscrNow.Width, -tscrNow.Height, SRCCOPY);break;
			case 6:bmbuf.PaintPicture(bm.hDC,0,0);break;
		}
		pUpdateGBuf();
		break;
	case 198://releasekey
		i=(unsigned char)stk[--esp];
		if(i&0x80){
			memset(KeySt,0,128);
			KeyPr=0;
		}else{
			KeySt[i]=0;
		}
		break;
	case 199://getblock
		pGetBlock(stk[esp - 6], stk[esp - 5], stk[esp - 4], stk[esp - 3], stk[esp - 2],gd+(unsigned short)/*pGetAbsoluteAddr*/(stk[esp - 1]));
		esp-=6;
		break;
	case 200://sin
		stk[esp-1]=TheSin[(stk[esp-1]&0x7fff)%360];
		break;
	case 201://cos
		stk[esp-1]=TheSin[((stk[esp-1]&0x7fff)+90)%360];
		break;
	case 202://fillarea
		if(stk[--esp] & 0x40){//screen
			pFillArea(bm.hDC,stk[esp-2],stk[esp-1]);
			pUpdateG();
			redrawDirty=1;
		}else{//buf
			pFillArea(bmbuf.hDC,stk[esp-2],stk[esp-1]);
			pUpdateGBuf();
		}
		esp-=2;
		break;
/****************************** following functions are LavaX3/GVM1.1 ******************************/
	case 203:
		if(nGVMVersion==3){//SetGraphMode
			i=(unsigned char)stk[esp-1];
			switch(i){
			case 0:
			case 1:
			case 4:
			case 8:
				stk[esp-1]=tscrNow.ColorDepth;
				if(!i) break;
				tscrNow.ColorDepth=i;
				pApplyClrDepth();
				redrawDirty=1;
				break;
			default:
				stk[esp-1]=0;
			}
		}else{
			goto _label_SetFgColor;
		}
		break;
	case 204://SetBgColor
		i=stk[--esp];
		if(nGVMVersion==3)
			i &= (1<<tscrNow.ColorDepth)-1;
		nBkColor=i;
		break;
	case 205:
		if(nGVMVersion==3){//SetFgColor
_label_SetFgColor:
			i=stk[--esp];
			if(nGVMVersion==3)
				i &= (1<<tscrNow.ColorDepth)-1;
			nFgColor=i;
		}else{//SetBkMode
			nBkMode=stk[--esp];
		}
		break;
	case 206:
		if(nGVMVersion==3){//SetList
			//TODO:
			esp-=2;
		}else{//SetFillColor (undocumented)
			nFillColor=stk[--esp];
		}
		break;
	case 207://fade only in 4-bit color mode
		//argument=0-15
		//TODO:
		esp--;
		break;
	//case 208://exec unsupported!!!
	case 209://FindFile
		//TODO:
		esp-=2;
		stk[esp-1]=0;
		break;
	case 210://GetFileNum
		//TODO:
		stk[esp-1]=0;
		break;
	case 0xD3://system function
		switch(stk[--esp]){
		case 0x14://PY2GB
			//TODO:
			esp-=2;
			stk[esp-1]=-1;
			break;
		case 0x1f://gettickcount
			stk[esp++]=timeGetTime()/*GetTickCount()*/-nTickCount0;
			break;
		default://err!!
			pSystemFuncErr(eip,1,stk[esp]);
			return 0;
		}
		break;
	case 0xD4://math function
		switch(stk[--esp]){
		case 0://[return a float(0x100)] (undocumented)
			stk[esp++]=0x100;
			break;
		case 1://itof
			goto _label_float_itof;
		case 2://fadd
			goto _label_float_fadd;
		case 3://fsub
			goto _label_float_fsub;
		case 4://fmul
			goto _label_float_fmul;
		case 5://fdiv
			goto _label_float_fdiv;
		case 6://ftoi
			goto _label_float_ftoi;
		case 7://sin
			*(float*)&stk[esp-1] = (float)sin(*(float*)&stk[esp-1]);
			break;
		case 8://cos
			*(float*)&stk[esp-1] = (float)cos(*(float*)&stk[esp-1]);
			break;
		case 9://tan
			*(float*)&stk[esp-1] = (float)tan(*(float*)&stk[esp-1]);
			break;
		case 0xA://asin
			*(float*)&stk[esp-1] = (float)asin(*(float*)&stk[esp-1]);
			break;
		case 0xB://acos
			*(float*)&stk[esp-1] = (float)acos(*(float*)&stk[esp-1]);
			break;
		case 0xC://atan
			*(float*)&stk[esp-1] = (float)atan(*(float*)&stk[esp-1]);
			break;
		case 0xD://sqrt
			*(float*)&stk[esp-1] = (float)sqrt(*(float*)&stk[esp-1]);
			break;
		case 0xE://exp
			*(float*)&stk[esp-1] = (float)exp(*(float*)&stk[esp-1]);
			break;
		case 0xF://log
			*(float*)&stk[esp-1] = (float)log(*(float*)&stk[esp-1]);
			break;
		case 0x10://atof
			i=(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]);
			*(float*)&stk[esp-1] = (float)atof((char*)&gd[i]);
			break;
		//case 0x11://ftoa (undocumented)
		//case 0x12://(undocumented)
		case 0x13://abs
			*(float*)&stk[esp-1] = (float)fabs(*(float*)&stk[esp-1]);
			break;
		default://err!!
			pSystemFuncErr(eip,1,stk[esp]);
			return 0;
		}
		break;
	case 0xD5://setpalette
		if(nGVMVersion==3){
			esp-=2;
			if(tscrNow.ColorDepth==8){
				i=pApplyPalette((unsigned char)stk[esp-1],(unsigned short)stk[esp],&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp+1])]);
			}else
				i=0;
			stk[esp-1]=i;
		}
		break;
/****************************** LavaX3 float functions!!!!!!!!!!!!!!! ******************************/
	case 0x54://itof
_label_float_itof:
		*(float*)&stk[esp-1] = (float)stk[esp-1];
		break;
	case 0x55://ftoi
_label_float_ftoi:
		stk[esp-1] = (int) *(float*)&stk[esp-1];
		break;
	case 0x57://float+int
	case 0x58://int+float
		i=esp-op+0x56;
		*(float*)&stk[i] = (float)stk[i];
	case 0x56://fadd
_label_float_fadd:
		esp--;
		*(float*)&stk[esp-1] += *(float*)&stk[esp];
		break;
	case 0x5A://float-int
	case 0x5B://int-float
		i=esp-op+0x59;
		*(float*)&stk[i] = (float)stk[i];
	case 0x59://fsub
_label_float_fsub:
		esp--;
		*(float*)&stk[esp-1] -= *(float*)&stk[esp];
		break;
	case 0x5D://float*int
	case 0x5E://int*float
		i=esp-op+0x5C;
		*(float*)&stk[i] = (float)stk[i];
	case 0x5C://fmul
_label_float_fmul:
		esp--;
		*(float*)&stk[esp-1] *= *(float*)&stk[esp];
		break;
	case 0x60://float/int
	case 0x61://int/float
		i=esp-op+0x5F;
		*(float*)&stk[i] = (float)stk[i];
	case 0x5F://fdiv
_label_float_fdiv:
		esp--;
		*(float*)&stk[esp-1] /= *(float*)&stk[esp];
		break;
	case 0x62://-float;
		*(float*)&stk[esp-1] = -(*(float*)&stk[esp-1]);
		break;
	case 0x63://float"<"
		esp--;
		stk[esp-1] = (*(float*)&stk[esp-1] < *(float*)&stk[esp])?-1:0;
		break;
	case 0x64://float">"
		esp--;
		stk[esp-1] = (*(float*)&stk[esp-1] > *(float*)&stk[esp])?-1:0;
		break;
	case 0x65://float"=="
		esp--;
		stk[esp-1] = (*(float*)&stk[esp-1] == *(float*)&stk[esp])?-1:0;
		break;
	case 0x66://float"!="
		esp--;
		stk[esp-1] = (*(float*)&stk[esp-1] != *(float*)&stk[esp])?-1:0;
		break;
	case 0x67://float"<="
		esp--;
		stk[esp-1] = (*(float*)&stk[esp-1] <= *(float*)&stk[esp])?-1:0;
		break;
	case 0x68://float">="
		esp--;
		stk[esp-1] = (*(float*)&stk[esp-1] >= *(float*)&stk[esp])?-1:0;
		break;
/****************************** unknown command !!!!!!!!!!!!!!!!!!!!! ******************************/
	default://err!!!
		pSystemFuncErr(eip,1,0);
		return 0;
	}
	eip++;
	return 1;
}

//fix the error function!!!
int pWQXShowImageFix(int& xdest,int& ydest,int xdestmax,int ydestmax,int& width,int& height,int& xsrc,int &ysrc,int xsrcmax,int ysrcmax){
	//check x size
	if(xsrc>=xsrcmax){
		return 0;//out of screen
	}else if(xsrc<0){
		xdest-=xsrc;
		width+=xsrc;
		xsrc=0;
	}
	if(xdest>=xdestmax){
		return 0;//out of screen
	}else if(xdest<0){
		xsrc-=xdest;
		width+=xdest;
		xdest=0;
	}
	if(xsrc+width>xsrcmax)
		width=xsrcmax-xsrc;
	if(xdest+width>xdestmax)
		width=xdestmax-xdest;
	if(width<0) return 0;
	//check y size
	if(ysrc>=ysrcmax){
		return 0;//out of screen
	}else if(ysrc<0){
		ydest-=ysrc;
		height+=ysrc;
		ysrc=0;
	}
	if(ydest>=ydestmax){
		return 0;//out of screen
	}else if(ydest<0){
		ysrc-=ydest;
		height+=ydest;
		ydest=0;
	}
	if(ysrc+height>ysrcmax)
		height=ysrcmax-ysrc;
	if(ydest+height>ydestmax)
		height=ydestmax-ydest;
	if(height<0) return 0;
	//ok!
	return 1;
}

//must be in another thread;
int pSystemFuncGVM2(unsigned char op){
	//int i=0,j=0;
	int x,y,w,h;
	eip++;
	switch(op){
	case 0x81:
		op=fd[eip];
		switch(op){
		case 0://143 abs
		case 1://144 rand
		case 2://145 srand
			return pSystemFunc(143+op);
		case 3://200 sin
		case 4://201 cos
			return pSystemFunc(197+op);
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	case 0x82:
		op=fd[eip];
		switch(op){
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
		case 10:
			//isXXXXX 155-165
			return pSystemFunc(155+op);
		case 0xB://170 tolower
		case 0xC://171 toupper
			return pSystemFunc((170-0xB)+op);
		case 0xD://129 getchar
			return pSystemFunc(129);
		case 0xE://147 inkey
			return pSystemFunc(147);
		case 0xF://198 releasekey
			return pSystemFunc(198);
		case 0x10://188 checkkey
			return pSystemFunc(188);
		case 0x11://getmousepos
			*(int*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])] = *(int*)&tCursorPos;
			stk[esp-1]=MouseSt;
			if(MouseSt==2) MouseSt=1;
			//mouseup=0
			//mousedown=1
			//mousemove=2
			break;
		case 0x12://ptinrect
			esp-=4;
			stk[esp-1]=pWQXPtInRect(stk[esp-1],stk[esp],stk[esp+1],stk[esp+2],(short)stk[esp+3],stk[esp+3]>>16);
			break;
		case 0x13://mouseinrect
			esp-=3;
			stk[esp-1]=pWQXPtInRect(stk[esp-1],stk[esp],stk[esp+1],stk[esp+2],tCursorPos.x,tCursorPos.y);
			break;
		case 0x14://hasmouse
			stk[esp++]=1;
			break;
		case 0x15://releasemouse (undocumented)
			KeySt[0xC]=0;
			MouseSt=0;//??
			break;
		//case 0x16://checkmouse (undocumented)
		//case 0x17://checkmousemsg (undocumented)
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	case 0x83:
		op=fd[eip];
		switch(op){
		case 0://166 strcat
		case 1://167 strchr
		case 2://168 strcmp
			return pSystemFunc(166+op);
		case 3://131 strcpy
		case 4://132 strlen
			return pSystemFunc((131-3)+op);
		case 5://169 strstr
			return pSystemFunc(169);
		case 6://172 memset
		case 7://173 memcpy
			return pSystemFunc((172-6)+op);
		case 8://189 memmove
			return pSystemFunc(189);
		case 9://184 sprintf
			return pSystemFunc(184);
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	case 0x84:
		op=fd[eip];
		switch(op){
		case 0://174 fopen
		case 1://175 fclose
		case 2://176 fread
		case 3://177 fwrite
		case 4://178 fseek
		case 5://179 ftell
			return pSystemFunc(174+op);
		case 6://182 getc
		case 7://183 putc
			return pSystemFunc((182-6)+op);
		case 8://180 feof
		case 9://181 rewind
			return pSystemFunc((180-8)+op);
		case 0xA://192 chdir
			return pSystemFunc(192);
		case 0xB://185 mkdir
		case 0xC://186 kill
			return pSystemFunc((185-0xB)+op);
		case 0xD://GetOpenFileName
			esp-=2;
			stk[esp-1]=pFileList((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])],
				(char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp+1])],
				(char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp])]);
			break;
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	case 0x85:
		op=fd[eip];
		switch(op){
		//case 0://SetDC (undocumented)
		//case 1://GetDC (undocumented)
		case 2://SetLCDMode
			nLCDMode=stk[--esp];
			break;
		case 3://SetFgColor
			nFgColor=stk[--esp];
			break;
		case 4://SetBkColor
			nBkColor=stk[--esp];
			break;
		case 5://SetFontSize
			ScrType=(stk[--esp]>12)?0:1;
			break;
		case 6://SetBkMode
			nBkMode=stk[--esp];
			break;
		case 7://SetFillColor (undocumented)
			nFillColor=stk[--esp];
			break;
		//case 8://SetFontBold (undocumented)
		//case 9://SetFontItalic (undocumented)
		//case 0xA://SetFont (undocumented)
		case 0xB://GetLCDMode
			stk[esp++]=nLCDMode;
			break;
		case 0xC://GetFgColor
			stk[esp++]=nFgColor;
			break;
		case 0xD://GetBkColor
			stk[esp++]=nBkColor;
			break;
		case 0xE://GetFontSize
			stk[esp++]=ScrType?12:16;
			break;
		case 0xF://GetBkMode
			stk[esp++]=nBkMode;
			break;
		case 0x10://GetFillColor (undocumented)
			stk[esp++]=nFillColor;
			break;
		//case 0x11://GetFontBold (undocumented)
		//case 0x12://GetFontItalic (undocumented)
		//case 0x13://GetFont (undocumented)
		case 0x14://ClearScreen
			if(nLCDMode)
				pCls(bm.hDC);
			else
				pCls(bmbuf.hDC);
			break;
		case 0x15://ClearScreenRange
			esp-=3;
			if(stk[esp]>stk[esp+2]){
				y=stk[esp+2];
				h=stk[esp]-stk[esp+2]+1;
			}else{
				y=stk[esp];
				h=stk[esp+2]-stk[esp]+1;
			}
			esp--;
			if(stk[esp]>stk[esp+2]){
				x=stk[esp+2];
				w=stk[esp]-stk[esp+2]+1;
			}else{
				x=stk[esp];
				w=stk[esp+2]-stk[esp]+1;
			}
			if(nLCDMode)
				pCls(bm.hDC,x,y,w,h);
			else
				pCls(bmbuf.hDC,x,y,w,h);
			break;
		case 0x16://point
			y=stk[--esp];
			x=stk[--esp];
			SetPixelV(nLCDMode?bm.hDC:bmbuf.hDC,x,y,pColor(nFgColor));
			break;
		case 0x17://getpoint
			y=stk[--esp];
			x=stk[esp-1];
			if(nLCDMode)
				stk[esp-1]=pWQXGetPixel(bm,x,y);
			else
				stk[esp-1]=pWQXGetPixel(bmbuf,x,y);
			break;
		case 0x18://line
			pDrawLine(stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-1],nLCDMode?1:0x41);
			esp-=4;
			break;
		case 0x19://hline
			pDrawLine(stk[esp-3],stk[esp-1],stk[esp-2],stk[esp-1],nLCDMode?1:0x41);
			esp-=3;
			break;
		case 0x1A://vline
			pDrawLine(stk[esp-3],stk[esp-2],stk[esp-3],stk[esp-1],nLCDMode?1:0x41);
			esp-=3;
			break;
		case 0x1B://rectangle
		case 0x25://rectanglenot
			x=(op==0x1B)?1:2;
			if(!nLCDMode) x|=0x40;
			pDrawRect(stk[esp-5],stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-1]?1:0,x);
			esp-=5;
			break;
		case 0x1C://circle
			pDrawEllipse(stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-2],stk[esp-1]?1:0,nLCDMode?1:0x41);
			esp-=4;
			break;
		case 0x1D://ellipse
			pDrawEllipse(stk[esp-5],stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-1]?1:0,nLCDMode?1:0x41);
			esp-=5;
			break;
		case 0x1E://refresh
			bmbuf.PaintPicture(bm.hDC,0,0);
			redrawDirty=1;
			break;
		case 0x1F://refreshrange
			esp-=3;
			if(stk[esp]>stk[esp+2]){
				y=stk[esp+2];
				h=stk[esp]-stk[esp+2]+1;
			}else{
				y=stk[esp];
				h=stk[esp+2]-stk[esp]+1;
			}
			esp--;
			if(stk[esp]>stk[esp+2]){
				x=stk[esp+2];
				w=stk[esp]-stk[esp+2]+1;
			}else{
				x=stk[esp];
				w=stk[esp+2]-stk[esp]+1;
			}
			bmbuf.PaintPicture(bm.hDC,x,y,w,h,x,y);
			redrawDirty=1;
			break;
		case 0x20://textout
			y=nLCDMode?0x41:1;
			if(!ScrType) y|=0x80;
			pWQXTextOut(stk[esp-3],stk[esp-2],gd+(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1]),y);
			esp-=3;
			break;
		case 0x21://charout
			x=(unsigned char)stk[esp-1];
			y=nLCDMode?0x41:1;
			if(!ScrType) y|=0x80;
			pWQXTextOut(stk[esp-3],stk[esp-2],(unsigned char*)&x,y);
			esp-=3;
			break;
		case 0x22://digitout
			_itoa(stk[esp-1],sbuf,10);
			y=nLCDMode?0x41:1;
			if(!ScrType) y|=0x80;
			pWQXTextOut(stk[esp-3],stk[esp-2],(unsigned char*)sbuf,y);
			esp-=3;
			break;
		//case 0x23://YbOut (undocumented)
		case 0x24://writeblock
			pWriteBlock(stk[esp-6],stk[esp-5],stk[esp-4],stk[esp-3],(stk[esp-1]&15)|(nLCDMode?0x40:0),gd+(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-2]));
			esp-=6;
			break;
		case 0x26://SaveScreen!!
			stk[esp-4]=pWQXSaveScreen(0,stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-1]);
			esp-=3;
			break;
		case 0x27://ShowScreen!!
			stk[esp-4]=pWQXShowScreen(0,stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-1],1);
			esp-=3;
			break;
		case 0x28://RGB16
			stk[esp-3] = (RGB_5bit[(unsigned char)stk[esp-3]]<<11) //red
				| (RGB_6bit[(unsigned char)stk[esp-2]]<<5) //green
				| RGB_5bit[(unsigned char)stk[esp-1]]; //blue
			esp-=2;
			break;
		case 0x29://SaveRgn!!
			y=0;
			for(x=1;x<=MAXRGN;x++){
				if(lpbmSaveScr[x]==NULL){
					y=x;
					break;
				}
			}
			if(y){
				if(!pWQXSaveScreen(y,stk[esp-4],stk[esp-3],stk[esp-2],stk[esp-1]))
					y=0;
			}
			stk[esp-4]=y;
			esp-=3;
			break;
		case 0x2A://ShowRgn!!
			stk[esp-3]=pWQXShowScreen(stk[esp-3],stk[esp-2],stk[esp-1],0,0,0);
			esp-=2;
			break;
		case 0x2B://FreeRgn!!
			pWQXFreeScreen(stk[--esp]);
			break;
		//case 0x2C://TextOutEx (undocumented)
		//case 0x2D://LoadFont (undocumented)
		//case 0x2E://DelFont (undocumented)
		case 0x2F://height
		case 0x30://width
			x=(unsigned short)stk[esp-1];
			y=0;
			if(tRes[x].lpRes!=NULL){
				if(tRes[x].lpRes->ResType==wqxRT_BITMAP){
					y=(op==0x30)?tRes[x].lpRes->Width:tRes[x].lpRes->Height;
				}
			}
			stk[esp-1]=y;
			break;
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	case 0x86:
		op=fd[eip];
		switch(op){
		case 0://PlaySndFile
			y=0;
			if(mus!=NULL && tSet.bPlaySound){
				if(pGetFileName((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])])){
					if(mus->OpenSong(sbuf)){
						mus->PlaySong();
						y=1;
					}
				}
			}
			stk[esp-1]=y;
			break;
		case 1://PlaySndID
			x=(unsigned short)stk[esp-1];
			y=0;
			if(tRes[x].lpRes!=NULL){
				if(tRes[x].lpRes->ResType==wqxRT_MP3){
					if(mus!=NULL && tSet.bPlaySound){
						if(mus->OpenSong((char*)&fd[tRes[x].lpRes->Offset],TRUE,0,tRes[x].lpRes->Size)){
							mus->PlaySong();
							y=1;
						}
					}
				}
			}
			stk[esp-1]=y;
			break;
		//case 2://PlaySndBuf (undocumented)
		case 3://StopSnd
			if(mus!=NULL) mus->StopSong();
			break;
		case 4://PauseSnd
			if(mus!=NULL) mus->PauseSong();
			break;
		case 5://ResumeSnd
			if(mus!=NULL && tSet.bPlaySound) mus->UnpauseSong();
			break;
		case 6://LoadString
			esp--;
			x=(unsigned short)stk[esp-1];
			y=0;
			if(tRes[x].lpRes!=NULL){
				if(tRes[x].lpRes->ResType==wqxRT_STRING){
					y=tRes[x].lpRes->Size;
					strcpy((char*)&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp])],(char*)&fd[tRes[x].lpRes->Offset]);
				}
			}
			stk[esp-1]=y;
			break;
		case 7://showimage
			x=(unsigned short)stk[esp-9];
			y=0;
			if(tRes[x].lpRes!=NULL){
				if(tRes[x].lpRes->ResType==wqxRT_BITMAP && tRes[x].lpbm!=NULL){
					w=(int)(nLCDMode?bm.hDC:bmbuf.hDC);
					if(pWQXShowImageFix(stk[esp-8],stk[esp-7],tscrNow.Width,tscrNow.Height,stk[esp-6],stk[esp-5],
						stk[esp-4],stk[esp-3],tRes[x].lpRes->Width,tRes[x].lpRes->Height)){//fix the error!!!
						if(stk[esp-2]){//transparentblt
							TransparentBlt((HDC)w,stk[esp-8],stk[esp-7],stk[esp-6],stk[esp-5],tRes[x].lpbm->hDC,stk[esp-4],stk[esp-3],stk[esp-6],stk[esp-5],pColor(stk[esp-1]));
						}else{
							tRes[x].lpbm->PaintPicture((HDC)w,stk[esp-8],stk[esp-7],stk[esp-6],stk[esp-5],stk[esp-4],stk[esp-3]);
						}
					}
					y=1;
					if(nLCDMode) redrawDirty=1;
				}
			}
			stk[esp-9]=y;
			esp-=8;
			break;
		case 8://bitblt
			x=(unsigned short)stk[esp-8];
			y=0;
			if(tRes[x].lpRes!=NULL){
				if(tRes[x].lpRes->ResType==wqxRT_BITMAP && tRes[x].lpbm!=NULL){
//					//check x size
//					w=stk[esp-3];//xsrc;
//					if(w>=tRes[x].lpRes->Width){
//						y=1;//out of screen
//					}else if(w<0){
//						stk[esp-7]-=w;//xdest
//						stk[esp-5]+=w;//width
//						stk[esp-3]=0;//xsrc
//						w=0;
//					}
//					if(w+stk[esp-5] /*width*/>tRes[x].lpRes->Width){
//						stk[esp-5]=tRes[x].lpRes->Width - w;//width
//					}
//					if(stk[esp-5] /*width*/<0)
//						y=1;
//					else if(stk[esp-5]>512)
//						stk[esp-5]=512;
//					//check y size
//					w=stk[esp-2];//ysrc;
//					if(w>=tRes[x].lpRes->Height){
//						y=1;//out of screen
//					}else if(w<0){
//						stk[esp-6]-=w;//ydest
//						stk[esp-4]+=w;//height
//						stk[esp-2]=0;//ysrc
//						w=0;
//					}
//					if(w+stk[esp-4] /*height*/>tRes[x].lpRes->Height){
//						stk[esp-4]=tRes[x].lpRes->Height - w;//height
//					}
//					if(stk[esp-4] /*height*/<0)
//						y=1;
//					else if(stk[esp-4]>512)
//						stk[esp-4]=512;
					if(!pWQXShowImageFix(stk[esp-7],stk[esp-6],tscrNow.Width/*512?*/,tscrNow.Height/*512?*/,stk[esp-5],stk[esp-4],
						stk[esp-3],stk[esp-2],tRes[x].lpRes->Width,tRes[x].lpRes->Height))
						y=1;
					//draw!!
					if(!y){
						//draw to bmTmp2
						tRes[x].lpbm->PaintPicture(bmTmp2.hDC,0,0,stk[esp-5],stk[esp-4],stk[esp-3],stk[esp-2]);
						//draw
						pWriteBlockTmp2(stk[esp-7],stk[esp-6],stk[esp-5],stk[esp-4],(stk[esp-1]&7)|(nLCDMode?0x40:0));
					}
					y=1;
				}
			}
			stk[esp-8]=y;
			esp-=7;
			break;
		case 9://GetSndStatus
			y=0;
			if(mus!=NULL){
				y=(mus->IsPlaying() && !mus->IsFinished())?1:0;
			}
			stk[esp++]=y;
			break;
		case 0xA://LoadData
			x=(unsigned short)stk[esp-4];
			y=0;
			if(tRes[x].lpRes!=NULL){
				w=stk[esp-3];//offset
				h=stk[esp-2];//size
				if(w+h> (int) tRes[x].lpRes->Size){
					h=tRes[x].lpRes->Size - w;
				}
				if(w<0 || h<=0) h=0;
				if(h){
					memcpy(&gd[(unsigned short)/*pGetAbsoluteAddr*/(stk[esp-1])],&fd[tRes[x].lpRes->Offset + w],h);
				}
				y=h;
			}
			stk[esp-4]=y;
			esp-=3;
			break;
		case 0xB://GetPlayElapsedTime (undocumented)
			y=0;
			if(mus!=NULL){
				if(mus->IsPlaying() && !mus->IsFinished()){
					y=mus->PlayedTime();
				}
			}
			stk[esp++]=y;
			break;
		//case 0xC://SetSndFile0 (undocumented)
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	case 0x87:
		op=fd[eip];
		switch(op){
		case 0://194 GetTime
		case 1://195 SetTime
			return pSystemFunc(194+op);
		case 2://GetYear
			GetLocalTime(&tTime);
			stk[esp++]=tTime.wYear;
			break;
		case 3://GetMonth
			GetLocalTime(&tTime);
			stk[esp++]=tTime.wMonth;
			break;
		case 4://GetDay
			GetLocalTime(&tTime);
			stk[esp++]=tTime.wDay;
			break;
		case 5://GetHour
			GetLocalTime(&tTime);
			stk[esp++]=tTime.wHour;
			break;
		case 6://GetMinute
			GetLocalTime(&tTime);
			stk[esp++]=tTime.wMinute;
			break;
		case 7://GetSecond
			GetLocalTime(&tTime);
			stk[esp++]=tTime.wSecond;
			break;
		case 8://SetYear
		case 9://SetMonth
		case 0xA://SetDay
		case 0xB://SetHour
		case 0xC://SetMinute
		case 0xD://SetSecond
			//TODO:
			esp--;
			break;
		case 0xE://135 delay
			return pSystemFunc(135);
		case 0xF://beep
			MessageBeep(MB_OK);
			break;
		case 0x10://msgbox
			//TODO:
			stk[esp-3]=1;
			esp-=2;
			break;
		case 0x11://exit
			esp--;
			return 0;
		case 0x12://187 getms
			return pSystemFunc(187);
		case 0x13://gettickcount
			stk[esp++]=timeGetTime()/*GetTickCount()*/-nTickCount0;
			break;
		default:
			pSystemFuncErr(eip-1,2,0);
			return 0;
		}
		break;
	default://err!!!
		pSystemFuncErr(eip-1,2,0);
		return 0;
	}
	eip++;
	return 1;
}

//must be in another thread;
int pStep(){
	int i,j;
	unsigned char op;
	if(eip<0 || eip>=fm){//out of range!!!
		sprintf(sbuf,"Instruction pointer out of range!!! eip=%d (&H%X)",eip,eip);
		GVM1Err(sbuf);
		return 0;
	}
	op=fd[eip];
	i=j=0;
	switch(op){
	case 0://nop
	case 0xff://EOF??
	case 68://#loadall ???
		eip++;
		break;
	case 0x41://init
		i=*(unsigned short*)&fd[eip+1];
		j=*(unsigned short*)&fd[eip+3];
		memcpy(gd+i,fd+(eip+5),j);
		eip+=j+5;
		break;
	case 64://end of code
		return 0;
	case 1://push1b
		stk[esp++]=fd[eip+1];
		eip+=2;
		break;
	case 2://push2b
		stk[esp++]=*(short*)&fd[eip+1];
		eip+=3;
		break;
	case 3://push4b
		stk[esp++]=*(int*)&fd[eip+1];
		eip+=5;
		break;
	case 14://'push1b local/global var
	case 15://'push2b local/global var
	case 16://'push4b local/global var
		i=ebp;
		op-=10;
	case 4:
	case 5:
	case 6:
		i+= *(unsigned short*)&fd[eip+1];
		if(op==4) stk[esp++]=gd[i];
		else if(op==5) stk[esp++]=*(short*)&gd[i];
		else stk[esp++]=*(int*)&gd[i];
		eip+=3;
		break;
	case 17://'push1b global/local var+pop4b
	case 18://'push2b global/local var+pop4b
	case 19://'push4b global/local var+pop4b
		i=ebp;
		op-=10;
	case 7:
	case 8:
	case 9:
		i+= *(unsigned short*)&fd[eip+1] + stk[esp-1];
		if(op==7) stk[esp-1]=gd[i];
		else if(op==8) stk[esp-1]=*(short*)&gd[i];
		else stk[esp-1]=*(int*)&gd[i];
		eip+=3;
		break;
	case 20://lea
	case 21:
	case 22:
		i=0x800000;
		op-=10;
	case 10:
	case 11:
	case 12:
		i |= (unsigned short)(*(unsigned short*)&fd[eip+1] + stk[esp-1]);
		stk[esp-1]=i|(64<<op);
		eip+=3;
		break;
	case 13://string
		eip++;
		i=strlen((char*)(fd+eip))+1;
		if(lpStrBuf+i>STRBUFE) lpStrBuf=STRBUF;
		memcpy(&gd[lpStrBuf],&fd[eip],i);
		stk[esp++]=lpStrBuf;
		lpStrBuf+=i;
		eip+=i;
		break;
	case 23://?
		stk[esp-1]=(unsigned short)(*(unsigned short*)&fd[eip+1] + (unsigned short)stk[esp-1]);
		eip+=3;
		break;
	case 24://?
		//stk[esp-1]=(unsigned short)(*(unsigned short*)&fd[eip+1] + (unsigned short)stk[esp-1]) | 0x800000;
		stk[esp-1]=(unsigned short)(*(unsigned short*)&fd[eip+1] + (unsigned short)stk[esp-1] + (unsigned short)ebp);
		eip+=3;
		break;
	case 25://absoulute address
		stk[esp++]=(unsigned short)(*(unsigned short*)&fd[eip+1] + (unsigned short)ebp);
		eip+=3;
		break;
	case 0x1a:
		stk[esp++]=TBUF;
		eip++;
		break;
	case 0x1b:
		stk[esp++]=GRAPH;
		eip++;
		break;
	case 66:
		stk[esp++]=GBUF;
		eip++;
		break;
	case 69:
		stk[esp-1] += *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 70:
		stk[esp-1] -= *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 71:
		stk[esp-1] *= *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 72:
		stk[esp-1] /= *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 73:
		stk[esp-1] %= *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 74:
		*(unsigned int*)&stk[esp-1] <<= *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 75:
		*(unsigned int*)&stk[esp-1] >>= *(short*)&fd[eip+1];
		eip+=3;
		break;
	case 76:
		stk[esp-1] = (stk[esp-1] == *(short*)&fd[eip+1])?-1:0;
		eip+=3;
		break;
	case 77:
		stk[esp-1] = (stk[esp-1] != *(short*)&fd[eip+1])?-1:0;
		eip+=3;
		break;
	case 78:
		stk[esp-1] = (stk[esp-1] > *(short*)&fd[eip+1])?-1:0;
		eip+=3;
		break;
	case 79:
		stk[esp-1] = (stk[esp-1] < *(short*)&fd[eip+1])?-1:0;
		eip+=3;
		break;
	case 80:
		stk[esp-1] = (stk[esp-1] >= *(short*)&fd[eip+1])?-1:0;
		eip+=3;
		break;
	case 81:
		stk[esp-1] = (stk[esp-1] <= *(short*)&fd[eip+1])?-1:0;
		eip+=3;
		break;
	case 33:
		esp--;eip++;
		stk[esp-1] += stk[esp];
		break;
	case 34:
		esp--;eip++;
		stk[esp-1] -= stk[esp];
		break;
	case 35:
		esp--;eip++;
		stk[esp-1] &= stk[esp];
		break;
	case 36:
		esp--;eip++;
		stk[esp-1] |= stk[esp];
		break;
	case 37:
		eip++;
		stk[esp-1] = ~stk[esp-1];
		break;
	case 38:
		esp--;eip++;
		stk[esp-1] ^= stk[esp];
		break;
	case 39:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1]&&stk[esp])?-1:0;
		break;
	case 40:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1]||stk[esp])?-1:0;
		break;
	case 41:
		eip++;
		stk[esp-1] = stk[esp-1]?0:-1;
		break;
	case 42:
		esp--;eip++;
		stk[esp-1] *= stk[esp];
		break;
	case 43:
		esp--;eip++;
		stk[esp-1] /= stk[esp];
		break;
	case 44:
		esp--;eip++;
		stk[esp-1] %= stk[esp];
		break;
	case 45:
		esp--;eip++;
		*(unsigned int*)&stk[esp-1] <<= stk[esp];
		break;
	case 46:
		esp--;eip++;
		*(unsigned int*)&stk[esp-1] >>= stk[esp];
		break;
	case 47:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1] == stk[esp])?-1:0;
		break;
	case 48:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1] != stk[esp])?-1:0;
		break;
	case 49:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1] <= stk[esp])?-1:0;
		break;
	case 50:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1] >= stk[esp])?-1:0;
		break;
	case 51:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1] > stk[esp])?-1:0;
		break;
	case 52:
		esp--;eip++;
		stk[esp-1] = (stk[esp-1] < stk[esp])?-1:0;
		break;
	case 28:
		eip++;
		stk[esp-1] = -stk[esp-1];
		break;
	case 53:
		esp--;eip++;
		pSetValue(stk[esp-1],stk[esp]);
		stk[esp-1]=stk[esp];
		break;
	case 54://a=(char *)b
		stk[esp-1]=gd[(unsigned short)stk[esp-1]];
		eip++;
		break;
	case 55:
		stk[esp-1]=(unsigned short)stk[esp-1] | 0x10000;
		eip++;
		break;
	case 56:
		esp--;eip++;break;
	case 29://++a
		i=stk[esp-1];
		j=pGetAbsoluteAddr(i);
		switch(i&0x70000){
		case 0x10000:i= ++ gd[j];break;
		case 0x20000:i= ++ (*(short*)&gd[j]);break;
		default:i= ++ (*(int*)&gd[j]);
		}
		stk[esp-1]=i;
		eip++;break;
	case 30://--a
		i=stk[esp-1];
		j=pGetAbsoluteAddr(i);
		switch(i&0x70000){
		case 0x10000:i= -- gd[j];break;
		case 0x20000:i= -- (*(short*)&gd[j]);break;
		default:i= -- (*(int*)&gd[j]);
		}
		stk[esp-1]=i;
		eip++;break;
	case 31://a++
		i=stk[esp-1];
		j=pGetAbsoluteAddr(i);
		switch(i&0x70000){
		case 0x10000:i=gd[j]++;break;
		case 0x20000:i=(*(short*)&gd[j])++;break;
		default:i=(*(int*)&gd[j])++;
		}
		stk[esp-1]=i;
		eip++;break;
	case 32://a--
		i=stk[esp-1];
		j=pGetAbsoluteAddr(i);
		switch(i&0x70000){
		case 0x10000:i=gd[j]--;break;
		case 0x20000:i=(*(short*)&gd[j])--;break;
		default:i=(*(int*)&gd[j])--;
		}
		stk[esp-1]=i;
		eip++;break;
	case 57://jz
		eip+=4;
		if(!stk[esp]) eip=*(int*)&fd[eip-3] & 0xffffff;
		break;
	case 58://jnz
		eip+=4;
		if(stk[esp]) eip=*(int*)&fd[eip-3] & 0xffffff;
		break;
	case 59://goto
		eip=*(int*)&fd[eip+1] & 0xffffff;
		break;
	case 60://base
		ebp=*(unsigned short*)&fd[eip+1];
		ebp2=ebp;
		eip+=3;
		break;
	case 61://call
		eip+=4;
		//save old ebp and return address
		*(int*)&gd[ebp2]=eip;
		*(unsigned short*)&gd[ebp2+3]=ebp;
		//call
		ebp=ebp2;
		eip=*(int*)&fd[eip-3] & 0xffffff;
		break;
	case 62://function
		ebp2 += *(unsigned short*)&fd[eip+1];
		i=fd[eip+3];//argcount
		if(i){
			esp-=i;
			memcpy(&gd[ebp+5],&stk[esp],i<<2);
		}
		eip+=4;
		break;
	case 63://return
		ebp2=ebp;
		ebp=*(unsigned short*)&gd[ebp2+3];
		eip=*(int*)&gd[ebp2] & 0xffffff;
		break;
	case 0x52://unknown GVM2 command ?? GVM1:a=(int *)b ??
		if(nGVMVersion!=2){
			stk[esp-1]=*(short*)&gd[(unsigned short)stk[esp-1]];
			eip++;
			break;
		}
	case 0x53://unknown GVM2 command ?? GVM1:a=(long *)b ??
		if(nGVMVersion!=2){
			stk[esp-1]=*(int*)&gd[(unsigned short)stk[esp-1]];
			eip++;
			break;
		}
		eip+=4;
		break;
	//case 106://(int *)a=b ??? (undocumented)
	//case 107://(long *)a=b ??? (undocumented)
	default://RTL function
		if(nGVMVersion==2)//gvm2
			return pSystemFuncGVM2(op);
		else//gvm1
			return pSystemFunc(op);
	}
	return 1;
}