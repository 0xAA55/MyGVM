// MyGVM.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "resource.h"
#include "cDibSection.h"

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst; // current instance
TCHAR szTitle[]="MyGVM"; // The title bar text
TCHAR szWindowClass[]="我是窗口";// :-3

HACCEL hAccelTable;

//WQX keyboard class
TCHAR szKeybdClass[]="我是键盘";// :-3

//bitmaps
cDibSection bmKeybd;

cDibSection bm,bmbuf,bmTmp,bmTmp2;

//windows
HWND hWndMain,hWndKeybd;

//menu
HMENU hMnu;

//timers
UINT tmrKey;

//timer proc
void CALLBACK tmrKey_Timer(
  HWND hwnd,     // handle of window for timer messages
  UINT uMsg,     // WM_TIMER message
  UINT idEvent,  // timer identifier
  DWORD dwTime   // current system time
);

// Foward declarations of functions included in this code module:
int					MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);

LRESULT CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK frmOption(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK frmTiao(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK frmTiao2(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK KeyControlProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

//key check
unsigned char KeyMap[256]={0,0,0,0,0,0,0,0,0,0,0,0,0,13,0,0,26,18,0,0,0,0,0,0,0,0,0,27,
0,0,0,0,32,19,14,0,0,23,20,22,21,0,0,0,0,0,0,0,48,98,110,109,103,104,106,116,121,117,0,
0,0,0,0,0,0,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,
116,117,118,119,120,121,122,0,0,0,0,0,48,98,110,109,103,104,106,116,121,117,0,0,13,0,
46,0,28,29,30,31,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,46,0,
25,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
//GVM2
unsigned char KeyMap2[256]={0,0,0,0,0,0,0,0,0,0,0,0,0,13,0,0,0x13,18,0,0,0,0,0,0,0,0,0,27,
0,0,0,0,32,0x18,0x19,0,0,20,21,22,23,0,0,0,0,0,0,0,48,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0,
0,0,0,0,0,0,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,
116,117,118,119,120,121,122,0,0,0,0,0,48,98,110,109,103,104,106,116,121,117,0,0,13,0,
46,0,28,29,30,31,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,46,0,
0xF,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

//common dialog
char fn[MAX_PATH];
OPENFILENAME tOFN_Lava={sizeof(OPENFILENAME),0,0,"Lava or GVM2\0*.lav;*.gvm\0\0",NULL,0,1,fn,MAX_PATH,NULL,0,App.Path,NULL,OFN_FILEMUSTEXIST|OFN_HIDEREADONLY,0,0,NULL,NULL,NULL,NULL};
OPENFILENAME tOFN_JSYT={sizeof(OPENFILENAME),0,0,"金山游调\0*.jsyt\0\0",NULL,0,1,fn,MAX_PATH,NULL,0,App.Path,NULL,OFN_FILEMUSTEXIST|OFN_HIDEREADONLY,0,0,NULL,NULL,NULL,NULL};
OPENFILENAME tSFN_JSYT={sizeof(OPENFILENAME),0,0,"金山游调\0*.jsyt\0\0",NULL,0,1,fn,MAX_PATH,NULL,0,App.Path,NULL,OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST,0,0,"jsyt",NULL,NULL,NULL};

//key state
char KeyStVB[128],KeySt[128];
int KeyPr;

//keyboard control
unsigned char KeybdMap[60]={0,255,255,0,28,29,30,31,0,0,
255,255,255,255,255,255,255,255,255,255,
'q','w','e','r','t','y','u','i','o','p',
'a','s','d','f','g','h','j','k','l',13,
'z','x','c','v','b','n','m',19,20,14,
25,26,18,27,48,46,32,23,21,22
};
//GVM2
unsigned char KeybdMap2[60]={0,255,255,0,28,29,30,31,0,0,
255,255,255,255,255,255,255,255,255,255,
'q','w','e','r','t','y','u','i','o','p',
'a','s','d','f','g','h','j','k','l',13,
'z','x','c','v','b','n','m',0x18,0x15,0x19,
15,19,18,27,48,46,32,0x14,0x17,0x16
};
int KeyNow=0;
RECT rectKeybd;

//?????????
LPCTSTR lpCaption=NULL,lpCOld=NULL;
int Tiao[4];
//0 dialog type
//1 address
//2 value
//3 var type

//settings
#define strConfig "MyGVM.cfg"
typeSettings tSet;

//CheckListBox
#ifndef ListView_SetCheckState
   #define ListView_SetCheckState(hwndLV, i, fCheck) \
      ListView_SetItemState(hwndLV, i, \
      INDEXTOSTATEIMAGEMASK((fCheck)+1), LVIS_STATEIMAGEMASK)
#endif

//change caption:async operation!!!
void ChangeCaption(){
	ModifyMenu(hMnu,IDM_STATE,MF_BYCOMMAND|MF_STRING|MF_GRAYED,IDM_STATE,lpCaption);
	DrawMenuBar(hWndMain);
}

//redraw
void pRedraw(HDC hdc){
	switch(tscrNow.ScreenType){
	case 0x12://160x80
		StretchBlt(hdc,0,40,320,160,bm.hDC,0,0,160,80,SRCCOPY);
		break;
	case 0x23://240x160
		bm.PaintPicture(hdc,40,40);
		break;
	case 0x34://320x240
		bm.PaintPicture(hdc,0,0);
		break;
	case 0x45://176x208
		bm.PaintPicture(hdc,72,16);
		break;
	}
	redrawDirty=0;
}

//redraw
void fRedraw(){
	HDC hdc;
	//VB6-style redraw
	hdc=GetDC(hWndMain);
	pRedraw(hdc);
	ReleaseDC(hWndMain,hdc);
}

//restart
void pReset(){
	if(bRun){
		AsyncAbort();
		AsyncRun();
	}
}

//load setting
void LoadSetting(){
	FILE *f;
	strcpy(fn,App.Path);
	strcat(fn,strConfig);
	//default value
	memset(&tSet,0,sizeof(typeSettings));
	tSet.nDelayTime=1000;
	tSet.bPlaySound=1;
	//
	if((f=fopen(fn,"r"))!=NULL){
		fread(&tSet,1,sizeof(typeSettings),f);
		fclose(f);
	}
}

//save setting
void SaveSetting(){
	FILE *f;
	strcpy(fn,App.Path);
	strcat(fn,strConfig);
	if((f=fopen(fn,"w"))!=NULL){
		fwrite(&tSet,1,sizeof(typeSettings),f);
		fclose(f);
	}
}

int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
	MSG msg;
	// init XP visual styles
	InitCommonControls();

	// init class
	MyRegisterClass(hInstance);

	//load setting
	LoadSetting();
	//load picture
	HBITMAP hBmp;
	hBmp=(HBITMAP)LoadImage(hInstance,(LPCTSTR)IDB_KEYBD,IMAGE_BITMAP,0,0,0);
	bmKeybd.CreateFromHBitmap(hBmp);
	DeleteObject(hBmp);
	//init interpreter
	GVM1Init();

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, (LPCTSTR)IDC_MYGVM);
	//init timer
	tmrKey=SetTimer(0,0,10, (TIMERPROC)tmrKey_Timer);
	//init common dialog
	tOFN_Lava.hwndOwner=hWndMain;

	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) 
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	//clear up
	GVMFree();
	KillTimer(0,tmrKey);

	return msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
//  COMMENTS:
//
//    This function and its usage is only necessary if you want this code
//    to be compatible with Win32 systems prior to the 'RegisterClassEx'
//    function that was added to Windows 95. It is important to call this function
//    so that the application will get 'well formed' small icons associated
//    with it.
//
int MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX); 

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= (WNDPROC)WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_MYGVM);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_BTNFACE+1);
	wcex.lpszMenuName	= (LPCSTR)IDC_MYGVM;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= NULL;//LoadIcon(wcex.hInstance, (LPCTSTR)IDI_MYGVM);
	RegisterClassEx(&wcex);

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= (WNDPROC)KeyControlProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= NULL;
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= NULL;
	wcex.lpszClassName	= szKeybdClass;
	wcex.hIconSm		= NULL;
	RegisterClassEx(&wcex);

	return 1;
}

//
//   FUNCTION: InitInstance(HANDLE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   //HWND hWnd;

   hInst = hInstance; // Store instance handle in our global variable

   hWndMain = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPED | WS_SYSMENU | WS_MINIMIZEBOX,
      CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, NULL, NULL, hInstance, NULL);

   if (!hWndMain)
   {
      return FALSE;
   }
   //get menu
   hMnu=GetMenu(hWndMain);
   //set window size
   RECT r1,r2;
   GetClientRect(hWndMain,&r1);
   GetWindowRect(hWndMain,&r2);
   SetWindowPos(hWndMain,NULL,0,0,320+r2.right-r2.left-r1.right,368+r2.bottom-r2.top-r1.bottom,SWP_NOMOVE|SWP_NOZORDER);

   //load keyboard
   hWndKeybd=CreateWindow(szKeybdClass,NULL,WS_CHILD|WS_VISIBLE,0,240,320,128,hWndMain,NULL,hInstance,NULL);

   if (!hWndKeybd)
   {
      return FALSE;
   }


   ShowWindow(hWndMain, nCmdShow);
   UpdateWindow(hWndMain);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, unsigned, WORD, LONG)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND	- process the application menu
//  WM_PAINT	- Paint the main window
//  WM_DESTROY	- post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	int nMouseStNew=2;//mousemove
	PAINTSTRUCT ps;
	HDC hdc;
	POINT p;
	RECT r;

	switch (message) 
	{
		case WM_COMMAND:
			wmId    = LOWORD(wParam); 
			wmEvent = HIWORD(wParam); 
			// Parse the menu selections:
			switch (wmId)
			{
				case IDM_ABOUT:
					bBreak++;
					DialogBox(hInst, (LPCTSTR)IDD_ABOUTBOX, hWnd, (DLGPROC)About);
					bBreak--;
					//test!!!
					/*
					char s[256];
					strcpy(s,App.Path);
					strcat(s,"test.bmp");
					bm.SavePicture(s);
					*/
					/*
					wmId=GetLastError();
					LPVOID lpMsgBuf;
					FormatMessage( 
						FORMAT_MESSAGE_ALLOCATE_BUFFER | 
						FORMAT_MESSAGE_FROM_SYSTEM | 
						FORMAT_MESSAGE_IGNORE_INSERTS,
						NULL,
						wmId,
						MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
						(LPTSTR) &lpMsgBuf,
						0,
						NULL 
					);
					sprintf(s,"Error %d",wmId);
					// Display the string.
					MessageBox( NULL, (LPCTSTR)lpMsgBuf, s, MB_OK | MB_ICONINFORMATION );
					// Free the buffer.
					LocalFree( lpMsgBuf );
					*/
					//pTest();
					break;
				case IDM_OPTIONS:
					bBreak++;
					DialogBox(hInst, (LPCTSTR)IDD_OPTIONS, hWnd, (DLGPROC)frmOption);
					bBreak--;
					break;
				case IDM_TIAO:
					if(bRun || 1){
						bBreak++;
						DialogBox(hInst, (LPCTSTR)IDD_TIAO, hWnd, (DLGPROC)frmTiao);
						bBreak--;
					}
					break;
				case IDM_EXIT:
				   DestroyWindow(hWnd);
				   break;
				case IDM_OPEN:
					//open file
					if(!bRun){
						fn[0]=0;
						if(GetOpenFileName(&tOFN_Lava)){
							if(LoadFile(fn)){
								lpCaption="[Terminated]";
								InvalidateRect(hWndMain,NULL,TRUE);
							}else
								MessageBox(hWnd,"Open file error!!","Error",MB_ICONHAND);
						}
					}
					break;
				case IDM_RUN:
					AsyncRun();
					break;
				case IDM_RESET:
					pReset();
					break;
				case IDM_BREAK:
					bBreak=1;
					break;
				case IDM_CONTINUE:
					bBreak=0;
					break;
				default:
				   return DefWindowProc(hWnd, message, wParam, lParam);
			}
			break;
		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
			pRedraw(hdc);
			EndPaint(hWnd, &ps);
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		case WM_LBUTTONDOWN:
			SetCapture(hWnd);
			nMouseStNew=1;//mousedown
			wParam |= MK_LBUTTON;
		case WM_MOUSEMOVE:
			if((wParam & MK_LBUTTON) && nGVMVersion==2){
				p.x=LOWORD(lParam);
				p.y=HIWORD(lParam);
				r.left=0;
				r.top=0;
				switch(tscrNow.ScreenType){
				case 0x12://160x80
					p.x>>=1;
					p.y-=40;
					p.y>>=1;
					r.right=160;
					r.bottom=80;
					break;
				case 0x23://240x160
					p.x-=40;
					p.y-=40;
					r.right=240;
					r.bottom=160;
					break;
				case 0x34://320x240
					r.right=320;
					r.bottom=240;
					break;
				case 0x45://176x208
					p.x-=72;
					p.y-=16;
					r.right=176;
					r.bottom=208;
					break;
				default:
					return DefWindowProc(hWnd, message, wParam, lParam);
				}
				if(PtInRect(&r,p)){
					tCursorPos.x=(short)p.x;
					tCursorPos.y=(short)p.y;
					if((MouseSt=nMouseStNew)==1)
						KeyNow=0xC;
				}
			}
			break;
		case WM_LBUTTONUP:
			if(KeyNow==0xC) KeyNow=0;
			MouseSt=0;
			ReleaseCapture();
			break;
		case WM_SETCURSOR:
			switch(tscrNow.ScreenType){
			case 0x12://160x80
				r.left=0;
				r.top=40;
				r.right=320;
				r.bottom=200;
				break;
			case 0x23://240x160
				r.left=40;
				r.top=40;
				r.right=280;
				r.bottom=200;
				break;
			case 0x34://320x240
				r.left=0;
				r.top=0;
				r.right=320;
				r.bottom=240;
				break;
			case 0x45://176x208
				r.left=72;
				r.top=16;
				r.right=248;
				r.bottom=224;
				break;
			default:
				return DefWindowProc(hWnd, message, wParam, lParam);
			}
			GetCursorPos(&p);
			ScreenToClient(hWnd,&p);
			if(PtInRect(&r,p)){
				SetCursor(LoadCursor(NULL,(LPCTSTR)IDC_UPARROW));
			}else{
				SetCursor(LoadCursor(NULL,(LPCTSTR)IDC_ARROW));
			}
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
   }
   return 0;
}

// Mesage handler for about box.
LRESULT CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
		case WM_INITDIALOG:
			return TRUE;
		case WM_COMMAND:
			if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) 
			{
				EndDialog(hDlg, LOWORD(wParam));
				return TRUE;
			}
			break;
	}
    return FALSE;
}

// options!!
LRESULT CALLBACK frmOption(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	int i;
	switch (message)
	{
		case WM_INITDIALOG:
			_itoa(tSet.nDelayTime,fn,10);
			SendDlgItemMessage(hDlg,IDC_DELAYTIME,WM_SETTEXT,0,(LPARAM)fn);
			CheckRadioButton(hDlg,IDC_RADIO1,IDC_RADIO2,IDC_RADIO1+tSet.nKeyMode);
			SendDlgItemMessage(hDlg,IDC_CHKSOUND,BM_SETCHECK,tSet.bPlaySound?BST_CHECKED:BST_UNCHECKED,0);
			return TRUE;

		case WM_COMMAND:
			switch(LOWORD(wParam)){
			case IDOK:
				SendDlgItemMessage(hDlg,IDC_DELAYTIME,WM_GETTEXT,MAX_PATH,(LPARAM)fn);
				i=atoi(fn);
				if(i>=0&&i<=10000) tSet.nDelayTime=i;
				tSet.nKeyMode=(SendDlgItemMessage(hDlg,IDC_RADIO2,BM_GETCHECK,0,0))?1:0;
				tSet.bPlaySound=(SendDlgItemMessage(hDlg,IDC_CHKSOUND,BM_GETCHECK,0,0))?1:0;
				SaveSetting();
			case IDCANCEL:
				EndDialog(hDlg, LOWORD(wParam));
				return TRUE;
			}
			break;
	}
    return FALSE;
}

// usercontrol!!
LRESULT CALLBACK KeyControlProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam){
	PAINTSTRUCT ps;
	HDC hdc;
	short x,y;
	int i;
	switch (message)
	{
	case WM_PAINT:
		hdc = BeginPaint(hWnd, &ps);
		bmKeybd.PaintPicture(hdc,0,0);
		if(KeyNow){//press the key
			BitBlt(hdc,rectKeybd.left,rectKeybd.top,32,22,0,0,0,DSTINVERT);
		}
		EndPaint(hWnd, &ps);
		break;
	case WM_LBUTTONDOWN:
		x=LOWORD(lParam);
		y=HIWORD(lParam);
		if(x>=0&&y>=0&&x<320&&y<128){
			x>>=5;
			y=(y+4)/22;
			//calc rect
			rectKeybd.left=(x<<5);
			rectKeybd.top=y*22-4;
			rectKeybd.right=rectKeybd.left+32;
			rectKeybd.bottom=rectKeybd.top+22;
			//get key
			i=x+y*10;
			if(i==1)//on/off
				AsyncRun();
			else if(i==2)//pause
				bBreak=!bBreak;
			else if(i==12)//reset
				pReset();
			KeyNow=(nGVMVersion==2)?KeybdMap2[i]:KeybdMap[i];
			//redraw
			InvalidateRect(hWnd,&rectKeybd,TRUE);
		}
		SetCapture(hWnd);
		break;
	case WM_LBUTTONUP:
		KeyNow=0;
		InvalidateRect(hWnd,&rectKeybd,TRUE);
		ReleaseCapture();
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return FALSE;
}

void Tab1_Change(HWND hDlg){
	LVITEM tItem;
	HWND hWnd;
	int id,i,j=0;
	int k;
	unsigned char *gdPrev,*searchRet;
	id=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
	hWnd=GetDlgItem(hDlg,IDC_LSTSEARCHRET);
	SendMessage(hWnd,LVM_DELETEALLITEMS,0,0);
	if(id>=0 && id<lpSearchCount){
		//show type
		switch(lpSearch[id].type){
		case 1:
			strcpy(fn,"Type:Byte");
			break;
		case 2:
			strcpy(fn,"Type:Integer");
			break;
		case 4:
			strcpy(fn,"Type:Long");
			break;
		case 7:
			strcpy(fn,"Type:All Integer");
			break;
		case 8:
			strcpy(fn,"Type:Float");
			break;
		case 15:
			strcpy(fn,"Type:All Number");
			break;
		default:
			sprintf(fn,"Type:%d",lpSearch[id].type);
		}
		SendDlgItemMessage(hDlg,IDC_SEARCHTYPE,WM_SETTEXT,0,(LPARAM)fn);
		//list data
		gdPrev=lpSearch[id].gdPrev;
		searchRet=lpSearch[id].searchRet;
		if(gdPrev==NULL || searchRet==NULL) return;//error!!!
		tItem.mask=LVIF_TEXT|LVIF_PARAM;
		tItem.iItem=0;
		tItem.iSubItem=0;
		tItem.pszText=fn;
		tItem.lParam=0x20000;
		if(lpSearch[id].Count==0){
			strcpy(fn,"(Not Found)");
			SendMessage(hWnd,LVM_INSERTITEM,0,(LPARAM)&tItem);
		}else{
			sprintf(fn,"(%d Values)",lpSearch[id].Count);
			SendMessage(hWnd,LVM_INSERTITEM,0,(LPARAM)&tItem);
			if(lpSearch[id].Count<1024){
				//set count
				SendMessage(hWnd,LVM_SETITEMCOUNT,lpSearch[id].Count+1,0);
				//insert item
				for(i=0;i<65536;i++){
					if(searchRet[i]){
						j++;
						tItem.iItem=j;
						tItem.iSubItem=0;
						tItem.lParam=i;
						sprintf(fn,"&H%04X",i);
						SendMessage(hWnd,LVM_INSERTITEM,0,(LPARAM)&tItem);
						for(k=1;k<=4;k++){
							tItem.iSubItem=k;
							JSYTGetValue(i,k,fn);
							SendMessage(hWnd,LVM_SETITEMTEXT,j,(LPARAM)&tItem);
						}
					}
				}
			}
		}
	}
}

void lstLock_Change(HWND hDlg){
	LVITEM tItem;
	HWND hWnd;
	int i,j;
	hWnd=GetDlgItem(hDlg,IDC_LSTLOCK);
	SendMessage(hWnd,LVM_DELETEALLITEMS,0,0);
	if(tJSYT.Count>0 && tJSYT.item!=NULL){
		tItem.pszText=fn;
		tItem.mask=LVIF_TEXT|LVIF_PARAM;
		tItem.stateMask=LVIS_STATEIMAGEMASK;//checkbox mask
		for(i=0;i<tJSYT.Count;i++){
			tItem.iItem=i;
			tItem.iSubItem=0;
			tItem.lParam=tJSYT.item[i].address;
			tItem.state=tJSYT.item[i].enabled?0x2000:0x1000;//0x1000=unchecked 0x2000=checked
			//name
			strcpy(fn,tJSYT.item[i].sName);
			SendMessage(hWnd,LVM_INSERTITEM,0,(LPARAM)&tItem);
			SendMessage(hWnd,LVM_SETITEMSTATE,i,(LPARAM)&tItem);//????
			//address
			tItem.iSubItem=1;
			sprintf(fn,"&H%04X",tJSYT.item[i].address);
			SendMessage(hWnd,LVM_SETITEMTEXT,i,(LPARAM)&tItem);
			//type
			tItem.iSubItem=2;
			j=tJSYT.item[i].type;
			switch(j){
			case 1:
				strcpy(fn,"Byte");
				break;
			case 2:
				strcpy(fn,"Integer");
				break;
			case 3:
				strcpy(fn,"Long");
				break;
			case 4:
				strcpy(fn,"Float");
				break;
			default:
				j=0;
			}
			if(!j) continue;//error!!!
			SendMessage(hWnd,LVM_SETITEMTEXT,i,(LPARAM)&tItem);
			//value
			tItem.iSubItem=3;
			JSYTGetValueEx(&tJSYT.item[i].value,j,fn);
			SendMessage(hWnd,LVM_SETITEMTEXT,i,(LPARAM)&tItem);
			//old value
			tItem.iSubItem=4;
			JSYTGetValue(tJSYT.item[i].address,j,fn);
			SendMessage(hWnd,LVM_SETITEMTEXT,i,(LPARAM)&tItem);
		}
	}
}

//add watch
void pAddWatch(HWND hDlg){
	int i;
	i=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
	if(i>=0 && i<lpSearchCount){
		Tiao[0]=2;
		if(DialogBox(hInst, (LPCTSTR)IDD_TIAO2, hDlg, (DLGPROC)frmTiao2)==IDOK){
			unsigned char *searchRet=lpSearch[i].searchRet;
			int j=(unsigned short)Tiao[1];
			unsigned char k=Tiao[3];
			if(!k) return;
			if(!searchRet[j]){
				lpSearch[i].Count++;
				searchRet[j] = k;
				Tab1_Change(hDlg);
			}else{
				searchRet[j] |= k;
			}
		}
	}
}

//add lock
void pAddLock(HWND hDlg,int lp){
	int i;
	i=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
	if(i>=0 && i<lpSearchCount){
		extern unsigned char gd[70000];//:-3
		Tiao[0]=3;
		//address
		Tiao[1]=lp;
		//value and type
		Tiao[3]=1;
		if(lp){
			Tiao[2]=*(int*)&gd[lp];
			unsigned char ret=lpSearch[i].searchRet[lp];
			if(ret&8) Tiao[3]=4;
			else if(ret&4) Tiao[3]=3;
			else if(ret&2){
				Tiao[3]=2;
				Tiao[2]=*(short*)&gd[lp];
			}else{
				Tiao[2] &= 0xff;
			}
		}else{
			Tiao[2]=0;
		}
		if(DialogBox(hInst, (LPCTSTR)IDD_TIAO2, hDlg, (DLGPROC)frmTiao2)==IDOK){
			JSYTAddLock((unsigned short)Tiao[1],Tiao[3],Tiao[2],fn);
			lstLock_Change(hDlg);
		}
	}
}

// 金山游调
LRESULT CALLBACK frmTiao(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	TCITEM tItem={TCIF_TEXT,0,0,fn,0,-1,0};
	LVCOLUMN tCol;
	LVITEM tLvItem;
	HWND hWnd;
	int i,j,k,m;
	switch (message)
	{
		case WM_INITDIALOG:
			//set ListView1 style
			hWnd=GetDlgItem(hDlg,IDC_LSTSEARCHRET);
			SendMessage(hWnd,LVM_SETEXTENDEDLISTVIEWSTYLE,0,LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
			//add column
			tCol.mask=LVCF_TEXT|LVCF_WIDTH;
			tCol.cx=96;
			tCol.pszText=(LPSTR)"Address";
			SendMessage(hWnd,LVM_INSERTCOLUMN,0,(LPARAM)&tCol);
			tCol.mask=LVCF_SUBITEM|LVCF_TEXT|LVCF_WIDTH;
			tCol.pszText= (LPSTR)"Byte";
			tCol.iSubItem=1;
			SendMessage(hWnd,LVM_INSERTCOLUMN,1,(LPARAM)&tCol);
			tCol.pszText= (LPSTR)"Integer";
			tCol.iSubItem=2;
			SendMessage(hWnd,LVM_INSERTCOLUMN,2,(LPARAM)&tCol);
			tCol.pszText= (LPSTR)"Long";
			tCol.iSubItem=3;
			SendMessage(hWnd,LVM_INSERTCOLUMN,3,(LPARAM)&tCol);
			tCol.pszText= (LPSTR)"Float";
			tCol.iSubItem=4;
			SendMessage(hWnd,LVM_INSERTCOLUMN,4,(LPARAM)&tCol);
			//set ListView2 style
			hWnd=GetDlgItem(hDlg,IDC_LSTLOCK);
			SendMessage(hWnd,LVM_SETEXTENDEDLISTVIEWSTYLE,0,LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_CHECKBOXES);
			//add column
			tCol.mask=LVCF_TEXT|LVCF_WIDTH;
			tCol.pszText= (LPSTR)"Name";
			SendMessage(hWnd,LVM_INSERTCOLUMN,0,(LPARAM)&tCol);
			tCol.mask=LVCF_SUBITEM|LVCF_TEXT|LVCF_WIDTH;
			tCol.pszText= (LPSTR)"Address";
			tCol.iSubItem=1;
			SendMessage(hWnd,LVM_INSERTCOLUMN,1,(LPARAM)&tCol);
			tCol.pszText= (LPSTR)"Type";
			tCol.iSubItem=2;
			SendMessage(hWnd,LVM_INSERTCOLUMN,2,(LPARAM)&tCol);
			tCol.pszText= (LPSTR)"Value";
			tCol.iSubItem=3;
			SendMessage(hWnd,LVM_INSERTCOLUMN,3,(LPARAM)&tCol);
			tCol.pszText= (LPSTR)"Old Value";
			tCol.iSubItem=4;
			SendMessage(hWnd,LVM_INSERTCOLUMN,4,(LPARAM)&tCol);
			//add locked item
			lstLock_Change(hDlg);
			//add tab
			hWnd=GetDlgItem(hDlg,IDC_TAB1);
			for(i=0;i<lpSearchCount;i++){
				strcpy(fn,lpSearch[i].sName);
				SendMessage(hWnd,TCM_INSERTITEM,i,(LPARAM)&tItem);
			}
			Tab1_Change(hDlg);
			return TRUE;
		case WM_COMMAND:
			switch(LOWORD(wParam)){
			case IDCANCEL:
				EndDialog(hDlg, LOWORD(wParam));
				return TRUE;
			case IDOK://search!!
				i=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
				if(i>=0 && i<lpSearchCount){
					SendDlgItemMessage(hDlg,IDC_TXTSEARCH,WM_GETTEXT,MAX_PATH,(LPARAM)fn);
					JSYTSearch(i,fn);
					Tab1_Change(hDlg);
				}
				break;
			case IDC_SEARCHNEW:
				fn[0]=0;
				Tiao[0]=1;
				if(DialogBox(hInst, (LPCTSTR)IDD_TIAO2, hDlg, (DLGPROC)frmTiao2)==IDOK){
					if(JSYTAddSearch(Tiao[3],fn)){
						i=lpSearchCount-1;
						strcpy(fn,lpSearch[i].sName);
						SendDlgItemMessage(hDlg,IDC_TAB1,TCM_INSERTITEM,i,(LPARAM)&tItem);
					}
				}
				break;
			case IDC_SEARCHDEL:
				i=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
				if(i>=0 && i<lpSearchCount &&
					MessageBox(hDlg,"Are you sure?","Delete Search",MB_ICONEXCLAMATION | MB_YESNO)==IDYES){
					if(JSYTDeleteSearch(i)){
						SendDlgItemMessage(hDlg,IDC_TAB1,TCM_DELETEITEM,i,0);
						if(i>=lpSearchCount) i=lpSearchCount-1;
						SendDlgItemMessage(hDlg,IDC_TAB1,TCM_SETCURSEL,i,0);
						Tab1_Change(hDlg);
					}
				}
				break;
			case IDC_SEARCHCLEAR://clear
				i=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
				if(i>=0 && i<lpSearchCount){
					JSYTSearchClear(i);
					Tab1_Change(hDlg);
				}
				break;
			case IDC_SEARCHEDIT:
				i=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
				if(i>=0 && i<lpSearchCount){
					strcpy(fn,lpSearch[i].sName);
					Tiao[0]=0;
					Tiao[3]=lpSearch[i].type;
					if(DialogBox(hInst, (LPCTSTR)IDD_TIAO2, hDlg, (DLGPROC)frmTiao2)==IDOK && (unsigned char)Tiao[3]){
						fn[18]=0;
						strcpy(lpSearch[i].sName,fn);
						lpSearch[i].type=(unsigned char)Tiao[3];
						SendDlgItemMessage(hDlg,IDC_TAB1,TCM_SETITEM,i,(LPARAM)&tItem);
						//update search result
						lpSearch[i].Count=0;
						for(j=0;j<65536;j++){
							lpSearch[i].searchRet[j] &= (unsigned char)Tiao[3];
							if(lpSearch[i].searchRet[j]) lpSearch[i].Count++;
						}
						Tab1_Change(hDlg);
					}
				}
				break;
			case IDC_ADDJSYT:
				pAddLock(hDlg,0);
				break;
			case IDC_ADDWATCH:
				pAddWatch(hDlg);
				break;
			case IDC_DELJSYT:
_label_delete_tiao:
				i=SendDlgItemMessage(hDlg,IDC_LSTLOCK,LVM_GETSELECTIONMARK,0,0);
				if(i>=0 && i<tJSYT.Count && tJSYT.item){
					if(JSYTDeleteLock(i)){
						SendDlgItemMessage(hDlg,IDC_LSTLOCK,LVM_DELETEITEM,i,0);
					}
				}
				break;
			case IDC_CLEARJSYT:
				JSYTClearLock();
				lstLock_Change(hDlg);
				break;
			case IDC_LOADJSYT:
				fn[0]=0;
				tOFN_JSYT.hwndOwner=hDlg;
				if(GetOpenFileName(&tOFN_JSYT)){
					JSYTLoadLock(fn);
					lstLock_Change(hDlg);
				}
				break;
			case IDC_LOADJSYT2:
				fn[0]=0;
				tOFN_JSYT.hwndOwner=hDlg;
				if(GetOpenFileName(&tOFN_JSYT)){
					JSYTAppendLock(fn);
					lstLock_Change(hDlg);
				}
				break;
			case IDC_SAVEJSYT:
				fn[0]=0;
				tSFN_JSYT.hwndOwner=hDlg;
				if(GetSaveFileName(&tSFN_JSYT)){
					JSYTSaveLock(fn);
				}
				break;
			}
			break;
		case WM_NOTIFY:
			switch(((LPNMHDR)lParam)->idFrom){
			case IDC_TAB1:
				if(((LPNMHDR)lParam)->code==TCN_SELCHANGE){
					Tab1_Change(hDlg);
				}
				break;
			case IDC_LSTSEARCHRET:
				switch(((LPNMHDR)lParam)->code){
				case NM_DBLCLK:
					i=((LPNMLISTVIEW)lParam)->iItem;
					if(i>0){//first row=count
						tLvItem.mask=LVIF_PARAM;
						tLvItem.iItem=i;
						tLvItem.iSubItem=0;
						SendDlgItemMessage(hDlg,IDC_LSTSEARCHRET,LVM_GETITEM,0,(LPARAM)&tLvItem);
						i=tLvItem.lParam;
						if(i>=0 && i<65536){
							pAddLock(hDlg,i);
						}
					}
					break;
				case LVN_KEYDOWN:
					j=SendDlgItemMessage(hDlg,IDC_TAB1,TCM_GETCURSEL,0,0);
					if(SendDlgItemMessage(hDlg,IDC_LSTSEARCHRET,LVM_GETSELECTEDCOUNT,0,0)==0) j=-1;
					if(((LPNMLVKEYDOWN)lParam)->wVKey == VK_DELETE && j>=0 && j<lpSearchCount){
						m=SendDlgItemMessage(hDlg,IDC_LSTSEARCHRET,LVM_GETITEMCOUNT,0,0);
						for(k=1;k<m;k++){
							tLvItem.mask=LVIF_PARAM|LVIF_STATE;
							tLvItem.iItem=k;
							tLvItem.iSubItem=0;
							tLvItem.stateMask=LVIS_SELECTED;
							SendDlgItemMessage(hDlg,IDC_LSTSEARCHRET,LVM_GETITEM,0,(LPARAM)&tLvItem);
							i=tLvItem.lParam;
							if(i>=0 && i<65536 && tLvItem.state){
								if(lpSearch[j].searchRet[i]){
									lpSearch[j].searchRet[i]=0;
									lpSearch[j].Count--;
								}
							}
						}
						Tab1_Change(hDlg);
					}
					break;
				}
				break;
			case IDC_LSTLOCK:
				switch(((LPNMHDR)lParam)->code){
				case NM_DBLCLK:
					i=((LPNMLISTVIEW)lParam)->iItem;
					if(i>=0 && i<tJSYT.Count && tJSYT.item){
						Tiao[0]=4;
						Tiao[1]=tJSYT.item[i].address;
						Tiao[2]=tJSYT.item[i].value;
						Tiao[3]=tJSYT.item[i].type;
						strcpy(fn,tJSYT.item[i].sName);
						if(DialogBox(hInst, (LPCTSTR)IDD_TIAO2, hDlg, (DLGPROC)frmTiao2)==IDOK){
							tJSYT.item[i].address=Tiao[1];
							tJSYT.item[i].value=Tiao[2];
							tJSYT.item[i].type=Tiao[3];
							fn[21]=0;
							strcpy(tJSYT.item[i].sName,fn);
							lstLock_Change(hDlg);
						}
					}
					break;
				case LVN_ITEMCHANGED:
					i=((LPNMLISTVIEW)lParam)->iItem;
					if(i>=0 && i<tJSYT.Count && tJSYT.item){
						j=SendDlgItemMessage(hDlg,IDC_LSTLOCK,LVM_GETITEMSTATE,i,LVIS_STATEIMAGEMASK);
						tJSYT.item[i].enabled=(j&0x2000)?1:0;
					}
					break;
				case LVN_KEYDOWN:
					if(((LPNMLVKEYDOWN)lParam)->wVKey == VK_DELETE)
						goto _label_delete_tiao;
					break;
				}
				break;
			}
			break;
	}
    return FALSE;
}

//TiaoType:
//0=edit search
//1=add search
//2=add watch
//3=add lock
//4=edit lock
//
LRESULT CALLBACK frmTiao2(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam){
	int wmId;
	HWND hWnd;
	int i;
	char* lpStr;
	switch (message)
	{
		case WM_INITDIALOG:
			//init
			switch(Tiao[0]){
			case 0:
				SendMessage(hDlg,WM_SETTEXT,0,(LPARAM)"Edit Search");
				EnableWindow(GetDlgItem(hDlg,IDC_TXTADDR),0);
				EnableWindow(GetDlgItem(hDlg,IDC_TXTVAL),0);
				break;
			case 1:
				SendMessage(hDlg,WM_SETTEXT,0,(LPARAM)"Add Search");
				EnableWindow(GetDlgItem(hDlg,IDC_TXTADDR),0);
				EnableWindow(GetDlgItem(hDlg,IDC_TXTVAL),0);
				Tiao[3]=7;
				break;
			case 2:
				SendMessage(hDlg,WM_SETTEXT,0,(LPARAM)"Add Watch");
				EnableWindow(GetDlgItem(hDlg,IDC_TXTVAL),0);
				EnableWindow(GetDlgItem(hDlg,IDC_TXTNAME),0);
				Tiao[1]=0;
				Tiao[3]=7;
				break;
			case 3:
				SendMessage(hDlg,WM_SETTEXT,0,(LPARAM)"Add Lock");
				EnableWindow(GetDlgItem(hDlg,IDC_CMBTYPE),0);
				break;
			case 4:
				SendMessage(hDlg,WM_SETTEXT,0,(LPARAM)"Edit Lock");
				EnableWindow(GetDlgItem(hDlg,IDC_CMBTYPE),0);
				break;
			default:
				return FALSE;
			}
			//show name
			hWnd=GetDlgItem(hDlg,IDC_TXTNAME);
			if(IsWindowEnabled(hWnd)){
				SendMessage(hWnd,WM_SETTEXT,0,(LPARAM)&fn);
			}
			//show address
			hWnd=GetDlgItem(hDlg,IDC_TXTADDR);
			if(IsWindowEnabled(hWnd)){
				sprintf(fn,"&H%04X",Tiao[1]);
				SendMessage(hWnd,WM_SETTEXT,0,(LPARAM)&fn);
			}
			//show value(lock only)
			hWnd=GetDlgItem(hDlg,IDC_TXTVAL);
			if(IsWindowEnabled(hWnd)){
				JSYTGetValueEx(&Tiao[2],Tiao[3],fn);
				SendMessage(hWnd,WM_SETTEXT,0,(LPARAM)&fn);
				SendDlgItemMessage(hDlg,IDC_CHECK1-1+Tiao[3],BM_SETCHECK,1,0);
			}else{
				hWnd=GetDlgItem(hDlg,IDC_CMBTYPE);
				//add item
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"Byte");
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"Integer");
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"Long");
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"All Integer");
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"Float");
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"All Number");
				SendMessage(hWnd,CB_ADDSTRING,0,(LPARAM)"Custom");
				switch(Tiao[3]){
				case 1:i=0;break;
				case 2:i=1;break;
				case 4:i=2;break;
				case 7:i=3;break;
				case 8:i=4;break;
				case 15:i=5;break;
				default:i=6;
				}
				SendMessage(hWnd,CB_SETCURSEL,i,0);
				for(i=0;i<4;i++){
					if(Tiao[3] & (1<<i)){
						SendDlgItemMessage(hDlg,IDC_CHECK1+i,BM_SETCHECK,1,0);
					}
				}
			}
			return TRUE;
		case WM_COMMAND:
			wmId=LOWORD(wParam);
			switch(wmId){
			case IDOK:
				//get address
				hWnd=GetDlgItem(hDlg,IDC_TXTADDR);
				if(IsWindowEnabled(hWnd)){
					SendMessage(hWnd,WM_GETTEXT,MAX_PATH,(LPARAM)&fn);
					if(fn[0]=='&'){
						lpStr=fn+1;
						if(fn[1]=='h' || fn[1]=='H'){
							goto _label_myatoi_hex;
						}else if(fn[1]=='o' || fn[1]=='O'){
							lpStr++;
						}
						//oct
						sscanf(lpStr,"%o",&Tiao[1]);
					}else if(fn[0]=='0' && (fn[1]=='x' || fn[1]=='X')){
_label_myatoi_hex:
						//hex
						sscanf(fn+2,"%x",&Tiao[1]);
					}else{
						Tiao[1]=atoi(fn);
					}
				}
				Tiao[1] &= 0xffff;
				//get value
				hWnd=GetDlgItem(hDlg,IDC_TXTVAL);
				if(IsWindowEnabled(hWnd)){
					SendMessage(hWnd,WM_GETTEXT,MAX_PATH,(LPARAM)&fn);
					if(Tiao[3]==4)
						*(float*)&Tiao[2]=(float)atof(fn);
					else
						Tiao[2]=atoi(fn);
				}
				//get name
				hWnd=GetDlgItem(hDlg,IDC_TXTNAME);
				if(IsWindowEnabled(hWnd)){
					SendMessage(hWnd,WM_GETTEXT,MAX_PATH,(LPARAM)&fn);
				}
			case IDCANCEL: 
				EndDialog(hDlg, wmId);
				return TRUE;
			case IDC_CHECK1:
			case IDC_CHECK2:
			case IDC_CHECK3:
			case IDC_CHECK4:
				if(Tiao[0]<3){
					if(SendDlgItemMessage(hDlg,wmId,BM_GETCHECK,0,0)){
						Tiao[3] |= (1<<(wmId-IDC_CHECK1));
					}else{
						Tiao[3] &= ~(1<<(wmId-IDC_CHECK1));
					}
					switch(Tiao[3]){
					case 1:i=0;break;
					case 2:i=1;break;
					case 4:i=2;break;
					case 7:i=3;break;
					case 8:i=4;break;
					case 15:i=5;break;
					default:i=6;
					}
					SendDlgItemMessage(hDlg,IDC_CMBTYPE,CB_SETCURSEL,i,0);
				}else{//like a option button
					Tiao[3] = wmId-IDC_CHECK1+1;
					for(i=IDC_CHECK1;i<=IDC_CHECK4;i++){
						SendDlgItemMessage(hDlg,i,BM_SETCHECK,(wmId==i)?1:0,0);
					}
				}
				break;
			case IDC_CMBTYPE:
				if(HIWORD(wParam)==CBN_SELCHANGE && Tiao[0]<3){
					//cmbType_Click()
					i=SendDlgItemMessage(hDlg,IDC_CMBTYPE,CB_GETCURSEL,0,0);
					switch(i){
					case 0:i=1;break;
					case 1:i=2;break;
					case 2:i=4;break;
					case 3:i=7;break;
					case 4:i=8;break;
					case 5:i=15;break;
					default:
						return FALSE;
					}
					Tiao[3]=i;
					for(i=0;i<4;i++){
						SendDlgItemMessage(hDlg,IDC_CHECK1+i,BM_SETCHECK,(Tiao[3] & (1<<i))?1:0,0);
					}
				}
				break;
			}
			break;
		case WM_NOTIFY:
			break;
	}
    return FALSE;
}

//interpreter error!!!
void GVM1Err(LPCTSTR lpStr){
	MessageBox(hWndMain,lpStr,"Error",MB_ICONHAND);
}

void CALLBACK tmrKey_Timer(
  HWND hwnd,     // handle of window for timer messages
  UINT uMsg,     // WM_TIMER message
  UINT idEvent,  // timer identifier
  DWORD dwTime   // current system time
  ){
	//check key
	int i,j;
	unsigned short keyMask;
	keyMask=(tSet.nKeyMode==1)?0x1:0x8000;
	memset(KeyStVB,0,sizeof KeyStVB);
	for(i=0;i<256;i++){
		j=(nGVMVersion==2) ? KeyMap2[i] : KeyMap[i];
		if(j){
			if(GetAsyncKeyState(i)&keyMask) KeyStVB[j]=1;
		}
	}
	KeySt[0]=0;
	for(i=1;i<128;i++){
		if(KeyStVB[i] || i==KeyNow){
			if(!KeySt[i]){
				KeySt[i]=1;
				KeyPr=i;
			}
		}else if(KeySt[i]){
			KeySt[i]=0;
			KeyPr=0;//???
		}
	}
	//redraw?
	if(redrawDirty){
		//fix the bug!!
		if(hThreadRun)
			SuspendThread(hThreadRun);
		fRedraw();
		//fix the bug!!
		if(hThreadRun)
			ResumeThread(hThreadRun);
	}
	/*
	//fix the bug method 2!!
	redrawTimeOut=1;
	*/
	//??????????
	if(lpCaption!=lpCOld){
		lpCOld=lpCaption;
		ChangeCaption();
	}
}