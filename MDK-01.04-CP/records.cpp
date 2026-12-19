#include <windows.h>
#include <iostream>
#include <string>

bool CloseHandleChecked(HANDLE& h)
{
    if (h == INVALID_HANDLE_VALUE || h == nullptr)
    {
        return true;
    }

    HANDLE toClose = h;
    h = INVALID_HANDLE_VALUE;
    if (!CloseHandle(toClose))
    {
        const DWORD err = GetLastError();
        std::cout << "Ошибка CloseHandle. Код: " << err << '\n';
        return false;
    }
    return true;
}

bool IsValidRecordData(const std::string& text)
{
    if (text.size() != 8)
    {
        return false;
    }
    for (char ch : text)
    {
        if (ch < 'A' || ch > 'Z')
        {
            return false;
        }
    }
    return true;
}

int main()
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    std::string recordStr;
    std::cout << "Введите номер записи (1 или 2): ";
    if (!std::getline(std::cin, recordStr))
    {
        std::cout << "Ошибка чтения номера записи.\n";
        return 1;
    }

    int record = 0;
    if (recordStr == "1")
    {
        record = 1;
    }
    else if (recordStr == "2")
    {
        record = 2;
    }
    else
    {
        std::cout << "Ошибка ввода: номер записи должен быть 1 или 2.\n";
        return 1;
    }

    std::string data;
    std::cout << "Введите ровно 8 заглавных латинских букв (A-Z): ";
    if (!std::getline(std::cin, data))
    {
        std::cout << "Ошибка чтения строки.\n";
        return 1;
    }

    if (!IsValidRecordData(data))
    {
        std::cout << "Ошибка ввода: строка должна состоять ровно из 8 заглавных латинских букв (A-Z).\n";
        return 1;
    }

    HANDLE file = CreateFileW(
        L"records.txt",
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (file == INVALID_HANDLE_VALUE)
    {
        const DWORD err = GetLastError();
        std::cout << "Ошибка CreateFileW. Код: " << err << '\n';
        return 1;
    }

    const DWORD offset = static_cast<DWORD>((record - 1) * 8);
    OVERLAPPED region{};
    region.Offset = offset;

    const BOOL locked = LockFileEx(
        file,
        LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY,
        0,
        8,
        0,
        &region
    );

    if (!locked)
    {
        const DWORD err = GetLastError();
        std::cout << "Не удалось заблокировать запись " << record
            << ". Код ошибки: " << err << '\n';
        CloseHandleChecked(file);
        return 1;
    }

    std::cout << "Запись " << record << ": LOCKED\n";
    std::cout << "Нажмите Enter для записи и снятия блокировки...";
    std::string pause;
    std::getline(std::cin, pause);

    bool ok = true;

    LARGE_INTEGER position{};
    position.QuadPart = static_cast<LONGLONG>(offset);
    if (!SetFilePointerEx(file, position, nullptr, FILE_BEGIN))
    {
        const DWORD err = GetLastError();
        std::cout << "Ошибка SetFilePointerEx. Код: " << err << '\n';
        ok = false;
    }

    if (ok)
    {
        DWORD bytesWritten = 0;
        const BOOL writeOk = WriteFile(file, data.data(), 8, &bytesWritten, nullptr);
        if (!writeOk)
        {
            const DWORD err = GetLastError();
            std::cout << "Ошибка WriteFile. Код: " << err << '\n';
            ok = false;
        }
        else if (bytesWritten != 8)
        {
            std::cout << "Ошибка WriteFile: записано " << bytesWritten
                << " байт вместо 8.\n";
            ok = false;
        }
        else
        {
            std::cout << "Запись " << record << " успешно обновлена ("
                << bytesWritten << " байт): " << data << '\n';
        }
    }

    if (!UnlockFileEx(file, 0, 8, 0, &region))
    {
        const DWORD err = GetLastError();
        std::cout << "Ошибка UnlockFileEx. Код: " << err << '\n';
        ok = false;
    }
    else
    {
        std::cout << "Блокировка снята.\n";
    }

    if (!CloseHandleChecked(file))
    {
        ok = false;
    }

    return ok ? 0 : 1;
}