#include <filesystem>
#include <iostream>
#include <limits>
#include <string>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "AdminMonitor.h"
#include "ItemRepository.h"

namespace {

void PrintItem(const Item& item) {
    std::cout << "  [" << item.id << "] " << item.name << " = " << item.value << "\n";
}

void PrintAll(const ItemRepository& repo) {
    const auto& items = repo.ReadAll();
    if (items.empty()) {
        std::cout << "저장된 데이터가 없습니다.\n";
        return;
    }
    for (const auto& item : items) {
        PrintItem(item);
    }
}

int ReadInt() {
    int value;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "숫자를 입력해주세요: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return value;
}

std::string ReadLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

void PrintMenu() {
    std::cout << "\n===== 데이터 CRUD 메뉴 =====\n"
        << "1. 생성 (Create)\n"
        << "2. 전체 조회 (Read All)\n"
        << "3. 단건 조회 (Read)\n"
        << "4. 수정 (Update)\n"
        << "5. 삭제 (Delete)\n"
        << "6. 실시간 모니터링 (관리자 도구)\n"
        << "0. 종료\n"
        << "선택: ";
}

} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    const std::filesystem::path dataFile = "data.json";

    try {
        ItemRepository repo(dataFile);
        std::cout << "데이터 파일 로드 완료: " << std::filesystem::absolute(dataFile).string() << "\n";

        bool running = true;
        while (running) {
            PrintMenu();
            int choice = ReadInt();

            switch (choice) {
            case 1: {
                std::string name = ReadLine("이름: ");
                std::string value = ReadLine("값: ");
                Item created = repo.Create(name, value);
                std::cout << "생성되었습니다.\n";
                PrintItem(created);
                break;
            }
            case 2: {
                PrintAll(repo);
                break;
            }
            case 3: {
                std::cout << "조회할 id: ";
                int id = ReadInt();
                auto found = repo.Read(id);
                if (found) {
                    PrintItem(*found);
                } else {
                    std::cout << "id " << id << " 데이터를 찾을 수 없습니다.\n";
                }
                break;
            }
            case 4: {
                std::cout << "수정할 id: ";
                int id = ReadInt();
                std::string name = ReadLine("새 이름: ");
                std::string value = ReadLine("새 값: ");
                if (repo.Update(id, name, value)) {
                    std::cout << "수정되었습니다.\n";
                } else {
                    std::cout << "id " << id << " 데이터를 찾을 수 없습니다.\n";
                }
                break;
            }
            case 5: {
                std::cout << "삭제할 id: ";
                int id = ReadInt();
                if (repo.Delete(id)) {
                    std::cout << "삭제되었습니다.\n";
                } else {
                    std::cout << "id " << id << " 데이터를 찾을 수 없습니다.\n";
                }
                break;
            }
            case 6: {
                RunAdminMonitor(repo, dataFile);
                break;
            }
            case 0:
                running = false;
                break;
            default:
                std::cout << "잘못된 선택입니다.\n";
                break;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "오류: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
