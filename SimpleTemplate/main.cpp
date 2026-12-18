#include <iostream>
#include <tuple>
// static_assert (C++11) mit eigenen Typen
// ---------------------------------------
// static_assert nimmt jeden konstanten bool-Ausdruck, also auch
// Type Traits angewendet auf eigene Typen:
//
//   template <typename T>
//   void send(T& dev) {
//       static_assert(std::is_same_v<T, UartHandle>, "send() nur fuer UartHandle");
//   }
//
// Typische Pruefungen fuer eigene Typen (<type_traits>, _v-Formen ab C++17):
//   std::is_base_of_v<Device, T>                    T erbt von Device
//   std::is_nothrow_move_constructible_v<Buffer>    vector<Buffer> verschiebt
//                                                   beim Wachsen statt zu kopieren
//   !std::is_copy_constructible_v<FileHandle>       Handle bleibt move-only
//   std::is_trivially_copyable_v<Telegram>          memcpy / Senden ueber die
//                                                   Leitung ist erlaubt
//   sizeof(Telegram) == 8, alignof(Telegram) == 4   Layout von Hardware-Strukturen
//   std::is_standard_layout_v<Reg>                  passt zum C-Layout
//
// Eigene Eigenschaften als eigener Trait:
//
//   template <typename T> struct is_device : std::false_type {};
//   template <> struct is_device<UartHandle> : std::true_type {};
//   static_assert(is_device<UartHandle>::value, "");
//
// Ob ein Member existiert, laesst sich mit std::void_t (C++17) pruefen,
// das ist aber umstaendlich. Lesbar wird es erst mit concepts (C++20).
//
// Was man wissen muss:
// - Bis C++14 ist der Text als zweites Argument Pflicht, ab C++17 optional.
// - Der Typ muss an der Stelle des static_assert vollstaendig sein. Sonst
//   schlaegt sizeof fehl, und viele Traits fuehren zu undefined behavior.
// - Ein static_assert direkt hinter der Klassendefinition dokumentiert die
//   Invariante beim Typ selbst, z. B.
//     static_assert(std::is_nothrow_move_constructible_v<Buffer>);
//   Die Pruefung kostet nichts zur Laufzeit.




template<typename T1, typename T2>
auto add(T1 t1, T2 t2)-> decltype(t1 + t2) {
    static_assert (std::is_arithmetic<T1>::value, "Parameter 1 sollte eine Zahl sein"); // Prüfung zur Compilezeit
    static_assert (std::is_arithmetic<T2>::value, "Parameter 2 sollte eine Zahl sein");
    return t1 + t2;
}

// Variadic Template
template<typename T>
void f(T t)
{
    std::cout << t << std::endl;

}


template<typename T, typename... Tail>
void f(T head, Tail... tail)
{
    f(head);
    f(tail...);

}

template<typename T>
T sum(T t)
{
    static_assert (std::is_arithmetic<T>::value, "Parameter sollte eine Zahl sein"); // Prüfung zur Compilezeit
    return t;
}



template<typename T, typename... Tail>
auto sum(T head, Tail... tail)
{

    return sum(head) + sum(tail...);
}



int main() {

    std::tuple<int, int, double> myTup{ 10,20,30.0 };

    auto t1 = std::get<0>(myTup);
    std::cout << t1 << std::endl;
    auto t3 = std::get<2>(myTup) ;

    int x;
    int y;
    int z;

    std::tie(x, y, z) = myTup;

    //const auto[x, y, z] = myTup;

    std::cout << x << std::endl;

    auto e1 = add(5, 4);
    auto e2 = add(3.0, 4);

    f(1, 3.4, "Hallo", e1, 5);

    auto result =sum(1, 1.2, 16UL, 3.0);

    std::cout << result << std::endl;
    return 0;
}
