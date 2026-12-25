#include <iostream>
#include <windows.h>
#include <iomanip>
#include <cstring>

using namespace std;


void PrintFileTime(const char* label, const FILETIME& utc_time)
{
    FILETIME local_time;
    SYSTEMTIME system_time;

    if (FileTimeToLocalFileTime(&utc_time, &local_time) && FileTimeToSystemTime(&local_time, &system_time))
    {
        cout << label << setfill('0') << setw(2) << system_time.wDay << "." << setw(2) << system_time.wMonth << "." << setw(4) << system_time.wYear << " " << setw(2) << system_time.wHour << ":" << setw(2) << system_time.wMinute << ":" << setw(2) << system_time.wSecond << setfill(' ') << '\n';
    }
    else
    {
        cerr << "Ошибка преобразования времени: " << GetLastError() << '\n';
    }
}


const char* GetShortFileName(LPCSTR file_path)
{
    const char* last_backslash = strrchr(file_path, '\\');
    const char* last_slash = strrchr(file_path, '/');
    const char* separator = (last_backslash > last_slash) ? last_backslash : last_slash;

    return (separator != NULL) ? (separator + 1) : file_path;
}


bool IsTextFile(HANDLE file_handle)
{
    // Сбрасываем указатель в начало файла перед проверкой
    LARGE_INTEGER start_pos = {};
    if (!SetFilePointerEx(file_handle, start_pos, NULL, FILE_BEGIN))
    {
        return false;
    }

    const DWORD buffer_size = 4096;
    unsigned char buffer[buffer_size];
    DWORD bytes_read = 0;

    while (ReadFile(file_handle, buffer, buffer_size, &bytes_read, NULL) && bytes_read > 0)
    {
        for (DWORD i = 0; i < bytes_read; i++)
        {
            unsigned char byte = buffer[i];

            // Нулевой байт или управляющие символы у бинарника
            if (byte == 0x00)
            {
                return false;
            }
            if (byte < 0x20 && byte != '\t' && byte != '\n' && byte != '\r' && byte != '\v' && byte != '\f')
            {
                return false;
            }
        }
    }

    // Возвращаем указатель в начало для последующего чтения
    return SetFilePointerEx(file_handle, start_pos, NULL, FILE_BEGIN) != FALSE;
}


void PrintInfo(LPSTR FileName)
{
    if (FileName == NULL || FileName[0] == '\0')
    {
        cerr << "Ошибка PrintInfo: не указано имя файла.\n";
        return;
    }

    DWORD file_attributes = GetFileAttributesA(FileName);
    if (file_attributes == INVALID_FILE_ATTRIBUTES)
    {
        cerr << "Ошибка доступа к файлу: " << GetLastError() << '\n';
        return;
    }
    if (file_attributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        cerr << "Ошибка PrintInfo: указанный путь является каталогом.\n";
        return;
    }


    // Открытие файла для чтения метаданных
    HANDLE file_handle = CreateFileA(
        FileName,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка открытия файла: " << GetLastError() << '\n';
        return;
    }


    cout << "Имя файла: " << GetShortFileName(FileName) << '\n';


    LARGE_INTEGER file_size;
    if (GetFileSizeEx(file_handle, &file_size))
    {
        double size_in_bytes = static_cast<double>(file_size.QuadPart);
        cout << fixed << setprecision(2);
        cout << "Размер файла:\n";
        cout << "  " << file_size.QuadPart << " Б\n";
        cout << "  " << size_in_bytes / 1024.0 << " КиБ\n";
        cout << "  " << size_in_bytes / (1024.0 * 1024.0) << " МиБ\n";
        cout << "  " << size_in_bytes / 1000.0 << " КБ\n";
        cout << "  " << size_in_bytes / (1000.0 * 1000.0) << " МБ\n";
    }
    else
    {
        cerr << "Ошибка получения размера файла: " << GetLastError() << '\n';
    }


    DWORD file_type = GetFileType(file_handle);
    cout << "Тип файла: ";
    switch (file_type)
    {
    case FILE_TYPE_DISK:
        cout << "Дисковый файл (FILE_TYPE_DISK)\n";
        break;
    case FILE_TYPE_CHAR:
        cout << "Символьное устройство (FILE_TYPE_CHAR)\n";
        break;
    case FILE_TYPE_PIPE:
        cout << "Канал или сокет (FILE_TYPE_PIPE)\n";
        break;
    case FILE_TYPE_REMOTE:
        cout << "Удалённый файл (FILE_TYPE_REMOTE)\n";
        break;
    default:
        cout << "Неизвестный тип (FILE_TYPE_UNKNOWN)\n";
        break;
    }


    FILETIME creation_time, last_access_time, last_write_time;
    if (GetFileTime(file_handle, &creation_time, &last_access_time, &last_write_time))
    {
        PrintFileTime("Время создания: ", creation_time);
        PrintFileTime("Время последнего доступа: ", last_access_time);
        PrintFileTime("Время последнего изменения: ", last_write_time);
    }
    else
    {
        cerr << "Ошибка получения времени файла: " << GetLastError() << '\n';
    }


    // Проверка, является ли файл исполняемым бинарным
    DWORD binary_type = 0;
    if (GetBinaryTypeA(FileName, &binary_type))
    {
        cout << "Бинарный файл: Да (";
        switch (binary_type)
        {
        case SCS_32BIT_BINARY:
            cout << "32-битное приложение Windows";
            break;
        case SCS_64BIT_BINARY:
            cout << "64-битное приложение Windows";
            break;
        case SCS_DOS_BINARY:
            cout << "Приложение MS-DOS";
            break;
        case SCS_WOW_BINARY:
            cout << "16-битное приложение Windows";
            break;
        case SCS_PIF_BINARY:
            cout << "PIF-файл MS-DOS";
            break;
        case SCS_POSIX_BINARY:
            cout << "Приложение POSIX";
            break;
        case SCS_OS216_BINARY:
            cout << "16-битное приложение OS/2";
            break;
        default:
            cout << "Неизвестный бинарный тип";
            break;
        }
        cout << ")\n";
    }
    else
    {
        cout << "Бинарный файл: Нет\n";
    }


    CloseHandle(file_handle);
}


void PrintText(LPSTR FileName)
{
    if (FileName == NULL || FileName[0] == '\0')
    {
        cerr << "Ошибка PrintText: не указано имя файла.\n";
        return;
    }

    DWORD file_attributes = GetFileAttributesA(FileName);
    if (file_attributes == INVALID_FILE_ATTRIBUTES)
    {
        cerr << "Ошибка доступа к файлу: " << GetLastError() << '\n';
        return;
    }
    if (file_attributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        cerr << "Ошибка PrintText: указанный путь является каталогом.\n";
        return;
    }


    // Сразу отсеиваем исполняемые бинарные файлы
    DWORD binary_type = 0;
    if (GetBinaryTypeA(FileName, &binary_type))
    {
        cout << "\nФайл не является текстовым.\n";
        return;
    }


    HANDLE file_handle = CreateFileA(
        FileName,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (file_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка открытия файла: " << GetLastError() << '\n';
        return;
    }


    if (!IsTextFile(file_handle))
    {
        cout << "\nФайл не является текстовым.\n";
        CloseHandle(file_handle);
        return;
    }


    // Построчное/блочное чтение и вывод содержимого текстового файла
    cout << "\nСодержимое файла:\n";
    const DWORD buffer_size = 4096;
    char buffer[buffer_size];
    DWORD bytes_read = 0;

    while (ReadFile(file_handle, buffer, buffer_size, &bytes_read, NULL) && bytes_read > 0)
    {
        cout.write(buffer, bytes_read);
    }
    cout << '\n';


    CloseHandle(file_handle);
}


int main(int argc, char* argv[])
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_CTYPE, "Russian");


    if (argc != 2)
    {
        cerr << "Ошибка: передайте путь к файлу в качестве аргумента командной строки.\n";
        cerr << "Пример: " << argv[0] << " C:\\test.txt\n";
        return 1;
    }


    LPSTR file_name = argv[1];

    PrintInfo(file_name);
    PrintText(file_name);

    return 0;
}