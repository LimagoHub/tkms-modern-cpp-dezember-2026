// before: C++98-Stil. Die Datei steckt in einer Klasse, aber close() ruft man
// selbst auf. Einen schliessenden Destruktor hat TextFile absichtlich nicht:
// Die Klasse wird kopiert (Rueckgabe per Wert, Container), und jede Kopie
// wuerde beim Zerstoeren dasselbe FILE* schliessen.
#include <cstdio>
#include <string>

static int g_open = 0;  // Zaehler offener Handles, macht das Leck sichtbar

class TextFile {
public:
    TextFile() : f_(0) {}
    bool open(const char* path, const char* mode) {
        f_ = std::fopen(path, mode);
        if (f_) ++g_open;
        return f_ != 0;
    }
    void close() { if (f_) { std::fclose(f_); f_ = 0; --g_open; } }
    bool read_line(std::string& out) {
        char buf[64];
        if (!std::fgets(buf, sizeof buf, f_)) return false;
        out = buf;
        return true;
    }
    void write(const char* text) { std::fputs(text, f_); }

private:
    FILE* f_;
};

// Liest die Kopfzeile. Rueckgabe: true = ok.
bool read_header(const char* path, std::string& out) {
    TextFile f;
    if (!f.open(path, "r")) return false;
    if (!f.read_line(out)) return false;                  // Datei bleibt offen
    if (out.compare(0, 7, "SEMINAR") != 0) return false;  // Datei bleibt offen
    f.close();
    return true;
}

static void write_file(const char* path, const char* text) {
    TextFile f;
    if (!f.open(path, "w")) return;
    f.write(text);
    f.close();
}

int main() {
    write_file("ok.txt", "SEMINAR 1\n");
    write_file("bad.txt", "irgendwas\n");
    write_file("empty.txt", "");

    std::string line;
    const char* files[] = {"ok.txt", "bad.txt", "empty.txt", "missing.txt"};
    for (int i = 0; i < 4; ++i) {
        bool ok = read_header(files[i], line);
        std::printf("%-12s ok=%d  offene Handles: %d\n", files[i], ok, g_open);
    }
    std::remove("ok.txt");
    std::remove("bad.txt");
    std::remove("empty.txt");
}
