#include <iostream>
#include <cstdint>
#include <cerrno>
#include <cstring>
#include <unistd.h>
#include <sys/mman.h>

using namespace std;

int main()
{
    long ps = sysconf(_SC_PAGESIZE);
    if (ps <= 0)
    {
        cerr << "Ошибка получения размера страницы: " << strerror(errno) << '\n';
        return 1;
    }

    size_t page_size = static_cast<size_t>(ps);
    size_t half_size = 128 * page_size;
    size_t reserved_memory = 256 * page_size;

    void* block_address = mmap(nullptr, reserved_memory, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (block_address == MAP_FAILED)
    {
        cerr << "Ошибка mmap: " << strerror(errno) << '\n';
        return 1;
    }

    cout << "PID: " << getpid() << '\n';
    cout << "Размер 1 страницы: " << page_size << " байт.\n";
    cout << "[Этап 1] Зарезервировано 256 страниц по адресу: " << block_address << '\n';
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    void* second_part_address = static_cast<char*>(block_address) + half_size;
    if (mprotect(second_part_address, half_size, PROT_READ | PROT_WRITE) == -1)
    {
        cerr << "Ошибка mprotect (RW): " << strerror(errno) << '\n';
        munmap(block_address, reserved_memory);
        return 1;
    }
    cout << "[Этап 2] Для второй половины (128 страниц) по адресу " << second_part_address
        << " установлены права PROT_READ | PROT_WRITE.\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    int* array = static_cast<int*>(second_part_address);
    size_t count_of_elements = half_size / sizeof(int);
    for (size_t i = 0; i < count_of_elements; i++)
    {
        array[i] = static_cast<int>(i);
    }
    cout << "[Этап 3] Память заполнена числами от 0 до " << count_of_elements - 1 << ".\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    if (mprotect(second_part_address, half_size, PROT_READ) == -1)
    {
        cerr << "Ошибка mprotect (R): " << strerror(errno) << '\n';
        munmap(block_address, reserved_memory);
        return 1;
    }
    cout << "[Этап 4] Права доступа второй половины изменены на PROT_READ (только чтение).\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    if (munmap(second_part_address, half_size) == -1)
    {
        cerr << "Ошибка munmap (вторая половина): " << strerror(errno) << '\n';
        return 1;
    }
    cout << "[Этап 5] Освобождены 128 страниц с массивом.\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    if (munmap(block_address, half_size) == -1)
    {
        cerr << "Ошибка munmap (оставшаяся половина): " << strerror(errno) << '\n';
        return 1;
    }
    cout << "[Этап 6] Освобождены оставшиеся 128 страниц виртуальной памяти.\n";
    cout << "Нажмите Enter для выхода...\n";
    cin.get();

    return 0;
}