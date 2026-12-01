#include <iostream>
#include "OS12.h"


int main()
{
    OS12HANDEL h1 = nullptr;
    OS12HANDEL h2 = nullptr;
    try
    {
        h1 = OS12::Init();
        h2 = OS12::Init();

        std::cout << "OS12::Adder::Add(h1, 2, 3) = " << OS12::Adder::Add(h1, 2, 3) << "\n";
        std::cout << "OS12::Adder::Add(h2, 2, 3) = " << OS12::Adder::Add(h2, 2, 3) << "\n";
        std::cout << "OS12::Adder::Sub(h1, 2, 3) = " << OS12::Adder::Sub(h1, 2, 3) << "\n";
        std::cout << "OS12::Adder::Sub(h2, 2, 3) = " << OS12::Adder::Sub(h2, 2, 3) << "\n";
        std::cout << "OS12::Multiplier::Mul(h1, 2, 3) = " << OS12::Multiplier::Mul(h1, 2, 3) << "\n";
        std::cout << "OS12::Multiplier::Mul(h2, 2, 3) = " << OS12::Multiplier::Mul(h2, 2, 3) << "\n";
        std::cout << "OS12::Multiplier::Div(h1, 2, 3) = " << OS12::Multiplier::Div(h1, 2, 3) << "\n";
        std::cout << "OS12::Multiplier::Div(h2, 2, 3) = " << OS12::Multiplier::Div(h2, 2, 3) << "\n";

        OS12::Dispose(h1);
        h1 = nullptr;
        OS12::Dispose(h2);
        h2 = nullptr;
    }
    catch (int error)
    {
        if (h2) OS12::Dispose(h2);
        if (h1) OS12::Dispose(h1);
        std::cerr << "OS12: HRESULT = 0x" << std::hex << static_cast<unsigned int>(error) << '\n';
        return 1;
    }
    return 0;
}
