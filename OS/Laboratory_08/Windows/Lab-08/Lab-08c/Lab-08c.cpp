#include <iostream>
#include <windows.h>
#include <iomanip>

using namespace std;

void HeapInfo(HANDLE heap)
{
    if (heap == NULL)
    {
        cout << "Куча не существует или уже уничтожена.\n";
        return;
    }

    if (!HeapLock(heap))
    {
        cerr << "Ошибка блокировки кучи: " << GetLastError() << '\n';
        return;
    }

    PROCESS_HEAP_ENTRY entry;
    ZeroMemory(&entry, sizeof(entry));

    SIZE_T totalCommitted = 0;
    SIZE_T totalAllocated = 0;

    cout << "================================================================================\n";
    cout << left << setw(18) << "Адрес начала" << setw(15) << "Размер (Б)" << setw(15) << "Заголовок (Б)" << "Тип области\n";
    cout << "--------------------------------------------------------------------------------\n";

    while (HeapWalk(heap, &entry))
    {
        cout << left << setw(18) << entry.lpData << setw(15) << entry.cbData << setw(15) << static_cast<DWORD>(entry.cbOverhead);

        if (entry.wFlags & PROCESS_HEAP_REGION)
        {
            cout << "Регион кучи (Committed: " << entry.Region.dwCommittedSize << " Б, Uncommitted: " << entry.Region.dwUnCommittedSize << " Б)";
            totalCommitted += entry.Region.dwCommittedSize;
        }
        else if (entry.wFlags & PROCESS_HEAP_UNCOMMITTED_RANGE)
        {
            cout << "Неподтверждённая область (Uncommitted)";
        }
        else if (entry.wFlags & PROCESS_HEAP_ENTRY_BUSY)
        {
            cout << "Занятый блок (Busy)";
            totalAllocated += entry.cbData;
        }
        else
        {
            cout << "Свободный блок (Free)";
        }

        cout << '\n';
    }

    DWORD err = GetLastError();
    if (err != ERROR_NO_MORE_ITEMS)
    {
        cerr << "Ошибка обхода кучи (HeapWalk): " << err << '\n';
    }

    HeapUnlock(heap);

    cout << "--------------------------------------------------------------------------------\n";
    cout << "Общий размер подтверждённой памяти кучи (Committed): " << totalCommitted << " Б (" << totalCommitted / 1024 << " КиБ)\n";
    cout << "Суммарный размер занятых блоков (Busy): " << totalAllocated << " Б (" << totalAllocated / 1024 << " КиБ)\n";
    cout << "================================================================================\n";
}

int main()
{
    setlocale(LC_CTYPE, "Russian");

    const int block_count = 10;

    int kilobyte = 1024;
    SIZE_T initial_size = kilobyte * kilobyte;
    SIZE_T max_size = 8 * kilobyte * kilobyte;
    SIZE_T block_size = 512 * kilobyte;


    HANDLE heap = HeapCreate(0, initial_size, max_size);
    if (heap == NULL)
    {
        cerr << "Ошибка создания кучи: " << GetLastError() << '\n';
        return 1;
    }
    cout << "Куча успешно создана.\n";
    HeapInfo(heap);
    system("pause & cls");


    int* blocks[block_count] = { nullptr };
    for (int i = 0; i < block_count; ++i)
    {
        blocks[i] = static_cast<int*>(HeapAlloc(heap, 0, block_size));
        if (blocks[i] == NULL)
        {
            cerr << "Ошибка на итерации " << i + 1 << ": " << GetLastError() << '\n';
            HeapDestroy(heap);
            return 1;
        }

        cout << "Итерация " << i + 1 << " из " << block_count << "): выделен блок 512 КиБ.\n";
        HeapInfo(heap);
        system("pause & cls");
    }


    SIZE_T elementsCount = block_size / sizeof(int);
    for (int i = 0; i < block_count; ++i)
    {
        for (SIZE_T j = 0; j < elementsCount; ++j)
        {
            blocks[i][j] = static_cast<int>(j);
        }
    }
    cout << "Блоки заполнены массивами целых чисел.\n";
    system("pause & cls");

    
    for (int i = 0; i < block_count; ++i)
    {
        if (!HeapFree(heap, 0, blocks[i]))
        {
            cerr << "Ошибка HeapFree на итерации " << i + 1 << ": " << GetLastError() << '\n';
            HeapDestroy(heap);
            return 1;
        }
        blocks[i] = nullptr;
    }

    cout << "Память освобождена.\n";
    HeapInfo(heap);
    system("pause & cls");

    
    if (!HeapDestroy(heap))
    {
        cerr << "Ошибка HeapDestroy: " << GetLastError() << '\n';
        return 1;
    }
    heap = NULL;

    cout << "Куча уничтожена.\n";
    HeapInfo(heap);
    system("pause");

    return 0;
}