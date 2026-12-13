// after: Jede Ressource hat einen Besitzer-Typ. Die Funktion enthaelt kein Cleanup.
#include <cstdio>
#include <memory>

static int g_file = 0, g_buf = 0, g_conn = 0;  // offene Ressourcen, wie in before

// Attrappe einer Verbindung (C-API-Stil): kein Netzwerk, conn_send schreibt nichts.
struct Connection { int id; };
static Connection* conn_open() { ++g_conn; return new Connection{1}; }
static void conn_close(Connection* c) { delete c; --g_conn; }
static int conn_send(Connection*, const char*, std::size_t, bool fail) { return fail ? -1 : 0; }

struct FileCloser { void operator()(FILE* f) const { std::fclose(f); --g_file; } };
struct BufFree { void operator()(char* p) const { delete[] p; --g_buf; } };
struct ConnCloser { void operator()(Connection* c) const { conn_close(c); } };
using FilePtr = std::unique_ptr<FILE, FileCloser>;
using BufPtr = std::unique_ptr<char, BufFree>;
using ConnPtr = std::unique_ptr<Connection, ConnCloser>;

// fail_at: 0 = kein Fehler, 1 = erstes Senden scheitert, 2 = zweites Senden scheitert.
bool send_report(const char* path, int fail_at) {
    FilePtr f{std::fopen(path, "r")};
    if (!f) return false;
    ++g_file;
    BufPtr buf{new char[256]};
    ++g_buf;
    std::size_t n = std::fread(buf.get(), 1, 256, f.get());
    ConnPtr conn{conn_open()};
    if (conn_send(conn.get(), "HEADER", 6, fail_at == 1) != 0) return false;
    if (conn_send(conn.get(), buf.get(), n, fail_at == 2) != 0) return false;
    return true;  // Freigabe in umgekehrter Reihenfolge: conn, buf, f
}

int main() {
    std::FILE* f = std::fopen("ok.txt", "w");
    std::fputs("SEMINAR 1\n", f);
    std::fclose(f);

    struct { const char* path; int fail_at; } cases[] = {
        {"ok.txt", 0}, {"missing.txt", 0}, {"ok.txt", 1}, {"ok.txt", 2}};
    for (auto& c : cases) {
        bool ok = send_report(c.path, c.fail_at);
        std::printf("%-12s fail_at=%d ok=%d  offen: Datei=%d Puffer=%d Verbindung=%d\n",
                    c.path, c.fail_at, ok, g_file, g_buf, g_conn);
    }
    std::remove("ok.txt");
}
