#include <iostream>
#include <windows.h>
#include <string>

using namespace std;


wstring AnsiToWide(const char* text)
{
    int size_needed = MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
    if (size_needed <= 0)
    {
        return L"";
    }

    wstring result(size_needed - 1, L'\0');
    MultiByteToWideChar(CP_ACP, 0, text, -1, &result[0], size_needed);
    return result;
}


string WideToConsole(const wchar_t* text, int length = -1)
{
    int size_needed = WideCharToMultiByte(1251, 0, text, length, NULL, 0, NULL, NULL);
    if (size_needed <= 0)
    {
        return "";
    }

    int result_len = (length == -1) ? (size_needed - 1) : size_needed;
    string result(result_len, '\0');
    WideCharToMultiByte(1251, 0, text, length, &result[0], size_needed, NULL, NULL);
    return result;
}


bool PrintDirectoryContents(const wstring& dir_path)
{
    wstring search_pattern = dir_path;
    if (!search_pattern.empty() && search_pattern.back() != L'\\' && search_pattern.back() != L'/')
    {
        search_pattern += L'\\';
    }
    search_pattern += L'*';


    WIN32_FIND_DATAW find_data;
    HANDLE find_handle = FindFirstFileW(search_pattern.c_str(), &find_data);
    if (find_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка чтения содержимого каталога: " << GetLastError() << '\n';
        return false;
    }

    cout << "Содержимое каталога (первый уровень):\n";
    bool is_empty = true;

    do
    {
        if (wcscmp(find_data.cFileName, L".") == 0 || wcscmp(find_data.cFileName, L"..") == 0)
        {
            continue;
        }

        is_empty = false;
        if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            cout << "  [Каталог] " << WideToConsole(find_data.cFileName) << '\n';
        }
        else
        {
            cout << "  [Файл]    " << WideToConsole(find_data.cFileName) << '\n';
        }
    } while (FindNextFileW(find_handle, &find_data));

    if (is_empty)
    {
        cout << "  (каталог пуст)\n";
    }

    FindClose(find_handle);
    return true;
}


void PrintActionInfo(const FILE_NOTIFY_INFORMATION* info)
{
    int name_chars = static_cast<int>(info->FileNameLength / sizeof(WCHAR));
    string item_name = WideToConsole(info->FileName, name_chars);

    cout << "Событие: ";
    switch (info->Action)
    {
    case FILE_ACTION_ADDED:
        cout << "Добавлен файл/каталог (FILE_ACTION_ADDED)";
        break;
    case FILE_ACTION_REMOVED:
        cout << "Удалён файл/каталог (FILE_ACTION_REMOVED)";
        break;
    case FILE_ACTION_MODIFIED:
        cout << "Изменён файл/каталог или его атрибуты (FILE_ACTION_MODIFIED)";
        break;
    case FILE_ACTION_RENAMED_OLD_NAME:
        cout << "Переименование — старое имя (FILE_ACTION_RENAMED_OLD_NAME)";
        break;
    case FILE_ACTION_RENAMED_NEW_NAME:
        cout << "Переименование — новое имя (FILE_ACTION_RENAMED_NEW_NAME)";
        break;
    default:
        cout << "Неизвестное событие (" << info->Action << ")";
        break;
    }

    cout << " -> " << item_name << '\n';
}


int main(int argc, char* argv[])
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_CTYPE, "Russian");


    if (argc != 2)
    {
        cerr << "Ошибка: передайте путь к каталогу в качестве аргумента командной строки.\n";
        cerr << "Пример: " << argv[0] << " C:\\test_dir\n";
        return 1;
    }

    wstring dir_path = AnsiToWide(argv[1]);


    DWORD dir_attributes = GetFileAttributesW(dir_path.c_str());
    if (dir_attributes == INVALID_FILE_ATTRIBUTES)
    {
        cerr << "Ошибка: заданный каталог не существует (код: " << GetLastError() << ").\n";
        return 1;
    }
    if (!(dir_attributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        cerr << "Ошибка: указанный путь не является каталогом.\n";
        return 1;
    }


    if (!PrintDirectoryContents(dir_path))
    {
        return 1;
    }


    HANDLE dir_handle = CreateFileW(
        dir_path.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );

    if (dir_handle == INVALID_HANDLE_VALUE)
    {
        cerr << "Ошибка открытия каталога для отслеживания: " << GetLastError() << '\n';
        return 1;
    }


    DWORD notify_filter = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_ATTRIBUTES | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_LAST_ACCESS | FILE_NOTIFY_CHANGE_CREATION;

    alignas(DWORD) BYTE buffer[4096];
    DWORD bytes_returned = 0;

    cout << "\nОтслеживание изменений запущено (для выхода нажмите Ctrl+C)...\n";

    while (true)
    {
        BOOL success = ReadDirectoryChangesW(
            dir_handle,
            buffer,
            sizeof(buffer),
            FALSE,         
            notify_filter,
            &bytes_returned,
            NULL,
            NULL
        );

        if (!success)
        {
            cerr << "Ошибка ReadDirectoryChangesW: " << GetLastError() << '\n';
            break;
        }

        DWORD offset = 0;
        while (true)
        {
            const FILE_NOTIFY_INFORMATION* info = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(buffer + offset);
            PrintActionInfo(info);

            if (info->NextEntryOffset == 0)
            {
                break;
            }
            offset += info->NextEntryOffset;
        }
    }

    CloseHandle(dir_handle);
    return 0;
}