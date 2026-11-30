// Digital Library Search and Recommendation Engine
// Native Windows GUI (Win32) + standard ISO C++17. No Qt, Python, browser or database server.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <uxtheme.h>

#include "LibraryEngine.h"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

namespace {
constexpr COLORREF BG = RGB(246, 248, 252);
constexpr COLORREF INK = RGB(24, 39, 65);
constexpr COLORREF MUTED = RGB(103, 117, 139);
constexpr COLORREF BLUE = RGB(49, 99, 225);
constexpr COLORREF TEAL = RGB(15, 144, 119);
constexpr COLORREF BORDER = RGB(226, 231, 239);
constexpr COLORREF SIDEBAR = RGB(18, 33, 57);
constexpr int SIDEBAR_W = 221;
constexpr int CONTENT_X = 246;

constexpr int ID_SEARCH = 101;
constexpr int ID_GENRE = 102;
constexpr int ID_SORT = 103;
constexpr int ID_CLEAR = 104;
constexpr int ID_LIST = 105;
constexpr int ID_RECS = 106;
constexpr int ID_NAV_LIBRARY = 110;
constexpr int ID_NAV_FOR_YOU = 111;
constexpr int ID_NAV_SHELF = 112;
constexpr int ID_NAV_ANALYTICS = 113;
constexpr int ID_NEW = 120;
constexpr int ID_BORROW = 121;
constexpr int ID_FAVORITE = 122;
constexpr int ID_EDIT = 123;
constexpr int ID_DELETE = 124;
constexpr int ID_EXPORT = 125;
constexpr int ID_ABOUT = 126;
constexpr int ID_FOCUS_SEARCH = 130;
constexpr int ID_REFRESH = 131;
constexpr int ID_SAVE_DIALOG = 201;
constexpr int ID_CANCEL_DIALOG = 202;

enum class Page { Library, ForYou, Shelf, Analytics };

std::wstring wide(const std::string& src) {
    if (src.empty()) return L"";
    const int size = MultiByteToWideChar(CP_UTF8, 0, src.data(),
                                        static_cast<int>(src.size()), nullptr, 0);
    if (size <= 0) return L"";
    std::wstring out(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, src.data(), static_cast<int>(src.size()),
                        &out[0], size);
    return out;
}

std::string utf8(const std::wstring& src) {
    if (src.empty()) return "";
    const int size = WideCharToMultiByte(CP_UTF8, 0, src.data(),
                                        static_cast<int>(src.size()), nullptr, 0,
                                        nullptr, nullptr);
    if (size <= 0) return "";
    std::string out(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, src.data(), static_cast<int>(src.size()),
                        &out[0], size, nullptr, nullptr);
    return out;
}

std::wstring controlText(HWND hwnd) {
    const int length = GetWindowTextLengthW(hwnd);
    std::wstring result(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(hwnd, &result[0], length + 1);
    result.resize(static_cast<size_t>(length));
    return result;
}

HFONT font(int px, int weight = FW_NORMAL) {
    return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

void setFont(HWND hwnd, HFONT f) {
    SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(f), TRUE);
}

void roundedBox(HDC dc, int x, int y, int w, int h, COLORREF fill,
                COLORREF outline = BORDER, int radius = 15) {
    if (w <= 0 || h <= 0) return;
    HBRUSH b = CreateSolidBrush(fill);
    HPEN p = CreatePen(PS_SOLID, 1, outline);
    HGDIOBJ oldB = SelectObject(dc, b);
    HGDIOBJ oldP = SelectObject(dc, p);
    RoundRect(dc, x, y, x + w, y + h, radius, radius);
    SelectObject(dc, oldP);
    SelectObject(dc, oldB);
    DeleteObject(p);
    DeleteObject(b);
}

void fillRect(HDC dc, int x, int y, int w, int h, COLORREF color) {
    RECT r = {x, y, x + w, y + h};
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &r, brush);
    DeleteObject(brush);
}

void textAt(HDC dc, const std::wstring& value, int x, int y, int width,
            int height, HFONT f, COLORREF color, UINT style = DT_LEFT | DT_SINGLELINE | DT_VCENTER) {
    HGDIOBJ oldFont = SelectObject(dc, f);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    RECT r = {x, y, x + width, y + height};
    DrawTextW(dc, value.c_str(), -1, &r, style | DT_NOPREFIX);
    SelectObject(dc, oldFont);
}

std::wstring formatOneDecimal(double n) {
    std::wostringstream os;
    os << std::fixed << std::setprecision(1) << n;
    return os.str();
}

std::filesystem::path userDatabasePath() {
    wchar_t appData[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, appData))) {
        return std::filesystem::path(appData) / L"DigitalLibraryEngine" / L"library.db";
    }
    wchar_t current[MAX_PATH] = {};
    GetCurrentDirectoryW(MAX_PATH, current);
    return std::filesystem::path(current) / L"DigitalLibraryEngine" / L"library.db";
}

std::wstring shorten(const std::wstring& str, size_t limit) {
    return str.size() <= limit ? str : str.substr(0, limit - 3) + L"...";
}

class BookEditor {
public:
    static bool open(HWND owner, HINSTANCE instance,
                     const Book* source, const std::vector<std::string>& genres,
                     Book& result) {
        BookEditor d;
        d.owner_ = owner;
        d.instance_ = instance;
        if (source) d.book_ = *source;
        d.genres_ = genres;
        static bool registered = false;
        if (!registered) {
            WNDCLASSEXW wc = {};
            wc.cbSize = sizeof(wc);
            wc.hInstance = instance;
            wc.lpszClassName = L"DigitalLibrary.BookEditor";
            wc.lpfnWndProc = &BookEditor::wndProc;
            wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
            registered = RegisterClassExW(&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
        }
        if (!registered) return false;
        RECT parentRect = {};
        GetWindowRect(owner, &parentRect);
        const int width = 558, height = 758;
        const int x = parentRect.left + (parentRect.right - parentRect.left - width) / 2;
        const int y = parentRect.top + (parentRect.bottom - parentRect.top - height) / 2;
        HWND window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"DigitalLibrary.BookEditor",
            source ? L"Edit Book | Digital Library" : L"Add Book | Digital Library",
            WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, width, height,
            owner, nullptr, instance, &d);
        if (!window) return false;
        EnableWindow(owner, FALSE);
        ShowWindow(window, SW_SHOW);
        UpdateWindow(window);
        MSG msg = {};
        while (IsWindow(window)) {
            const BOOL status = GetMessageW(&msg, nullptr, 0, 0);
            if (status <= 0) {
                if (status == 0) PostQuitMessage(static_cast<int>(msg.wParam));
                break;
            }
            if (!IsDialogMessageW(window, &msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
        if (d.accepted_) result = d.book_;
        return d.accepted_;
    }

private:
    HWND owner_ = nullptr;
    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;
    HFONT f_ = nullptr;
    HFONT titleFont_ = nullptr;
    bool accepted_ = false;
    Book book_;
    std::vector<std::string> genres_;
    HWND title_ = nullptr, author_ = nullptr, genre_ = nullptr, year_ = nullptr;
    HWND copies_ = nullptr, rating_ = nullptr, tags_ = nullptr, description_ = nullptr;

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
        BookEditor* self = reinterpret_cast<BookEditor*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            self = static_cast<BookEditor*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->hwnd_ = hwnd;
        }
        if (!self) return DefWindowProcW(hwnd, message, wp, lp);
        switch (message) {
            case WM_CREATE: self->makeControls(); return 0;
            case WM_COMMAND:
                if (LOWORD(wp) == ID_SAVE_DIALOG && HIWORD(wp) == BN_CLICKED) {
                    self->trySave(); return 0;
                }
                if (LOWORD(wp) == ID_CANCEL_DIALOG) { DestroyWindow(hwnd); return 0; }
                break;
            case WM_CTLCOLORSTATIC:
                SetBkMode(reinterpret_cast<HDC>(wp), TRANSPARENT);
                SetTextColor(reinterpret_cast<HDC>(wp), INK);
                return reinterpret_cast<INT_PTR>(GetStockObject(WHITE_BRUSH));
            case WM_ERASEBKGND:
                {
                    RECT r;
                    GetClientRect(hwnd, &r);
                    FillRect(reinterpret_cast<HDC>(wp), &r, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
                }
                return 1;
            case WM_CLOSE: DestroyWindow(hwnd); return 0;
            case WM_DESTROY:
                DeleteObject(self->f_);
                DeleteObject(self->titleFont_);
                return 0;
        }
        return DefWindowProcW(hwnd, message, wp, lp);
    }

    HWND label(const wchar_t* caption, int x, int y, int w) {
        HWND h = CreateWindowExW(0, L"STATIC", caption, WS_CHILD | WS_VISIBLE,
            x, y, w, 24, hwnd_, nullptr, instance_, nullptr);
        setFont(h, f_);
        return h;
    }

    HWND edit(const std::wstring& content, int x, int y, int w, int h, DWORD extra = 0) {
        HWND e = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", content.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | extra,
            x, y, w, h, hwnd_, nullptr, instance_, nullptr);
        setFont(e, f_);
        return e;
    }

    void makeControls() {
        f_ = font(17);
        titleFont_ = font(24, FW_BOLD);
        HWND titleLabel = CreateWindowExW(0, L"STATIC",
            book_.id ? L"Update library record" : L"Add a new book",
            WS_CHILD | WS_VISIBLE, 25, 15, 470, 34, hwnd_, nullptr, instance_, nullptr);
        setFont(titleLabel, titleFont_);
        label(L"BOOK TITLE *", 26, 61, 480);
        title_ = edit(wide(book_.title), 26, 86, 496, 32, ES_AUTOHSCROLL);
        label(L"AUTHOR *", 26, 124, 480);
        author_ = edit(wide(book_.author), 26, 149, 496, 32, ES_AUTOHSCROLL);
        label(L"GENRE *", 26, 187, 480);
        genre_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_COMBOBOXW, wide(book_.genre).c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL,
            26, 212, 496, 250, hwnd_, nullptr, instance_, nullptr);
        setFont(genre_, f_);
        for (const auto& genre : genres_) SendMessageW(genre_, CB_ADDSTRING, 0,
                                              reinterpret_cast<LPARAM>(wide(genre).c_str()));
        label(L"PUBLICATION YEAR *", 26, 251, 220);
        label(L"TOTAL COPIES *", 283, 251, 220);
        year_ = edit(std::to_wstring(book_.year), 26, 276, 237, 32, ES_NUMBER);
        copies_ = edit(std::to_wstring(book_.totalCopies), 283, 276, 239, 32, ES_NUMBER);
        label(L"RATING (0.0 - 5.0) *", 26, 314, 480);
        rating_ = edit(formatOneDecimal(book_.rating), 26, 339, 496, 32, ES_AUTOHSCROLL);
        label(L"TOPIC TAGS (comma separated)", 26, 377, 480);
        tags_ = edit(wide(book_.tags), 26, 402, 496, 32, ES_AUTOHSCROLL);
        label(L"DESCRIPTION", 26, 440, 480);
        description_ = edit(wide(book_.description), 26, 465, 496, 107,
                            ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL);
        label(L"* Required fields  |  Changes are saved automatically", 26, 590, 490);
        HWND cancel = CreateWindowExW(0, L"BUTTON", L"Cancel",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            268, 631, 120, 38, hwnd_, reinterpret_cast<HMENU>(ID_CANCEL_DIALOG), instance_, nullptr);
        HWND save = CreateWindowExW(0, L"BUTTON", book_.id ? L"Save Changes" : L"Add Book",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            402, 631, 120, 38, hwnd_, reinterpret_cast<HMENU>(ID_SAVE_DIALOG), instance_, nullptr);
        setFont(cancel, f_);
        setFont(save, f_);
        SetFocus(title_);
    }

    void trySave() {
        Book updated = book_;
        updated.title = utf8(controlText(title_));
        updated.author = utf8(controlText(author_));
        updated.genre = utf8(controlText(genre_));
        updated.tags = utf8(controlText(tags_));
        updated.description = utf8(controlText(description_));
        try {
            std::wstring y = controlText(year_);
            std::wstring c = controlText(copies_);
            std::wstring r = controlText(rating_);
            size_t posY = 0, posC = 0, posR = 0;
            updated.year = std::stoi(y, &posY);
            updated.totalCopies = std::stoi(c, &posC);
            updated.rating = std::stod(r, &posR);
            if (posY != y.size() || posC != c.size() || posR != r.size() ||
                updated.year < 1450 || updated.year > 2100 ||
                updated.totalCopies < 1 || updated.totalCopies > 9999 ||
                updated.rating < 0 || updated.rating > 5) {
                throw std::invalid_argument("invalid field");
            }
        } catch (...) {
            MessageBoxW(hwnd_, L"Enter a valid year (1450-2100), copy count (1-9999), and rating (0-5).",
                        L"Check numeric fields", MB_ICONWARNING);
            return;
        }
        const auto blank = [](const std::string& text) {
            return text.find_first_not_of(" \t\r\n") == std::string::npos;
        };
        if (blank(updated.title) || blank(updated.author) || blank(updated.genre)) {
            MessageBoxW(hwnd_, L"Please enter the book title, author and genre.",
                        L"Required information", MB_ICONWARNING);
            return;
        }
        book_ = std::move(updated);
        accepted_ = true;
        DestroyWindow(hwnd_);
    }
};

class LibraryApp {
public:
    explicit LibraryApp(HINSTANCE instance)
        : instance_(instance), engine_(userDatabasePath()) {}

    int run(int show) {
        INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
        InitCommonControlsEx(&controls);
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.hInstance = instance_;
        wc.lpszClassName = L"DigitalLibrary.Main";
        wc.lpfnWndProc = &LibraryApp::windowProc;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wc.hIconSm = wc.hIcon;
        if (!RegisterClassExW(&wc)) return 1;
        hwnd_ = CreateWindowExW(0, wc.lpszClassName,
            L"Digital Library | Search & Recommendation Engine",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, 1470, 1000,
            nullptr, nullptr, instance_, this);
        if (!hwnd_) return 1;
        ShowWindow(hwnd_, show);
        UpdateWindow(hwnd_);
        ACCEL keys[] = {
            {static_cast<BYTE>(FVIRTKEY | FCONTROL), static_cast<WORD>('F'), ID_FOCUS_SEARCH},
            {static_cast<BYTE>(FVIRTKEY | FCONTROL), static_cast<WORD>('N'), ID_NEW},
            {static_cast<BYTE>(FVIRTKEY), VK_F5, ID_REFRESH}
        };
        HACCEL accel = CreateAcceleratorTableW(keys, 3);
        MSG msg = {};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (!TranslateAcceleratorW(hwnd_, accel, &msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        DestroyAcceleratorTable(accel);
        return static_cast<int>(msg.wParam);
    }

private:
    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    LibraryEngine engine_;
    HWND search_ = nullptr, genre_ = nullptr, sort_ = nullptr, list_ = nullptr;
    HWND recList_ = nullptr, clear_ = nullptr;
    HWND navLibrary_ = nullptr, navForYou_ = nullptr, navShelf_ = nullptr, navAnalytics_ = nullptr;
    HWND newBook_ = nullptr, export_ = nullptr, about_ = nullptr;
    HWND borrow_ = nullptr, favorite_ = nullptr, edit_ = nullptr, remove_ = nullptr;
    HFONT regular_ = nullptr, small_ = nullptr, bold_ = nullptr;
    HFONT big_ = nullptr, large_ = nullptr, tiny_ = nullptr;
    Page page_ = Page::Library;
    SortBy sortMode_ = SortBy::Relevance;
    int selectedId_ = 0;
    int resultCount_ = 0;
    bool updating_ = false;
    bool initializing_ = true;

    struct Layout {
        int w, h;
        int right;
        int detailX, detailW;
        int tableW, tableY, bottom;
        int recY;
    };

    Layout layout() const {
        RECT r = {};
        GetClientRect(hwnd_, &r);
        const int w = r.right, h = r.bottom;
        const int right = w - 25;
        const int dw = 356;
        const int dx = right - dw;
        return {w, h, right, dx, dw, dx - CONTENT_X - 17, 379, h - 65, h - 239};
    }

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        LibraryApp* self = reinterpret_cast<LibraryApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<LibraryApp*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->hwnd_ = hwnd;
        }
        if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
        return self->handle(msg, wp, lp);
    }

    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_CREATE: createUI(); return 0;
            case WM_GETMINMAXINFO:
                {
                    auto* limits = reinterpret_cast<MINMAXINFO*>(lp);
                    limits->ptMinTrackSize.x = 1190;
                    limits->ptMinTrackSize.y = 890;
                    return 0;
                }
            case WM_SIZE:
                if (search_) arrange();
                return 0;
            case WM_ERASEBKGND: return 1;
            case WM_PAINT: paint(); return 0;
            case WM_DRAWITEM:
                if (drawButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp))) return TRUE;
                break;
            case WM_NOTIFY:
                if (reinterpret_cast<NMHDR*>(lp)->idFrom == ID_LIST) {
                    auto* note = reinterpret_cast<NMHDR*>(lp);
                    if (note->code == LVN_ITEMCHANGED && !updating_) {
                        const int row = ListView_GetNextItem(list_, -1, LVNI_SELECTED);
                        if (row >= 0) {
                            LVITEMW item = {};
                            item.iItem = row;
                            item.mask = LVIF_PARAM;
                            if (ListView_GetItem(list_, &item) && selectedId_ != static_cast<int>(item.lParam)) {
                                selectedId_ = static_cast<int>(item.lParam);
                                updateDetails();
                            }
                        }
                        return 0;
                    }
                    if (note->code == NM_DBLCLK) { editSelected(); return 0; }
                    if (note->code == LVN_COLUMNCLICK) {
                        const auto* col = reinterpret_cast<NMLISTVIEW*>(lp);
                        const SortBy modes[] = {SortBy::Title, SortBy::Title,
                                                 SortBy::Title, SortBy::Newest,
                                                 SortBy::Rating, SortBy::Availability};
                        if (col->iSubItem >= 0 && col->iSubItem < 6) {
                            sortMode_ = modes[col->iSubItem];
                            SendMessageW(sort_, CB_SETCURSEL,
                                         static_cast<WPARAM>(sortIndex(sortMode_)), 0);
                            rebuildView();
                        }
                        return 0;
                    }
                }
                break;
            case WM_COMMAND:
                onCommand(LOWORD(wp), HIWORD(wp));
                return 0;
            case WM_DESTROY:
                DeleteObject(regular_);
                DeleteObject(small_);
                DeleteObject(bold_);
                DeleteObject(big_);
                DeleteObject(large_);
                DeleteObject(tiny_);
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(hwnd_, msg, wp, lp);
    }

    HWND button(const wchar_t* label, int id) {
        HWND h = CreateWindowExW(0, L"BUTTON", label,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 100, 38, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            instance_, nullptr);
        setFont(h, regular_);
        return h;
    }

    void createUI() {
        regular_ = font(17);
        small_ = font(14);
        tiny_ = font(12);
        bold_ = font(17, FW_SEMIBOLD);
        big_ = font(28, FW_BOLD);
        large_ = font(22, FW_BOLD);
        navLibrary_ = button(L"  Library catalog", ID_NAV_LIBRARY);
        navForYou_ = button(L"  For you", ID_NAV_FOR_YOU);
        navShelf_ = button(L"  My shelf", ID_NAV_SHELF);
        navAnalytics_ = button(L"  Analytics", ID_NAV_ANALYTICS);
        newBook_ = button(L"+  Add new book", ID_NEW);
        export_ = button(L"Export as CSV", ID_EXPORT);
        about_ = button(L"How it works", ID_ABOUT);
        search_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            0, 0, 300, 34, hwnd_, reinterpret_cast<HMENU>(ID_SEARCH), instance_, nullptr);
        setFont(search_, regular_);
        SendMessageW(search_, EM_SETCUEBANNER, TRUE,
                     reinterpret_cast<LPARAM>(L"Search titles, authors, tags, topics..."));
        genre_ = CreateWindowExW(0, WC_COMBOBOXW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 160, 230, hwnd_, reinterpret_cast<HMENU>(ID_GENRE), instance_, nullptr);
        sort_ = CreateWindowExW(0, WC_COMBOBOXW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 180, 230, hwnd_, reinterpret_cast<HMENU>(ID_SORT), instance_, nullptr);
        setFont(genre_, regular_);
        setFont(sort_, regular_);
        populateGenres();
        const wchar_t* sorts[] = {L"Relevance", L"Title A-Z", L"Highest rated",
                                   L"Newest", L"Most available"};
        for (auto name : sorts) SendMessageW(sort_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
        SendMessageW(sort_, CB_SETCURSEL, 0, 0);
        clear_ = button(L"Clear", ID_CLEAR);
        list_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
            0, 0, 400, 400, hwnd_, reinterpret_cast<HMENU>(ID_LIST), instance_, nullptr);
        ListView_SetExtendedListViewStyle(list_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER |
                                                LVS_EX_LABELTIP);
        SetWindowTheme(list_, L"Explorer", nullptr);
        setFont(list_, regular_);
        const wchar_t* columns[] = {L"Title", L"Author", L"Genre", L"Year", L"Rating", L"Available"};
        for (int i = 0; i < 6; ++i) {
            LVCOLUMNW c = {};
            c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
            c.pszText = const_cast<wchar_t*>(columns[i]);
            c.cx = 100;
            c.fmt = i < 3 ? LVCFMT_LEFT : LVCFMT_CENTER;
            ListView_InsertColumn(list_, i, &c);
        }
        recList_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | LBS_NOTIFY | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
            0, 0, 300, 100, hwnd_, reinterpret_cast<HMENU>(ID_RECS), instance_, nullptr);
        setFont(recList_, small_);
        borrow_ = button(L"Borrow", ID_BORROW);
        favorite_ = button(L"Favorite", ID_FAVORITE);
        edit_ = button(L"Edit", ID_EDIT);
        remove_ = button(L"Delete", ID_DELETE);
        initializing_ = false;
        arrange();
        rebuildView();
    }

    void populateGenres() {
        std::wstring previous = L"All genres";
        const int oldIndex = static_cast<int>(SendMessageW(genre_, CB_GETCURSEL, 0, 0));
        if (oldIndex >= 0) {
            wchar_t buffer[256] = {};
            SendMessageW(genre_, CB_GETLBTEXT, oldIndex, reinterpret_cast<LPARAM>(buffer));
            previous = buffer;
        }
        SendMessageW(genre_, CB_RESETCONTENT, 0, 0);
        SendMessageW(genre_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"All genres"));
        for (const auto& cat : engine_.genres()) {
            std::wstring value = wide(cat);
            SendMessageW(genre_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(value.c_str()));
        }
        int selection = static_cast<int>(SendMessageW(genre_, CB_FINDSTRINGEXACT,
                            static_cast<WPARAM>(-1), reinterpret_cast<LPARAM>(previous.c_str())));
        if (selection == CB_ERR) selection = 0;
        SendMessageW(genre_, CB_SETCURSEL, selection, 0);
    }

    void arrange() {
        const Layout d = layout();
        const int searchWidth = std::max(250, d.right - CONTENT_X - 483);
        const int sx = CONTENT_X;
        const int y = 287;
        auto move = [](HWND hwnd, int x, int y, int w, int h) {
            MoveWindow(hwnd, x, y, std::max(1, w), std::max(1, h), TRUE);
        };
        move(navLibrary_, 16, 167, 190, 44);
        move(navForYou_, 16, 218, 190, 44);
        move(navShelf_, 16, 269, 190, 44);
        move(navAnalytics_, 16, 320, 190, 44);
        move(newBook_, 17, d.h - 235, 188, 45);
        move(export_, 17, d.h - 178, 188, 43);
        move(about_, 17, d.h - 125, 188, 42);
        move(search_, sx, y, searchWidth, 36);
        move(genre_, sx + searchWidth + 10, y, 154, 240);
        move(sort_, sx + searchWidth + 174, y, 181, 240);
        move(clear_, sx + searchWidth + 365, y, 107, 36);
        move(list_, CONTENT_X, d.tableY, d.tableW, d.bottom - d.tableY);
        move(borrow_, d.detailX + 15, d.recY - 68, 103, 39);
        move(favorite_, d.detailX + 123, d.recY - 68, 105, 39);
        move(edit_, d.detailX + 233, d.recY - 68, 51, 39);
        move(remove_, d.detailX + 289, d.recY - 68, 53, 39);
        move(recList_, d.detailX + 17, d.recY + 49, d.detailW - 34,
             d.bottom - d.recY - 66);
        const int table = d.tableW - 6;
        const int colWidths[] = {static_cast<int>(table * 0.29), static_cast<int>(table * 0.22),
                                 static_cast<int>(table * 0.18), static_cast<int>(table * 0.09),
                                 static_cast<int>(table * 0.09), static_cast<int>(table * 0.13)};
        for (int i = 0; i < 6; ++i) ListView_SetColumnWidth(list_, i, colWidths[i]);
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    static int sortIndex(SortBy mode) { return static_cast<int>(mode); }

    std::string genreFilter() const {
        const int index = static_cast<int>(SendMessageW(genre_, CB_GETCURSEL, 0, 0));
        if (index < 0) return "All genres";
        wchar_t label[256] = {};
        SendMessageW(genre_, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(label));
        return utf8(label);
    }

    void rebuildView() {
        if (initializing_ || !list_) return;
        updating_ = true;
        const std::string query = utf8(controlText(search_));
        auto found = engine_.search(query, genreFilter(), sortMode_);
        std::vector<int> ids;
        if (page_ == Page::ForYou) {
            const auto all = engine_.recommend(selectedId_, engine_.books().size());
            for (const auto& r : all) {
                for (const auto& hit : found) if (hit.id == r.id) { ids.push_back(r.id); break; }
            }
        } else {
            for (const auto& hit : found) {
                const Book* b = engine_.get(hit.id);
                if (!b) continue;
                if (page_ == Page::Shelf && !b->favorite && !b->borrowed) continue;
                ids.push_back(hit.id);
            }
        }
        if (page_ == Page::Analytics) {
            std::stable_sort(ids.begin(), ids.end(), [&](int a, int b) {
                const Book* p = engine_.get(a), *q = engine_.get(b);
                if (p->rating != q->rating) return p->rating > q->rating;
                return p->title < q->title;
            });
        }
        resultCount_ = static_cast<int>(ids.size());
        ListView_DeleteAllItems(list_);
        int rowToSelect = -1;
        for (int i = 0; i < static_cast<int>(ids.size()); ++i) {
            const Book* b = engine_.get(ids[i]);
            if (!b) continue;
            std::wstring title = wide(b->title);
            if (b->favorite) title = L"\u2605 " + title;
            LVITEMW item = {};
            item.mask = LVIF_TEXT | LVIF_PARAM;
            item.iItem = i;
            item.lParam = b->id;
            item.pszText = const_cast<wchar_t*>(title.c_str());
            const int at = ListView_InsertItem(list_, &item);
            const std::wstring author = wide(b->author);
            const std::wstring genre = wide(b->genre);
            const std::wstring year = std::to_wstring(b->year);
            const std::wstring rating = L"\u2605 " + formatOneDecimal(b->rating);
            const std::wstring available = std::to_wstring(b->availableCopies()) +
                                             L" / " + std::to_wstring(b->totalCopies);
            ListView_SetItemText(list_, at, 1, const_cast<wchar_t*>(author.c_str()));
            ListView_SetItemText(list_, at, 2, const_cast<wchar_t*>(genre.c_str()));
            ListView_SetItemText(list_, at, 3, const_cast<wchar_t*>(year.c_str()));
            ListView_SetItemText(list_, at, 4, const_cast<wchar_t*>(rating.c_str()));
            ListView_SetItemText(list_, at, 5, const_cast<wchar_t*>(available.c_str()));
            if (b->id == selectedId_) rowToSelect = at;
        }
        if (rowToSelect < 0 && !ids.empty()) {
            rowToSelect = 0;
            selectedId_ = ids[0];
        }
        if (ids.empty()) selectedId_ = 0;
        if (rowToSelect >= 0) {
            ListView_SetItemState(list_, rowToSelect, LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(list_, rowToSelect, FALSE);
        }
        updating_ = false;
        updateDetails();
    }

    void updateDetails() {
        const Book* b = engine_.get(selectedId_);
        EnableWindow(borrow_, b && (b->borrowed || b->availableCopies() > 0));
        EnableWindow(favorite_, b != nullptr);
        EnableWindow(edit_, b != nullptr);
        EnableWindow(remove_, b != nullptr);
        SetWindowTextW(borrow_, b && b->borrowed ? L"Return" : L"Borrow");
        SetWindowTextW(favorite_, b && b->favorite ? L"Unfavorite" : L"Favorite");
        SendMessageW(recList_, LB_RESETCONTENT, 0, 0);
        if (b) {
            const auto recs = engine_.recommend(selectedId_, 5);
            for (const auto& rec : recs) {
                const Book* match = engine_.get(rec.id);
                if (!match) continue;
                const std::wstring caption = shorten(wide(match->title), 33) +
                    L"  -  " + wide(rec.reason);
                const LRESULT idx = SendMessageW(recList_, LB_ADDSTRING, 0,
                                                 reinterpret_cast<LPARAM>(caption.c_str()));
                if (idx != LB_ERR) SendMessageW(recList_, LB_SETITEMDATA,
                                                 static_cast<WPARAM>(idx), rec.id);
            }
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
        InvalidateRect(borrow_, nullptr, TRUE);
        InvalidateRect(favorite_, nullptr, TRUE);
    }

    void selectBook(int id) {
        const int count = ListView_GetItemCount(list_);
        for (int row = 0; row < count; ++row) {
            LVITEMW info = {};
            info.mask = LVIF_PARAM;
            info.iItem = row;
            if (ListView_GetItem(list_, &info) && static_cast<int>(info.lParam) == id) {
                selectedId_ = id;
                ListView_SetItemState(list_, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
                ListView_SetItemState(list_, row, LVIS_SELECTED | LVIS_FOCUSED,
                                     LVIS_SELECTED | LVIS_FOCUSED);
                ListView_EnsureVisible(list_, row, FALSE);
                updateDetails();
                return;
            }
        }
    }

    void changePage(Page mode) {
        if (page_ == mode) return;
        page_ = mode;
        rebuildView();
        InvalidateRect(navLibrary_, nullptr, TRUE);
        InvalidateRect(navForYou_, nullptr, TRUE);
        InvalidateRect(navShelf_, nullptr, TRUE);
        InvalidateRect(navAnalytics_, nullptr, TRUE);
    }

    void addBook() {
        Book result;
        if (!BookEditor::open(hwnd_, instance_, nullptr, engine_.genres(), result)) return;
        std::string error;
        if (!engine_.add(result, &error)) {
            MessageBoxW(hwnd_, wide(error.empty() ? "Could not save book. Check data folder permissions." : error).c_str(),
                        L"Add book failed", MB_OK | MB_ICONERROR);
            return;
        }
        const Book& created = engine_.books().back();
        page_ = Page::Library;
        SetWindowTextW(search_, L"");
        SendMessageW(genre_, CB_SETCURSEL, 0, 0);
        populateGenres();
        selectedId_ = created.id;
        rebuildView();
    }

    void editSelected() {
        const Book* chosen = engine_.get(selectedId_);
        if (!chosen) return;
        Book edited;
        if (!BookEditor::open(hwnd_, instance_, chosen, engine_.genres(), edited)) return;
        std::string error;
        if (!engine_.update(edited, &error)) {
            MessageBoxW(hwnd_, wide(error.empty() ? "Could not save updated record." : error).c_str(),
                        L"Edit book failed", MB_ICONERROR);
            return;
        }
        populateGenres();
        rebuildView();
    }

    void removeSelected() {
        const Book* b = engine_.get(selectedId_);
        if (!b) return;
        const std::wstring prompt = L"Permanently delete \"" + wide(b->title) + L"\" from the library?";
        if (MessageBoxW(hwnd_, prompt.c_str(), L"Confirm deletion",
                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
        engine_.erase(selectedId_);
        selectedId_ = 0;
        populateGenres();
        rebuildView();
    }

    void exportLibrary() {
        wchar_t path[MAX_PATH] = L"library_export.csv";
        OPENFILENAMEW dialog = {};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = hwnd_;
        dialog.lpstrFilter = L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
        dialog.lpstrFile = path;
        dialog.nMaxFile = MAX_PATH;
        dialog.lpstrDefExt = L"csv";
        dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
        if (GetSaveFileNameW(&dialog)) {
            if (engine_.exportCsv(path))
                MessageBoxW(hwnd_, L"CSV exported successfully.", L"Export complete", MB_OK | MB_ICONINFORMATION);
            else
                MessageBoxW(hwnd_, L"Could not write the selected file.", L"Export error", MB_OK | MB_ICONERROR);
        }
    }

    void onCommand(int id, int notice) {
        if (initializing_) return;
        if (id == ID_SEARCH && notice == EN_CHANGE) { rebuildView(); return; }
        if (id == ID_GENRE && notice == CBN_SELCHANGE) { rebuildView(); return; }
        if (id == ID_SORT && notice == CBN_SELCHANGE) {
            sortMode_ = static_cast<SortBy>(SendMessageW(sort_, CB_GETCURSEL, 0, 0));
            rebuildView(); return;
        }
        if (id == ID_RECS && notice == LBN_DBLCLK) {
            const int idx = static_cast<int>(SendMessageW(recList_, LB_GETCURSEL, 0, 0));
            if (idx != LB_ERR) {
                const int target = static_cast<int>(SendMessageW(recList_, LB_GETITEMDATA, idx, 0));
                if (target > 0) {
                    page_ = Page::Library;
                    selectedId_ = target;
                    SetWindowTextW(search_, L"");
                    SendMessageW(genre_, CB_SETCURSEL, 0, 0);
                    rebuildView();
                }
            }
            return;
        }
        // Keyboard accelerators use HIWORD(wParam) == 1, not BN_CLICKED.
        if (notice != BN_CLICKED && notice != 1 &&
            id != ID_FOCUS_SEARCH && id != ID_REFRESH) return;
        switch (id) {
            case ID_NAV_LIBRARY: changePage(Page::Library); break;
            case ID_NAV_FOR_YOU: changePage(Page::ForYou); break;
            case ID_NAV_SHELF: changePage(Page::Shelf); break;
            case ID_NAV_ANALYTICS: changePage(Page::Analytics); break;
            case ID_NEW: addBook(); break;
            case ID_CLEAR:
                SetWindowTextW(search_, L"");
                SendMessageW(genre_, CB_SETCURSEL, 0, 0);
                SendMessageW(sort_, CB_SETCURSEL, 0, 0);
                sortMode_ = SortBy::Relevance;
                rebuildView();
                break;
            case ID_BORROW:
                {
                    std::string error;
                    if (!engine_.toggleBorrow(selectedId_, &error))
                        MessageBoxW(hwnd_, wide(error.empty() ? "Unable to save checkout." : error).c_str(),
                                    L"Borrow / Return", MB_ICONWARNING);
                    rebuildView();
                }
                break;
            case ID_FAVORITE: engine_.toggleFavorite(selectedId_); rebuildView(); break;
            case ID_EDIT: editSelected(); break;
            case ID_DELETE: removeSelected(); break;
            case ID_EXPORT: exportLibrary(); break;
            case ID_ABOUT:
                MessageBoxW(hwnd_,
                    L"DIGITAL LIBRARY - C++17 + Native Win32 GUI\n\n"
                    L"SEARCH: An inverted index maps each keyword to matching book IDs. "
                    L"All query words must match. Results are ranked using weighted "
                    L"title, author, tag, genre and description matches.\n\n"
                    L"RECOMMENDATION: Content-based filtering scores common genres, authors "
                    L"and Jaccard tag overlap. Favorites and borrowed books affect your taste "
                    L"profile. A max-heap returns top suggestions.\n\n"
                    L"DATA: Add/edit/delete books, borrow/return copies, favorite books, "
                    L"and export CSV. Your catalog is saved inside your Windows AppData folder.\n\n"
                    L"SHORTCUTS: Ctrl+F = search, Ctrl+N = new book, F5 = refresh.\n"
                    L"TIP: Double-click a recommendation to open its record.",
                    L"How the engine works", MB_ICONINFORMATION | MB_OK);
                break;
            case ID_FOCUS_SEARCH: SetFocus(search_); SendMessageW(search_, EM_SETSEL, 0, -1); break;
            case ID_REFRESH: rebuildView(); break;
        }
    }

    bool drawButton(const DRAWITEMSTRUCT* info) {
        if (!info || info->CtlType != ODT_BUTTON) return false;
        RECT r = info->rcItem;
        const int id = static_cast<int>(info->CtlID);
        const bool nav = id >= ID_NAV_LIBRARY && id <= ID_NAV_ANALYTICS;
        const bool selectedNav = (id == ID_NAV_LIBRARY && page_ == Page::Library) ||
            (id == ID_NAV_FOR_YOU && page_ == Page::ForYou) ||
            (id == ID_NAV_SHELF && page_ == Page::Shelf) ||
            (id == ID_NAV_ANALYTICS && page_ == Page::Analytics);
        const bool disabled = (info->itemState & ODS_DISABLED) != 0;
        const bool pushed = (info->itemState & ODS_SELECTED) != 0;
        COLORREF bg, fg, edge;
        if (nav) {
            bg = selectedNav ? RGB(43, 71, 116) : SIDEBAR;
            fg = selectedNav ? RGB(255, 255, 255) : RGB(178, 192, 214);
            edge = bg;
        } else if (id == ID_NEW || id == ID_BORROW) {
            bg = disabled ? RGB(211, 219, 230) : (pushed ? RGB(32, 75, 170) : BLUE);
            fg = RGB(255, 255, 255);
            edge = bg;
        } else if (id == ID_DELETE) {
            bg = RGB(253, 235, 235);
            fg = disabled ? MUTED : RGB(181, 54, 62);
            edge = bg;
        } else {
            bg = pushed ? RGB(213, 227, 246) : RGB(233, 240, 250);
            fg = disabled ? MUTED : INK;
            edge = bg;
        }
        roundedBox(info->hDC, r.left + 1, r.top + 1,
                   r.right - r.left - 2, r.bottom - r.top - 2, bg, edge, 13);
        if (selectedNav) fillRect(info->hDC, r.left + 1, r.top + 9, 4, r.bottom - r.top - 18, RGB(107, 165, 255));
        std::wstring caption = controlText(info->hwndItem);
        textAt(info->hDC, caption, r.left + (nav ? 12 : 3), r.top,
               r.right - r.left - (nav ? 16 : 6), r.bottom - r.top,
               id == ID_NEW ? bold_ : regular_, fg,
               (nav ? DT_LEFT : DT_CENTER) | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        return true;
    }

    void statCard(HDC dc, int x, int y, int width, const wchar_t* caption,
                  const std::wstring& value, COLORREF accent) {
        roundedBox(dc, x, y, width, 81, RGB(255, 255, 255));
        roundedBox(dc, x + 14, y + 18, 5, 45, accent, accent, 4);
        textAt(dc, caption, x + 32, y + 12, width - 39, 24, small_, MUTED);
        textAt(dc, value, x + 32, y + 33, width - 39, 38, big_, INK);
    }

    void drawPanel(HDC dc, const Layout& d) {
        roundedBox(dc, d.detailX, d.tableY, d.detailW, d.recY - d.tableY - 13,
                   RGB(255, 255, 255));
        roundedBox(dc, d.detailX, d.recY, d.detailW, d.bottom - d.recY,
                   RGB(255, 255, 255));
        textAt(dc, L"BOOK DETAILS", d.detailX + 18, d.tableY + 13,
               d.detailW - 35, 22, tiny_, BLUE);
        const Book* book = engine_.get(selectedId_);
        if (!book) {
            textAt(dc, L"No book selected", d.detailX + 18, d.tableY + 56,
                   d.detailW - 36, 45, large_, MUTED);
            textAt(dc, L"Try a different search or choose a book.", d.detailX + 18,
                   d.tableY + 112, d.detailW - 36, 60, small_, MUTED, DT_WORDBREAK);
        } else {
            textAt(dc, wide(book->title), d.detailX + 18, d.tableY + 41,
                   d.detailW - 35, 51, large_, INK,
                   DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
            textAt(dc, L"by " + wide(book->author), d.detailX + 18, d.tableY + 94,
                   d.detailW - 35, 25, small_, MUTED, DT_END_ELLIPSIS | DT_SINGLELINE);
            roundedBox(dc, d.detailX + 18, d.tableY + 127, d.detailW - 36, 27,
                       RGB(237, 243, 253), RGB(237, 243, 253), 8);
            textAt(dc, wide(book->genre) + L"    |    " + std::to_wstring(book->year) +
                       L"    |    Rating " + formatOneDecimal(book->rating),
                   d.detailX + 28, d.tableY + 128, d.detailW - 56, 25,
                   small_, BLUE, DT_SINGLELINE | DT_END_ELLIPSIS);
            if (d.recY - 68 > d.tableY + 191) {
                textAt(dc, L"Copies available: " + std::to_wstring(book->availableCopies()) +
                           L" of " + std::to_wstring(book->totalCopies) +
                           (book->borrowed ? L"  (1 borrowed by you)" : L""),
                       d.detailX + 18, d.tableY + 163, d.detailW - 36, 25,
                       small_, book->availableCopies() > 0 ? TEAL : RGB(183, 70, 75),
                       DT_SINGLELINE | DT_END_ELLIPSIS);
            }
            const int descriptionTop = d.tableY + 193;
            const int height = d.recY - 82 - descriptionTop;
            if (height > 14) {
                textAt(dc, wide(book->description), d.detailX + 18,
                       descriptionTop, d.detailW - 35, height,
                       small_, MUTED, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
            }
        }
        textAt(dc, L"RELATED BOOKS", d.detailX + 17, d.recY + 13,
               177, 23, bold_, INK);
        textAt(dc, L"Double-click to explore", d.detailX + 197, d.recY + 15,
               d.detailW - 212, 22, tiny_, MUTED, DT_RIGHT | DT_SINGLELINE);
    }

    void paintContent(HDC dc, const Layout& d) {
        RECT bounds = {0, 0, d.w, d.h};
        HBRUSH bodyBrush = CreateSolidBrush(BG);
        FillRect(dc, &bounds, bodyBrush);
        DeleteObject(bodyBrush);
        fillRect(dc, 0, 0, SIDEBAR_W, d.h, SIDEBAR);
        fillRect(dc, SIDEBAR_W, 0, d.w - SIDEBAR_W, 91, RGB(255, 255, 255));
        fillRect(dc, SIDEBAR_W, 90, d.w - SIDEBAR_W, 1, BORDER);

        // Brand / top banner
        roundedBox(dc, 23, 27, 43, 43, BLUE, BLUE, 13);
        textAt(dc, L"DL", 28, 32, 34, 32, large_, RGB(255, 255, 255), DT_CENTER | DT_VCENTER);
        textAt(dc, L"SHELFSMART", 76, 27, 135, 26, bold_, RGB(255, 255, 255));
        textAt(dc, L"Digital Library", 76, 50, 140, 20, small_, RGB(154, 173, 204));
        textAt(dc, L"WORKSPACE", 24, 128, 165, 20, tiny_, RGB(125, 149, 184));
        textAt(dc, L"TOOLS", 24, d.h - 267, 165, 20, tiny_, RGB(125, 149, 184));
        fillRect(dc, 25, d.h - 70, 169, 1, RGB(52, 71, 101));
        textAt(dc, L"100% C++  |  OFFLINE", 23, d.h - 59, 184, 22,
               tiny_, RGB(154, 173, 204));
        textAt(dc, L"DIGITAL LIBRARY", CONTENT_X, 24, 445, 30,
               large_, INK);
        textAt(dc, L"SEARCH & RECOMMENDATION ENGINE", CONTENT_X, 54,
               470, 22, small_, MUTED);
        roundedBox(dc, d.right - 208, 31, 207, 31,
                   RGB(237, 245, 255), RGB(237, 245, 255), 10);
        textAt(dc, L"NATIVE WIN32  /  C++17", d.right - 199, 34, 189, 26,
               tiny_, BLUE, DT_CENTER | DT_SINGLELINE | DT_VCENTER);

        std::wstring heading = L"Explore the collection";
        std::wstring description = L"Search the catalog, discover related books, and manage your shelf.";
        if (page_ == Page::ForYou) {
            heading = L"Picked for you";
            description = L"Recommendations ranked by shared topics, genres, authors and reading history.";
        } else if (page_ == Page::Shelf) {
            heading = L"My shelf";
            description = L"A quick view of your borrowed titles and saved favorites.";
        } else if (page_ == Page::Analytics) {
            heading = L"Library insights";
            description = L"Collection metrics, available inventory and top-rated titles.";
        }
        textAt(dc, heading, CONTENT_X, 112, d.right - CONTENT_X, 44, big_, INK);
        textAt(dc, description, CONTENT_X, 151, d.right - CONTENT_X, 25, small_, MUTED,
               DT_SINGLELINE | DT_END_ELLIPSIS);

        const LibraryStats s = engine_.stats();
        const int cardGap = 13;
        const int statWidth = (d.right - CONTENT_X - 3 * cardGap) / 4;
        statCard(dc, CONTENT_X, 191, statWidth, L"TOTAL BOOKS",
                 std::to_wstring(s.titles), BLUE);
        statCard(dc, CONTENT_X + statWidth + cardGap, 191, statWidth, L"AVAILABLE COPIES",
                 std::to_wstring(s.available), TEAL);
        statCard(dc, CONTENT_X + (statWidth + cardGap) * 2, 191, statWidth,
                 L"MY BORROWED BOOKS", std::to_wstring(s.borrowed), RGB(234, 157, 52));
        statCard(dc, CONTENT_X + (statWidth + cardGap) * 3, 191, statWidth,
                 L"MY FAVORITES", std::to_wstring(s.favorites), RGB(190, 80, 130));
        textAt(dc, L"SEARCH BOOKS", CONTENT_X, 326, 400, 25, tiny_, MUTED);
        textAt(dc, std::to_wstring(resultCount_) + L" results", CONTENT_X, 351,
               d.tableW, 23, bold_, INK);
        textAt(dc, L"Select a row to view details", CONTENT_X + 177, 352,
               std::max(100, d.tableW - 185), 21, tiny_, MUTED,
               DT_RIGHT | DT_SINGLELINE | DT_END_ELLIPSIS);

        drawPanel(dc, d);
        fillRect(dc, SIDEBAR_W, d.h - 45, d.w - SIDEBAR_W, 1, BORDER);
        textAt(dc, L"Index search  +  Weighted similarity  +  Priority queue (top-K)",
               CONTENT_X, d.h - 40, d.right - CONTENT_X - 5, 27,
               tiny_, MUTED, DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    void paint() {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd_, &ps);
        if (!dc) return;
        const Layout d = layout();
        HDC offscreen = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, std::max(1, d.w), std::max(1, d.h));
        HGDIOBJ original = SelectObject(offscreen, bitmap);
        paintContent(offscreen, d);
        BitBlt(dc, 0, 0, d.w, d.h, offscreen, 0, 0, SRCCOPY);
        SelectObject(offscreen, original);
        DeleteObject(bitmap);
        DeleteDC(offscreen);
        EndPaint(hwnd_, &ps);
    }
};
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int cmdShow) {
    LibraryApp app(instance);
    return app.run(cmdShow);
}
