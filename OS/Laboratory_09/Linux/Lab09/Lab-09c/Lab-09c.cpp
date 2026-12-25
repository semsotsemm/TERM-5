#include <iostream>
#include <cstring>
#include <cerrno>
#include <string>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/inotify.h>

using namespace std;


bool PrintDirectoryContents(const char* dir_path)
{
    DIR* dir_stream = opendir(dir_path);
    if (dir_stream == nullptr)
    {
        cerr << "Ошибка открытия каталога: " << strerror(errno) << '\n';
        return false;
    }

    cout << "Содержимое каталога (первый уровень):\n";
    bool is_empty = true;

    struct dirent* entry = nullptr;
    while ((entry = readdir(dir_stream)) != nullptr)
    {
        // Пропускаем служебные ссылки на текущий и родительский каталоги
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        is_empty = false;

        string full_path = string(dir_path) + "/" + entry->d_name;
        struct stat item_stat;
        bool is_directory = false;

        if (lstat(full_path.c_str(), &item_stat) == 0)
        {
            is_directory = S_ISDIR(item_stat.st_mode);
        }
        else if (entry->d_type == DT_DIR)
        {
            is_directory = true;
        }

        if (is_directory)
        {
            cout << "  [Каталог] " << entry->d_name << '\n';
        }
        else
        {
            cout << "  [Файл]    " << entry->d_name << '\n';
        }
    }

    if (is_empty)
    {
        cout << "  (каталог пуст)\n";
    }

    closedir(dir_stream);
    return true;
}


void PrintEventInfo(const struct inotify_event* event)
{
    cout << "Событие: ";

    uint32_t mask = event->mask;
    bool first = true;

    auto PrintFlag = [&](const char* description)
        {
            if (!first)
            {
                cout << " | ";
            }
            cout << description;
            first = false;
        };

    // Все события, входящие в IN_ALL_EVENTS, а также системные флаги ядра
    if (mask & IN_ACCESS)        PrintFlag("Чтение (IN_ACCESS)");
    if (mask & IN_ATTRIB)        PrintFlag("Изменение метаданных (IN_ATTRIB)");
    if (mask & IN_CLOSE_WRITE)   PrintFlag("Закрыт после записи (IN_CLOSE_WRITE)");
    if (mask & IN_CLOSE_NOWRITE) PrintFlag("Закрыт без записи (IN_CLOSE_NOWRITE)");
    if (mask & IN_CREATE)        PrintFlag("Создан (IN_CREATE)");
    if (mask & IN_DELETE)        PrintFlag("Удалён (IN_DELETE)");
    if (mask & IN_DELETE_SELF)   PrintFlag("Отслеживаемый каталог удалён (IN_DELETE_SELF)");
    if (mask & IN_MODIFY)        PrintFlag("Изменён (IN_MODIFY)");
    if (mask & IN_MOVE_SELF)     PrintFlag("Отслеживаемый каталог перемещён (IN_MOVE_SELF)");
    if (mask & IN_MOVED_FROM)    PrintFlag("Перемещён из каталога / старое имя (IN_MOVED_FROM)");
    if (mask & IN_MOVED_TO)      PrintFlag("Перемещён в каталог / новое имя (IN_MOVED_TO)");
    if (mask & IN_OPEN)          PrintFlag("Открыт (IN_OPEN)");
    if (mask & IN_IGNORED)       PrintFlag("Наблюдение снято (IN_IGNORED)");
    if (mask & IN_Q_OVERFLOW)    PrintFlag("Переполнение очереди событий (IN_Q_OVERFLOW)");
    if (mask & IN_UNMOUNT)       PrintFlag("Файловая система размонтирована (IN_UNMOUNT)");

    if (mask & IN_ISDIR)
    {
        cout << " [Каталог]";
    }

    if (event->len > 0)
    {
        cout << " -> " << event->name;
    }

    cout << '\n';
}


int main(int argc, char* argv[])
{
    setlocale(LC_CTYPE, "");


    if (argc != 2)
    {
        cerr << "Ошибка: передайте путь к каталогу в качестве аргумента командной строки.\n";
        cerr << "Пример: " << argv[0] << " ./test_dir\n";
        return 1;
    }

    const char* dir_path = argv[1];


    // Проверка существования каталога
    struct stat dir_stat;
    if (stat(dir_path, &dir_stat) == -1)
    {
        cerr << "Ошибка: заданный каталог не существует (" << strerror(errno) << ").\n";
        return 1;
    }
    if (!S_ISDIR(dir_stat.st_mode))
    {
        cerr << "Ошибка: указанный путь не является каталогом.\n";
        return 1;
    }


    if (!PrintDirectoryContents(dir_path))
    {
        return 1;
    }


    // Инициализация подсистемы inotify
    int inotify_fd = inotify_init();
    if (inotify_fd == -1)
    {
        cerr << "Ошибка inotify_init: " << strerror(errno) << '\n';
        return 1;
    }


    // Подписка на все возможные события каталога (IN_ALL_EVENTS)
    int watch_fd = inotify_add_watch(inotify_fd, dir_path, IN_ALL_EVENTS);
    if (watch_fd == -1)
    {
        cerr << "Ошибка inotify_add_watch: " << strerror(errno) << '\n';
        close(inotify_fd);
        return 1;
    }


    alignas(struct inotify_event) char buffer[4096];

    cout << "\nОтслеживание изменений запущено (для выхода нажмите Ctrl+C)...\n";

    while (true)
    {
        ssize_t bytes_read = read(inotify_fd, buffer, sizeof(buffer));
        if (bytes_read == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }
            cerr << "Ошибка чтения событий inotify: " << strerror(errno) << '\n';
            break;
        }

        // Обход всех структур inotify_event, пришедших за один вызов read
        ssize_t offset = 0;
        while (offset < bytes_read)
        {
            const struct inotify_event* event = reinterpret_cast<const struct inotify_event*>(buffer + offset);
            PrintEventInfo(event);
            offset += static_cast<ssize_t>(sizeof(struct inotify_event) + event->len);
        }
    }

    inotify_rm_watch(inotify_fd, watch_fd);
    close(inotify_fd);
    return 0;
}