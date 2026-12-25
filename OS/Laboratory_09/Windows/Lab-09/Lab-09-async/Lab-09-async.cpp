#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <new>
#include <clocale>


const DWORD BLOCK_SIZE = 64 * 1024;
const int MAX_CONCURRENT_FILES = 4;


struct FileEntry
{
    std::wstring name;
    ULONGLONG size;
};


struct FileCopyContext
{
    OVERLAPPED overlapped;
    HANDLE src_handle;
    HANDLE dst_handle;
    BYTE* buffer;
    ULONGLONG file_size;
    ULONGLONG current_offset;
};


volatile LONG stop_requested = 0;
int active_files_count = 0;
size_t completed_files_count = 0;
size_t total_files_count = 0;
ULONGLONG total_bytes_all = 0;
ULONGLONG total_bytes_copied = 0;
ULONGLONG last_progress_tick = 0;


VOID CALLBACK OnReadComplete(DWORD error_code, DWORD bytes_transferred, LPOVERLAPPED overlapped);
VOID CALLBACK OnWriteComplete(DWORD error_code, DWORD bytes_transferred, LPOVERLAPPED overlapped);


std::wstring AnsiToWide(const char* text)
{
    int size_needed = MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
    if (size_needed <= 0)
    {
        return L"";
    }

    std::wstring result(static_cast<size_t>(size_needed - 1), L'\0');
    MultiByteToWideChar(CP_ACP, 0, text, -1, &result[0], size_needed);
    return result;
}


BOOL WINAPI ConsoleCtrlHandler(DWORD ctrl_type)
{
    if (ctrl_type == CTRL_C_EVENT || ctrl_type == CTRL_BREAK_EVENT)
    {
        InterlockedExchange(&stop_requested, 1);
        return TRUE;
    }

    return FALSE;
}


void PrintProgressBar(bool force_update = false)
{
    ULONGLONG now = GetTickCount64();
    if (!force_update && (now - last_progress_tick < 50))
    {
        return;
    }
    last_progress_tick = now;

    double percent = 100.0;
    if (total_bytes_all > 0)
    {
        percent = (static_cast<double>(total_bytes_copied) * 100.0) / static_cast<double>(total_bytes_all);
        if (percent > 100.0)
        {
            percent = 100.0;
        }
    }

    const int bar_width = 40;
    int filled = static_cast<int>((percent / 100.0) * bar_width);

    std::cout << "\r[";
    for (int i = 0; i < bar_width; i++)
    {
        std::cout << (i < filled ? '#' : '-');
    }

    std::cout << "] " << std::fixed << std::setprecision(1) << std::setw(5) << percent << "% | " << "Файлов: " << completed_files_count << "/" << total_files_count << " | Активно: " << active_files_count << " | " << (total_bytes_copied / 1024) << "/" << (total_bytes_all / 1024) << " КиБ   " << std::flush;
}


// Сбрасывает буферы на диск, закрывает дескрипторы и освобождает память 
void FinishCopyTask(FileCopyContext* ctx, bool completed_fully)
{
    if (ctx->dst_handle != INVALID_HANDLE_VALUE)
    {
        FlushFileBuffers(ctx->dst_handle);
        CloseHandle(ctx->dst_handle);
    }

    if (ctx->src_handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(ctx->src_handle);
    }

    active_files_count--;
    if (completed_fully)
    {
        completed_files_count++;
    }

    PrintProgressBar(true);

    delete[] ctx->buffer;
    delete ctx;
}


void StartRead(FileCopyContext* ctx)
{
    ZeroMemory(&ctx->overlapped, sizeof(OVERLAPPED));
    ctx->overlapped.Offset = static_cast<DWORD>(ctx->current_offset & 0xFFFFFFFFULL);
    ctx->overlapped.OffsetHigh = static_cast<DWORD>(ctx->current_offset >> 32);

    BOOL ok = ReadFileEx(
        ctx->src_handle,
        ctx->buffer,
        BLOCK_SIZE,
        &ctx->overlapped,
        OnReadComplete
    );

    if (!ok)
    {
        DWORD err = GetLastError();
        if (err == ERROR_HANDLE_EOF)
        {
            FinishCopyTask(ctx, true);
        }
        else
        {
            std::cerr << "\nОшибка ReadFileEx: " << err << '\n';
            FinishCopyTask(ctx, false);
        }
    }
}


void StartWrite(FileCopyContext* ctx, DWORD bytes_to_write)
{
    ZeroMemory(&ctx->overlapped, sizeof(OVERLAPPED));
    ctx->overlapped.Offset = static_cast<DWORD>(ctx->current_offset & 0xFFFFFFFFULL);
    ctx->overlapped.OffsetHigh = static_cast<DWORD>(ctx->current_offset >> 32);

    BOOL ok = WriteFileEx(
        ctx->dst_handle,
        ctx->buffer,
        bytes_to_write,
        &ctx->overlapped,
        OnWriteComplete
    );

    if (!ok)
    {
        std::cerr << "\nОшибка WriteFileEx: " << GetLastError() << '\n';
        FinishCopyTask(ctx, false);
    }
}


VOID CALLBACK OnReadComplete(DWORD error_code, DWORD bytes_transferred, LPOVERLAPPED overlapped)
{
    FileCopyContext* ctx = reinterpret_cast<FileCopyContext*>(overlapped);

    if (error_code == ERROR_HANDLE_EOF || bytes_transferred == 0)
    {
        FinishCopyTask(ctx, true);
        return;
    }

    if (error_code != 0)
    {
        std::cerr << "\nОшибка завершения чтения: " << error_code << '\n';
        FinishCopyTask(ctx, false);
        return;
    }

    if (stop_requested != 0)
    {
        FinishCopyTask(ctx, false);
        return;
    }

    StartWrite(ctx, bytes_transferred);
}


VOID CALLBACK OnWriteComplete(DWORD error_code, DWORD bytes_transferred, LPOVERLAPPED overlapped)
{
    FileCopyContext* ctx = reinterpret_cast<FileCopyContext*>(overlapped);

    if (error_code != 0)
    {
        std::cerr << "\nОшибка завершения записи: " << error_code << '\n';
        FinishCopyTask(ctx, false);
        return;
    }

    ctx->current_offset += bytes_transferred;
    total_bytes_copied += bytes_transferred;
    PrintProgressBar();

    if (ctx->current_offset >= ctx->file_size)
    {
        FinishCopyTask(ctx, true);
        return;
    }

    if (stop_requested != 0)
    {
        FinishCopyTask(ctx, false);
        return;
    }

    StartRead(ctx);
}


void StartFileCopy(const FileEntry& entry, const std::wstring& src_dir, const std::wstring& dst_dir)
{
    std::wstring src_path = src_dir + L"\\" + entry.name;
    std::wstring dst_path = dst_dir + L"\\" + entry.name;

    HANDLE src_handle = CreateFileW(
        src_path.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
        NULL
    );

    if (src_handle == INVALID_HANDLE_VALUE)
    {
        std::cerr << "\nОшибка открытия исходного файла: " << GetLastError() << '\n';
        return;
    }

    HANDLE dst_handle = CreateFileW(
        dst_path.c_str(),
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
        NULL
    );

    if (dst_handle == INVALID_HANDLE_VALUE)
    {
        std::cerr << "\nОшибка создания файла-приёмника: " << GetLastError() << '\n';
        CloseHandle(src_handle);
        return;
    }

    // Если файл пустой считаем что его уже скопировали
    if (entry.size == 0)
    {
        CloseHandle(src_handle);
        CloseHandle(dst_handle);
        completed_files_count++;
        PrintProgressBar(true);
        return;
    }

    FileCopyContext* ctx = new (std::nothrow) FileCopyContext();
    BYTE* buffer = new (std::nothrow) BYTE[BLOCK_SIZE];
    if (ctx == NULL || buffer == NULL)
    {
        delete[] buffer;
        delete ctx;
        CloseHandle(src_handle);
        CloseHandle(dst_handle);
        std::cerr << "\nОшибка выделения памяти под буфер 64 КиБ.\n";
        return;
    }

    ZeroMemory(&ctx->overlapped, sizeof(OVERLAPPED));
    ctx->src_handle = src_handle;
    ctx->dst_handle = dst_handle;
    ctx->buffer = buffer;
    ctx->file_size = entry.size;
    ctx->current_offset = 0;

    active_files_count++;
    StartRead(ctx);
}


bool CollectFiles(const std::wstring& src_dir, std::vector<FileEntry>& file_list)
{
    std::wstring search_pattern = src_dir + L"\\*";
    WIN32_FIND_DATAW find_data;
    HANDLE find_handle = FindFirstFileW(search_pattern.c_str(), &find_data);

    if (find_handle == INVALID_HANDLE_VALUE)
    {
        std::cerr << "Ошибка чтения каталога-источника: " << GetLastError() << '\n';
        return false;
    }

    do
    {
        if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            continue;
        }

        LARGE_INTEGER size;
        size.LowPart = find_data.nFileSizeLow;
        size.HighPart = find_data.nFileSizeHigh;

        FileEntry entry;
        entry.name = find_data.cFileName;
        entry.size = static_cast<ULONGLONG>(size.QuadPart);

        file_list.push_back(entry);
        total_bytes_all += entry.size;

    } while (FindNextFileW(find_handle, &find_data));

    FindClose(find_handle);
    return true;
}


int main(int argc, char* argv[])
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_CTYPE, "Russian");


    if (argc != 3)
    {
        std::cerr << "Ошибка: укажите каталог-источник и каталог-приёмник.\n";
        std::cerr << "Пример: " << argv[0] << " C:\\source C:\\destination\n";
        return 1;
    }

    std::wstring src_dir = AnsiToWide(argv[1]);
    std::wstring dst_dir = AnsiToWide(argv[2]);

    while (!src_dir.empty() && (src_dir.back() == L'\\' || src_dir.back() == L'/'))
    {
        src_dir.pop_back();
    }
    while (!dst_dir.empty() && (dst_dir.back() == L'\\' || dst_dir.back() == L'/'))
    {
        dst_dir.pop_back();
    }


    DWORD src_attrs = GetFileAttributesW(src_dir.c_str());
    if (src_attrs == INVALID_FILE_ATTRIBUTES || !(src_attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        std::cerr << "Ошибка: каталог-источник не существует (код: " << GetLastError() << ").\n";
        return 1;
    }


    DWORD dst_attrs = GetFileAttributesW(dst_dir.c_str());
    if (dst_attrs == INVALID_FILE_ATTRIBUTES)
    {
        if (!CreateDirectoryW(dst_dir.c_str(), NULL))
        {
            std::cerr << "Ошибка создания каталога-приёмника: " << GetLastError() << '\n';
            return 1;
        }
        std::cout << "Каталог-приёмник создан.\n";
    }
    else if (!(dst_attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        std::cerr << "Ошибка: указанный путь приёмника не является каталогом.\n";
        return 1;
    }


    std::vector<FileEntry> file_list;
    if (!CollectFiles(src_dir, file_list))
    {
        return 1;
    }

    if (file_list.empty())
    {
        std::cout << "В каталоге-источнике нет файлов для копирования.\n";
        return 0;
    }

    total_files_count = file_list.size();


    if (!SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE))
    {
        std::cerr << "Ошибка установки обработчика Ctrl+C: " << GetLastError() << '\n';
        return 1;
    }

    std::cout << "Найдено файлов: " << total_files_count << ". Запуск асинхронного копирования (Ctrl+C для остановки)...\n";
    PrintProgressBar(true);


    size_t next_file_index = 0;

    while ((next_file_index < file_list.size() && stop_requested == 0) || active_files_count > 0)
    {
        while (stop_requested == 0 && active_files_count < MAX_CONCURRENT_FILES && next_file_index < file_list.size())
        {
            StartFileCopy(file_list[next_file_index], src_dir, dst_dir);
            next_file_index++;
        }

        if (active_files_count > 0)
        {
            SleepEx(50, TRUE);
        }
    }

    PrintProgressBar(true);
    std::cout << '\n';

    if (stop_requested != 0)
    {
        std::cout << "Копирование остановлено пользователем. Частично скопированные файлы сохранены.\n";
    }
    else
    {
        std::cout << "Копирование успешно завершено.\n";
    }

    return 0;
}