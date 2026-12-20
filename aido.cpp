#include <iostream>
#include <optional>
#include <string>
#include <vector>

using namespace std;

class AsciiGlyph {
private:
    char ch_;
    int ascii_;
    int width_bucket_;

public:
    AsciiGlyph(char ch, int width_bucket)
        : ch_(ch), ascii_(static_cast<unsigned char>(ch)), width_bucket_(width_bucket) {}

    char ch() const { return ch_; }
    int ascii() const { return ascii_; }
    int width_bucket() const { return width_bucket_; }
};

class AsciiGlyphTable {
private:
    vector<AsciiGlyph> glyphs_;

public:
    AsciiGlyphTable() {
        const string bucket0 = " !',.:;il|";
        const string bucket1 = "\"()-/[]fjt{}I";
        const string bucket2 = "$+0123456789<=>?\\^_`abceghknopqsuvxyz~";
        const string bucket3 = "#%&*@ABCDEFGHJKLMNPQRSTUVWXYZmw";

        glyphs_.reserve(95);
        for (int code = 32; code <= 126; ++code) {
            char c = static_cast<char>(code);
            int bucket = 2;
            if (bucket0.find(c) != string::npos) bucket = 0;
            else if (bucket1.find(c) != string::npos) bucket = 1;
            else if (bucket2.find(c) != string::npos) bucket = 2;
            else if (bucket3.find(c) != string::npos) bucket = 3;

            glyphs_.emplace_back(c, bucket);
        }
    }

    const vector<AsciiGlyph>& all() const { return glyphs_; }

    optional<AsciiGlyph> find_by_char(char c) const {
        int code = static_cast<unsigned char>(c);
        if (code < 32 || code > 126) return nullopt;
        return glyphs_[code - 32];
    }

    optional<AsciiGlyph> find_by_ascii(int code) const {
        if (code < 32 || code > 126) return nullopt;
        return glyphs_[code - 32];
    }
};

int main() {
    AsciiGlyphTable table;

    if (auto g = table.find_by_char(' ')) {
        cout << "char='" << g->ch() << "'"
             << " ascii=" << g->ascii()
             << " bucket=" << g->width_bucket() << "\n";
    }

    if (auto g = table.find_by_ascii(33)) {
        cout << "char='" << g->ch() << "'"
             << " ascii=" << g->ascii()
             << " bucket=" << g->width_bucket() << "\n";
    }

    cout << "총 등록 개수: " << table.all().size() << "\n";
    return 0;
}