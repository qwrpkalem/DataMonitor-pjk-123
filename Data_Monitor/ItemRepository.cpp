#include "ItemRepository.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

using nlohmann::json;

ItemRepository::ItemRepository(std::filesystem::path filePath)
    : m_filePath(std::move(filePath)) {
    Load();
}

void ItemRepository::Load() {
    m_items.clear();

    if (!std::filesystem::exists(m_filePath)) {
        return;
    }

    std::ifstream in(m_filePath, std::ios::binary);
    if (!in) {
        throw std::runtime_error("데이터 파일을 열 수 없습니다: " + m_filePath.string());
    }

    json root;
    try {
        in >> root;
    } catch (const json::parse_error& e) {
        throw std::runtime_error(
            "데이터 파일 파싱에 실패했습니다: " + m_filePath.string() + " (" + e.what() + ")");
    }

    m_items = root.get<std::vector<Item>>();
}

void ItemRepository::Save() const {
    if (m_filePath.has_parent_path()) {
        std::filesystem::create_directories(m_filePath.parent_path());
    }

    // 임시 파일에 먼저 쓰고 원자적으로 rename하여, 저장 도중 프로그램이 종료되어도
    // 기존 데이터 파일이 손상되지 않도록 한다.
    std::filesystem::path tmpPath = m_filePath;
    tmpPath += ".tmp";

    {
        std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw std::runtime_error("임시 파일을 생성할 수 없습니다: " + tmpPath.string());
        }
        out << json(m_items).dump(4);
        if (!out) {
            throw std::runtime_error("데이터 저장 중 오류가 발생했습니다: " + tmpPath.string());
        }
    }

    std::filesystem::rename(tmpPath, m_filePath);
}

int ItemRepository::NextId() const {
    int maxId = 0;
    for (const auto& item : m_items) {
        maxId = std::max(maxId, item.id);
    }
    return maxId + 1;
}

Item ItemRepository::Create(const std::string& name, const std::string& value) {
    Item item{ NextId(), name, value };
    m_items.push_back(item);
    Save();
    return item;
}

std::optional<Item> ItemRepository::Read(int id) const {
    auto it = std::find_if(m_items.begin(), m_items.end(),
        [id](const Item& item) { return item.id == id; });
    if (it == m_items.end()) {
        return std::nullopt;
    }
    return *it;
}

const std::vector<Item>& ItemRepository::ReadAll() const {
    return m_items;
}

bool ItemRepository::Update(int id, const std::string& name, const std::string& value) {
    auto it = std::find_if(m_items.begin(), m_items.end(),
        [id](const Item& item) { return item.id == id; });
    if (it == m_items.end()) {
        return false;
    }
    it->name = name;
    it->value = value;
    Save();
    return true;
}

bool ItemRepository::Delete(int id) {
    auto it = std::find_if(m_items.begin(), m_items.end(),
        [id](const Item& item) { return item.id == id; });
    if (it == m_items.end()) {
        return false;
    }
    m_items.erase(it);
    Save();
    return true;
}

void ItemRepository::Reload() {
    Load();
}
