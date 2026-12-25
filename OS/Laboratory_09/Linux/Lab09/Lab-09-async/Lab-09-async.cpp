#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <cstring>
#include <cerrno>
#include <csignal>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <aio.h>

using namespace std;


const size_t BLOCK_SIZE = 64 * 1024; // Размер блока копирования: 64 КиБ
const int MAX_CONCURRENT_FILES = 4;  // Одновременно копируется 4 файла (в диапазоне 3-5)


struct FileEntry
{
    string name;
    off_t size;
};


struct CopyContext
{
    struct aiocb aio_cb;
    int src_fd;
    int dst_fd;
    unsigned char* buffer;
    off_t file_size;
    off_t current_offset;
    bool is_reading;
    string file_name;
};


// Глобальное состояние процесса копирования
volatile sig_atomic_t stop_requested = 0;
vector<CopyContext*> active_tasks;
size_t completed_files_count = 0;
size_t total_files_count = 0;
unsigned long long total_bytes_all = 0;
unsigned long long total_bytes_copied = 0;
unsigned long long last_progress_tick = 0;


unsigned long long GetTickMs()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<unsigned long long>(ts.tv_sec) * 1000ULL +
        static_cast<unsigned long long>(ts.tv_nsec) / 1000000ULL;
}


// Обработчик Ctrl+C (SIGINT): выставляет флаг остановки без аварийного завершения
void SignalHandler(int signal_num)
{
    if (signal_num == SIGINT || signal_num == SIGTERM)
    {
        stop_requested = 1;
    }
}


void PrintProgressBar(bool force_update = false)
{
    unsigned long long now = GetTickMs();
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

    cout << "\r[";
    for (int i = 0; i < bar_width; i++)
    {
        cout << (i < filled ? '#' : '-');
    }

    cout << "] "
        << fixed << setprecision(1) << setw(5) << percent << "% | "
        << "Файлов: " << completed_files_count << "/" << total_files_count
        << " | Активно: " << active_tasks.size()
        << " | " << (total_bytes_copied / 1024) << "/" << (total_bytes_all / 1024) << " КиБ   "
        << flush;
}


// Сбрасывает буферы на диск, закрывает дескрипторы и освобождает память задачи
void FinishCopyTask(CopyContext* ctx, bool completed_fully)
{
    if (ctx->dst_fd != -1)
    {
        fsync(ctx->dst_fd);
        close(ctx->dst_fd);
    }

    if (ctx->src_fd != -1)
    {
        close(ctx->src_fd);
    }

    if (completed_fully)
    {
        completed_files_count++;
    }

    delete[] ctx->buffer;
    delete ctx;
}


bool StartRead(CopyContext* ctx)
{
    memset(&ctx->aio_cb, 0, sizeof(struct aiocb));
    ctx->aio_cb.aio_fildes = ctx->src_fd;
    ctx->aio_cb.aio_buf = ctx->buffer;
    ctx->aio_cb.aio_nbytes = BLOCK_SIZE;
    ctx->aio_cb.aio_offset = ctx->current_offset;
    ctx->is_reading = true;

    if (aio_read(&ctx->aio_cb) == -1)
    {
        cerr << "\nОшибка aio_read: " << strerror(errno) << '\n';
        return false;
    }

    return true;
}


bool StartWrite(CopyContext* ctx, size_t bytes_to_write)
{
    memset(&ctx->aio_cb, 0, sizeof(struct aiocb));
    ctx->aio_cb.aio_fildes = ctx->dst_fd;
    ctx->aio_cb.aio_buf = ctx->buffer;
    ctx->aio_cb.aio_nbytes = bytes_to_write;
    ctx->aio_cb.aio_offset = ctx->current_offset;
    ctx->is_reading = false;

    if (aio_write(&ctx->aio_cb) == -1)
    {
        cerr << "\nОшибка aio_write: " << strerror(errno) << '\n';
        return false;
    }

    return true;
}


// Возвращает true, если копирование этого файла завершено (успешно, по ошибке или по Ctrl+C)
bool OnReadComplete(CopyContext* ctx, int err_code, ssize_t bytes_transferred)
{
    if (err_code != 0)
    {
        cerr << "\nОшибка завершения чтения: " << strerror(err_code) << '\n';
        FinishCopyTask(ctx, false);
        return true;
    }

    if (bytes_transferred == 0)
    {
        FinishCopyTask(ctx, true);
        return true;
    }

    // При Ctrl+C не запускаем новую запись, а корректно сохраняем уже записанные блоки
    if (stop_requested != 0)
    {
        FinishCopyTask(ctx, false);
        return true;
    }

    if (!StartWrite(ctx, static_cast<size_t>(bytes_transferred)))
    {
        FinishCopyTask(ctx, false);
        return true;
    }

    return false;
}


bool OnWriteComplete(CopyContext* ctx, int err_code, ssize_t bytes_transferred)
{
    if (err_code != 0 || bytes_transferred < 0)
    {
        cerr << "\nОшибка завершения записи: " << strerror(err_code) << '\n';
        FinishCopyTask(ctx, false);
        return true;
    }

    ctx->current_offset += bytes_transferred;
    total_bytes_copied += static_cast<unsigned long long>(bytes_transferred);
    PrintProgressBar();

    if (ctx->current_offset >= ctx->file_size)
    {
        FinishCopyTask(ctx, true);
        return true;
    }

    // При Ctrl+C сохраняем частично скопированный файл и закрываем его
    if (stop_requested != 0)
    {
        FinishCopyTask(ctx, false);
        return true;
    }

    if (!StartRead(ctx))
    {
        FinishCopyTask(ctx, false);
        return true;
    }

    return false;
}


void StartFileCopy(const FileEntry& entry, const string& src_dir, const string& dst_dir)
{
    string src_path = src_dir + "/" + entry.name;
    string dst_path = dst_dir + "/" + entry.name;

    int src_fd = open(src_path.c_str(), O_RDONLY);
    if (src_fd == -1)
    {
        cerr << "\nОшибка открытия исходного файла \"" << entry.name << "\": " << strerror(errno) << '\n';
        return;
    }

    int dst_fd = open(dst_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (dst_fd == -1)
    {
        cerr << "\nОшибка создания файла-приёмника \"" << entry.name << "\": " << strerror(errno) << '\n';
        close(src_fd);
        return;
    }

    // Пустые файлы сразу считаем скопированными
    if (entry.size == 0)
    {
        fsync(dst_fd);
        close(src_fd);
        close(dst_fd);
        completed_files_count++;
        PrintProgressBar(true);
        return;
    }

    CopyContext* ctx = new (nothrow) CopyContext();
    unsigned char* buffer = new (nothrow) unsigned char[BLOCK_SIZE];
    if (ctx == nullptr || buffer == nullptr)
    {
        delete[] buffer;
        delete ctx;
        close(src_fd);
        close(dst_fd);
        cerr << "\nОшибка выделения памяти под буфер 64 КиБ.\n";
        return;
    }

    memset(&ctx->aio_cb, 0, sizeof(struct aiocb));
    ctx->src_fd = src_fd;
    ctx->dst_fd = dst_fd;
    ctx->buffer = buffer;
    ctx->file_size = entry.size;
    ctx->current_offset = 0;
    ctx->is_reading = true;
    ctx->file_name = entry.name;

    if (StartRead(ctx))
    {
        active_tasks.push_back(ctx);
    }
    else
    {
        FinishCopyTask(ctx, false);
    }
}


bool CollectFiles(const string& src_dir, vector<FileEntry>& file_list)
{
    DIR* dir_stream = opendir(src_dir.c_str());
    if (dir_stream == nullptr)
    {
        cerr << "Ошибка чтения каталога-источника: " << strerror(errno) << '\n';
        return false;
    }

    struct dirent* entry = nullptr;
    while ((entry = readdir(dir_stream)) != nullptr)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        string full_path = src_dir + "/" + entry->d_name;
        struct stat item_stat;
        if (stat(full_path.c_str(), &item_stat) == -1)
        {
            continue;
        }

        // Копируем только обычные файлы
        if (!S_ISREG(item_stat.st_mode))
        {
            continue;
        }

        FileEntry file_entry;
        file_entry.name = entry->d_name;
        file_entry.size = item_stat.st_size;

        file_list.push_back(file_entry);
        total_bytes_all += static_cast<unsigned long long>(file_entry.size);
    }

    closedir(dir_stream);
    return true;
}


int main(int argc, char* argv[])
{
    setlocale(LC_CTYPE, "");


    if (argc != 3)
    {
        cerr << "Ошибка: укажите каталог-источник и каталог-приёмник.\n";
        cerr << "Пример: " << argv[0] << " ./source ./destination\n";
        return 1;
    }

    string src_dir = argv[1];
    string dst_dir = argv[2];

    while (src_dir.size() > 1 && src_dir.back() == '/')
    {
        src_dir.pop_back();
    }
    while (dst_dir.size() > 1 && dst_dir.back() == '/')
    {
        dst_dir.pop_back();
    }


    // Проверка существования каталога-источника
    struct stat src_stat;
    if (stat(src_dir.c_str(), &src_stat) == -1 || !S_ISDIR(src_stat.st_mode))
    {
        cerr << "Ошибка: каталог-источник не существует (" << strerror(errno) << ").\n";
        return 1;
    }


    // Проверка или создание каталога-приёмника
    struct stat dst_stat;
    if (stat(dst_dir.c_str(), &dst_stat) == -1)
    {
        if (mkdir(dst_dir.c_str(), 0755) == -1)
        {
            cerr << "Ошибка создания каталога-приёмника: " << strerror(errno) << '\n';
            return 1;
        }
        cout << "Каталог-приёмник создан.\n";
    }
    else if (!S_ISDIR(dst_stat.st_mode))
    {
        cerr << "Ошибка: указанный путь приёмника не является каталогом.\n";
        return 1;
    }


    vector<FileEntry> file_list;
    if (!CollectFiles(src_dir, file_list))
    {
        return 1;
    }

    if (file_list.empty())
    {
        cout << "В каталоге-источнике нет файлов для копирования.\n";
        return 0;
    }

    total_files_count = file_list.size();


    // Регистрация обработчика Ctrl+C (без SA_RESTART, чтобы сразу прерывать ожидание)
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SignalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    cout << "Найдено файлов: " << total_files_count << ". Запуск асинхронного копирования (Ctrl+C для остановки)...\n";
    PrintProgressBar(true);


    size_t next_file_index = 0;

    // Основной неблокирующий цикл: поддерживает до MAX_CONCURRENT_FILES активных операций POSIX AIO
    while ((next_file_index < file_list.size() && stop_requested == 0) || !active_tasks.empty())
    {
        while (stop_requested == 0 &&
            static_cast<int>(active_tasks.size()) < MAX_CONCURRENT_FILES &&
            next_file_index < file_list.size())
        {
            StartFileCopy(file_list[next_file_index], src_dir, dst_dir);
            next_file_index++;
        }

        if (active_tasks.empty())
        {
            continue;
        }

        // Ожидаем завершения хотя бы одной асинхронной операции (таймаут 50 мс)
        const struct aiocb* aio_list[MAX_CONCURRENT_FILES];
        int count = static_cast<int>(active_tasks.size());
        for (int i = 0; i < count; i++)
        {
            aio_list[i] = &active_tasks[i]->aio_cb;
        }

        struct timespec timeout;
        timeout.tv_sec = 0;
        timeout.tv_nsec = 50 * 1000 * 1000;
        aio_suspend(aio_list, count, &timeout);

        // Проверяем статусы активных операций и вызываем обработчики завершения
        for (size_t i = 0; i < active_tasks.size(); )
        {
            CopyContext* ctx = active_tasks[i];
            int err = aio_error(&ctx->aio_cb);

            if (err == EINPROGRESS)
            {
                i++;
                continue;
            }

            ssize_t bytes_transferred = aio_return(&ctx->aio_cb);
            bool task_finished = false;

            if (ctx->is_reading)
            {
                task_finished = OnReadComplete(ctx, err, bytes_transferred);
            }
            else
            {
                task_finished = OnWriteComplete(ctx, err, bytes_transferred);
            }

            if (task_finished)
            {
                active_tasks.erase(active_tasks.begin() + static_cast<ptrdiff_t>(i));
                PrintProgressBar(true);
            }
            else
            {
                i++;
            }
        }
    }

    PrintProgressBar(true);
    cout << '\n';

    if (stop_requested != 0)
    {
        cout << "Копирование остановлено пользователем (Ctrl+C). Частично скопированные файлы сохранены.\n";
    }
    else
    {
        cout << "Копирование успешно завершено.\n";
    }

    return 0;
}