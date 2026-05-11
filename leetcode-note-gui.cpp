#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

const COLORREF kBg = RGB(255, 246, 250);
const COLORREF kPanel = RGB(255, 255, 255);
const COLORREF kSoftPink = RGB(255, 229, 241);
const COLORREF kLinePink = RGB(252, 205, 226);
const COLORREF kAccent = RGB(236, 72, 153);
const COLORREF kAccentDark = RGB(157, 23, 77);
const COLORREF kText = RGB(64, 31, 50);
const COLORREF kMuted = RGB(139, 79, 105);

int gDpi = 96;

int dp(int value) {
    return MulDiv(value, gDpi, 96);
}

HFONT makeFont(int pointSize, int weight = FW_NORMAL) {
    return CreateFontW(-MulDiv(pointSize, gDpi, 72), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
}

void enableDpiAwareness() {
    HMODULE user32 = LoadLibraryW(L"user32.dll");
    if (user32) {
        auto setContext = reinterpret_cast<BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT)>(
            GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (setContext && setContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
            return;
        }
    }
    SetProcessDPIAware();
}

void initDpi() {
    HDC dc = GetDC(nullptr);
    if (dc) {
        gDpi = GetDeviceCaps(dc, LOGPIXELSX);
        ReleaseDC(nullptr, dc);
    }
    if (gDpi <= 0) {
        gDpi = 96;
    }
}

struct JsonValue {
    enum class Type { Null, Object, Array, String, Bool };

    Type type = Type::Null;
    map<string, JsonValue> object;
    vector<JsonValue> array;
    string text;
    bool boolean = false;

    static JsonValue makeObject() {
        JsonValue value;
        value.type = Type::Object;
        return value;
    }

    static JsonValue makeArray() {
        JsonValue value;
        value.type = Type::Array;
        return value;
    }

    static JsonValue makeString(string text) {
        JsonValue value;
        value.type = Type::String;
        value.text = std::move(text);
        return value;
    }

    static JsonValue makeBool(bool boolean) {
        JsonValue value;
        value.type = Type::Bool;
        value.boolean = boolean;
        return value;
    }
};

class JsonParser {
public:
    explicit JsonParser(string source) : source_(std::move(source)) {}

    JsonValue parse() {
        skipSpace();
        JsonValue value = parseValue();
        skipSpace();
        if (pos_ != source_.size()) {
            throw runtime_error("JSON has trailing content");
        }
        return value;
    }

private:
    string source_;
    size_t pos_ = 0;

    void skipSpace() {
        while (pos_ < source_.size() && isspace(static_cast<unsigned char>(source_[pos_]))) {
            ++pos_;
        }
    }

    char peek() const {
        return pos_ < source_.size() ? source_[pos_] : '\0';
    }

    char take() {
        if (pos_ >= source_.size()) {
            throw runtime_error("Unexpected JSON end");
        }
        return source_[pos_++];
    }

    void expect(char expected) {
        if (take() != expected) {
            throw runtime_error("Unexpected JSON token");
        }
    }

    JsonValue parseValue() {
        skipSpace();
        char ch = peek();
        if (ch == '{') return parseObject();
        if (ch == '[') return parseArray();
        if (ch == '"') return JsonValue::makeString(parseString());
        if (source_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            return JsonValue::makeBool(true);
        }
        if (source_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            return JsonValue::makeBool(false);
        }
        if (source_.compare(pos_, 4, "null") == 0) {
            pos_ += 4;
            return JsonValue();
        }
        throw runtime_error("Unsupported JSON value");
    }

    JsonValue parseObject() {
        JsonValue result = JsonValue::makeObject();
        expect('{');
        skipSpace();
        if (peek() == '}') {
            take();
            return result;
        }

        while (true) {
            skipSpace();
            string key = parseString();
            skipSpace();
            expect(':');
            result.object[key] = parseValue();
            skipSpace();
            char ch = take();
            if (ch == '}') break;
            if (ch != ',') throw runtime_error("Expected comma in object");
        }
        return result;
    }

    JsonValue parseArray() {
        JsonValue result = JsonValue::makeArray();
        expect('[');
        skipSpace();
        if (peek() == ']') {
            take();
            return result;
        }

        while (true) {
            result.array.push_back(parseValue());
            skipSpace();
            char ch = take();
            if (ch == ']') break;
            if (ch != ',') throw runtime_error("Expected comma in array");
        }
        return result;
    }

    string parseString() {
        expect('"');
        string result;
        while (true) {
            char ch = take();
            if (ch == '"') break;
            if (ch != '\\') {
                result.push_back(ch);
                continue;
            }

            char escaped = take();
            switch (escaped) {
            case '"':
            case '\\':
            case '/':
                result.push_back(escaped);
                break;
            case 'n':
                result.push_back('\n');
                break;
            case 'r':
                result.push_back('\r');
                break;
            case 't':
                result.push_back('\t');
                break;
            default:
                throw runtime_error("Unsupported JSON escape");
            }
        }
        return result;
    }
};

struct Note {
    wstring id;
    wstring title;
    wstring difficulty;
    vector<wstring> tags;
    wstring mistake;
    wstring idea;
    wstring code;
    bool reviewed = false;
    wstring lastReviewed;
};

wstring fromUtf8(const string& text) {
    if (text.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
    return result;
}

string toUtf8(const wstring& text) {
    if (text.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size, nullptr, nullptr);
    return result;
}

wstring trim(wstring value) {
    while (!value.empty() && iswspace(value.front())) value.erase(value.begin());
    while (!value.empty() && iswspace(value.back())) value.pop_back();
    return value;
}

wstring lowerCopy(wstring value) {
    transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(towlower(ch));
    });
    return value;
}

vector<wstring> splitTags(const wstring& text) {
    vector<wstring> tags;
    wstring current;
    for (wchar_t ch : text) {
        if (ch == L',' || ch == L'，') {
            current = trim(current);
            if (!current.empty()) tags.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    current = trim(current);
    if (!current.empty()) tags.push_back(current);
    return tags;
}

wstring joinTags(const vector<wstring>& tags) {
    wstring result;
    for (size_t i = 0; i < tags.size(); ++i) {
        if (i) result += L", ";
        result += tags[i];
    }
    return result;
}

wstring today() {
    auto now = chrono::system_clock::now();
    time_t raw = chrono::system_clock::to_time_t(now);
    tm localTime{};
    localtime_s(&localTime, &raw);
    wostringstream stream;
    stream << put_time(&localTime, L"%Y-%m-%d");
    return stream.str();
}

string jsonEscape(const string& value) {
    string result;
    for (char ch : value) {
        switch (ch) {
        case '"': result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default: result.push_back(ch); break;
        }
    }
    return result;
}

string stringField(const JsonValue& object, const string& key) {
    auto it = object.object.find(key);
    if (it == object.object.end() || it->second.type != JsonValue::Type::String) return "";
    return it->second.text;
}

bool boolField(const JsonValue& object, const string& key) {
    auto it = object.object.find(key);
    return it != object.object.end() && it->second.type == JsonValue::Type::Bool && it->second.boolean;
}

vector<wstring> tagsField(const JsonValue& object) {
    vector<wstring> tags;
    auto it = object.object.find("tags");
    if (it == object.object.end() || it->second.type != JsonValue::Type::Array) return tags;

    for (const JsonValue& item : it->second.array) {
        if (item.type == JsonValue::Type::String) tags.push_back(fromUtf8(item.text));
    }
    return tags;
}

vector<Note> loadNotes(const filesystem::path& path) {
    if (!filesystem::exists(path)) return {};

    ifstream input(path, ios::binary);
    if (!input) throw runtime_error("Cannot read notes.json");

    string content((istreambuf_iterator<char>(input)), istreambuf_iterator<char>());
    if (content.empty()) return {};

    JsonValue root = JsonParser(content).parse();
    auto notesIt = root.object.find("notes");
    if (root.type != JsonValue::Type::Object || notesIt == root.object.end() || notesIt->second.type != JsonValue::Type::Array) {
        return {};
    }

    vector<Note> notes;
    for (const JsonValue& item : notesIt->second.array) {
        if (item.type != JsonValue::Type::Object) continue;
        Note note;
        note.id = fromUtf8(stringField(item, "id"));
        note.title = fromUtf8(stringField(item, "title"));
        note.difficulty = fromUtf8(stringField(item, "difficulty"));
        note.tags = tagsField(item);
        note.mistake = fromUtf8(stringField(item, "mistake"));
        note.idea = fromUtf8(stringField(item, "idea"));
        note.code = fromUtf8(stringField(item, "code"));
        note.reviewed = boolField(item, "reviewed");
        note.lastReviewed = fromUtf8(stringField(item, "lastReviewed"));
        if (!note.id.empty()) notes.push_back(note);
    }
    return notes;
}

void saveNotes(const filesystem::path& path, const vector<Note>& notes) {
    ofstream output(path, ios::binary);
    if (!output) throw runtime_error("Cannot write notes.json");

    output << "{\n  \"notes\": [\n";
    for (size_t i = 0; i < notes.size(); ++i) {
        const Note& note = notes[i];
        output << "    {\n";
        output << "      \"id\": \"" << jsonEscape(toUtf8(note.id)) << "\",\n";
        output << "      \"title\": \"" << jsonEscape(toUtf8(note.title)) << "\",\n";
        output << "      \"difficulty\": \"" << jsonEscape(toUtf8(note.difficulty)) << "\",\n";
        output << "      \"tags\": [";
        for (size_t j = 0; j < note.tags.size(); ++j) {
            if (j) output << ", ";
            output << "\"" << jsonEscape(toUtf8(note.tags[j])) << "\"";
        }
        output << "],\n";
        output << "      \"mistake\": \"" << jsonEscape(toUtf8(note.mistake)) << "\",\n";
        output << "      \"idea\": \"" << jsonEscape(toUtf8(note.idea)) << "\",\n";
        output << "      \"code\": \"" << jsonEscape(toUtf8(note.code)) << "\",\n";
        output << "      \"reviewed\": " << (note.reviewed ? "true" : "false") << ",\n";
        output << "      \"lastReviewed\": \"" << jsonEscape(toUtf8(note.lastReviewed)) << "\"\n";
        output << "    }" << (i + 1 == notes.size() ? "\n" : ",\n");
    }
    output << "  ]\n}\n";
}

filesystem::path appDirectory() {
    wchar_t buffer[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length > 0 && length < MAX_PATH) {
        return filesystem::path(buffer).parent_path();
    }
    return filesystem::current_path();
}

wstring getWindowText(HWND hwnd) {
    int length = GetWindowTextLengthW(hwnd);
    wstring text(length, L'\0');
    GetWindowTextW(hwnd, text.data(), length + 1);
    return text;
}

void setWindowText(HWND hwnd, const wstring& text) {
    SetWindowTextW(hwnd, text.c_str());
}

enum ControlId {
    ID_SEARCH = 1001,
    ID_LIST = 1002,
    ID_DETAIL = 1003,
    ID_ADD = 1004,
    ID_EDIT = 1005,
    ID_DELETE = 1006,
    ID_REVIEW = 1007,
    ID_STATUS = 1008,

    ID_DLG_ID = 2001,
    ID_DLG_TITLE = 2002,
    ID_DLG_DIFFICULTY = 2003,
    ID_DLG_TAGS = 2004,
    ID_DLG_MISTAKE = 2005,
    ID_DLG_IDEA = 2006,
    ID_DLG_CODE = 2007,
    ID_DLG_OK = 2008,
    ID_DLG_CANCEL = 2009
};

struct AppState {
    HINSTANCE instance = nullptr;
    HWND window = nullptr;
    HWND search = nullptr;
    HWND list = nullptr;
    HWND detail = nullptr;
    HWND status = nullptr;
    HWND addButton = nullptr;
    HWND editButton = nullptr;
    HWND deleteButton = nullptr;
    HWND reviewButton = nullptr;
    HFONT titleFont = nullptr;
    HFONT uiFont = nullptr;
    HBRUSH bgBrush = nullptr;
    HBRUSH panelBrush = nullptr;
    HBRUSH softBrush = nullptr;
    filesystem::path dataPath;
    vector<Note> notes;
    vector<int> visible;
};

struct NoteDialogState {
    Note note;
    vector<Note>* allNotes = nullptr;
    wstring originalId;
    bool accepted = false;
    bool editMode = false;
    HFONT font = nullptr;
    HWND window = nullptr;
    HWND id = nullptr;
    HWND title = nullptr;
    HWND difficulty = nullptr;
    HWND tags = nullptr;
    HWND mistake = nullptr;
    HWND idea = nullptr;
    HWND code = nullptr;
};

AppState* gApp = nullptr;

bool noteMatches(const Note& note, const wstring& query) {
    if (query.empty()) return true;
    wstring content = lowerCopy(note.id + L" " + note.title + L" " + note.difficulty + L" " +
                                joinTags(note.tags) + L" " + note.mistake + L" " + note.idea);
    return content.find(query) != wstring::npos;
}

wstring detailText(const Note& note) {
    wostringstream stream;
    stream << L"题号：" << note.id << L"\r\n";
    stream << L"标题：" << note.title << L"\r\n";
    stream << L"难度：" << note.difficulty << L"\r\n";
    stream << L"标签：" << (note.tags.empty() ? L"-" : joinTags(note.tags)) << L"\r\n";
    stream << L"状态：" << (note.reviewed ? L"已复习" : L"待复习") << L"\r\n";
    stream << L"最后复习：" << (note.lastReviewed.empty() ? L"-" : note.lastReviewed) << L"\r\n\r\n";
    stream << L"【错误原因】\r\n" << (note.mistake.empty() ? L"-" : note.mistake) << L"\r\n\r\n";
    stream << L"【正确思路】\r\n" << (note.idea.empty() ? L"-" : note.idea) << L"\r\n\r\n";
    stream << L"【代码模板】\r\n" << (note.code.empty() ? L"-" : note.code);
    return stream.str();
}

void setFont(HWND hwnd, HFONT font) {
    SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

void fillRoundRect(HDC dc, RECT rect, int radius, COLORREF fill, COLORREF outline) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, outline);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void paintBackground(HWND hwnd, HDC dc) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    HBRUSH bg = CreateSolidBrush(kBg);
    FillRect(dc, &rc, bg);
    DeleteObject(bg);

    RECT header{0, 0, rc.right, dp(104)};
    HBRUSH headerBrush = CreateSolidBrush(RGB(255, 236, 245));
    FillRect(dc, &header, headerBrush);
    DeleteObject(headerBrush);

    HPEN dotPen = CreatePen(PS_SOLID, 1, RGB(248, 176, 211));
    HBRUSH dotBrush = CreateSolidBrush(RGB(255, 216, 235));
    HGDIOBJ oldPen = SelectObject(dc, dotPen);
    HGDIOBJ oldBrush = SelectObject(dc, dotBrush);
    for (int y = dp(14); y < dp(94); y += dp(22)) {
        for (int x = rc.right - dp(330) + (y % dp(44)); x < rc.right - dp(20); x += dp(34)) {
            Ellipse(dc, x, y, x + dp(7), y + dp(7));
        }
    }
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(dotBrush);
    DeleteObject(dotPen);

    HPEN linePen = CreatePen(PS_SOLID, 1, RGB(251, 196, 222));
    oldPen = SelectObject(dc, linePen);
    for (int x = rc.right - dp(250); x < rc.right + dp(40); x += dp(42)) {
        MoveToEx(dc, x, 0, nullptr);
        LineTo(dc, x - dp(130), dp(104));
    }
    SelectObject(dc, oldPen);
    DeleteObject(linePen);
}

void drawModernButton(const DRAWITEMSTRUCT* item) {
    bool pressed = (item->itemState & ODS_SELECTED) != 0;
    bool focus = (item->itemState & ODS_FOCUS) != 0;
    int id = static_cast<int>(item->CtlID);
    bool primary = id == ID_ADD || id == ID_DLG_OK;

    RECT rect = item->rcItem;
    if (pressed) {
        OffsetRect(&rect, 0, 1);
    }

    COLORREF fill = primary ? kAccent : kPanel;
    COLORREF outline = primary ? kAccent : kLinePink;
    COLORREF text = primary ? RGB(255, 255, 255) : kAccentDark;
    if (id == ID_DELETE) {
        text = RGB(190, 18, 60);
        outline = RGB(253, 164, 175);
        fill = RGB(255, 241, 242);
    }
    if (id == ID_REVIEW) {
        fill = RGB(253, 242, 248);
    }
    if (focus) {
        outline = kAccentDark;
    }

    fillRoundRect(item->hDC, rect, 18, fill, outline);

    wchar_t label[128]{};
    GetWindowTextW(item->hwndItem, label, 128);
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, text);
    DrawTextW(item->hDC, label, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void setStatus(const wstring& text) {
    if (gApp && gApp->status) setWindowText(gApp->status, text);
}

int selectedNoteIndex() {
    int row = ListView_GetNextItem(gApp->list, -1, LVNI_SELECTED);
    if (row < 0) return -1;
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!ListView_GetItem(gApp->list, &item)) return -1;
    return static_cast<int>(item.lParam);
}

void showSelectedDetails() {
    int index = selectedNoteIndex();
    if (index < 0 || index >= static_cast<int>(gApp->notes.size())) {
        setWindowText(gApp->detail, L"选择左侧错题后，这里会显示完整笔记。");
        return;
    }
    setWindowText(gApp->detail, detailText(gApp->notes[index]));
}

void refreshList() {
    wstring query = lowerCopy(trim(getWindowText(gApp->search)));
    ListView_DeleteAllItems(gApp->list);
    gApp->visible.clear();

    for (int i = 0; i < static_cast<int>(gApp->notes.size()); ++i) {
        if (!noteMatches(gApp->notes[i], query)) continue;
        const Note& note = gApp->notes[i];
        int row = static_cast<int>(gApp->visible.size());
        gApp->visible.push_back(i);

        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = row;
        item.pszText = const_cast<wchar_t*>(note.id.c_str());
        item.lParam = i;
        ListView_InsertItem(gApp->list, &item);
        ListView_SetItemText(gApp->list, row, 1, const_cast<wchar_t*>(note.title.c_str()));
        ListView_SetItemText(gApp->list, row, 2, const_cast<wchar_t*>(note.difficulty.c_str()));
        wstring status = note.reviewed ? L"已复习" : L"待复习";
        ListView_SetItemText(gApp->list, row, 3, const_cast<wchar_t*>(status.c_str()));
        wstring tags = joinTags(note.tags);
        ListView_SetItemText(gApp->list, row, 4, const_cast<wchar_t*>(tags.c_str()));
    }

    wostringstream status;
    status << L"共 " << gApp->notes.size() << L" 道错题";
    if (!query.empty()) status << L"，当前显示 " << gApp->visible.size() << L" 条";
    setStatus(status.str());
    showSelectedDetails();
}

void saveAndRefresh() {
    saveNotes(gApp->dataPath, gApp->notes);
    refreshList();
}

void addLabel(HWND parent, HFONT font, const wchar_t* text, int x, int y, int w, int h) {
    HWND label = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE, dp(x), dp(y), dp(w), dp(h), parent, nullptr, gApp->instance, nullptr);
    setFont(label, font);
}

HWND addEdit(HWND parent, HFONT font, int id, int x, int y, int w, int h, DWORD extraStyle = 0) {
    HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | extraStyle,
                                dp(x), dp(y), dp(w), dp(h), parent, reinterpret_cast<HMENU>(id), gApp->instance, nullptr);
    setFont(edit, font);
    return edit;
}

LRESULT CALLBACK noteDialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    NoteDialogState* state = reinterpret_cast<NoteDialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return TRUE;
    }

    switch (message) {
    case WM_CREATE: {
        state = reinterpret_cast<NoteDialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        state->window = hwnd;
        state->font = makeFont(10);

        addLabel(hwnd, state->font, L"题号", 20, 22, 70, 24);
        state->id = addEdit(hwnd, state->font, ID_DLG_ID, 95, 18, 150, 30);
        addLabel(hwnd, state->font, L"标题", 265, 22, 70, 24);
        state->title = addEdit(hwnd, state->font, ID_DLG_TITLE, 335, 18, 365, 30);

        addLabel(hwnd, state->font, L"难度", 20, 65, 70, 24);
        state->difficulty = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                            dp(95), dp(62), dp(150), dp(120), hwnd, reinterpret_cast<HMENU>(ID_DLG_DIFFICULTY), gApp->instance, nullptr);
        setFont(state->difficulty, state->font);
        SendMessageW(state->difficulty, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Easy"));
        SendMessageW(state->difficulty, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Medium"));
        SendMessageW(state->difficulty, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Hard"));

        addLabel(hwnd, state->font, L"标签", 265, 65, 70, 24);
        state->tags = addEdit(hwnd, state->font, ID_DLG_TAGS, 335, 62, 365, 30);

        addLabel(hwnd, state->font, L"错误原因", 20, 110, 100, 24);
        state->mistake = addEdit(hwnd, state->font, ID_DLG_MISTAKE, 20, 138, 680, 95, ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL);

        addLabel(hwnd, state->font, L"正确思路", 20, 250, 100, 24);
        state->idea = addEdit(hwnd, state->font, ID_DLG_IDEA, 20, 278, 680, 95, ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL);

        addLabel(hwnd, state->font, L"代码模板", 20, 390, 100, 24);
        state->code = addEdit(hwnd, state->font, ID_DLG_CODE, 20, 418, 680, 125, ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL | WS_HSCROLL);

        HWND ok = CreateWindowExW(0, L"BUTTON", L"保存", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON | BS_OWNERDRAW,
                                  dp(500), dp(560), dp(90), dp(34), hwnd, reinterpret_cast<HMENU>(ID_DLG_OK), gApp->instance, nullptr);
        HWND cancel = CreateWindowExW(0, L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                      dp(610), dp(560), dp(90), dp(34), hwnd, reinterpret_cast<HMENU>(ID_DLG_CANCEL), gApp->instance, nullptr);
        setFont(ok, state->font);
        setFont(cancel, state->font);

        setWindowText(state->id, state->note.id);
        setWindowText(state->title, state->note.title);
        setWindowText(state->tags, joinTags(state->note.tags));
        setWindowText(state->mistake, state->note.mistake);
        setWindowText(state->idea, state->note.idea);
        setWindowText(state->code, state->note.code);

        int difficultyIndex = 1;
        if (state->note.difficulty == L"Easy") difficultyIndex = 0;
        if (state->note.difficulty == L"Hard") difficultyIndex = 2;
        SendMessageW(state->difficulty, CB_SETCURSEL, difficultyIndex, 0);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == ID_DLG_CANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
        if (LOWORD(wParam) == ID_DLG_OK) {
            Note note = state->note;
            note.id = trim(getWindowText(state->id));
            note.title = trim(getWindowText(state->title));
            note.tags = splitTags(getWindowText(state->tags));
            note.mistake = trim(getWindowText(state->mistake));
            note.idea = trim(getWindowText(state->idea));
            note.code = trim(getWindowText(state->code));

            int selected = static_cast<int>(SendMessageW(state->difficulty, CB_GETCURSEL, 0, 0));
            const wchar_t* difficulties[] = {L"Easy", L"Medium", L"Hard"};
            note.difficulty = difficulties[max(0, min(2, selected))];

            if (note.id.empty() || note.title.empty()) {
                MessageBoxW(hwnd, L"题号和标题不能为空。", L"无法保存", MB_ICONWARNING);
                return 0;
            }

            for (const Note& existing : *state->allNotes) {
                if (existing.id == note.id && (!state->editMode || note.id != state->originalId)) {
                    MessageBoxW(hwnd, L"这个题号已经存在。", L"无法保存", MB_ICONWARNING);
                    return 0;
                }
            }

            state->note = note;
            state->accepted = true;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        paintBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return 1;
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, kText);
        SetBkMode(dc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(gApp->bgBrush);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, kText);
        SetBkColor(dc, kPanel);
        return reinterpret_cast<LRESULT>(gApp->panelBrush);
    }
    case WM_DRAWITEM:
        drawModernButton(reinterpret_cast<DRAWITEMSTRUCT*>(lParam));
        return TRUE;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (state && state->font) {
            DeleteObject(state->font);
            state->font = nullptr;
        }
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

bool openNoteDialog(HWND owner, Note& note, vector<Note>& allNotes, bool editMode) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = noteDialogProc;
        wc.hInstance = gApp->instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = L"LeetCodeNoteDialog";
        RegisterClassW(&wc);
        registered = true;
    }

    NoteDialogState state;
    state.note = note;
    state.originalId = note.id;
    state.allNotes = &allNotes;
    state.editMode = editMode;

    RECT ownerRect{};
    GetWindowRect(owner, &ownerRect);
    int width = dp(740);
    int height = dp(650);
    int x = ownerRect.left + static_cast<int>(max<LONG>(0, ((ownerRect.right - ownerRect.left) - width) / 2));
    int y = ownerRect.top + static_cast<int>(max<LONG>(0, ((ownerRect.bottom - ownerRect.top) - height) / 2));

    HWND dialog = CreateWindowExW(WS_EX_DLGMODALFRAME, L"LeetCodeNoteDialog",
                                  editMode ? L"编辑错题" : L"新增错题",
                                  WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                  x, y, width, height, owner, nullptr, gApp->instance, &state);
    EnableWindow(owner, FALSE);

    MSG msg{};
    while (IsWindow(dialog) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(dialog, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);

    if (state.accepted) {
        note = state.note;
        return true;
    }
    return false;
}

void onAddNote() {
    Note note;
    note.difficulty = L"Medium";
    if (!openNoteDialog(gApp->window, note, gApp->notes, false)) return;
    gApp->notes.push_back(note);
    saveAndRefresh();
    setStatus(L"已新增错题。");
}

void onEditNote() {
    int index = selectedNoteIndex();
    if (index < 0) {
        MessageBoxW(gApp->window, L"请先选择一道错题。", L"提示", MB_ICONINFORMATION);
        return;
    }

    Note note = gApp->notes[index];
    if (!openNoteDialog(gApp->window, note, gApp->notes, true)) return;
    gApp->notes[index] = note;
    saveAndRefresh();
    setStatus(L"已保存修改。");
}

void onDeleteNote() {
    int index = selectedNoteIndex();
    if (index < 0) {
        MessageBoxW(gApp->window, L"请先选择一道错题。", L"提示", MB_ICONINFORMATION);
        return;
    }

    wstring message = L"确定删除「" + gApp->notes[index].title + L"」吗？";
    if (MessageBoxW(gApp->window, message.c_str(), L"确认删除", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) != IDYES) {
        return;
    }

    gApp->notes.erase(gApp->notes.begin() + index);
    saveAndRefresh();
    setStatus(L"已删除错题。");
}

void onReviewNote() {
    int index = selectedNoteIndex();
    if (index < 0) {
        MessageBoxW(gApp->window, L"请先选择一道错题。", L"提示", MB_ICONINFORMATION);
        return;
    }

    gApp->notes[index].reviewed = true;
    gApp->notes[index].lastReviewed = today();
    saveAndRefresh();
    setStatus(L"已标记为已复习。");
}

void createMainControls(HWND hwnd) {
    gApp->bgBrush = CreateSolidBrush(kBg);
    gApp->panelBrush = CreateSolidBrush(kPanel);
    gApp->softBrush = CreateSolidBrush(kSoftPink);

    gApp->uiFont = makeFont(10);
    gApp->titleFont = makeFont(17, FW_SEMIBOLD);

    HWND title = CreateWindowExW(0, L"STATIC", L"LeetCode 错题笔记", WS_CHILD | WS_VISIBLE,
                                 dp(22), dp(14), dp(320), dp(38), hwnd, nullptr, gApp->instance, nullptr);
    setFont(title, gApp->titleFont);
    HWND subtitle = CreateWindowExW(0, L"STATIC", L"把做错的题变成下一次的稳定分数", WS_CHILD | WS_VISIBLE,
                                    dp(24), dp(52), dp(360), dp(24), hwnd, nullptr, gApp->instance, nullptr);
    setFont(subtitle, gApp->uiFont);

    gApp->search = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                   dp(18), dp(72), dp(300), dp(34), hwnd, reinterpret_cast<HMENU>(ID_SEARCH), gApp->instance, nullptr);
    SendMessageW(gApp->search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"搜索题号、标题、标签或错误原因"));
    setFont(gApp->search, gApp->uiFont);

    gApp->addButton = CreateWindowExW(0, L"BUTTON", L"新增", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                      dp(335), dp(60), dp(78), dp(32), hwnd, reinterpret_cast<HMENU>(ID_ADD), gApp->instance, nullptr);
    gApp->editButton = CreateWindowExW(0, L"BUTTON", L"编辑", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                       dp(421), dp(60), dp(78), dp(32), hwnd, reinterpret_cast<HMENU>(ID_EDIT), gApp->instance, nullptr);
    gApp->deleteButton = CreateWindowExW(0, L"BUTTON", L"删除", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                         dp(507), dp(60), dp(78), dp(32), hwnd, reinterpret_cast<HMENU>(ID_DELETE), gApp->instance, nullptr);
    gApp->reviewButton = CreateWindowExW(0, L"BUTTON", L"已复习", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                         dp(593), dp(60), dp(86), dp(32), hwnd, reinterpret_cast<HMENU>(ID_REVIEW), gApp->instance, nullptr);
    setFont(gApp->addButton, gApp->uiFont);
    setFont(gApp->editButton, gApp->uiFont);
    setFont(gApp->deleteButton, gApp->uiFont);
    setFont(gApp->reviewButton, gApp->uiFont);

    gApp->list = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                 dp(18), dp(110), dp(560), dp(420), hwnd, reinterpret_cast<HMENU>(ID_LIST), gApp->instance, nullptr);
    setFont(gApp->list, gApp->uiFont);
    ListView_SetExtendedListViewStyle(gApp->list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(gApp->list, kPanel);
    ListView_SetTextBkColor(gApp->list, kPanel);
    ListView_SetTextColor(gApp->list, kText);

    const wchar_t* headers[] = {L"题号", L"标题", L"难度", L"状态", L"标签"};
    int widths[] = {dp(70), dp(190), dp(75), dp(80), dp(170)};
    for (int i = 0; i < 5; ++i) {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        column.pszText = const_cast<wchar_t*>(headers[i]);
        column.cx = widths[i];
        column.iSubItem = i;
        ListView_InsertColumn(gApp->list, i, &column);
    }

    gApp->detail = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL |
                                   ES_AUTOHSCROLL | ES_READONLY | WS_VSCROLL | WS_HSCROLL,
                                   dp(595), dp(110), dp(470), dp(420), hwnd, reinterpret_cast<HMENU>(ID_DETAIL), gApp->instance, nullptr);
    setFont(gApp->detail, gApp->uiFont);

    gApp->status = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                   dp(18), dp(545), dp(760), dp(28), hwnd, reinterpret_cast<HMENU>(ID_STATUS), gApp->instance, nullptr);
    setFont(gApp->status, gApp->uiFont);
}

void layoutMain(HWND hwnd) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    int margin = dp(18);
    int top = dp(124);
    int bottom = dp(48);
    int gap = dp(16);
    int listWidth = max(dp(460), (width - margin * 2 - gap) / 2);
    int detailWidth = width - margin * 2 - gap - listWidth;
    int bodyHeight = max(dp(220), height - top - bottom);

    MoveWindow(gApp->search, margin, dp(76), min(dp(360), width - dp(430)), dp(34), TRUE);
    MoveWindow(gApp->addButton, width - dp(372), dp(76), dp(78), dp(34), TRUE);
    MoveWindow(gApp->editButton, width - dp(286), dp(76), dp(78), dp(34), TRUE);
    MoveWindow(gApp->deleteButton, width - dp(200), dp(76), dp(78), dp(34), TRUE);
    MoveWindow(gApp->reviewButton, width - dp(114), dp(76), dp(96), dp(34), TRUE);
    MoveWindow(gApp->list, margin, top, listWidth, bodyHeight, TRUE);
    MoveWindow(gApp->detail, margin + listWidth + gap, top, detailWidth, bodyHeight, TRUE);
    MoveWindow(gApp->status, margin, height - dp(34), width - margin * 2, dp(24), TRUE);
}

LRESULT CALLBACK mainProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        createMainControls(hwnd);
        refreshList();
        return 0;
    case WM_SIZE:
        layoutMain(hwnd);
        return 0;
    case WM_ERASEBKGND:
        paintBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_SEARCH:
            if (HIWORD(wParam) == EN_CHANGE) refreshList();
            return 0;
        case ID_ADD:
            onAddNote();
            return 0;
        case ID_EDIT:
            onEditNote();
            return 0;
        case ID_DELETE:
            onDeleteNote();
            return 0;
        case ID_REVIEW:
            onReviewNote();
            return 0;
        }
        break;
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, reinterpret_cast<HWND>(lParam) == gApp->status ? kMuted : kText);
        SetBkMode(dc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(gApp->bgBrush);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, kText);
        SetBkColor(dc, kPanel);
        return reinterpret_cast<LRESULT>(gApp->panelBrush);
    }
    case WM_DRAWITEM:
        drawModernButton(reinterpret_cast<DRAWITEMSTRUCT*>(lParam));
        return TRUE;
    case WM_NOTIFY: {
        auto* header = reinterpret_cast<NMHDR*>(lParam);
        if (header->idFrom == ID_LIST && header->code == LVN_ITEMCHANGED) {
            showSelectedDetails();
            return 0;
        }
        if (header->idFrom == ID_LIST && header->code == NM_DBLCLK) {
            onEditNote();
            return 0;
        }
        break;
    }
    case WM_DESTROY:
        if (gApp->uiFont) DeleteObject(gApp->uiFont);
        if (gApp->titleFont) DeleteObject(gApp->titleFont);
        if (gApp->bgBrush) DeleteObject(gApp->bgBrush);
        if (gApp->panelBrush) DeleteObject(gApp->panelBrush);
        if (gApp->softBrush) DeleteObject(gApp->softBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    enableDpiAwareness();
    initDpi();

    INITCOMMONCONTROLSEX controls{};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&controls);

    AppState app;
    gApp = &app;
    app.instance = instance;
    app.dataPath = appDirectory() / L"notes.json";

    try {
        app.notes = loadNotes(app.dataPath);
    } catch (const exception& error) {
        wstring message = L"读取 notes.json 失败：\n" + fromUtf8(error.what());
        MessageBoxW(nullptr, message.c_str(), L"LeetCode 错题笔记", MB_ICONERROR);
        return 1;
    }

    WNDCLASSW wc{};
    wc.lpfnWndProc = mainProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"LeetCodeNoteApp";
    RegisterClassW(&wc);

    HWND window = CreateWindowExW(0, L"LeetCodeNoteApp", L"LeetCode 错题笔记",
                                  WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                  CW_USEDEFAULT, CW_USEDEFAULT, dp(1120), dp(680),
                                  nullptr, nullptr, instance, nullptr);
    app.window = window;
    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
