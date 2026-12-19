#include <windows.h>
#include <iostream>

bool CloseHandleChecked(HANDLE& h, const char* name)
{
    if (h == INVALID_HANDLE_VALUE || h == nullptr)
    {
        return true;
    }

    HANDLE toClose = h;
    h = INVALID_HANDLE_VALUE;
    if (!CloseHandle(toClose))
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка CloseHandle(" << name << "). Код: " << err << '\n';
        return false;
    }
    return true;
}

void ReadFourBytesAt(HANDLE hFile, LONGLONG offset, const char* label)
{
    std::cout << label << " (смещение " << offset << "): ";

    LARGE_INTEGER position{};
    position.QuadPart = offset;
    if (!SetFilePointerEx(hFile, position, nullptr, FILE_BEGIN))
    {
        DWORD err = GetLastError();
        std::cout << "ОШИБКА SetFilePointerEx, код: " << err << '\n';
        return;
    }

    char buffer[4]{};
    DWORD bytesRead = 0;
    BOOL ok = ReadFile(hFile, buffer, 4, &bytesRead, nullptr);
    if (!ok)
    {
        DWORD err = GetLastError();
        std::cout << "ОТКАЗ ReadFile, код ошибки: " << err << '\n';
        return;
    }

    std::cout << "УСПЕХ, прочитано байт: " << bytesRead << ", данные: ";
    std::cout.write(buffer, bytesRead);
    std::cout << '\n';
}

int main()
{
    SetConsoleOutputCP(1251);

    const wchar_t* path = L"range_demo.txt";
    const DWORD shareRW = FILE_SHARE_READ | FILE_SHARE_WRITE;

    // === Задание 1А: оба дескриптора с FILE_SHARE_READ | FILE_SHARE_WRITE ===
    std::cout << "=== Опыт 1А: у a и b стоит FILE_SHARE_READ | FILE_SHARE_WRITE ===\n";
    HANDLE a = CreateFileW(
        path,
        GENERIC_READ | GENERIC_WRITE,
        shareRW,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (a == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка открытия a. Код: " << err << '\n';
        return 1;
    }

    HANDLE b = CreateFileW(
        path,
        GENERIC_READ,
        shareRW,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (b == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка открытия b. Код: " << err << '\n';
        CloseHandleChecked(a, "a");
        return 1;
    }

    std::cout << "Оба открытия (a и b) прошли успешно.\n";
    bool closedB = CloseHandleChecked(b, "b (1А)");
    bool closedA = CloseHandleChecked(a, "a (1А)");
    if (!closedB || !closedA)
    {
        return 1;
    }

    // === Задание 1Б: у b только FILE_SHARE_READ ===
    std::cout << "\n=== Опыт 1Б: у b только FILE_SHARE_READ ===\n";
    a = CreateFileW(
        path,
        GENERIC_READ | GENERIC_WRITE,
        shareRW,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (a == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка открытия a. Код: " << err << '\n';
        return 1;
    }

    b = CreateFileW(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (b == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        std::cout << "Второе открытие (b) ОТКЛОНЕНО. Код ошибки: " << err << '\n';
    }
    else
    {
        std::cout << "Второе открытие (b) прошло успешно.\n";
        if (!CloseHandleChecked(b, "b (1Б)"))
        {
            CloseHandleChecked(a, "a (1Б)");
            return 1;
        }
    }

    if (!CloseHandleChecked(a, "a (1Б)"))
    {
        return 1;
    }

    // === Задания 2 и 3: возврат исходных флагов, блокировка [0, 8) и три чтения ===
    std::cout << "\n=== Задания 2 и 3: блокировка [0, 8) и три опыта чтения ===\n";
    a = CreateFileW(
        path,
        GENERIC_READ | GENERIC_WRITE,
        shareRW,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (a == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка повторного открытия a. Код: " << err << '\n';
        return 1;
    }

    b = CreateFileW(
        path,
        GENERIC_READ,
        shareRW,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (b == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка повторного открытия b. Код: " << err << '\n';
        CloseHandleChecked(a, "a");
        return 1;
    }

    OVERLAPPED lockRegion{};
    const DWORD flags = LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY;
    BOOL locked = LockFileEx(a, flags, 0, 8, 0, &lockRegion);
    if (!locked)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка LockFileEx. Код: " << err << '\n';
        CloseHandleChecked(b, "b");
        CloseHandleChecked(a, "a");
        return 1;
    }
    std::cout << "Блокировка [0, 8) через дескриптор a установлена.\n";

    // Опыт 1: блокировка действует, смещение 2
    ReadFourBytesAt(b, 2, "Опыт 1 (блокировка действует)");

    // Опыт 2: блокировка действует, смещение 8
    ReadFourBytesAt(b, 8, "Опыт 2 (блокировка действует)");

    // Снятие блокировки после первых двух попыток чтения
    BOOL unlocked = UnlockFileEx(a, 0, 8, 0, &lockRegion);
    if (!unlocked)
    {
        DWORD err = GetLastError();
        std::cout << "Ошибка UnlockFileEx. Код: " << err
            << ". Третий опыт остановлен.\n";
        CloseHandleChecked(b, "b");
        CloseHandleChecked(a, "a");
        return 1;
    }
    std::cout << "Блокировка [0, 8) снята.\n";

    // Опыт 3: блокировка снята, смещение 2
    ReadFourBytesAt(b, 2, "Опыт 3 (блокировка снята)");

    closedB = CloseHandleChecked(b, "b");
    closedA = CloseHandleChecked(a, "a");
    if (!closedB || !closedA)
    {
        return 1;
    }

    return 0;
}