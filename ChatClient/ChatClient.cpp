#include <afxwin.h>
#include "MainDlg.h"

class CChatClientApp : public CWinApp {
public:
    BOOL InitInstance() override {
        CWinApp::InitInstance();
        CMainDlg dlg; m_pMainWnd = &dlg; dlg.DoModal();
        return FALSE;
    }
};

CChatClientApp theApp;
