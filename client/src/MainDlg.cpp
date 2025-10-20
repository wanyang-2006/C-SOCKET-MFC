#include "MainDlg.h"
#include "resource.h"
#include <sstream>
#include <string>
#include <codecvt>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static std::string WideToUtf8(const std::wstring& w) {
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
    return conv.to_bytes(w);
}
static std::wstring Utf8ToWide(const std::string& s) {
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
    return conv.from_bytes(s);
}

CMainDlg::CMainDlg() : CDialogEx(IDD) {}

BEGIN_MESSAGE_MAP(CMainDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BTN_REGISTER, &CMainDlg::OnBnClickedRegister)
    ON_BN_CLICKED(IDC_BTN_LOGIN, &CMainDlg::OnBnClickedLogin)
    ON_BN_CLICKED(IDC_BTN_ADD_FRIEND, &CMainDlg::OnBnClickedAddFriend)
    ON_BN_CLICKED(IDC_BTN_CREATE_GROUP, &CMainDlg::OnBnClickedCreateGroup)
    ON_BN_CLICKED(IDC_BTN_JOIN_GROUP, &CMainDlg::OnBnClickedJoinGroup)
    ON_BN_CLICKED(IDC_BTN_SEND_USER, &CMainDlg::OnBnClickedSendToUser)
    ON_BN_CLICKED(IDC_BTN_SEND_GROUP, &CMainDlg::OnBnClickedSendToGroup)
END_MESSAGE_MAP()

BOOL CMainDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    SetWindowText(L"Socket聊天 - 注册/好友/群聊 示例");

    // 创建控件（简单布局，无美化）
    int y = 10; int x = 10; int w = 250; int h = 24; int gap = 6;

    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"服务器:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editServer.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_AUTOHSCROLL, CRect(x+60, y, x+60+w, y+h), this, IDC_EDIT_SERVER);
    m_editServer.SetWindowTextW(L"127.0.0.1");

    y += h + gap;
    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"端口:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editPort.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_AUTOHSCROLL, CRect(x+60, y, x+60+100, y+h), this, IDC_EDIT_PORT);
    m_editPort.SetWindowTextW(L"5555");

    y += h + gap;
    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"用户名:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editUser.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_AUTOHSCROLL, CRect(x+60, y, x+60+w, y+h), this, IDC_EDIT_USER);

    y += h + gap;
    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"密码:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editPass.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_PASSWORD|ES_AUTOHSCROLL, CRect(x+60, y, x+60+w, y+h), this, IDC_EDIT_PASS);

    y += h + gap;
    m_btnRegister.Create(L"注册", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x, y, x+60, y+h), this, IDC_BTN_REGISTER);
    m_btnLogin.Create(L"登录", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x+70, y, x+130, y+h), this, IDC_BTN_LOGIN);

    y += h + gap;
    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"好友:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editFriend.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_AUTOHSCROLL, CRect(x+60, y, x+60+w, y+h), this, IDC_EDIT_FRIEND);
    m_btnAddFriend.Create(L"加好友", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x+320, y, x+380, y+h), this, IDC_BTN_ADD_FRIEND);

    y += h + gap;
    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"群名:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editGroup.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_AUTOHSCROLL, CRect(x+60, y, x+60+w, y+h), this, IDC_EDIT_GROUP);
    m_btnCreateGroup.Create(L"建群", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x+320, y, x+380, y+h), this, IDC_BTN_CREATE_GROUP);
    m_btnJoinGroup.Create(L"加群", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x+390, y, x+450, y+h), this, IDC_BTN_JOIN_GROUP);

    y += h + gap;
    CreateDlgControl(WS_CHILD|WS_VISIBLE|SS_LEFT, L"消息:", x, y, 60, h, 0, (HMENU)0, L"STATIC");
    m_editMessage.Create(WS_CHILD|WS_BORDER|WS_VISIBLE|ES_AUTOHSCROLL, CRect(x+60, y, x+60+w+200, y+h), this, IDC_EDIT_MESSAGE);

    y += h + gap;
    m_btnSendToUser.Create(L"发给好友", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x, y, x+80, y+h), this, IDC_BTN_SEND_USER);
    m_btnSendToGroup.Create(L"发到群", WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON, CRect(x+90, y, x+170, y+h), this, IDC_BTN_SEND_GROUP);

    y += h + gap;
    m_listLog.Create(WS_CHILD|WS_VISIBLE|WS_BORDER|LBS_NOTIFY, CRect(x, y, x+600, y+260), this, IDC_LIST_LOG);

    return TRUE;
}

void CMainDlg::AppendLog(const std::wstring& text) {
    m_listLog.AddString(text.c_str());
}

void CMainDlg::SendMsg(const chat::Message& m) {
    auto s = chat::encode(m);
#ifdef _WIN32
    std::lock_guard<std::mutex> lk(m_sendMtx);
    send(m_sock, s.c_str(), (int)s.size(), 0);
#else
    // Not used on Linux for MFC
#endif
}

void CMainDlg::NetLoop(const std::string& host, uint16_t port) {
#ifdef _WIN32
    WSADATA wsaData; WSAStartup(MAKEWORD(2,2), &wsaData);
    addrinfo hints{}; hints.ai_family=AF_INET; hints.ai_socktype=SOCK_STREAM; hints.ai_protocol=IPPROTO_TCP;
    addrinfo* res=nullptr;
    std::string portStr = std::to_string(port);
    if (getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res)!=0) {
        AppendLog(L"解析服务器失败"); return; }
    SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (connect(s, res->ai_addr, (int)res->ai_addrlen)!=0) { freeaddrinfo(res); AppendLog(L"连接失败"); return; }
    freeaddrinfo(res);
    m_sock = (int)s;

    char buf[4096];
    std::string rb;
    while (m_running) {
        int n = recv((SOCKET)m_sock, buf, sizeof(buf), 0);
        if (n<=0) break;
        rb.append(buf, buf+n);
        size_t pos;
        while ((pos = rb.find('\n')) != std::string::npos) {
            std::string line = rb.substr(0, pos+1);
            rb.erase(0, pos+1);
            auto msgOpt = chat::decode(line);
            if (!msgOpt) continue;
            auto& msg = *msgOpt;
            if (msg.type == "REGISTER_ACK") AppendLog(L"注册: 成功");
            else if (msg.type == "LOGIN_ACK") AppendLog(L"登录: 成功");
            else if (msg.type == "ADD_FRIEND_ACK") AppendLog(L"加好友: 成功");
            else if (msg.type == "CREATE_GROUP_ACK") AppendLog(L"建群: 成功");
            else if (msg.type == "JOIN_GROUP_ACK") AppendLog(L"加群: 成功");
            else if (msg.type == "RECV_MSG") {
                auto from = Utf8ToWide(chat::getField(msg, "from").value_or(""));
                auto body = Utf8ToWide(chat::getField(msg, "body").value_or(""));
                AppendLog(L"[好友]" + from + L": " + body);
            } else if (msg.type == "RECV_GROUP_MSG") {
                auto from = Utf8ToWide(chat::getField(msg, "from").value_or(""));
                auto group = Utf8ToWide(chat::getField(msg, "group").value_or(""));
                auto body = Utf8ToWide(chat::getField(msg, "body").value_or(""));
                AppendLog(L"[群:" + group + L"]" + from + L": " + body);
            } else if (msg.type == "FRIEND_ADDED") {
                auto u = Utf8ToWide(chat::getField(msg, "user").value_or(""));
                AppendLog(L"系统: 好友互加成功: " + u);
            } else if (msg.type == "ERROR") {
                auto e = Utf8ToWide(chat::getField(msg, "error").value_or("错误"));
                AppendLog(L"错误: " + e);
            }
        }
    }
    closesocket((SOCKET)m_sock);
    WSACleanup();
#endif
}

void CMainDlg::OnBnClickedRegister() {
    CString hostW, portW, userW, passW;
    m_editServer.GetWindowTextW(hostW);
    m_editPort.GetWindowTextW(portW);
    m_editUser.GetWindowTextW(userW);
    m_editPass.GetWindowTextW(passW);

    std::string host = WideToUtf8(std::wstring(hostW));
    uint16_t port = (uint16_t)_wtoi(portW);

    if (!m_running) { m_running=true; m_netThread = std::thread(&CMainDlg::NetLoop, this, host, port); Sleep(300); }

    chat::Message m{"REGISTER",{}}; chat::setField(m,"username",WideToUtf8(std::wstring(userW))); chat::setField(m,"password",WideToUtf8(std::wstring(passW)));
    SendMsg(m);
}

void CMainDlg::OnBnClickedLogin() {
    CString userW, passW;
    m_editUser.GetWindowTextW(userW);
    m_editPass.GetWindowTextW(passW);
    chat::Message m{"LOGIN",{}}; chat::setField(m,"username",WideToUtf8(std::wstring(userW))); chat::setField(m,"password",WideToUtf8(std::wstring(passW)));
    SendMsg(m);
}

void CMainDlg::OnBnClickedAddFriend() {
    CString f;
    m_editFriend.GetWindowTextW(f);
    chat::Message m{"ADD_FRIEND",{}}; chat::setField(m,"target",WideToUtf8(std::wstring(f)));
    SendMsg(m);
}

void CMainDlg::OnBnClickedCreateGroup() {
    CString g; m_editGroup.GetWindowTextW(g);
    chat::Message m{"CREATE_GROUP",{}}; chat::setField(m,"group",WideToUtf8(std::wstring(g)));
    SendMsg(m);
}

void CMainDlg::OnBnClickedJoinGroup() {
    CString g; m_editGroup.GetWindowTextW(g);
    chat::Message m{"JOIN_GROUP",{}}; chat::setField(m,"group",WideToUtf8(std::wstring(g)));
    SendMsg(m);
}

void CMainDlg::OnBnClickedSendToUser() {
    CString f, b; m_editFriend.GetWindowTextW(f); m_editMessage.GetWindowTextW(b);
    chat::Message m{"SEND_MSG",{}}; chat::setField(m,"scope","user"); chat::setField(m,"to",WideToUtf8(std::wstring(f))); chat::setField(m,"body",WideToUtf8(std::wstring(b)));
    SendMsg(m);
}

void CMainDlg::OnBnClickedSendToGroup() {
    CString g, b; m_editGroup.GetWindowTextW(g); m_editMessage.GetWindowTextW(b);
    chat::Message m{"SEND_MSG",{}}; chat::setField(m,"scope","group"); chat::setField(m,"to",WideToUtf8(std::wstring(g))); chat::setField(m,"body",WideToUtf8(std::wstring(b)));
    SendMsg(m);
}
