#include <iostream>
#include <windows.h>


using namespace std;


int main()
{
    setlocale(LC_CTYPE, "Russian");
    

    SYSTEM_INFO system_info;
    GetSystemInfo(&system_info);
    DWORD page_size = system_info.dwPageSize;


    SIZE_T reserved_memory = 256 * page_size;
    LPVOID block_address = VirtualAlloc(NULL, reserved_memory, MEM_RESERVE, PAGE_NOACCESS);
    if (block_address == NULL)
    {
        cerr << "Ошибка: " << GetLastError() << '\n';
        return 1;
    }
    
    
    cout << "PID: " << GetCurrentProcessId() << '\n';
    cout << "Размер 1 страницы: " << page_size << "байт.\n";
    cout << "Адрес зарезервированной памяти: " << block_address << '\n';
    cin.get();


    LPVOID second_part_block_address = static_cast<BYTE*>(block_address) + 128 * page_size;
    SIZE_T commit_size = 128 * page_size;
    LPVOID commited_address = VirtualAlloc(second_part_block_address, commit_size, MEM_COMMIT, PAGE_READWRITE);
    if (commited_address == NULL)
    {
        cerr << "Ошибка: " << GetLastError() << '\n';
        return 1;
    }
    cout << "Адрес физической памяти: " << commited_address << '\n';
    cin.get();


    int* array = static_cast<int*>(commited_address);
    SIZE_T count_of_elements = commit_size / sizeof(int);
    for (SIZE_T i = 0; i < count_of_elements; i++)
    {
        *(array + i) = static_cast<int>(i);
    }
    cout << "Выделенная физическая память заполнена числами от 0 до " << count_of_elements - 1 << '\n';
    cin.get();



    DWORD old_protect;
    if (!VirtualProtect(commited_address, commit_size, PAGE_READONLY, &old_protect))
    {
        cout << "Ошибка изменения атрибута безопасности:" << GetLastError() << '\n';
        return 1;
    }
    cout << "Атрибут безопасности успешно изменен на read only.\n";
    cin.get();


    
    if (!VirtualFree(commited_address, commit_size, MEM_DECOMMIT)) 
    {
        cerr << "Ошибка освобождения выделенной физической памяти: " << GetLastError() << '\n';
        return 1;
    }
    cout << "Физическая память успешно освобождена.\n";
    cin.get();


    if (!VirtualFree(block_address, 0, MEM_RELEASE))
    {
        cerr << "Ошибка освобождения виртуальной памяти: " << GetLastError() << '\n';
        return 1;
    }
    cout << "Вся виртуальная память освобождена.\n";
    cin.get();
    return 0;
}