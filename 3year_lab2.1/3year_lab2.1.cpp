#include <windows.h>
#include <iostream>
#include <string>

CRITICAL_SECTION cs;
CRITICAL_SECTION cs_console;
int global_checksum = 0;
std::string text_data = "Cybersecurity";
int text_len;
int k_threads = 4;

struct ThreadParams {
    int id;
    int k;
};

DWORD WINAPI calcChecksum(LPVOID param) {
    ThreadParams* p = (ThreadParams*)param;
    int local_sum = 0;
    DWORD threadId = GetCurrentThreadId();

    for (int i = p->id; i < text_len; i += p->k) {
        unsigned char ch = text_data[i];
        local_sum += ch;

        EnterCriticalSection(&cs_console);
        std::cout << "[Поток ID: " << threadId << " | Номер: " << p->id
            << "] Шаг: обработка символа '" << ch << "' (код " << (int)ch
            << "). Локальная сумма: " << local_sum << std::endl;
        LeaveCriticalSection(&cs_console);
    }

    EnterCriticalSection(&cs);
    global_checksum = (global_checksum + local_sum) % 256;

    EnterCriticalSection(&cs_console);
    std::cout << "[Поток ID: " << threadId << " | Номер: " << p->id
        << "] Шаг: добавление локальной суммы к глобальной. Текущая общая сумма: "
        << global_checksum << std::endl;
    LeaveCriticalSection(&cs_console);
    LeaveCriticalSection(&cs);

    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");
    text_len = text_data.length();
    InitializeCriticalSection(&cs);
    InitializeCriticalSection(&cs_console);

    HANDLE* hThreads = new HANDLE[k_threads];
    ThreadParams* params = new ThreadParams[k_threads];

    for (int i = 0; i < k_threads; i++) {
        params[i].id = i;
        params[i].k = k_threads;
        hThreads[i] = CreateThread(NULL, 0, calcChecksum, &params[i], 0, NULL);
    }

    WaitForMultipleObjects(k_threads, hThreads, TRUE, INFINITE);

    std::cout << "Итоговая контрольная сумма: " << global_checksum << std::endl;

    for (int i = 0; i < k_threads; i++) {
        CloseHandle(hThreads[i]);
    }

    delete[] hThreads;
    delete[] params;
    DeleteCriticalSection(&cs);
    DeleteCriticalSection(&cs_console);

    return 0;
}