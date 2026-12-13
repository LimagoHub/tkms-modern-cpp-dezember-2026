// before: C++98-Stil ohne Heap. Ein Kommando-Parser als Klasse mit
// Festpuffern: Zeile kopieren, damit eine Null dahinter steht, mit strtok
// zerlegen, Woerter in Member-Puffer kopieren. std::string waere hier Heap.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

class Command {
public:
    explicit Command(const char* rx, std::size_t len) : value_(0) {
        std::memcpy(line_, rx, len);
        line_[len] = '\0';

        char* verb = std::strtok(line_, " ");
        char* name = std::strtok(NULL, " ");
        char* arg = std::strtok(NULL, " ");

        std::strncpy(verb_, verb, sizeof verb_ - 1);
        verb_[sizeof verb_ - 1] = '\0';
        std::strncpy(key_, name, sizeof key_ - 1);   // "laenger wird kein Parametername"
        key_[sizeof key_ - 1] = '\0';
        value_ = std::atoi(arg);
    }
    bool is(const char* verb, const char* key) const {
        return std::strcmp(verb_, verb) == 0 && std::strcmp(key_, key) == 0;
    }
    const char* key() const { return key_; }
    int value() const { return value_; }
    const char* raw() const { return line_; }   // fuer das Protokoll

private:
    char line_[32];
    char verb_[8];
    char key_[8];
    int value_;
};

int main() {
    // Der Empfangspuffer enthaelt 16 gueltige Zeichen, dahinter Reste.
    const char rx[] = "SET CALIBRATE 12#3a#";
    const Command cmd(rx, 16);

    if (cmd.is("SET", "CALIBRATE"))
        std::printf("CALIBRATE = %d\n", cmd.value());
    else
        std::printf("unbekannt: %s (erwartet CALIBRATE = 12)\n", cmd.key());
    std::printf("Protokoll: '%s' (erwartet 'SET CALIBRATE 12')\n", cmd.raw());
}
