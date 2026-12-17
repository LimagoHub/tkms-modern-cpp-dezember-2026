#include <iostream>
#include <string>
#include <memory>

auto au = 1UL;

struct event {
    const size_t id;
    const int timestamp;

    const std::string payload;
};



class Schwein {
    std::string name;
    int gewicht;

    void set_gewicht(int gewicht) {
        this->gewicht = gewicht;
    }
public:
    explicit Schwein(const std::string &name)
        : name{name}, gewicht{10} {
    }

    [[nodiscard]] std::string get_name() const {
        return name;
    }

    void set_name(const std::string &name) {
        this->name = name;
    }

    [[nodiscard]] int get_gewicht() const {
        return gewicht;
    }

    void fuettern() {
        set_gewicht(get_gewicht() + 1);
    }

};


class Stack {

    public:
        Stack(size_t size):size{size}, data{new int[size]} {

        }


        Stack(const Stack &other)= delete;
        Stack(Stack &&other) {

        }
        ~Stack() {
            delete[] data;
        }

private:
        int * data;
        size_t size;
};

namespace hw { namespace literals {

    struct DataSize { std::uint64_t bits; };

    constexpr auto operator"" _bit (unsigned long long v) -> DataSize { return DataSize{v}; }
    constexpr auto operator"" _Mbit(unsigned long long v) -> DataSize { return DataSize{v * 1000000}; }
    constexpr auto operator"" _B   (unsigned long long v) -> DataSize { return DataSize{v * 8}; }
    constexpr auto operator"" _KiB (unsigned long long v) -> DataSize { return DataSize{v * 8 * 1024}; }

    constexpr auto bytes(DataSize s) -> std::uint64_t { return s.bits / 8; }

}}  // namespace hw::literals

using namespace hw::literals;

auto x = 1_Mbit;

class Foo {
public:
    Foo() {
        std::cout << "Foo created" << std::endl;
    }
    ~Foo() {
        std::cout << "Foo destroyed" << std::endl;
    }

    auto bar()-> void
    {
        std::cout << "Bar called" << std::endl;
    }
};



std::shared_ptr<Foo> forth;
auto main()-> int{



    auto fritz = std::make_unique<Foo>();

    std::shared_ptr<Foo> ptr = std::move(fritz);
    std::cout << ptr.use_count() << std::endl;

    auto  other = ptr;
    std::cout << ptr.use_count() << std::endl;

    {
        auto third = ptr;
        std::cout << ptr.use_count() << std::endl;
    }

    std::cout << ptr.use_count() << std::endl;

    forth = ptr;
    std::cout << ptr.use_count() << std::endl;

    std::cout << "Ende" << std::endl;
    return 0;
}
