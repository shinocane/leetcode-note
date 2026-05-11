#include <algorithm>
#include <chrono>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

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
            throw runtime_error("JSON 末尾有多余内容");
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
        if (pos_ >= source_.size()) {
            return '\0';
        }
        return source_[pos_];
    }

    char take() {
        if (pos_ >= source_.size()) {
            throw runtime_error("JSON 意外结束");
        }
        return source_[pos_++];
    }

    void expect(char expected) {
        char actual = take();
        if (actual != expected) {
            ostringstream message;
            message << "JSON 解析错误：期望 '" << expected << "'，实际是 '" << actual << "'";
            throw runtime_error(message.str());
        }
    }

    JsonValue parseValue() {
        skipSpace();
        char ch = peek();
        if (ch == '{') {
            return parseObject();
        }
        if (ch == '[') {
            return parseArray();
        }
        if (ch == '"') {
            return JsonValue::makeString(parseString());
        }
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
        throw runtime_error("JSON 解析错误：不支持的值");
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
            if (ch == '}') {
                break;
            }
            if (ch != ',') {
                throw runtime_error("JSON 对象字段之间需要逗号");
            }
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
            if (ch == ']') {
                break;
            }
            if (ch != ',') {
                throw runtime_error("JSON 数组元素之间需要逗号");
            }
        }
        return result;
    }

    string parseString() {
        expect('"');
        string result;
        while (true) {
            char ch = take();
            if (ch == '"') {
                break;
            }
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
                throw runtime_error("JSON 字符串里有不支持的转义");
            }
        }
        return result;
    }
};

struct Note {
    string id;
    string title;
    string difficulty;
    vector<string> tags;
    string mistake;
    string idea;
    string code;
    bool reviewed = false;
    string lastReviewed;
};

string trim(const string& value) {
    size_t left = 0;
    while (left < value.size() && isspace(static_cast<unsigned char>(value[left]))) {
        ++left;
    }

    size_t right = value.size();
    while (right > left && isspace(static_cast<unsigned char>(value[right - 1]))) {
        --right;
    }

    return value.substr(left, right - left);
}

string lowerCopy(string value) {
    transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(tolower(ch));
    });
    return value;
}

vector<string> splitTags(const string& text) {
    vector<string> tags;
    string current;
    stringstream stream(text);
    while (getline(stream, current, ',')) {
        current = trim(current);
        if (!current.empty()) {
            tags.push_back(current);
        }
    }
    return tags;
}

string joinTags(const vector<string>& tags) {
    string result;
    for (size_t i = 0; i < tags.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += tags[i];
    }
    return result;
}

string today() {
    auto now = chrono::system_clock::now();
    time_t raw = chrono::system_clock::to_time_t(now);
    tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &raw);
#else
    localtime_r(&raw, &localTime);
#endif
    ostringstream stream;
    stream << put_time(&localTime, "%Y-%m-%d");
    return stream.str();
}

string jsonEscape(const string& value) {
    string result;
    for (char ch : value) {
        switch (ch) {
        case '"':
            result += "\\\"";
            break;
        case '\\':
            result += "\\\\";
            break;
        case '\n':
            result += "\\n";
            break;
        case '\r':
            result += "\\r";
            break;
        case '\t':
            result += "\\t";
            break;
        default:
            result.push_back(ch);
            break;
        }
    }
    return result;
}

string getStringField(const JsonValue& object, const string& key) {
    auto it = object.object.find(key);
    if (it == object.object.end() || it->second.type != JsonValue::Type::String) {
        return "";
    }
    return it->second.text;
}

bool getBoolField(const JsonValue& object, const string& key) {
    auto it = object.object.find(key);
    if (it == object.object.end() || it->second.type != JsonValue::Type::Bool) {
        return false;
    }
    return it->second.boolean;
}

vector<string> getTagsField(const JsonValue& object) {
    vector<string> result;
    auto it = object.object.find("tags");
    if (it == object.object.end() || it->second.type != JsonValue::Type::Array) {
        return result;
    }

    for (const JsonValue& item : it->second.array) {
        if (item.type == JsonValue::Type::String) {
            result.push_back(item.text);
        }
    }
    return result;
}

vector<Note> loadNotes(const filesystem::path& path) {
    if (!filesystem::exists(path)) {
        return {};
    }

    ifstream input(path);
    if (!input) {
        throw runtime_error("无法读取 notes.json");
    }

    string content((istreambuf_iterator<char>(input)), istreambuf_iterator<char>());
    if (trim(content).empty()) {
        return {};
    }

    JsonValue root = JsonParser(content).parse();
    if (root.type != JsonValue::Type::Object) {
        throw runtime_error("notes.json 顶层必须是对象");
    }

    auto notesIt = root.object.find("notes");
    if (notesIt == root.object.end() || notesIt->second.type != JsonValue::Type::Array) {
        return {};
    }

    vector<Note> notes;
    for (const JsonValue& item : notesIt->second.array) {
        if (item.type != JsonValue::Type::Object) {
            continue;
        }

        Note note;
        note.id = getStringField(item, "id");
        note.title = getStringField(item, "title");
        note.difficulty = getStringField(item, "difficulty");
        note.tags = getTagsField(item);
        note.mistake = getStringField(item, "mistake");
        note.idea = getStringField(item, "idea");
        note.code = getStringField(item, "code");
        note.reviewed = getBoolField(item, "reviewed");
        note.lastReviewed = getStringField(item, "lastReviewed");
        if (!note.id.empty()) {
            notes.push_back(note);
        }
    }
    return notes;
}

void saveNotes(const filesystem::path& path, const vector<Note>& notes) {
    ofstream output(path);
    if (!output) {
        throw runtime_error("无法写入 notes.json");
    }

    output << "{\n";
    output << "  \"notes\": [\n";
    for (size_t i = 0; i < notes.size(); ++i) {
        const Note& note = notes[i];
        output << "    {\n";
        output << "      \"id\": \"" << jsonEscape(note.id) << "\",\n";
        output << "      \"title\": \"" << jsonEscape(note.title) << "\",\n";
        output << "      \"difficulty\": \"" << jsonEscape(note.difficulty) << "\",\n";
        output << "      \"tags\": [";
        for (size_t j = 0; j < note.tags.size(); ++j) {
            if (j > 0) {
                output << ", ";
            }
            output << "\"" << jsonEscape(note.tags[j]) << "\"";
        }
        output << "],\n";
        output << "      \"mistake\": \"" << jsonEscape(note.mistake) << "\",\n";
        output << "      \"idea\": \"" << jsonEscape(note.idea) << "\",\n";
        output << "      \"code\": \"" << jsonEscape(note.code) << "\",\n";
        output << "      \"reviewed\": " << (note.reviewed ? "true" : "false") << ",\n";
        output << "      \"lastReviewed\": \"" << jsonEscape(note.lastReviewed) << "\"\n";
        output << "    }" << (i + 1 == notes.size() ? "\n" : ",\n");
    }
    output << "  ]\n";
    output << "}\n";
}

vector<Note>::iterator findNote(vector<Note>& notes, const string& id) {
    return find_if(notes.begin(), notes.end(), [&](const Note& note) {
        return note.id == id;
    });
}

vector<Note>::const_iterator findNote(const vector<Note>& notes, const string& id) {
    return find_if(notes.begin(), notes.end(), [&](const Note& note) {
        return note.id == id;
    });
}

filesystem::path appDirectory(const char* argv0) {
#ifdef _WIN32
    wchar_t buffer[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length > 0 && length < MAX_PATH) {
        return filesystem::path(buffer).parent_path();
    }
#endif
    return filesystem::absolute(argv0).parent_path();
}

void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

string readLine(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return trim(value);
}

string readBlock(const string& prompt) {
    cout << prompt << "\n";
    cout << "输入多行内容，单独输入一行 . 结束。\n";
    string result;
    string line;
    while (getline(cin, line)) {
        if (line == ".") {
            break;
        }
        result += line;
        result += '\n';
    }
    if (!result.empty()) {
        result.pop_back();
    }
    return result;
}

void printHelp() {
    cout << "\n命令：\n";
    cout << "  list      查看错题列表\n";
    cout << "  add       新增错题\n";
    cout << "  show      查看单题详情\n";
    cout << "  search    按题号、标题、标签、错误原因搜索\n";
    cout << "  review    标记已复习\n";
    cout << "  delete    删除错题\n";
    cout << "  help      查看帮助\n";
    cout << "  quit      退出\n\n";
}

void listNotes(const vector<Note>& notes) {
    if (notes.empty()) {
        cout << "还没有错题，先用 add 新增一条。\n";
        return;
    }

    cout << left << setw(8) << "题号"
         << setw(12) << "难度"
         << setw(12) << "复习"
         << setw(22) << "最后复习"
         << "标题 / 标签\n";
    cout << string(80, '-') << "\n";

    for (const Note& note : notes) {
        cout << left << setw(8) << note.id
             << setw(12) << note.difficulty
             << setw(12) << (note.reviewed ? "已复习" : "待复习")
             << setw(22) << (note.lastReviewed.empty() ? "-" : note.lastReviewed)
             << note.title;
        if (!note.tags.empty()) {
            cout << " [" << joinTags(note.tags) << "]";
        }
        cout << "\n";
    }
}

void showNote(const Note& note) {
    cout << "\n题号：" << note.id << "\n";
    cout << "标题：" << note.title << "\n";
    cout << "难度：" << note.difficulty << "\n";
    cout << "标签：" << (note.tags.empty() ? "-" : joinTags(note.tags)) << "\n";
    cout << "复习：" << (note.reviewed ? "已复习" : "待复习") << "\n";
    cout << "最后复习：" << (note.lastReviewed.empty() ? "-" : note.lastReviewed) << "\n";
    cout << "\n错误原因：\n" << (note.mistake.empty() ? "-" : note.mistake) << "\n";
    cout << "\n正确思路：\n" << (note.idea.empty() ? "-" : note.idea) << "\n";
    cout << "\n代码模板：\n" << (note.code.empty() ? "-" : note.code) << "\n\n";
}

void addNote(vector<Note>& notes) {
    Note note;
    note.id = readLine("题号：");
    if (note.id.empty()) {
        cout << "题号不能为空。\n";
        return;
    }
    if (findNote(notes, note.id) != notes.end()) {
        cout << "这个题号已经存在，可以先 delete 再 add。\n";
        return;
    }

    note.title = readLine("标题：");
    note.difficulty = readLine("难度（Easy/Medium/Hard）：");
    note.tags = splitTags(readLine("标签（用英文逗号分隔）："));
    note.mistake = readBlock("错误原因：");
    note.idea = readBlock("正确思路：");
    note.code = readBlock("代码模板：");
    note.reviewed = false;

    notes.push_back(note);
    cout << "已新增。\n";
}

void searchNotes(const vector<Note>& notes) {
    string keyword = lowerCopy(readLine("搜索关键词："));
    if (keyword.empty()) {
        return;
    }

    bool found = false;
    for (const Note& note : notes) {
        string haystack = lowerCopy(note.id + " " + note.title + " " + joinTags(note.tags) + " " + note.mistake + " " + note.idea);
        if (haystack.find(keyword) != string::npos) {
            cout << note.id << " | " << note.difficulty << " | " << note.title;
            if (!note.tags.empty()) {
                cout << " [" << joinTags(note.tags) << "]";
            }
            cout << "\n";
            found = true;
        }
    }

    if (!found) {
        cout << "没有搜到匹配的错题。\n";
    }
}

void markReviewed(vector<Note>& notes) {
    string id = readLine("要标记复习的题号：");
    auto it = findNote(notes, id);
    if (it == notes.end()) {
        cout << "没有找到这个题号。\n";
        return;
    }

    it->reviewed = true;
    it->lastReviewed = today();
    cout << "已标记为已复习。\n";
}

void deleteNote(vector<Note>& notes) {
    string id = readLine("要删除的题号：");
    auto it = findNote(notes, id);
    if (it == notes.end()) {
        cout << "没有找到这个题号。\n";
        return;
    }

    string confirm = lowerCopy(readLine("确认删除？输入 yes："));
    if (confirm != "yes") {
        cout << "已取消。\n";
        return;
    }

    notes.erase(it);
    cout << "已删除。\n";
}

int main(int argc, char* argv[]) {
    setupConsole();
    const filesystem::path dataPath = appDirectory(argc > 0 ? argv[0] : "") / "notes.json";
    vector<Note> notes;

    try {
        notes = loadNotes(dataPath);
    } catch (const exception& error) {
        cerr << "读取数据失败：" << error.what() << "\n";
        return 1;
    }

    cout << "LeetCode 错题笔记\n";
    cout << "数据文件：" << dataPath.string() << "\n";
    printHelp();

    string command;
    while (true) {
        command = lowerCopy(readLine("> "));

        try {
            if (command == "list") {
                listNotes(notes);
            } else if (command == "add") {
                addNote(notes);
                saveNotes(dataPath, notes);
            } else if (command == "show") {
                string id = readLine("题号：");
                auto it = findNote(notes, id);
                if (it == notes.end()) {
                    cout << "没有找到这个题号。\n";
                } else {
                    showNote(*it);
                }
            } else if (command == "search") {
                searchNotes(notes);
            } else if (command == "review") {
                markReviewed(notes);
                saveNotes(dataPath, notes);
            } else if (command == "delete") {
                deleteNote(notes);
                saveNotes(dataPath, notes);
            } else if (command == "help") {
                printHelp();
            } else if (command == "quit" || command == "exit") {
                break;
            } else if (!command.empty()) {
                cout << "未知命令，输入 help 查看可用命令。\n";
            }
        } catch (const exception& error) {
            cerr << "操作失败：" << error.what() << "\n";
        }
    }

    cout << "已退出。\n";
    return 0;
}
