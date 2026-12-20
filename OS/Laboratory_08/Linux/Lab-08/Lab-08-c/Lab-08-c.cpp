#include <iostream>
#include <cstdlib>
#include <cstdint>
#include <unistd.h>
#include <malloc.h>

using namespace std;

int main()
{
    const int block_count = 10;
    const size_t block_size = 512 * 1024; 
    const size_t elements_count = block_size / sizeof(int32_t); 

    cout << "PID: " << getpid() << '\n';
    cout << "Запустите в другом терминале: watch pmap -X " << getpid() << '\n';
    cout << "Нажмите Enter для начала...\n";
    cin.get();

    int32_t* blocks[block_count] = { nullptr };
    for (int i = 0; i < block_count; ++i)
    {
        blocks[i] = static_cast<int32_t*>(malloc(block_size));
        if (blocks[i] == nullptr)
        {
            cerr << "Ошибка malloc на итерации " << i + 1 << '\n';
            for (int j = 0; j < i; ++j)
            {
                free(blocks[j]);
            }
            return 1;
        }
        cout << "Блок " << i + 1 << " выделен по адресу: " << blocks[i] << '\n';
    }
    cout << "[Этап 1] Выделено 10 блоков по 512 КиБ (всего 5120 КиБ).\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    for (int i = 0; i < block_count; ++i)
    {
        for (size_t j = 0; j < elements_count; ++j)
        {
            blocks[i][j] = static_cast<int32_t>(j);
        }
    }
    cout << "[Этап 2] Все 10 блоков заполнены числами от 0 до " << elements_count - 1 << ".\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    for (int i = 0; i < block_count; ++i)
    {
        free(blocks[i]);
        blocks[i] = nullptr;
    }
    cout << "[Этап 3] Память всех 10 блоков освобождена (free).\n";
    cout << "Нажмите Enter для продолжения...\n";
    cin.get();

    malloc_trim(0);
    cout << "[Этап 4] Вызван malloc_trim(0). В Linux куча процесса уничтожается ОС при завершении программы.\n";
    cout << "Нажмите Enter для выхода...\n";
    cin.get();

    return 0;
}