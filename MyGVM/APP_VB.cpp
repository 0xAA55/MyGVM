// APP_VB.cpp: implementation of the APP_VB class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "APP_VB.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

APP_VB::APP_VB()
{
	int i;
	GetModuleFileName(NULL, Path, MAX_PATH);//winCE doesn't have this funcion!!
	i=strlen(Path)-1;
	for(;i>=0;i--){
		if(Path[i]=='\\'){
			Path[i+1]=0;
			return;
		}
	}
}

APP_VB::~APP_VB()
{
	//do nothing
}
