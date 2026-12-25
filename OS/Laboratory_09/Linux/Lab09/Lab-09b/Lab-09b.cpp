#include <iostream>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

using namespace std;


struct RowBounds
{
    size_t start;
    size_t end;
};


// Глобальные переменные для хранения дескриптора и буферов файла
int global_file_fd = -1;
char* file_buffer = nullptr;
char* temp_buffer = nullptr;
size_t buffer_capacity = 0;

RowBounds* row_bounds = nullptr;
int row_bounds_capacity = 0;


bool EnsureBufferCapacity(size_t required_size)
{
    if (required_size <= buffer_capacity)
    {
        return true;
    }

    size_t new_capacity = (buffer_capacity == 0) ? 4096 : buffer_capacity;
    while (new_capacity < required_size)
    {
        new_capacity *= 2;
    }

    char* new_file_buffer = new (nothrow) char[new_capacity];
    char* new_temp_buffer = new (nothrow) char[new_capacity];
    if (new_file_buffer == nullptr || new_temp_buffer == nullptr)
    {
        delete[] new_file_buffer;
        delete[] new_temp_buffer;
        cerr << "Ошибка выделения памяти под буферы.\n";
        return false;
    }

    if (file_buffer != nullptr)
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


bool EnsureRowBoundsCapacity(int required_rows)
{
    if (required_rows <= row_bounds_capacity)
    {
        return true;
    }

    int new_capacity = (row_bounds_capacity == 0) ? 128 : row_bounds_capacity * 2;
    while (new_capacity < required_rows)
    {
        new_capacity *= 2;
    }

    RowBounds* new_bounds = new (nothrow) RowBounds[new_capacity];
    if (new_bounds == nullptr)
    {
        cerr << "Ошибка выделения памяти под массив границ строк.\n";
        return false;
    }

    if (row_bounds != nullptr)
    {
        memcpy(new_bounds, row_bounds, static_cast<size_t>(row_bounds_capacity) * sizeof(RowBounds));
        delete[] row_bounds;
    }

    row_bounds = new_bounds;
    row_bounds_capacity = new_capacity;
    return true;
}


bool ReadFileToBuffer(int file_fd, size_t& total_bytes_read)
{
    struct stat file_stat;
    if (fstat(file_fd, &file_stat) == -1)
    {
        cerr << "Ошибка получения размера файла: " << strerror(errno) << '\n';
        return false;
    }

    size_t bytes_to_read = static_cast<size_t>(file_stat.st_size);
    if (!EnsureBufferCapacity(bytes_to_read + 1))
    {
        return false;
    }

    if (lseek(file_fd, 0, SEEK_SET) == -1)
    {
        cerr << "Ошибка установки указателя файла: " << strerror(errno) << '\n';
        return false;
    }

    total_bytes_read = 0;
    while (total_bytes_read < bytes_to_read)
    {
        ssize_t chunk = read(file_fd, file_buffer + total_bytes_read, bytes_to_read - total_bytes_read);
        if (chunk == -1)
        {
            cerr << "Ошибка чтения файла: " << strerror(errno) << '\n';
            return false;
        }
        if (chunk == 0)
        {
            break;
        }
        total_bytes_read += static_cast<size_t>(chunk);
    }

    file_buffer[total_bytes_read] = '\0';
    return true;
}


// Разбивает содержимое file_buffer на строки и возвращает их количество
int ParseRows(size_t data_size)
{
    int row_count = 0;
    size_t i = 0;

    while (i < data_size)
    {
        if (!EnsureRowBoundsCapacity(row_count + 1))
        {
            return -1;
        }

        size_t start = i;
        while (i < data_size && file_buffer[i] != '\n')
        {
            i++;
        }

        size_t end = i;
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


bool WriteBufferToFile(int file_fd, const char* data, size_t data_size)
{
    if (lseek(file_fd, 0, SEEK_SET) == -1)
    {
        cerr << "Ошибка установки указателя файла: " << strerror(errno) << '\n';
        return false;
    }

    size_t total_written = 0;
    while (total_written < data_size)
    {
        ssize_t chunk = write(file_fd, data + total_written, data_size - total_written);
        if (chunk == -1)
        {
            cerr << "Ошибка записи в файл: " << strerror(errno) << '\n';
            return false;
        }
        total_written += static_cast<size_t>(chunk);
    }

    // Обрезаем файл до новой длины на случай удаления строк
    if (ftruncate(file_fd, static_cast<off_t>(data_size)) == -1)
    {
        cerr << "Ошибка обрезки файла: " << strerror(errno) << '\n';
        return false;
    }

    return true;
}


bool OpenFile(char* filePath)
{
    if (filePath == nullptr || filePath[0] == '\0')
    {
        cerr << "Ошибка OpenFile: передан пустой путь к файлу.\n";
        return false;
    }

    if (global_file_fd != -1)
    {
        cerr << "Ошибка OpenFile: файл уже открыт. Сначала закройте текущий файл.\n";
        return false;
    }


    int file_fd = open(filePath, O_RDWR);
    if (file_fd == -1)
    {
        cerr << "Ошибка открытия файла: " << strerror(errno) << '\n';
        return false;
    }


    struct stat file_stat;
    size_t initial_capacity = 4096;
    if (fstat(file_fd, &file_stat) == 0)
    {
        if (S_ISDIR(file_stat.st_mode))
        {
            cerr << "Ошибка OpenFile: указанный путь является каталогом.\n";
            close(file_fd);
            return false;
        }

        size_t size_needed = static_cast<size_t>(file_stat.st_size) + 1024;
        if (size_needed > initial_capacity)
        {
            initial_capacity = size_needed;
        }
    }

    // Динамическое выделение глобальных буферов для работы с файлом
    if (!EnsureBufferCapacity(initial_capacity) || !EnsureRowBoundsCapacity(128))
    {
        close(file_fd);
        return false;
    }

    global_file_fd = file_fd;
    cout << "Файл успешно открыт (fd = " << global_file_fd << ").\n";
    return true;
}


bool AddRow(int file_fd, char* row, int pos)
{
    if (global_file_fd == -1 || file_fd != global_file_fd)
    {
        cerr << "Ошибка AddRow: файл не открыт или передан неверный дескриптор.\n";
        return false;
    }

    if (row == nullptr)
    {
        cerr << "Ошибка AddRow: добавляемая строка указывает на nullptr.\n";
        return false;
    }


    size_t data_size = 0;
    if (!ReadFileToBuffer(file_fd, data_size))
    {
        return false;
    }

    int row_count = ParseRows(data_size);
    if (row_count < 0)
    {
        return false;
    }


    // Определяем индекс вставки (0-based)
    int insert_index = -1;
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
        return false;
    }


    size_t new_row_len = strlen(row);
    size_t required_size = data_size + new_row_len + static_cast<size_t>(row_count) + 16;
    if (!EnsureBufferCapacity(required_size))
    {
        return false;
    }


    // Собираем обновлённое содержимое файла в temp_buffer
    size_t out_pos = 0;
    for (int i = 0; i <= row_count; i++)
    {
        if (i == insert_index)
        {
            memcpy(temp_buffer + out_pos, row, new_row_len);
            out_pos += new_row_len;
            temp_buffer[out_pos++] = '\n';
        }

        if (i < row_count)
        {
            size_t len = row_bounds[i].end - row_bounds[i].start;
            memcpy(temp_buffer + out_pos, file_buffer + row_bounds[i].start, len);
            out_pos += len;
            temp_buffer[out_pos++] = '\n';
        }
    }

    if (!WriteBufferToFile(file_fd, temp_buffer, out_pos))
    {
        return false;
    }

    cout << "Строка успешно добавлена.\n";
    return true;
}


bool RemRow(int file_fd, int pos)
{
    if (global_file_fd == -1 || file_fd != global_file_fd)
    {
        cerr << "Ошибка RemRow: файл не открыт или передан неверный дескриптор.\n";
        return false;
    }


    size_t data_size = 0;
    if (!ReadFileToBuffer(file_fd, data_size))
    {
        return false;
    }

    int row_count = ParseRows(data_size);
    if (row_count <= 0)
    {
        cerr << "Ошибка RemRow: файл пуст, удалять нечего.\n";
        return false;
    }


    // Определяем индекс удаляемой строки (0-based)
    int remove_index = -1;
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
        return false;
    }


    size_t out_pos = 0;
    for (int i = 0; i < row_count; i++)
    {
        if (i == remove_index)
        {
            continue;
        }

        size_t len = row_bounds[i].end - row_bounds[i].start;
        memcpy(temp_buffer + out_pos, file_buffer + row_bounds[i].start, len);
        out_pos += len;
        temp_buffer[out_pos++] = '\n';
    }

    if (!WriteBufferToFile(file_fd, temp_buffer, out_pos))
    {
        return false;
    }

    cout << "Строка успешно удалена.\n";
    return true;
}


bool PrintRow(int file_fd, int pos)
{
    if (global_file_fd == -1 || file_fd != global_file_fd)
    {
        cerr << "Ошибка PrintRow: файл не открыт или передан неверный дескриптор.\n";
        return false;
    }


    size_t data_size = 0;
    if (!ReadFileToBuffer(file_fd, data_size))
    {
        return false;
    }

    int row_count = ParseRows(data_size);
    if (row_count <= 0)
    {
        cerr << "Ошибка PrintRow: файл пуст.\n";
        return false;
    }


    int target_index = -1;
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
        return false;
    }


    size_t len = row_bounds[target_index].end - row_bounds[target_index].start;
    cout << "Строка " << (target_index + 1) << ": ";
    cout.write(file_buffer + row_bounds[target_index].start, static_cast<streamsize>(len));
    cout << '\n';

    return true;
}


bool PrintRows(int file_fd)
{
    if (global_file_fd == -1 || file_fd != global_file_fd)
    {
        cerr << "Ошибка PrintRows: файл не открыт или передан неверный дескриптор.\n";
        return false;
    }


    size_t data_size = 0;
    if (!ReadFileToBuffer(file_fd, data_size))
    {
        return false;
    }

    int row_count = ParseRows(data_size);
    if (row_count < 0)
    {
        return false;
    }

    if (row_count == 0)
    {
        cout << "Файл пуст.\n";
        return true;
    }

    cout << "Содержимое файла:\n";
    for (int i = 0; i < row_count; i++)
    {
        size_t len = row_bounds[i].end - row_bounds[i].start;
        cout << (i + 1) << ". ";
        cout.write(file_buffer + row_bounds[i].start, static_cast<streamsize>(len));
        cout << '\n';
    }

    return true;
}


bool CloseFile(int file_fd)
{
    if (global_file_fd == -1 || file_fd != global_file_fd)
    {
        cerr << "Ошибка CloseFile: файл не открыт или передан неверный дескриптор.\n";
        return false;
    }

    if (close(file_fd) == -1)
    {
        cerr << "Ошибка закрытия дескриптора файла: " << strerror(errno) << '\n';
        return false;
    }

    global_file_fd = -1;


    // Освобождение всех динамически выделенных глобальных буферов
    delete[] file_buffer;
    file_buffer = nullptr;

    delete[] temp_buffer;
    temp_buffer = nullptr;
    buffer_capacity = 0;

    delete[] row_bounds;
    row_bounds = nullptr;
    row_bounds_capacity = 0;

    cout << "Файл успешно закрыт, ресурсы освобождены.\n";
    return true;
}


bool ReadInt(const char* prompt, int& value)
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
    setlocale(LC_CTYPE, "");

    cout << "PID процесса: " << getpid() << '\n';


    const size_t input_buffer_size = 1024;
    char path_input[input_buffer_size];
    char row_input[input_buffer_size];

    int choice = -1;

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
            int pos = 0;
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

            AddRow(global_file_fd, row_input, pos);
            break;
        }

        case 3:
        {
            int pos = 0;
            if (ReadInt("Введите позицию (0 - первая, -1 - последняя, >0 - номер строки): ", pos))
            {
                RemRow(global_file_fd, pos);
            }
            break;
        }

        case 4:
        {
            int pos = 0;
            if (ReadInt("Введите позицию (0 - первая, -1 - последняя, >0 - номер строки): ", pos))
            {
                PrintRow(global_file_fd, pos);
            }
            break;
        }

        case 5:
            PrintRows(global_file_fd);
            break;

        case 6:
            CloseFile(global_file_fd);
            break;

        case 0:
            if (global_file_fd != -1)
            {
                CloseFile(global_file_fd);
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