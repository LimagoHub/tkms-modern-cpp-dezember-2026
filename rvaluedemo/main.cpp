#include <iostream>
#include <string>
#include <memory>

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
