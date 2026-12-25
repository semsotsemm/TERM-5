#include <iostream>
#include <iomanip>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

using namespace std;


void PrintFormattedTime(const char* label, time_t timestamp)
{
    struct tm local_time;
    if (localtime_r(&timestamp, &local_time) != nullptr)
    {
        cout << label
            << setfill('0')
            << setw(2) << local_time.tm_mday << "."
            << setw(2) << (local_time.tm_mon + 1) << "."
            << setw(4) << (local_time.tm_year + 1900) << " "
            << setw(2) << local_time.tm_hour << ":"
            << setw(2) << local_time.tm_min << ":"
            << setw(2) << local_time.tm_sec
            << setfill(' ') << '\n';
    }
    else
    {
        cerr << "Ошибка преобразования времени.\n";
    }
}


const char* GetShortFileName(const char* file_path)
{
    const char* last_slash = strrchr(file_path, '/');
    return (last_slash != nullptr) ? (last_slash + 1) : file_path;
}


bool IsTextFile(int file_descriptor)
{
    if (lseek(file_descriptor, 0, SEEK_SET) == -1)
    {
        return false;
    }

    const size_t buffer_size = 4096;
    unsigned char buffer[buffer_size];
    ssize_t bytes_read = 0;

    while ((bytes_read = read(file_descriptor, buffer, buffer_size)) > 0)
    {
        for (ssize_t i = 0; i < bytes_read; i++)
        {
            unsigned char byte = buffer[i];

            // Нулевой байт и непечатные управляющие символы указывают на нетекстовый файл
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

    if (bytes_read == -1)
    {
        return false;
    }

    // Возвращаем смещение в начало файла для последующего вывода
    return lseek(file_descriptor, 0, SEEK_SET) != -1;
}


void PrintInfo(char* FileName)
{
    if (FileName == nullptr || FileName[0] == '\0')
    {
        cerr << "Ошибка PrintInfo: не указано имя файла.\n";
        return;
    }


    // Используем statx для получения базовых метаданных и времени создания (btime)
    struct statx file_stat;
    if (statx(AT_FDCWD, FileName, AT_SYMLINK_NOFOLLOW, STATX_BASIC_STATS | STATX_BTIME, &file_stat) == -1)
    {
        cerr << "Ошибка получения информации о файле: " << strerror(errno) << '\n';
        return;
    }


    cout << "Имя файла: " << GetShortFileName(FileName) << '\n';


    // Размер файла в двоичных (1024) и десятичных (1000) единицах
    double size_in_bytes = static_cast<double>(file_stat.stx_size);
    cout << fixed << setprecision(2);
    cout << "Размер файла:\n";
    cout << "  " << file_stat.stx_size << " Б\n";
    cout << "  " << size_in_bytes / 1024.0 << " КиБ\n";
    cout << "  " << size_in_bytes / (1024.0 * 1024.0) << " МиБ\n";
    cout << "  " << size_in_bytes / 1000.0 << " КБ\n";
    cout << "  " << size_in_bytes / (1000.0 * 1000.0) << " МБ\n";


    // Системный тип файла в Linux
    cout << "Тип файла: ";
    if (S_ISREG(file_stat.stx_mode))
    {
        cout << "Обычный файл (regular file)\n";
    }
    else if (S_ISDIR(file_stat.stx_mode))
    {
        cout << "Каталог (directory)\n";
    }
    else if (S_ISLNK(file_stat.stx_mode))
    {
        cout << "Символическая ссылка (symbolic link)\n";
    }
    else if (S_ISCHR(file_stat.stx_mode))
    {
        cout << "Символьное устройство (character device)\n";
    }
    else if (S_ISBLK(file_stat.stx_mode))
    {
        cout << "Блочное устройство (block device)\n";
    }
    else if (S_ISFIFO(file_stat.stx_mode))
    {
        cout << "Именованный канал (FIFO/pipe)\n";
    }
    else if (S_ISSOCK(file_stat.stx_mode))
    {
        cout << "Сокет (socket)\n";
    }
    else
    {
        cout << "Неизвестный тип\n";
    }


    // Временные метки файла
    if (file_stat.stx_mask & STATX_BTIME)
    {
        PrintFormattedTime("Время создания: ", static_cast<time_t>(file_stat.stx_btime.tv_sec));
    }
    else
    {
        cout << "Время создания: не поддерживается файловой системой\n";
    }

    PrintFormattedTime("Время последнего доступа: ", static_cast<time_t>(file_stat.stx_atime.tv_sec));
    PrintFormattedTime("Время последнего изменения: ", static_cast<time_t>(file_stat.stx_mtime.tv_sec));
}


void PrintText(char* FileName)
{
    if (FileName == nullptr || FileName[0] == '\0')
    {
        cerr << "Ошибка PrintText: не указано имя файла.\n";
        return;
    }

    struct stat file_stat;
    if (stat(FileName, &file_stat) == -1)
    {
        cerr << "Ошибка доступа к файлу: " << strerror(errno) << '\n';
        return;
    }

    if (!S_ISREG(file_stat.st_mode))
    {
        cout << "\nФайл не является обычным текстовым файлом.\n";
        return;
    }


    int file_descriptor = open(FileName, O_RDONLY);
    if (file_descriptor == -1)
    {
        cerr << "Ошибка открытия файла: " << strerror(errno) << '\n';
        return;
    }


    if (!IsTextFile(file_descriptor))
    {
        cout << "\nФайл не является текстовым.\n";
        close(file_descriptor);
        return;
    }


    // Блочное чтение и вывод содержимого файла
    cout << "\nСодержимое файла:\n";
    const size_t buffer_size = 4096;
    char buffer[buffer_size];
    ssize_t bytes_read = 0;

    while ((bytes_read = read(file_descriptor, buffer, buffer_size)) > 0)
    {
        cout.write(buffer, bytes_read);
    }

    if (bytes_read == -1)
    {
        cerr << "\nОшибка чтения файла: " << strerror(errno) << '\n';
    }
    else
    {
        cout << '\n';
    }


    close(file_descriptor);
}


int main(int argc, char* argv[])
{
    setlocale(LC_CTYPE, "");


    if (argc != 2)
    {
        cerr << "Ошибка: передайте путь к файлу в качестве аргумента командной строки.\n";
        cerr << "Пример: " << argv[0] << " ./test.txt\n";
        return 1;
    }


    char* file_name = argv[1];

    PrintInfo(file_name);
    PrintText(file_name);

    return 0;
}