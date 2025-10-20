#include "MainDlg.h"
#include "resource.h"

BEGIN_MESSAGE_MAP(CMainDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BUTTON_CONNECT, &CMainDlg::OnBnClickedConnect)
    ON_BN_CLICKED(IDC_BUTTON_SEND, &CMainDlg::OnBnClickedSend)
    ON_WM_CLOSE()
END_MESSAGE_MAP()

CMainDlg::CMainDlg() : CDialogEx(IDD_MAINDLG) {}

BOOL CMainDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    m_history.SubclassDlgItem(IDC_EDIT_HISTORY, this);
    m_input.SubclassDlgItem(IDC_EDIT_INPUT, this);
    m_server.SubclassDlgItem(IDC_EDIT_SERVER, this);
    m_name.SubclassDlgItem(IDC_EDIT_NAME, this);
    m_server.SetWindowTextW(L"127.0.0.1:5555");
    return TRUE;
}

void CMainDlg::appendHistory(const CString& text) {
    int len = m_history.GetWindowTextLengthW();
    m_history.SetSel(len, len);
    m_history.ReplaceSel(text + L"\r\n");
}

void CMainDlg::OnBnClickedConnect() {
    if (m_socket != INVALID_SOCKET) return;

    CString serverText, nameText;
    m_server.GetWindowTextW(serverText);
    m_name.GetWindowTextW(nameText);
    if (serverText.IsEmpty() || nameText.IsEmpty()) { appendHistory(L"[系统] 请输入服务器和昵称"); return; }

    WSADATA wsaData; WSAStartup(MAKEWORD(2,2), &wsaData);

    CStringA serverA(serverText), nameA(nameText);
    std::string serverStr(serverA), nameStr(nameA);

    std::string host = "127.0.0.1"; int port = 5555;
    size_t colon = serverStr.find(':');
    if (colon != std::string::npos) {
        host = serverStr.substr(0, colon);
        port = atoi(serverStr.substr(colon + 1).c_str());
    } else {
        host = serverStr;
    }

    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET) { appendHistory(L"[系统] 创建Socket失败"); return; }

    sockaddr_in srv{}; srv.sin_family = AF_INET; srv.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &srv.sin_addr);
    if (connect(m_socket, (sockaddr*)&srv, sizeof(srv)) == SOCKET_ERROR) {
        appendHistory(L"[系统] 连接失败"); closesocket(m_socket); m_socket = INVALID_SOCKET; return;
    }

    // send nickname first (length-prefixed)
    int nlen = (int)nameStr.size();
    send(m_socket, (const char*)&nlen, sizeof(nlen), 0);
    send(m_socket, nameStr.c_str(), nlen, 0);

    m_running = true;
    m_recvThread = std::thread(&CMainDlg::recvThreadFunc, this);
    appendHistory(L"[系统] 已连接");
}

void CMainDlg::OnBnClickedSend() {
    if (m_socket == INVALID_SOCKET) return;
    CString text; m_input.GetWindowTextW(text); if (text.IsEmpty()) return;
    CStringA a(text); std::string msg(a);

    int len = (int)msg.size();
    send(m_socket, (const char*)&len, sizeof(len), 0);
    send(m_socket, msg.c_str(), len, 0);

    m_input.SetWindowTextW(L"");
}

void CMainDlg::recvThreadFunc() {
    while (m_running) {
        int len = 0;
        int r = recv(m_socket, (char*)&len, sizeof(len), MSG_WAITALL);
        if (r <= 0) break;
        if (len <= 0 || len > 8192) break;
        std::string buf(len, '\0');
        r = recv(m_socket, &buf[0], len, MSG_WAITALL);
        if (r <= 0) break;
        CStringW w(CA2W(buf.c_str()));
        appendHistory(w);
    }
    if (m_socket != INVALID_SOCKET) { closesocket(m_socket); m_socket = INVALID_SOCKET; }
}

void CMainDlg::OnClose() {
    m_running = false;
    if (m_socket != INVALID_SOCKET) shutdown(m_socket, SD_BOTH);
    if (m_recvThread.joinable()) m_recvThread.join();
    if (m_socket != INVALID_SOCKET) { closesocket(m_socket); m_socket = INVALID_SOCKET; }
    WSACleanup();
    CDialogEx::OnClose();
}
