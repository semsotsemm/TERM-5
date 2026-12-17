#include <iostream>
#include <Windows.h>
#include <iomanip>
#include <ctime>

using namespace std;

const int RAM_SIZE = 1024;
const int SWAP_SIZE = 2048;
const int PAGE_SIZE = 32;
const int RAM_FRAMES = RAM_SIZE / PAGE_SIZE;       // 32 кадра в ОЗУ
const int SWAP_FRAMES = SWAP_SIZE / PAGE_SIZE;     // 64 кадра в файле подкачки
const int PAGES_PER_THREAD = RAM_SIZE / PAGE_SIZE; // 32 виртуальные страницы на поток
const int THREAD_COUNT = 10;
const int CYCLE_TIME_MS = 1000;

int ram[RAM_SIZE];
int swap_file[SWAP_SIZE];

struct FrameInfo
{
	bool occupied;
	int owner_id;
	int virtual_page;
	ULONGLONG last_used;
};

struct PageTableEntry
{
	bool allocated;
	bool in_ram;
	int frame_index;
};

struct ThreadData
{
	int id;
	bool finished;
	int page_faults;
	ULONGLONG work_time_ms;
	ULONGLONG swap_time_ms;
};

FrameInfo ram_frames[RAM_FRAMES];
FrameInfo swap_frames[SWAP_FRAMES];
PageTableEntry page_tables[THREAD_COUNT][PAGES_PER_THREAD];
ThreadData threads_data[THREAD_COUNT];

HANDLE turn_events[THREAD_COUNT];
HANDLE step_done_event;
ULONGLONG access_counter = 0;

int GetRandom(int min_val, int max_val)
{
	return min_val + rand() % (max_val - min_val + 1);
}

int FindFreeRamFrame()
{
	for (int i = 0; i < RAM_FRAMES; i++)
	{
		if (!ram_frames[i].occupied)
		{
			return i;
		}
	}
	return -1;
}

int FindFreeSwapFrame()
{
	for (int i = 0; i < SWAP_FRAMES; i++)
	{
		if (!swap_frames[i].occupied)
		{
			return i;
		}
	}
	return -1;
}

int FindOldestRamFrame()
{
	int victim_idx = -1;
	ULONGLONG min_time = ULLONG_MAX;

	for (int i = 0; i < RAM_FRAMES; i++)
	{
		if (ram_frames[i].occupied && ram_frames[i].last_used < min_time)
		{
			min_time = ram_frames[i].last_used;
			victim_idx = i;
		}
	}
	return victim_idx;
}

bool SwapOut(int caller_id, bool use_delay)
{
	int ram_idx = FindOldestRamFrame();
	int swap_idx = FindFreeSwapFrame();

	if (ram_idx == -1 || swap_idx == -1)
	{
		return false;
	}

	if (use_delay)
	{
		int delay = GetRandom(300, 400);
		Sleep(delay);
		threads_data[caller_id].swap_time_ms += delay;
	}

	int ram_start = ram_idx * PAGE_SIZE;
	int swap_start = swap_idx * PAGE_SIZE;
	for (int i = 0; i < PAGE_SIZE; i++)
	{
		swap_file[swap_start + i] = ram[ram_start + i];
	}

	int victim_id = ram_frames[ram_idx].owner_id;
	int victim_vpage = ram_frames[ram_idx].virtual_page;

	page_tables[victim_id][victim_vpage].in_ram = false;
	page_tables[victim_id][victim_vpage].frame_index = swap_idx;

	swap_frames[swap_idx].occupied = true;
	swap_frames[swap_idx].owner_id = victim_id;
	swap_frames[swap_idx].virtual_page = victim_vpage;

	ram_frames[ram_idx].occupied = false;
	ram_frames[ram_idx].owner_id = -1;
	ram_frames[ram_idx].virtual_page = -1;

	return true;
}

bool SwapIn(int thread_id, int virtual_page)
{
	int swap_idx = page_tables[thread_id][virtual_page].frame_index;
	int ram_idx = FindFreeRamFrame();

	if (ram_idx == -1)
	{
		if (!SwapOut(thread_id, true))
		{
			return false;
		}
		ram_idx = FindFreeRamFrame();
	}

	int delay = GetRandom(300, 400);
	Sleep(delay);
	threads_data[thread_id].swap_time_ms += delay;

	int ram_start = ram_idx * PAGE_SIZE;
	int swap_start = swap_idx * PAGE_SIZE;
	for (int i = 0; i < PAGE_SIZE; i++)
	{
		ram[ram_start + i] = swap_file[swap_start + i];
	}

	swap_frames[swap_idx].occupied = false;
	swap_frames[swap_idx].owner_id = -1;
	swap_frames[swap_idx].virtual_page = -1;

	ram_frames[ram_idx].occupied = true;
	ram_frames[ram_idx].owner_id = thread_id;
	ram_frames[ram_idx].virtual_page = virtual_page;
	ram_frames[ram_idx].last_used = ++access_counter;

	page_tables[thread_id][virtual_page].in_ram = true;
	page_tables[thread_id][virtual_page].frame_index = ram_idx;

	return true;
}

int TranslateAddress(int thread_id, int virtual_addr)
{
	int vpage = virtual_addr / PAGE_SIZE;
	int offset = virtual_addr % PAGE_SIZE;

	if (vpage < 0 || vpage >= PAGES_PER_THREAD || !page_tables[thread_id][vpage].allocated)
	{
		return -1;
	}

	if (!page_tables[thread_id][vpage].in_ram)
	{
		threads_data[thread_id].page_faults++;
		if (!SwapIn(thread_id, vpage))
		{
			return -1;
		}
	}

	int ram_delay = GetRandom(30, 40);
	Sleep(ram_delay);

	int ram_idx = page_tables[thread_id][vpage].frame_index;
	ram_frames[ram_idx].last_used = ++access_counter;

	return ram_idx * PAGE_SIZE + offset;
}

void AllocateMemory(int thread_id, int elements_count, bool use_delay)
{
	int pages_needed = (elements_count + PAGE_SIZE - 1) / PAGE_SIZE;

	for (int p = 0; p < pages_needed; p++)
	{
		int free_vpage = -1;
		for (int i = 0; i < PAGES_PER_THREAD; i++)
		{
			if (!page_tables[thread_id][i].allocated)
			{
				free_vpage = i;
				break;
			}
		}

		if (free_vpage == -1)
		{
			break;
		}

		int ram_idx = FindFreeRamFrame();
		if (ram_idx == -1)
		{
			if (!SwapOut(thread_id, use_delay))
			{
				break;
			}
			ram_idx = FindFreeRamFrame();
		}

		ram_frames[ram_idx].occupied = true;
		ram_frames[ram_idx].owner_id = thread_id;
		ram_frames[ram_idx].virtual_page = free_vpage;
		ram_frames[ram_idx].last_used = ++access_counter;

		page_tables[thread_id][free_vpage].allocated = true;
		page_tables[thread_id][free_vpage].in_ram = true;
		page_tables[thread_id][free_vpage].frame_index = ram_idx;

		int phys_start = ram_idx * PAGE_SIZE;
		for (int j = 0; j < PAGE_SIZE; j++)
		{
			ram[phys_start + j] = thread_id * 1000 + free_vpage;
		}

		if (use_delay)
		{
			Sleep(GetRandom(30, 40));
		}
	}
}

void FreeMemory(int thread_id, int elements_count)
{
	int pages_to_free = (elements_count + PAGE_SIZE - 1) / PAGE_SIZE;

	for (int i = PAGES_PER_THREAD - 1; i >= 0 && pages_to_free > 0; i--)
	{
		if (page_tables[thread_id][i].allocated)
		{
			int frame_idx = page_tables[thread_id][i].frame_index;

			if (page_tables[thread_id][i].in_ram)
			{
				ram_frames[frame_idx].occupied = false;
				ram_frames[frame_idx].owner_id = -1;
				ram_frames[frame_idx].virtual_page = -1;
			}
			else
			{
				swap_frames[frame_idx].occupied = false;
				swap_frames[frame_idx].owner_id = -1;
				swap_frames[frame_idx].virtual_page = -1;
			}

			page_tables[thread_id][i].allocated = false;
			page_tables[thread_id][i].in_ram = false;
			page_tables[thread_id][i].frame_index = -1;
			pages_to_free--;
		}
	}
}

void FreeAllThreadMemory(int thread_id)
{
	FreeMemory(thread_id, RAM_SIZE);
}

void AccessRandomPage(int thread_id)
{
	int allocated_pages[PAGES_PER_THREAD];
	int count = 0;

	for (int i = 0; i < PAGES_PER_THREAD; i++)
	{
		if (page_tables[thread_id][i].allocated)
		{
			allocated_pages[count++] = i;
		}
	}

	if (count > 0)
	{
		int vpage = allocated_pages[GetRandom(0, count - 1)];
		int vaddr = vpage * PAGE_SIZE + GetRandom(0, PAGE_SIZE - 1);
		int paddr = TranslateAddress(thread_id, vaddr);

		if (paddr != -1)
		{
			ram[paddr] += 1;
		}
	}
}

void PrintStatistics(ULONGLONG app_time_ms, bool is_final)
{
	cout << "\n=========================================================================================\n";
	if (is_final)
	{
		cout << "ИТОГОВАЯ СТАТИСТИКА (время работы приложения: " << app_time_ms << " мс)\n";
	}
	else
	{
		cout << "ПРОМЕЖУТОЧНАЯ СТАТИСТИКА (время работы приложения: " << app_time_ms << " мс)\n";
	}
	cout << "=========================================================================================\n";
	cout << left << setw(8) << "Поток"
		<< setw(12) << "Статус"
		<< setw(14) << "ОЗУ (эл.)"
		<< setw(15) << "Swap (эл.)"
		<< setw(12) << "Промахи"
		<< setw(14) << "Работа (мс)"
		<< setw(14) << "Обмен (мс)" << '\n';
	cout << "-----------------------------------------------------------------------------------------\n";

	int total_ram = 0;
	int total_swap = 0;
	int total_faults = 0;

	for (int i = 0; i < THREAD_COUNT; i++)
	{
		int ram_used = 0;
		int swap_used = 0;

		for (int p = 0; p < PAGES_PER_THREAD; p++)
		{
			if (page_tables[i][p].allocated)
			{
				if (page_tables[i][p].in_ram)
				{
					ram_used += PAGE_SIZE;
				}
				else
				{
					swap_used += PAGE_SIZE;
				}
			}
		}

		total_ram += ram_used;
		total_swap += swap_used;
		total_faults += threads_data[i].page_faults;

		cout << left << setw(8) << i + 1
			<< setw(12) << (threads_data[i].finished ? "Завершён" : "Активен")
			<< setw(14) << ram_used
			<< setw(15) << swap_used
			<< setw(12) << threads_data[i].page_faults
			<< setw(14) << threads_data[i].work_time_ms
			<< setw(14) << threads_data[i].swap_time_ms << '\n';
	}

	cout << "-----------------------------------------------------------------------------------------\n";
	cout << "Всего занято в ОЗУ: " << total_ram << " / " << RAM_SIZE
		<< " | В Swap: " << total_swap << " / " << SWAP_SIZE
		<< " | Всего промахов: " << total_faults << '\n';
	cout << "=========================================================================================\n";
}

DWORD WINAPI ThreadWorker(LPVOID param)
{
	int id = *static_cast<int*>(param);

	while (true)
	{
		WaitForSingleObject(turn_events[id], INFINITE);

		ULONGLONG cycle_start = GetTickCount64();

		// Обращение к случайной своей странице (проверка преобразования адресов и подкачки)
		AccessRandomPage(id);

		// Выбор действия с вероятностями 40% / 40% / 20%
		int action = GetRandom(1, 100);
		if (action <= 40)
		{
			int alloc_size = GetRandom(64, 128);
			AllocateMemory(id, alloc_size, true);
		}
		else if (action <= 80)
		{
			int free_size = GetRandom(32, 64);
			FreeMemory(id, free_size);
		}
		else
		{
			FreeAllThreadMemory(id);
			threads_data[id].finished = true;
		}

		ULONGLONG elapsed = GetTickCount64() - cycle_start;
		if (elapsed < CYCLE_TIME_MS)
		{
			Sleep(static_cast<DWORD>(CYCLE_TIME_MS - elapsed));
		}

		threads_data[id].work_time_ms += (GetTickCount64() - cycle_start);

		SetEvent(step_done_event);

		if (threads_data[id].finished)
		{
			break;
		}
	}

	return 0;
}

int main()
{
	setlocale(LC_CTYPE, "Russian");
	srand(static_cast<unsigned int>(time(NULL)));

	// Инициализация таблиц кадров и страниц
	for (int i = 0; i < RAM_FRAMES; i++)
	{
		ram_frames[i] = { false, -1, -1, 0 };
	}
	for (int i = 0; i < SWAP_FRAMES; i++)
	{
		swap_frames[i] = { false, -1, -1, 0 };
	}

	HANDLE thread_handles[THREAD_COUNT];
	int thread_ids[THREAD_COUNT];
	step_done_event = CreateEvent(NULL, FALSE, FALSE, NULL);

	for (int i = 0; i < THREAD_COUNT; i++)
	{
		threads_data[i] = { i, false, 0, 0, 0 };
		thread_ids[i] = i;
		turn_events[i] = CreateEvent(NULL, FALSE, FALSE, NULL);

		for (int p = 0; p < PAGES_PER_THREAD; p++)
		{
			page_tables[i][p] = { false, false, -1 };
		}

		// Стартовое выделение разных объёмов памяти для каждого потока (64-160 элементов)
		AllocateMemory(i, GetRandom(64, 160), false);

		thread_handles[i] = CreateThread(NULL, 0, ThreadWorker, &thread_ids[i], 0, NULL);
	}

	cout << "Симуляция виртуальной памяти запущена (10 потоков)...\n";

	ULONGLONG app_start_time = GetTickCount64();
	ULONGLONG last_stat_time = app_start_time;

	// Планировщик: в каждый момент времени активен ровно один случайный поток
	while (true)
	{
		int active_threads[THREAD_COUNT];
		int active_count = 0;

		for (int i = 0; i < THREAD_COUNT; i++)
		{
			if (!threads_data[i].finished)
			{
				active_threads[active_count++] = i;
			}
		}

		if (active_count == 0)
		{
			break;
		}

		int next_thread = active_threads[GetRandom(0, active_count - 1)];
		SetEvent(turn_events[next_thread]);
		WaitForSingleObject(step_done_event, INFINITE);

		ULONGLONG now = GetTickCount64();
		if (now - last_stat_time >= 10000)
		{
			PrintStatistics(now - app_start_time, false);
			last_stat_time = now;
		}
	}

	WaitForMultipleObjects(THREAD_COUNT, thread_handles, TRUE, INFINITE);

	PrintStatistics(GetTickCount64() - app_start_time, true);

	for (int i = 0; i < THREAD_COUNT; i++)
	{
		CloseHandle(thread_handles[i]);
		CloseHandle(turn_events[i]);
	}
	CloseHandle(step_done_event);

	cout << "\nВсе потоки завершили работу. Нажмите Enter для выхода...\n";
	cin.get();

	return 0;
}