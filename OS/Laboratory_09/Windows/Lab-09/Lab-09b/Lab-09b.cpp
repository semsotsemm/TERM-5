#include <iostream>
#include <windows.h>
#include <cstring>

using namespace std;


struct RowBounds
{
    DWORD start;
    DWORD end;
};


// Глобальные переменные для хранения дескриптора и буферов файла
HANDLE global_file_handle = INVALID_HANDLE_VALUE;
char* file_buffer = NULL;
char* temp_buffer = NULL;
DWORD buffer_capacity = 0;

RowBounds* row_bounds = NULL;
INT row_bounds_capacity = 0;


bool EnsureBufferCapacity(DWORD required_size)
{
    if (required_size <= buffer_capacity)
    {
        return true;
    }

    DWORD new_capacity = (buffer_capacity == 0) ? 4096 : buffer_capacity;
    while (new_capacity < required_size)
    {
        new_capacity *= 2;
    }

    char* new_file_buffer = new (nothrow) char[new_capacity];
    char* new_temp_buffer = new (nothrow) char[new_capacity];
    if (new_file_buffer == NULL || new_temp_buffer == NULL)
    {
        delete[] new_file_buffer;
        delete[] new_temp_buffer;
        cerr << "Ошибка выделения памяти под буферы.\n";
        return false;
    }

    if (file_buffer != NULL)
    {
        memcpy(new_file_buffer, file_buffer, buffer_capacity);
        delete[] file_buffer;
    }
    delete[] temp_buffer;

    file_buffer = new_file_buffer;
    temp_buffer = new_temp_buffer;
    buffer_capacity = new_capacity;
    return true;
}


bool EnsureRowBoundsCapacity(INT required_rows)
{
    if (required_rows <= row_bounds_capacity)
    {
        return true;
    }

    INT new_capacity = (row_bounds_capacity == 0) ? 128 : row_bounds_capacity * 2;
    while (new_capacity < required_rows)
    {
        new_capacity *= 2;
    }

    RowBounds* new_bounds = new (nothrow) RowBounds[new_capacity];
    if (new_bounds == NULL)
    {
        cerr << "Ошибка выделения памяти под массив границ строк.\n";
        return false;
    }

    if (row_bounds != NULL)
    {
        memcpy(new_bounds, row_bounds, static_cast<size_t>(row_bounds_capacity) * sizeof(RowBounds));
        delete[] row_bounds;
    }

    row_bounds = new_bounds;
    row_bounds_capacity = new_capacity;
    return true;
}


bool ReadFileToBuffer(HANDLE file_handle, DWORD& total_bytes_read)
{
    LARGE_INTEGER file_size;
    if (!GetFileSizeEx(file_handle, &file_size))
    {
        cerr << "Ошибка получения размера файла: " << GetLastError() << '\n';
        return false;
    }

    DWORD bytes_to_read = static_cast<DWORD>(file_size.QuadPart);
    if (!EnsureBufferCapacity(bytes_to_read + 1))
    {
        return false;
    }

    LARGE_INTEGER start_pos = {};
    if (!SetFilePointerEx(file_handle, start_pos, NULL, FILE_BEGIN))
    {
        cerr << "Ошибка установки указателя файла: " << GetLastError() << '\n';
        return false;
    }

    total_bytes_read = 0;
    if (bytes_to_read > 0)
    {
        if (!ReadFile(file_handle, file_buffer, bytes_to_read, &total_bytes_read, NULL))
        {
            cerr << "Ошибка чтения файла: " << GetLastError() << '\n';
            return false;
        }
    }

    file_buffer[total_bytes_read] = '\0';
    return true;
}


// Разбивает содержимое file_buffer на строки и возвращает их количество
INT ParseRows(DWORD data_size)
{
    INT row_count = 0;
    DWORD i = 0;

    while (i < data_size)
    {
        if (!EnsureRowBoundsCapacity(row_count + 1))
        {
            return -1;
        }

        DWORD start = i;
        while (i < data_size && file_buffer[i] != '\n')
        {
            i++;
        }

        DWORD end = i;
        if (end > start && file_buffer[end - 1] == '\r')
        {
            end--;
        }

        row_bounds[row_count].start = start;
        row_bounds[row_count].end = end;
        row_count++;

        if (i < data_size && file_buffer[i] == '\n')
        {
            i++;
        }
    }

    return row_count;
}


bool WriteBufferToFile(HANDLE file_handle, const char* data, DWORD data_size)
{
    LARGE_INTEGER start_pos = {};
    if (!SetFilePointerEx(file_handle, start_pos, NULL, FILE_BEGIN))
    {
        cerr << "Ошибка установки указателя файла: " << GetLastError() << '\n';
        return false;
    }

    DWORD bytes_written = 0;
    if (data_size > 0)
    {
        if (!WriteFile(file_handle, data, data_size, &bytes_written, NULL) || bytes_written != data_size)
        {
            cerr << "Ошибка записи в файл: " << GetLastError() << '\n';
            return false;
        }
    }

    // Обрезаем файл по новой длине на случай уменьшения размера
    if (!SetEndOfFile(file_handle))
    {
        cerr << "Ошибка установки конца файла: " << GetLastError() << '\n';
        return false;
    }

    return true;
}


BOOL OpenFile(LPSTR filePath)
{
    if (filePath == NULL || filePath[0] == '\0')
    {
        cerr << "Ошибка OpenFile: передан пустой путь к файлу.\n";
        return FALSE;
    }

    if (global_file_handle != INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка OpenFile: файл уже открыт. Сначала закройте текущий файл.\n";
        return FALSE;
    }


    HANDLE file_handle = CreateFileA(
        filePath,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка открытия файла: " << GetLastError() << '\n';
        return FALSE;
    }


    // Динамическое выделение глобальных буферов под размер файла
    LARGE_INTEGER file_size;
    DWORD initial_capacity = 4096;
    if (GetFileSizeEx(file_handle, &file_size))
    {
        DWORD size_needed = static_cast<DWORD>(file_size.QuadPart) + 1024;
        if (size_needed > initial_capacity)
        {
            initial_capacity = size_needed;
        }
    }

    if (!EnsureBufferCapacity(initial_capacity) || !EnsureRowBoundsCapacity(128))
    {
        CloseHandle(file_handle);
        return FALSE;
    }

    global_file_handle = file_handle;
    cout << "Файл успешно открыт.\n";
    return TRUE;
}


BOOL AddRow(HANDLE hFile, LPSTR row, INT pos)
{
    if (global_file_handle == INVALID_HANDLE_VALUE || hFile != global_file_handle)
    {
        cerr << "Ошибка AddRow: файл не открыт или передан неверный дескриптор.\n";
        return FALSE;
    }

    if (row == NULL)
    {
        cerr << "Ошибка AddRow: добавляемая строка указывает на NULL.\n";
        return FALSE;
    }


    DWORD data_size = 0;
    if (!ReadFileToBuffer(hFile, data_size))
    {
        return FALSE;
    }

    INT row_count = ParseRows(data_size);
    if (row_count < 0)
    {
        return FALSE;
    }


    // Определяем индекс вставки (0-based)
    INT insert_index = -1;
    if (pos == 0)
    {
        insert_index = 0;
    }
    else if (pos == -1)
    {
        insert_index = row_count;
    }
    else if (pos > 0 && pos <= row_count + 1)
    {
        insert_index = pos - 1;
    }
    else
    {
        cerr << "Ошибка AddRow: недопустимая позиция " << pos << " (текущее количество строк: " << row_count << ").\n";
        return FALSE;
    }


    DWORD new_row_len = static_cast<DWORD>(strlen(row));
    DWORD required_size = data_size + new_row_len + static_cast<DWORD>(row_count) * 2 + 16;
    if (!EnsureBufferCapacity(required_size))
    {
        return FALSE;
    }


    // Собираем новое содержимое файла в temp_buffer
    DWORD out_pos = 0;
    for (INT i = 0; i <= row_count; i++)
    {
        if (i == insert_index)
        {
            memcpy(temp_buffer + out_pos, row, new_row_len);
            out_pos += new_row_len;
            temp_buffer[out_pos++] = '\r';
            temp_buffer[out_pos++] = '\n';
        }

        if (i < row_count)
        {
            DWORD len = row_bounds[i].end - row_bounds[i].start;
            memcpy(temp_buffer + out_pos, file_buffer + row_bounds[i].start, len);
            out_pos += len;
            temp_buffer[out_pos++] = '\r';
            temp_buffer[out_pos++] = '\n';
        }
    }

    if (!WriteBufferToFile(hFile, temp_buffer, out_pos))
    {
        return FALSE;
    }

    cout << "Строка успешно добавлена.\n";
    return TRUE;
}


BOOL RemRow(HANDLE hFile, INT pos)
{
    if (global_file_handle == INVALID_HANDLE_VALUE || hFile != global_file_handle)
    {
        cerr << "Ошибка RemRow: файл не открыт или передан неверный дескриптор.\n";
        return FALSE;
    }


    DWORD data_size = 0;
    if (!ReadFileToBuffer(hFile, data_size))
    {
        return FALSE;
    }

    INT row_count = ParseRows(data_size);
    if (row_count <= 0)
    {
        cerr << "Ошибка RemRow: файл пуст, удалять нечего.\n";
        return FALSE;
    }


    // Определяем индекс удаляемой строки (0-based)
    INT remove_index = -1;
    if (pos == 0)
    {
        remove_index = 0;
    }
    else if (pos == -1)
    {
        remove_index = row_count - 1;
    }
    else if (pos > 0 && pos <= row_count)
    {
        remove_index = pos - 1;
    }
    else
    {
        cerr << "Ошибка RemRow: недопустимая позиция " << pos << " (текущее количество строк: " << row_count << ").\n";
        return FALSE;
    }


    DWORD out_pos = 0;
    for (INT i = 0; i < row_count; i++)
    {
        if (i == remove_index)
        {
            continue;
        }

        DWORD len = row_bounds[i].end - row_bounds[i].start;
        memcpy(temp_buffer + out_pos, file_buffer + row_bounds[i].start, len);
        out_pos += len;
        temp_buffer[out_pos++] = '\r';
        temp_buffer[out_pos++] = '\n';
    }

    if (!WriteBufferToFile(hFile, temp_buffer, out_pos))
    {
        return FALSE;
    }

    cout << "Строка успешно удалена.\n";
    return TRUE;
}


BOOL PrintRow(HANDLE hFile, INT pos)
{
    if (global_file_handle == INVALID_HANDLE_VALUE || hFile != global_file_handle)
    {
        cerr << "Ошибка PrintRow: файл не открыт или передан неверный дескриптор.\n";
        return FALSE;
    }


    DWORD data_size = 0;
    if (!ReadFileToBuffer(hFile, data_size))
    {
        return FALSE;
    }

    INT row_count = ParseRows(data_size);
    if (row_count <= 0)
    {
        cerr << "Ошибка PrintRow: файл пуст.\n";
        return FALSE;
    }


    INT target_index = -1;
    if (pos == 0)
    {
        target_index = 0;
    }
    else if (pos == -1)
    {
        target_index = row_count - 1;
    }
    else if (pos > 0 && pos <= row_count)
    {
        target_index = pos - 1;
    }
    else
    {
        cerr << "Ошибка PrintRow: недопустимая позиция " << pos << " (текущее количество строк: " << row_count << ").\n";
        return FALSE;
    }


    DWORD len = row_bounds[target_index].end - row_bounds[target_index].start;
    cout << "Строка " << (target_index + 1) << ": ";
    cout.write(file_buffer + row_bounds[target_index].start, len);
    cout << '\n';

    return TRUE;
}


BOOL PrintRows(HANDLE hFile)
{
    if (global_file_handle == INVALID_HANDLE_VALUE || hFile != global_file_handle)
    {
        cerr << "Ошибка PrintRows: файл не открыт или передан неверный дескриптор.\n";
        return FALSE;
    }


    DWORD data_size = 0;
    if (!ReadFileToBuffer(hFile, data_size))
    {
        return FALSE;
    }

    INT row_count = ParseRows(data_size);
    if (row_count < 0)
    {
        return FALSE;
    }

    if (row_count == 0)
    {
        cout << "Файл пуст.\n";
        return TRUE;
    }

    cout << "Содержимое файла:\n";
    for (INT i = 0; i < row_count; i++)
    {
        DWORD len = row_bounds[i].end - row_bounds[i].start;
        cout << (i + 1) << ". ";
        cout.write(file_buffer + row_bounds[i].start, len);
        cout << '\n';
    }

    return TRUE;
}


BOOL CloseFile(HANDLE hFile)
{
    if (global_file_handle == INVALID_HANDLE_VALUE || hFile != global_file_handle)
    {
        cerr << "Ошибка CloseFile: файл не открыт или передан неверный дескриптор.\n";
        return FALSE;
    }

    if (!CloseHandle(hFile))
    {
        cerr << "Ошибка закрытия дескриптора файла: " << GetLastError() << '\n';
        return FALSE;
    }

    global_file_handle = INVALID_HANDLE_VALUE;


    // Освобождение всех динамически выделенных глобальных буферов
    delete[] file_buffer;
    file_buffer = NULL;

    delete[] temp_buffer;
    temp_buffer = NULL;
    buffer_capacity = 0;

    delete[] row_bounds;
    row_bounds = NULL;
    row_bounds_capacity = 0;

    cout << "Файл успешно закрыт, ресурсы освобождены.\n";
    return TRUE;
}


bool ReadInt(const char* prompt, INT& value)
{
    cout << prompt;
    if (!(cin >> value))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cerr << "Ошибка ввода: ожидалось целое число.\n";
        return false;
    }

    cin.ignore(10000, '\n');
    return true;
}


int main()
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_CTYPE, "Russian");


    const DWORD input_buffer_size = 1024;
    char path_input[input_buffer_size];
    char row_input[input_buffer_size];

    INT choice = -1;

    while (choice != 0)
    {
        cout << "\nВыберите выполняемую операцию:\n";
        cout << "1.Открыть файл.\n";
        cout << "2.Вставить строку.\n";
        cout << "3.Удалить строку.\n";
        cout << "4.Вывести строку.\n";
        cout << "5.Вывести файл.\n";
        cout << "6.Закрыть файл.\n";
        cout << "0.Выход.\n";

        if (!ReadInt("> ", choice))
        {
            continue;
        }

        switch (choice)
        {
        case 1:
            cout << "Введите путь к файлу: ";
            cin.getline(path_input, input_buffer_size);
            if (cin.fail())
            {
                cin.clear();
                cin.ignore(10000, '\n');
                cerr << "Ошибка ввода пути к файлу.\n";
                break;
            }
            OpenFile(path_input);
            break;

        case 2:
        {
            INT pos = 0;
            if (!ReadInt("Введите позицию (0 - начало, -1 - конец, >0 - номер строки): ", pos))
            {
                break;
            }

            cout << "Введите строку: ";
            cin.getline(row_input, input_buffer_size);
            if (cin.fail())
            {
                cin.clear();
                cin.ignore(10000, '\n');
                cerr << "Ошибка ввода строки.\n";
                break;
            }

            AddRow(global_file_handle, row_input, pos);
            break;
        }

        case 3:
        {
            INT pos = 0;
            if (ReadInt("Введите позицию (0 - первая, -1 - последняя, >0 - номер строки): ", pos))
            {
                RemRow(global_file_handle, pos);
            }
            break;
        }

        case 4:
        {
            INT pos = 0;
            if (ReadInt("Введите позицию (0 - первая, -1 - последняя, >0 - номер строки): ", pos))
            {
                PrintRow(global_file_handle, pos);
            }
            break;
        }

        case 5:
            PrintRows(global_file_handle);
            break;

        case 6:
            CloseFile(global_file_handle);
            break;

        case 0:
            if (global_file_handle != INVALID_HANDLE_VALUE)
            {
                CloseFile(global_file_handle);
            }
            cout << "Выход из программы.\n";
            break;

        default:
            cerr << "Неверный пункт меню.\n";
            break;
        }
    }

    return 0;
}