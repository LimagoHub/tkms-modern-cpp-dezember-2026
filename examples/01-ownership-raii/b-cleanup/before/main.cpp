// before: C++98-Stil. Cleanup vor jedem return, jeder neue Fehlerzweig kopiert
// den bisherigen. Puffer per new[], weil die Groesse spaeter konfigurierbar wird.
#include <cstddef>
#include <cstdio>

static int g_file = 0, g_buf = 0, g_conn = 0;  // offene Ressourcen, machen Lecks sichtbar

// Attrappe einer Verbindung (C-API-Stil): kein Netzwerk, conn_send schreibt nichts.
struct Connection { int id; };
static Connection* conn_open() { ++g_conn; Connection* c = new Connection; c->id = 1; return c; }
static void conn_close(Connection* c) { delete c; --g_conn; }
static int conn_send(Connection*, const char*, std::size_t, bool fail) { return fail ? -1 : 0; }

// fail_at: 0 = kein Fehler, 1 = erstes Senden scheitert, 2 = zweites Senden scheitert.
int send_report(const char* path, int fail_at) {
    FILE* f = std::fopen(path, "r");
    if (!f) return -1;
    ++g_file;
    char* buf = new char[256];
    ++g_buf;
    std::size_t n = std::fread(buf, 1, 256, f);
    Connection* conn = conn_open();
    if (conn_send(conn, "HEADER", 6, fail_at == 1) != 0) {
        conn_close(conn);
        delete[] buf; --g_buf;
        std::fclose(f); --g_file;
        return -1;
    }
    // spaeter ergaenzt: Body senden. Der Cleanup wurde hierher kopiert.
    if (conn_send(conn, buf, n, fail_at == 2) != 0) {
        delete[] buf; --g_buf;
        std::fclose(f); --g_file;
        return -1;
    }
    conn_close(conn);
    delete[] buf; --g_buf;
    std::fclose(f); --g_file;
    return 0;
}

int main() {
    std::FILE* f = std::fopen("ok.txt", "w");
    std::fputs("SEMINAR 1\n", f);
    std::fclose(f);

    struct Case { const char* path; int fail_at; };
    const Case cases[] = {{"ok.txt", 0}, {"missing.txt", 0}, {"ok.txt", 1}, {"ok.txt", 2}};
    for (int i = 0; i < 4; ++i) {
        const Case& c = cases[i];
        int rc = send_report(c.path, c.fail_at);
        std::printf("%-12s fail_at=%d rc=%2d  offen: Datei=%d Puffer=%d Verbindung=%d\n",
                    c.path, c.fail_at, rc, g_file, g_buf, g_conn);
    }
    std::remove("ok.txt");
}
