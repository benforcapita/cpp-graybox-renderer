#include "json.h"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
using std::string;

class Reader {
    const string& s;
    size_t pos = 0;

    [[noreturn]] void fail(const string& reason) const {
        int line = 1, column = 1;
        for (size_t i = 0; i < pos; ++i) {
            if (s[i] == '\n') { ++line; column = 1; }
            else ++column;
        }
        throw JsonError("line " + std::to_string(line) + ", column " +
                        std::to_string(column) + ": " + reason);
    }
    char peek() const { return s[pos]; }
    bool take(char c) {
        if (peek() != c) return false;
        ++pos;
        return true;
    }
    void space() { while (take(' ') || take('\n') || take('\r') || take('\t')) {} }
    void expect(char c) {
        if (!take(c)) fail(string("expected '") + c + "'");
    }
    unsigned hex4() {
        unsigned code = 0;
        for (int i = 0; i < 4; ++i) {
            char c = peek();
            code *= 16;
            if (c >= '0' && c <= '9') code += c - '0';
            else if (c >= 'a' && c <= 'f') code += c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') code += c - 'A' + 10;
            else fail("invalid Unicode escape");
            ++pos;
        }
        return code;
    }
    static void utf8(string& out, unsigned cp) {
        if (cp < 128) { out += char(cp); return; }
        int shift = cp < 2048 ? 6 : cp < 65536 ? 12 : 18;
        out += char((shift == 6 ? 0xc0 : shift == 12 ? 0xe0 : 0xf0) | (cp >> shift));
        while (shift) {
            shift -= 6;
            out += char(128 | ((cp >> shift) & 63));
        }
    }
    string str() {
        expect('"');
        string out;
        while (!take('"')) {
            unsigned char c = peek();
            if (c < 32) fail("control character or unterminated string");
            ++pos;
            if (c == '\\') {
                if (take('u')) {
                    unsigned cp = hex4();
                    if (cp >= 0xd800 && cp <= 0xdbff) {
                        expect('\\'); expect('u');
                        unsigned low = hex4();
                        if (low < 0xdc00 || low > 0xdfff) fail("invalid surrogate pair");
                        cp = 65536 + (cp - 0xd800) * 1024 + low - 0xdc00;
                    } else if (cp >= 0xdc00 && cp <= 0xdfff) fail("unpaired surrogate");
                    utf8(out, cp);
                } else {
                    size_t i = string("\"\\/bfnrt").find(peek());
                    if (i == string::npos) fail("invalid escape");
                    out += "\"\\/\b\f\n\r\t"[i];
                    ++pos;
                }
            } else if (c < 128) out += c;
            else {
                if (c < 194 || c > 244) fail("invalid UTF-8");
                int count = c < 224 ? 1 : c < 240 ? 2 : 3;
                unsigned cp = c & (63 >> count);
                for (int i = 0; i < count; ++i) {
                    if ((peek() & 192) != 128) fail("invalid UTF-8 continuation");
                    cp = cp * 64 + (s[pos++] & 63);
                }
                if ((count == 2 && cp < 2048) || (count == 3 && cp < 65536) ||
                    (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff) fail("invalid UTF-8");
                utf8(out, cp);
            }
        }
        return out;
    }
    void digits() {
        size_t start = pos;
        while (peek() >= '0' && peek() <= '9') ++pos;
        if (start == pos) fail("expected digit");
    }
    Json read(int depth) {
        if (depth > 128) fail("nesting limit exceeded");
        space();
        if (take('{')) {
            Json::Object obj;
            space();
            if (!take('}')) {
                do {
                    space();
                    auto key = str();
                    space(); expect(':');
                    if (!obj.emplace(key, read(depth+1)).second) fail("duplicate key: " + key);
                    space();
                } while (take(','));
                expect('}');
            }
            return obj;
        }
        if (take('[')) {
            Json::Array a;
            space();
            if (!take(']')) {
                do { a.push_back(read(depth+1)); space(); } while (take(','));
                expect(']');
            }
            return a;
        }
        if (peek() == '"') return str();
        if (!s.compare(pos, 4, "true")) { pos += 4; return true; }
        if (!s.compare(pos, 5, "false")) { pos += 5; return false; }
        if (!s.compare(pos, 4, "null")) { pos += 4; return {}; }
        size_t start = pos;
        take('-');
        if (!take('0')) digits();
        if (take('.')) digits();
        if (take('e') || take('E')) {
            if (!take('+')) take('-');
            digits();
        }
        double n;
        if (!(std::istringstream(s.substr(start, pos-start)) >> n)) fail("number out of range");
        return n;
    }
public:
    explicit Reader(const string& input) : s(input) {}
    Json parse() {
        auto v = read(0);
        space();
        if (pos != s.size()) fail("trailing input");
        return v;
    }
};

void quote(std::ostream& out, const string& s) {
    out << '"';
    for (unsigned char c : s) {
        if (c < 32) out << "\\u00" << std::hex << std::setw(2) << std::setfill('0') << int(c) << std::dec;
        else {
            if (c == '"' || c == '\\') out << '\\';
            out << c;
        }
    }
    out << '"';
}

void write(std::ostream& out, const Json& v) {
    if (auto n = v.as<double>()) {
        if (!std::isfinite(*n)) throw JsonError("non-finite number");
        out << std::setprecision(17) << *n;
    } else if (auto b = v.as<bool>()) out << (*b ? "true" : "false");
    else if (auto s = v.as<string>()) quote(out, *s);
    else if (auto a = v.as<Json::Array>()) {
        out << '[';
        for (const auto& item : *a) {
            if (&item != &a->front()) out << ',';
            write(out, item);
        }
        out << ']';
    } else if (auto obj = v.as<Json::Object>()) {
        out << '{';
        for (const auto& pair : *obj) {
            if (&pair != &*obj->begin()) out << ',';
            quote(out, pair.first);
            out << ':';
            write(out, pair.second);
        }
        out << '}';
    } else out << "null";
}
}

Json Json::parse(const std::string& text) { return Reader(text).parse(); }

const Json* Json::find(const std::string& key) const {
    if (auto obj = as<Object>()) {
        auto it = obj->find(key);
        if (it != obj->end()) return &it->second;
    }
    return nullptr;
}

std::string Json::dump() const {
    std::ostringstream out;
    write(out, *this);
    return out.str();
}
