#pragma once
#include <afxwin.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <string>

#pragma comment(lib, "Ws2_32.lib")

class CMainDlg : public CDialogEx {
public:
    CMainDlg();

    enum { IDD = IDD_MAINDLG };

protected:
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedConnect();
    afx_msg void OnBnClickedSend();
    afx_msg void OnClose();
    DECLARE_MESSAGE_MAP()

private:
    void appendHistory(const CString& text);
    void recvThreadFunc();

    SOCKET m_socket = INVALID_SOCKET;
    std::thread m_recvThread;
    std::atomic<bool> m_running{false};

    CEdit m_history;
    CEdit m_input;
    CEdit m_server;
    CEdit m_name;
};
