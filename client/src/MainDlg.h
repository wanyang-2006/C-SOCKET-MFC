#pragma once
#include <afxwin.h>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include "chat/protocol.h"

class CMainDlg : public CDialogEx {
public:
    CMainDlg();

    enum { IDD = 1000 };

protected:
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()

    // 控件
    CEdit m_editServer;
    CEdit m_editPort;
    CEdit m_editUser;
    CEdit m_editPass;
    CButton m_btnRegister;
    CButton m_btnLogin;

    CEdit m_editFriend;
    CButton m_btnAddFriend;

    CEdit m_editGroup;
    CButton m_btnCreateGroup;
    CButton m_btnJoinGroup;

    CEdit m_editMessage;
    CButton m_btnSendToUser;
    CButton m_btnSendToGroup;

    CListBox m_listLog;

    // 网络
    std::thread m_netThread;
    std::atomic<bool> m_running{false};
    int m_sock{-1};
    std::mutex m_sendMtx;

    void AppendLog(const std::wstring& text);
    void NetLoop(const std::string& host, uint16_t port);
    void SendMsg(const chat::Message& m);

    afx_msg void OnBnClickedRegister();
    afx_msg void OnBnClickedLogin();
    afx_msg void OnBnClickedAddFriend();
    afx_msg void OnBnClickedCreateGroup();
    afx_msg void OnBnClickedJoinGroup();
    afx_msg void OnBnClickedSendToUser();
    afx_msg void OnBnClickedSendToGroup();
};
