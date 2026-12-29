#include <iostream>
#include <windows.h>
#include <cstring>

using namespace std;


struct RowBounds
{
    DWORD start;
    DWORD end;
};


HANDLE global_file_handle = INVALID_HANDLE_VALUE;
char* file_buffer = NULL;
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
    if (new_file_buffer == NULL)
    {
        cerr << "Ошибка выделения памяти под буфер чтения.\n";
        return false;
    }

    if (file_buffer != NULL)
    {
        memcpy(new_file_buffer, file_buffer, buffer_capacity);
        delete[] file_buffer;
    }

    file_buffer = new_file_buffer;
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


bool ReadFileToBuffer(DWORD& total_bytes_read)
{
    LARGE_INTEGER file_size;
    if (!GetFileSizeEx(global_file_handle, &file_size))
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
    if (!SetFilePointerEx(global_file_handle, start_pos, NULL, FILE_BEGIN))
    {
        cerr << "Ошибка установки указателя файла: " << GetLastError() << '\n';
        return false;
    }

    total_bytes_read = 0;
    if (bytes_to_read > 0)
    {
        if (!ReadFile(global_file_handle, file_buffer, bytes_to_read, &total_bytes_read, NULL))
        {
            cerr << "Ошибка чтения файла: " << GetLastError() << '\n';
            return false;
        }
    }

    file_buffer[total_bytes_read] = '\0';
    return true;
}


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


bool WriteBytes(const char* data, DWORD data_size)
{
    if (data_size == 0)
    {
        return true;
    }

    DWORD bytes_written = 0;
    if (!WriteFile(global_file_handle, data, data_size, &bytes_written, NULL) || bytes_written != data_size)
    {
        cerr << "Ошибка записи в файл: " << GetLastError() << '\n';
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


BOOL AddRow(LPSTR row, INT pos)
{
    if (global_file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка AddRow: файл не открыт.\n";
        return FALSE;
    }

    if (row == NULL)
    {
        cerr << "Ошибка AddRow: добавляемая строка указывает на NULL.\n";
        return FALSE;
    }

    DWORD data_size = 0;
    if (!ReadFileToBuffer(data_size))
    {
        return FALSE;
    }

    INT row_count = ParseRows(data_size);
    if (row_count < 0)
    {
        return FALSE;
    }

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

    DWORD insert_offset = (insert_index < row_count) ? row_bounds[insert_index].start : data_size;

    LARGE_INTEGER seek_pos = {};
    seek_pos.QuadPart = static_cast<LONGLONG>(insert_offset);
    if (!SetFilePointerEx(global_file_handle, seek_pos, NULL, FILE_BEGIN))
    {
        cerr << "Ошибка установки указателя файла: " << GetLastError() << '\n';
        return FALSE;
    }

    const char* newline = "\r\n";
    if (insert_index == row_count && data_size > 0 && file_buffer[data_size - 1] != '\n')
    {
        if (!WriteBytes(newline, 2))
        {
            return FALSE;
        }
    }

    DWORD new_row_len = static_cast<DWORD>(strlen(row));
    if (!WriteBytes(row, new_row_len) ||
        !WriteBytes(newline, 2) ||
        !WriteBytes(file_buffer + insert_offset, data_size - insert_offset))
    {
        return FALSE;
    }

    if (!SetEndOfFile(global_file_handle))
    {
        cerr << "Ошибка установки конца файла: " << GetLastError() << '\n';
        return FALSE;
    }

    cout << "Строка успешно добавлена.\n";
    return TRUE;
}


BOOL RemRow(INT pos)
{
    if (global_file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка RemRow: файл не открыт.\n";
        return FALSE;
    }

    DWORD data_size = 0;
    if (!ReadFileToBuffer(data_size))
    {
        return FALSE;
    }

    INT row_count = ParseRows(data_size);
    if (row_count <= 0)
    {
        cerr << "Ошибка RemRow: файл пуст, удалять нечего.\n";
        return FALSE;
    }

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

    DWORD remove_start = row_bounds[remove_index].start;
    DWORD tail_start = (remove_index + 1 < row_count) ? row_bounds[remove_index + 1].start : data_size;

    LARGE_INTEGER seek_pos = {};
    seek_pos.QuadPart = static_cast<LONGLONG>(remove_start);
    if (!SetFilePointerEx(global_file_handle, seek_pos, NULL, FILE_BEGIN))
    {
        cerr << "Ошибка установки указателя файла: " << GetLastError() << '\n';
        return FALSE;
    }

    if (!WriteBytes(file_buffer + tail_start, data_size - tail_start))
    {
        return FALSE;
    }

    if (!SetEndOfFile(global_file_handle))
    {
        cerr << "Ошибка установки конца файла: " << GetLastError() << '\n';
        return FALSE;
    }

    cout << "Строка успешно удалена.\n";
    return TRUE;
}


BOOL PrintRow(INT pos)
{
    if (global_file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка PrintRow: файл не открыт.\n";
        return FALSE;
    }

    DWORD data_size = 0;
    if (!ReadFileToBuffer(data_size))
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


BOOL PrintRows()
{
    if (global_file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка PrintRows: файл не открыт.\n";
        return FALSE;
    }

    DWORD data_size = 0;
    if (!ReadFileToBuffer(data_size))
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


BOOL CloseFile()
{
    if (global_file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка CloseFile: файл не открыт.\n";
        return FALSE;
    }

    if (!CloseHandle(global_file_handle))
    {
        cerr << "Ошибка закрытия дескриптора файла: " << GetLastError() << '\n';
        return FALSE;
    }

    global_file_handle = INVALID_HANDLE_VALUE;

    delete[] file_buffer;
    file_buffer = NULL;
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

            AddRow(row_input, pos);
            break;
        }

        case 3:
        {
            INT pos = 0;
            if (ReadInt("Введите позицию (0 - первая, -1 - последняя, >0 - номер строки): ", pos))
            {
                RemRow(pos);
            }
            break;
        }

        case 4:
        {
            INT pos = 0;
            if (ReadInt("Введите позицию (0 - первая, -1 - последняя, >0 - номер строки): ", pos))
            {
                PrintRow(pos);
            }
            break;
        }

        case 5:
            PrintRows();
            break;

        case 6:
            CloseFile();
            break;

        case 0:
            if (global_file_handle != INVALID_HANDLE_VALUE)
            {
                CloseFile();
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