// after: std::string_view (C++17) zeigt in den Empfangspuffer, ohne Kopie,
// ohne Nullterminator, ohne Laengengrenze. Zahlen liest std::from_chars (C++17).
#include <charconv>
#include <cstdio>
#include <string_view>
#include <system_error>

// Liefert das naechste Wort und kuerzt rest dahinter. Aendert nichts im Puffer.
auto next_token(std::string_view& rest) -> std::string_view {
    const auto pos = rest.find(' ');
    const auto token = rest.substr(0, pos);
    rest = (pos == std::string_view::npos) ? std::string_view{} : rest.substr(pos + 1);
    return token;
}

auto handle(std::string_view line) -> void {
    auto rest = line;
    const auto verb = next_token(rest);
    const auto name = next_token(rest);
    const auto arg = next_token(rest);

    int value = 0;
    const char* const arg_end = arg.data() + arg.size();
    const auto parsed = std::from_chars(arg.data(), arg_end, value);
    const bool number_ok = parsed.ec == std::errc{} && parsed.ptr == arg_end;

    if (verb == "SET" && name == "CALIBRATE" && number_ok)
        std::printf("CALIBRATE = %d\n", value);
    else
        std::printf("unbekannt: %.*s\n", static_cast<int>(name.size()), name.data());

    // data() ist nicht nullterminiert: Laenge immer mitgeben.
    std::printf("Protokoll: '%.*s'\n", static_cast<int>(line.size()), line.data());
}

auto main() -> int {
    // Der Empfangspuffer enthaelt 16 gueltige Zeichen, dahinter Reste.
    const char rx[] = "SET CALIBRATE 12#3a#";
    handle(std::string_view{rx, 16});
}
