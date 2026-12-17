#include <iostream>
#include <Windows.h>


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
    setlocale(LC_CTYPE, "Russian");

	cout << "PID:" <<GetCurrentProcessId() << '\n';

	short number5 = 64;
	int number6;
	static int number7 = 256;
	static char char8;


	int* int_ptr;
	bool* bool_ptr;
	string* string_ptr;
	short* short_ptr;


	int_ptr = &number1;
	cout << "Адрес глобальной инициализированной переменной:\t\t\t" << int_ptr << '\n';
	bool_ptr = &bool2;
	cout << "Адрес глобальной неинициализированной переменной:\t\t" << bool_ptr << '\n';
	int_ptr = &number3;
	cout << "Адрес глобальной статической инициализированной переменной:\t" << int_ptr << '\n';
	string_ptr = &string4;
	cout << "Адрес глобальной статической неинициализированной переменной:\t" << string_ptr << '\n';
	short_ptr = &number5;
	cout << "Адрес локальной инициализированной переменной:\t\t\t" << short_ptr << '\n';
	int_ptr = &number6;
	cout << "Адрес локальной неинициализированной переменной:\t\t" << int_ptr << '\n';
	int_ptr = &number7;
	cout << "Адрес локальной статической инициализированной переменной:\t" << int_ptr << '\n';
	cout << "Адрес локальной статической неинициализированной переменной:\t" << static_cast<const void*>(&char8) << "\n\n\n";


	cout << "Адрес функции факториала:\t" << hex << reinterpret_cast<uintptr_t>(&GetFactorial) << '\n';
	cout << "Адрес функции main:\t\t" << hex << reinterpret_cast<uintptr_t>(&main) << '\n';
	cout << "Адрес argc:\t\t\t" << &argc << '\n';
	cout << "Адрес argv:\t\t\t" << &argv << '\n';

	cin.get();
}