#include "AdminMonitor.h"

#include <chrono>
#include <conio.h>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <system_error>
#include <thread>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {

constexpr auto kPollInterval = std::chrono::milliseconds(300);

// system("cls")로 매번 새 프로세스를 띄우는 대신 콘솔 버퍼를 직접 지워
// 실시간 갱신 시 깜빡임과 오버헤드를 줄인다.
void ClearScreen() {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (hConsole == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(hConsole, &csbi)) {
        return;
    }
    DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
    COORD home = { 0, 0 };
    DWORD written = 0;
    FillConsoleOutputCharacter(hConsole, ' ', cellCount, home, &written);
    FillConsoleOutputAttribute(hConsole, csbi.wAttributes, cellCount, home, &written);
    SetConsoleCursorPosition(hConsole, home);
}

std::string CurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_s(&tm, &t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void Render(const ItemRepository& repo, const std::filesystem::path& dataFile) {
    ClearScreen();
    std::cout << "===== 데이터 모니터 (관리자 도구) =====\n"
        << "파일: " << std::filesystem::absolute(dataFile).string() << "\n"
        << "갱신 시각: " << CurrentTimestamp() << "\n"
        << "종료하려면 q 키를 누르세요.\n\n";

    const auto& items = repo.ReadAll();
    if (items.empty()) {
        std::cout << "저장된 데이터가 없습니다.\n";
        return;
    }

    std::cout << std::left << std::setw(6) << "ID" << std::setw(20) << "NAME" << "VALUE\n";
    std::cout << std::string(50, '-') << "\n";
    for (const auto& item : items) {
        std::cout << std::left << std::setw(6) << item.id << std::setw(20) << item.name << item.value << "\n";
    }
}

} // namespace

void RunAdminMonitor(ItemRepository& repo, const std::filesystem::path& dataFile) {
    std::filesystem::file_time_type lastWrite{};
    bool hasLastWrite = false;

    while (true) {
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 'q' || ch == 'Q' || ch == 27) {
                break;
            }
        }

        std::error_code ec;
        std::filesystem::file_time_type currentWrite{};
        if (std::filesystem::exists(dataFile)) {
            currentWrite = std::filesystem::last_write_time(dataFile, ec);
        }

        bool changed = !hasLastWrite || currentWrite != lastWrite;
        if (changed) {
            repo.Reload();
            Render(repo, dataFile);
            lastWrite = currentWrite;
            hasLastWrite = true;
        }

        std::this_thread::sleep_for(kPollInterval);
    }

    std::cout << "\n모니터링을 종료합니다.\n";
}
