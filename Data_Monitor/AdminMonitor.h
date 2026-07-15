#pragma once
#include <filesystem>

#include "ItemRepository.h"

// 저장된 데이터의 현재 상태를 콘솔에서 실시간으로 감시하는 관리자 도구.
// 데이터 파일이 변경될 때마다 화면을 갱신하며, q 키를 누르면 종료된다.
void RunAdminMonitor(ItemRepository& repo, const std::filesystem::path& dataFile);
