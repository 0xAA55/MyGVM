
#if !defined(AFX_MYGVM_H__C07027C9_52AE_407A_A10B_2CA3E8682031__INCLUDED_)
#define AFX_MYGVM_H__C07027C9_52AE_407A_A10B_2CA3E8682031__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "resource.h"

void GVM1Err(LPCTSTR lpStr);

extern LPCTSTR lpCaption;

void fRedraw();

struct typeSettings{
	int nDelayTime;
	int nKeyMode;
	int bPlaySound;
};
extern typeSettings tSet;


#endif // !defined(AFX_MYGVM_H__C07027C9_52AE_407A_A10B_2CA3E8682031__INCLUDED_)
