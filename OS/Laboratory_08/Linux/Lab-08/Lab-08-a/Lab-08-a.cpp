#include <iostream>
#include <string>
#include <cstdint>
#include <unistd.h>

using namespace std;

int number1 = 4;
bool bool2;

static int number3 = 16;
static string string4;

int GetFactorial(int number)
{
    int factorial = 1;
    if (number < 0 || number > 10000)
    {
        return -1;
    }
    for (int i = 2; i <= number; i++)
    {
        factorial *= i;
    }
    return factorial;
}

int main(int argc, char* argv[])
{
    cout << "PID: " << getpid() << '\n';

    short number5 = 64;
    int number6;
    static int number7 = 256;
    static char char8;

    cout << "Адрес глобальной инициализированной переменной:\t\t\t" << &number1 << '\n';
    cout << "Адрес глобальной неинициализированной переменной:\t\t" << &bool2 << '\n';
    cout << "Адрес глобальной статической инициализированной переменной:\t" << &number3 << '\n';
    cout << "Адрес глобальной статической неинициализированной переменной:\t" << &string4 << '\n';
    cout << "Адрес локальной инициализированной переменной:\t\t\t" << &number5 << '\n';
    cout << "Адрес локальной неинициализированной переменной:\t\t" << &number6 << '\n';
    cout << "Адрес локальной статической инициализированной переменной:\t" << &number7 << '\n';
    cout << "Адрес локальной статической неинициализированной переменной:\t" << static_cast<const void*>(&char8) << "\n\n";

    cout << "Адрес функции факториала:\t0x" << hex << reinterpret_cast<uintptr_t>(&GetFactorial) << '\n';
    cout << "Адрес функции main:\t\t0x" << hex << reinterpret_cast<uintptr_t>(&main) << '\n';
    cout << "Адрес argc:\t\t\t" << &argc << '\n';
    cout << "Адрес argv:\t\t\t" << &argv << '\n';

    cin.get();
    return 0;
}