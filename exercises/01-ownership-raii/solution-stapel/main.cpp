// Uebung 01, Aufgabe 2: Loesung Schritte 1 bis 3 (Rule of five) mit Testtreiber.
// Ziel: Jede Zeile meldet "ok", die letzte lautet "fehler: 0".
#include "stapel.hpp"
#include <cstdio>
#include <string>
#include <utility>

static int g_fehler = 0;

auto check(bool ok, const char* was) -> void {
    std::printf("%-6s %s\n", ok ? "ok" : "FEHLER", was);
    if (!ok) ++g_fehler;
}

auto pop_wirft(Stack<int, 2>& s) -> bool {
    try { s.pop(); } catch (const StapelException&) { return true; }
    return false;
}

auto push_wirft(Stack<int, 2>& s, int v) -> bool {
    try { s.push(v); } catch (const StapelException&) { return true; }
    return false;
}

auto main() -> int {
    Stack<int, 2> s;
    check(s.empty() && !s.full(), "neuer Stapel ist leer");
    check(pop_wirft(s), "pop auf leeren Stapel wirft StapelException");

    s.push(1);
    check(!s.empty() && !s.full(), "nach einem push weder leer noch voll");
    s.push(2);
    check(s.full(), "nach zwei push voll");
    check(push_wirft(s, 3), "push auf vollen Stapel wirft StapelException");
    check(s.pop() == 2, "pop liefert das zuletzt abgelegte Element");
    check(s.pop() == 1, "danach das erste");
    check(s.empty(), "danach leer");

    Stack<std::string, 3> a;
    a.push("COM1");
    a.push("COM2");
    Stack<std::string, 3> kopie(a);
    check(kopie.pop() == "COM2" && !a.empty(), "Kopie ist unabhaengig vom Original");
    Stack<std::string, 3> b(std::move(a));
    check(a.empty(), "nach move ist die Quelle leer");
    check(b.pop() == "COM2" && b.pop() == "COM1", "Ziel hat die Elemente");
    a = std::move(kopie);
    check(a.pop() == "COM1" && kopie.empty(), "Move-Zuweisung");

    std::printf("fehler: %d\n", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
