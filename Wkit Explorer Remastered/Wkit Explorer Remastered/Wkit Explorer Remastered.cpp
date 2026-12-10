#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <shellapi.h>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")

#define ID_BTN_BACK    1001
#define ID_BTN_FWD     1002
#define ID_PATH        1004
#define ID_LISTVIEW    1005
#define ID_MENU_INFO   2000

#define CMD_OPEN_EXPLORER 3001
#define CMD_FILE_INFO     3002
#define CMD_PROPERTIES    3003
#define CMD_OPEN          3004
#define CMD_COPY_PATH     3005
#define CMD_REFRESH       3006

HINSTANCE g_hInst;
HWND g_hBtnBack, g_hBtnFwd, g_hPath, g_hList;
std::vector<std::wstring> g_history;
int g_histIdx = -1;

void RefreshList();
std::wstring GetCurrentPath();
void NavigateTo(const std::wstring& path, bool addToHistory = true);

void NavigateTo(const std::wstring& path, bool addToHistory) {
    if (addToHistory) {
        if (g_histIdx + 1 < (int)g_history.size())
            g_history.resize(g_histIdx + 1);
        g_history.push_back(path);
        g_histIdx = (int)g_history.size() - 1;
    }
    SetWindowTextW(g_hPath, path.c_str());
    RefreshList();
}
void GoBack() { if (g_histIdx > 0) { g_histIdx--; NavigateTo(g_history[g_histIdx], false); } }
void GoForward() { if (g_histIdx + 1 < (int)g_history.size()) { g_histIdx++; NavigateTo(g_history[g_histIdx], false); } }

std::wstring GetCurrentPath() {
    wchar_t buf[MAX_PATH]; GetWindowTextW(g_hPath, buf, MAX_PATH); return buf;
}

std::wstring GetSelectedItemPath() {
    int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);
    if (sel < 0) return L"";
    wchar_t text[MAX_PATH];
    ListView_GetItemText(g_hList, sel, 0, text, MAX_PATH);
    std::wstring full = GetCurrentPath();
    if (full.back() != L'\\') full += L'\\';
    return full + text;
}

std::wstring FormatSize(ULONGLONG size) {
    const wchar_t* units[] = { L"B", L"KB", L"MB", L"GB", L"TB" };
    double s = (double)size; int u = 0;
    while (s >= 1024 && u < 4) { s /= 1024; u++; }
    wchar_t buf[64];
    swprintf(buf, 64, L"%.2f %s", s, units[u]);
    return buf;
}

std::wstring FormatTime(const FILETIME& ft) {
    FILETIME lt; SYSTEMTIME st;
    if (!FileTimeToLocalFileTime(&ft, &lt) || !FileTimeToSystemTime(&lt, &st)) return L"N/A";
    wchar_t buf[64];
    swprintf(buf, 64, L"%04d-%02d-%02d %02d:%02d:%02d",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

void RefreshList() {
    ListView_DeleteAllItems(g_hList);

    HIMAGELIST hOld = ListView_GetImageList(g_hList, LVSIL_SMALL);
    if (hOld) ImageList_Destroy(hOld);
    HIMAGELIST hil = ImageList_Create(GetSystemMetrics(SM_CXSMICON),
        GetSystemMetrics(SM_CYSMICON),
        ILC_COLOR32 | ILC_MASK, 100, 100);
    ListView_SetImageList(g_hList, hil, LVSIL_SMALL);

    std::wstring path = GetCurrentPath();
    if (path.empty()) return;
    std::wstring pattern = path;
    if (pattern.back() != L'\\') pattern += L'\\';
    pattern += L'*';

    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    int idx = 0;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;

        std::wstring full = path;
        if (full.back() != L'\\') full += L'\\';
        full += name;

        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = idx;
        item.pszText = (LPWSTR)name.c_str();
        item.lParam = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;

        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(full.c_str(), 0, &sfi, sizeof(sfi),
            SHGFI_ICON | SHGFI_SMALLICON | SHGFI_ADDOVERLAYS)) {
            int img = ImageList_AddIcon(hil, sfi.hIcon);
            DestroyIcon(sfi.hIcon);
            item.iImage = img;
            item.mask |= LVIF_IMAGE;
        }

        ListView_InsertItem(g_hList, &item);
        idx++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

void ShowFileInfo() {
    std::wstring path = GetSelectedItemPath();
    if (path.empty()) {
        MessageBoxW(nullptr, L"Select an item first.", L"File Info", MB_OK | MB_ICONINFORMATION);
        return;
    }
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(path.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
        MessageBoxW(nullptr, L"Cannot read file info.", L"File Info", MB_OK | MB_ICONERROR);
        return;
    }
    std::wostringstream ss;
    ss << L"Name:      " << fd.cFileName << L"\n";
    ss << L"Path:      " << path << L"\n";
    ss << L"Type:      " << (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? L"Folder" : L"File") << L"\n";
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        std::wstring ext = PathFindExtensionW(path.c_str());
        ss << L"Extension: " << (ext.empty() ? L"(none)" : ext) << L"\n";
        ss << L"Size:      " << FormatSize(((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow) << L"\n";
    }
    ss << L"Created:   " << FormatTime(fd.ftCreationTime) << L"\n";
    ss << L"Modified:  " << FormatTime(fd.ftLastWriteTime) << L"\n";
    ss << L"Accessed:  " << FormatTime(fd.ftLastAccessTime) << L"\n";
    ss << L"Attributes:";
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)  ss << L" Directory";
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)   ss << L" ReadOnly";
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)     ss << L" Hidden";
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM)     ss << L" System";
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_ARCHIVE)    ss << L" Archive";
    FindClose(h);
    MessageBoxW(nullptr, ss.str().c_str(), L"File Info", MB_OK | MB_ICONINFORMATION);
}

void OpenInExplorer() {
    std::wstring path = GetSelectedItemPath();
    if (path.empty()) path = GetCurrentPath();
    DWORD attr = GetFileAttributesW(path.c_str());

    std::wstring params;
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY))
        params = L"/select,\"" + path + L"\"";
    else
        params = L"\"" + path + L"\"";

    ShellExecuteW(nullptr, L"open", L"explorer.exe", params.c_str(), nullptr, SW_SHOW);
}

void ShowContextMenu(HWND hwnd, POINT pt) {
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, CMD_OPEN, L"Open");
    AppendMenuW(hMenu, MF_STRING, CMD_OPEN_EXPLORER, L"Open in Windows Explorer");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, CMD_FILE_INFO, L"File Info");
    AppendMenuW(hMenu, MF_STRING, CMD_PROPERTIES, L"Properties");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, CMD_COPY_PATH, L"Copy Path");
    AppendMenuW(hMenu, MF_STRING, CMD_REFRESH, L"Refresh");

    int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN,
        pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);

    switch (cmd) {
    case CMD_OPEN: {
        std::wstring p = GetSelectedItemPath();
        if (p.empty()) break;
        DWORD attr = GetFileAttributesW(p.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
            NavigateTo(p);
        else
            ShellExecuteW(nullptr, L"open", p.c_str(), nullptr, nullptr, SW_SHOW);
        break;
    }
    case CMD_OPEN_EXPLORER: OpenInExplorer(); break;
    case CMD_FILE_INFO:     ShowFileInfo(); break;
    case CMD_PROPERTIES: {
        std::wstring p = GetSelectedItemPath();
        if (p.empty()) p = GetCurrentPath();
        SHELLEXECUTEINFOW sei{ sizeof(sei) };
        sei.lpVerb = L"properties";
        sei.lpFile = p.c_str();
        sei.nShow = SW_SHOW;
        sei.fMask = SEE_MASK_INVOKEIDLIST;
        ShellExecuteExW(&sei);
        break;
    }
    case CMD_COPY_PATH: {
        std::wstring p = GetSelectedItemPath();
        if (p.empty()) p = GetCurrentPath();
        OpenClipboard(hwnd); EmptyClipboard();
        HGLOBAL hglb = GlobalAlloc(GMEM_MOVEABLE, (p.size() + 1) * 2);
        memcpy(GlobalLock(hglb), p.c_str(), (p.size() + 1) * 2);
        GlobalUnlock(hglb);
        SetClipboardData(CF_UNICODETEXT, hglb);
        CloseClipboard();
        break;
    }
    case CMD_REFRESH: RefreshList(); break;
    }
}

void LayoutControls(HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    int btnW = 40, btnH = 28, pad = 6;
    MoveWindow(g_hBtnBack, pad, pad, btnW, btnH, TRUE);
    MoveWindow(g_hBtnFwd, rc.right - pad - btnW, pad, btnW, btnH, TRUE);
    MoveWindow(g_hPath, pad + btnW + pad, pad,
        rc.right - 2 * (pad + btnW + pad), btnH, TRUE);
    MoveWindow(g_hList, 0, pad + btnH + pad, rc.right, rc.bottom - (pad + btnH + pad), TRUE);
    LVCOLUMNW col{}; col.mask = LVCF_WIDTH; col.cx = rc.right - 40;
    ListView_SetColumn(g_hList, 0, &col);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        int btnW = 40, btnH = 28, pad = 6;
        g_hBtnBack = CreateWindowW(L"BUTTON", L"<", WS_CHILD | WS_VISIBLE,
            pad, pad, btnW, btnH, hwnd, (HMENU)ID_BTN_BACK, g_hInst, nullptr);
        g_hBtnFwd = CreateWindowW(L"BUTTON", L">", WS_CHILD | WS_VISIBLE,
            0, pad, btnW, btnH, hwnd, (HMENU)ID_BTN_FWD, g_hInst, nullptr);
        g_hPath = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            0, pad, 100, btnH, hwnd, (HMENU)ID_PATH, g_hInst, nullptr);
        g_hList = CreateWindowW(WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_ICON,
            0, 0, 100, 100, hwnd, (HMENU)ID_LISTVIEW, g_hInst, nullptr);
        LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR)L"Name"; col.cx = 600;
        ListView_InsertColumn(g_hList, 0, &col);
        ListView_SetExtendedListViewStyle(g_hList, LVS_EX_FULLROWSELECT);
        LayoutControls(hwnd);
        return 0;
    }
    case WM_SIZE: LayoutControls(hwnd); return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_BTN_BACK) GoBack();
        else if (LOWORD(wp) == ID_BTN_FWD) GoForward();
        else if (LOWORD(wp) == ID_MENU_INFO) {
            MessageBoxW(hwnd,
                L"wkit explorer\n"
                L"Version: 1.0\n"
                L"Written in: C++ (WinAPI)\n"
                L"Author: wkituser (github)",
                L"Info", MB_OK | MB_ICONINFORMATION);
        }
        else if (LOWORD(wp) == ID_PATH && HIWORD(wp) == EN_KILLFOCUS)
            NavigateTo(GetCurrentPath());
        return 0;
    case WM_NOTIFY: {
        NMHDR* nm = (NMHDR*)lp;
        if (nm->hwndFrom == g_hList) {
            if (nm->code == NM_DBLCLK) {
                std::wstring p = GetSelectedItemPath();
                if (p.empty()) break;
                DWORD attr = GetFileAttributesW(p.c_str());
                if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
                    NavigateTo(p);
                else
                    ShellExecuteW(nullptr, L"open", p.c_str(), nullptr, nullptr, SW_SHOW);
            }
            else if (nm->code == NM_CLICK || nm->code == NM_RCLICK) {
                POINT pt; GetCursorPos(&pt);
                ShowContextMenu(hwnd, pt);
            }
        }
        break;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmd) {
    g_hInst = hInst;
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"wkit_explorer_class";
    RegisterClassExW(&wc);

    HMENU hMenuBar = CreateMenu();
    HMENU hHelp = CreateMenu();
    AppendMenuW(hHelp, MF_STRING, ID_MENU_INFO, L"Info");
    AppendMenuW(hMenuBar, MF_POPUP, (UINT_PTR)hHelp, L"Help");

    HWND hwnd = CreateWindowExW(0, L"wkit_explorer_class", L"wkit explorer",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 800, 500,
        nullptr, hMenuBar, hInst, nullptr);
    ShowWindow(hwnd, nCmd);

    wchar_t desktop[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_DESKTOP, nullptr, 0, desktop);
    g_history.push_back(desktop); g_histIdx = 0;
    NavigateTo(desktop, false);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return 0;
}