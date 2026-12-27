#include <iostream>
#include <iomanip>
#include <windows.h>


using namespace std;


void PrintLine(int line_width = 90, char symbol = '=')
{
    string line(line_width, symbol);
    cout << line << '\n';
}


void PrintDate(FILETIME time) 
{
    SYSTEMTIME system_time_utc, system_time_local;
    FileTimeToSystemTime(&time, &system_time_utc);
    SystemTimeToTzSpecificLocalTime(NULL, &system_time_utc, &system_time_local);
    cout << setfill('0') << setw(2) << system_time_local.wDay << "." << setw(2) << system_time_local.wMonth << "." << setw(2) << system_time_local.wYear << ' ' << setw(2) << system_time_local.wHour << ":" << setw(2) << system_time_local.wMinute << ":" << setw(2) << system_time_local.wSecond;
    cout << endl;
}


void PrintText(LPSTR FileName)
{
    BYTE buffer[4096];
    DWORD count_of_readed_bytes;
    HANDLE file_handle = CreateFileA(FileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    SetFilePointer(file_handle, 0, NULL, FILE_BEGIN);
    if (!ReadFile(file_handle, buffer, sizeof(buffer), &count_of_readed_bytes, NULL))
    {
        cout << "Файл не текстовый, чтение невозможно.\n";
    }
    SetFilePointer(file_handle, 0, NULL, FILE_BEGIN);
    
    for (DWORD i = 0; i < count_of_readed_bytes; i++)
    {
        BYTE byte = buffer[i];
        if (byte < 32 && byte != '\t' && byte != '\n' && byte != '\r')
        {
            cout << "Файл не текстовый, чтение невозможно.\n";
            return;
        }
    }


    char symbols_buffer[4096];
    PrintLine();
    cout << "Содержимое файла:\n\n";
    while (ReadFile(file_handle, symbols_buffer, sizeof(symbols_buffer), &count_of_readed_bytes, NULL) && count_of_readed_bytes > 0)
    {
        cout.write(symbols_buffer, count_of_readed_bytes);
    }
    cout << '\n';
    PrintLine();
    CloseHandle(file_handle);
}


void PrintInfo(LPSTR FileName) 
{
    char full_path[MAX_PATH];
    LPSTR name_of_file;

    if (!(GetFullPathNameA(FileName, MAX_PATH, full_path, &name_of_file) != 0 && name_of_file != NULL))
    {
        cout << "Ошибка получения имени файла.";
        return;
    }


    HANDLE file_handle = CreateFileA(FileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    LARGE_INTEGER file_size;
    GetFileSizeEx(file_handle, &file_size);


    DWORD file_type = GetFileType(file_handle);
    string type_of_file;
    switch (file_type)
    {
        case FILE_TYPE_DISK:
            type_of_file = "Дисковый";
            break;
        case FILE_TYPE_CHAR:
            type_of_file = "Символьное устройство";
            break;
        case FILE_TYPE_PIPE:
            type_of_file = "Канал";
            break;
        default:
            if (GetLastError() == NO_ERROR)
            {
                type_of_file = "Неизвестно";
            }
            else 
            {
                type_of_file = "Ошибка получения";
            }
            break;
    }


    FILETIME time_file_create, time_file_last_access, time_file_last_edit;
    GetFileTime(file_handle, &time_file_create, &time_file_last_access, &time_file_last_edit);


    DWORD binary_type = 0;
    bool is_binary = false;
    string type_of_binary = "Бинарный файл, типа: ";
    if (GetBinaryTypeA(FileName, &binary_type))
    {
        is_binary = true;
        switch(binary_type) 
        {
            case SCS_32BIT_BINARY:
            {
                type_of_binary += "32 -битное приложение виндовс.\n";
                break;
            }
            case SCS_64BIT_BINARY:
            {
                type_of_binary += "64-битное приложение виндовс.\n";
                break;
            }
            case SCS_DOS_BINARY:
            {
                type_of_binary += "приложеине MS-DOS.\n";
                break;
            }
            case SCS_WOW_BINARY:
            {
                type_of_binary += "16-битное приложение виндовс.\n";
                break;
            }
            case SCS_PIF_BINARY:
            {
                type_of_binary += "PIF-файл.\n";
                break;
            }
            case SCS_POSIX_BINARY:
            {
                type_of_binary += "POSIX.\n";
                break;
            }
            case SCS_OS216_BINARY:
            {
                type_of_binary += "16-битное приложение OS/2.\n";
                break;
            }
            default: 
            {
                type_of_binary += "неизвестный тип.\n";
                break;
            }
        }
    }
    else 
    {
        type_of_binary = "Файл не бинарный.\n";
    }
    CloseHandle(file_handle);


    PrintLine();
    cout << "Имя файла: " << name_of_file << '\n';
    cout << "Размер файла: " << file_size.QuadPart << " Б. (" << file_size.QuadPart / 1024.0 << " КиБ / " << file_size.QuadPart / 1024.0 / 1024.0 << " МиБ / " << file_size.QuadPart / 1000.0 << " кБ / " << file_size.QuadPart / 1000.0 / 1000.0 << " мБ)\n";
    cout << "Тип файла: " << type_of_file << "\n";
    cout << "Дата создания: ";
    PrintDate(time_file_create);
    cout << "Дата последнего доступа: ";
    PrintDate(time_file_last_access);
    cout << "Дата последнего изменения:";
    PrintDate(time_file_last_edit);
    cout << type_of_binary;
    PrintLine();
}


int main(int argc, char* argv[])
{
    setlocale(LC_CTYPE, "Russian");
    if(argc != 2)
    {
        cout << "Использование: Lab-09a [file_path]";
        return -1;
    }

    PrintInfo(argv[1]);
    PrintText(argv[1]);
}