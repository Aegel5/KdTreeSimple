#include "KdTreeSimple.h"

#include <iostream>
#include <vector>
#include <random>
#include <cmath>
#include <limits>
#include <algorithm>
#include <cassert>



// Игровой объект для теста
struct GameUnit {
    float x, y;
    int id;

    // Обязательный контракт для KD-дерева
    float get_by_depth(int depth) const {
        return (depth % 2 == 0) ? x : y;
    }
};

int main() {
    setlocale(LC_ALL, "en_US.utf8");
    // Настройка генератора случайных чисел
    std::mt19937 rng(99); // Фиксированный сид для воспроизводимости тестов
    std::uniform_real_distribution<float> dist(0.0f, 100.0f);

    const int NUM_POINTS = 1000;
    std::vector<GameUnit> tree_nodes;
    tree_nodes.reserve(NUM_POINTS);

    for (int i = 0; i < NUM_POINTS; ++i) {
        tree_nodes.push_back({ GameUnit{ dist(rng), dist(rng), i } });
    }

    // -------------------------------------------------------------------------
    // ФАЗА 1: Сборка KD-дерева in-place
    // -------------------------------------------------------------------------
    std::cout << "[BUILD] Building KD-Tree for " << NUM_POINTS << " points in-place...\n";
    KDTreeSimple::build(tree_nodes);
    std::cout << "[BUILD] Done.\n\n";

    // Точка запроса (ищем вокруг центра карты)
    GameUnit query_point{ 50.0f, 50.0f, -1 };


    // -------------------------------------------------------------------------
    // СЦЕНАРИЙ 1: Поиск строго ближайшего соседа (Nearest Neighbor) + Верификация
    // -------------------------------------------------------------------------
    std::cout << "[TEST 1] Searching for Nearest Neighbor...\n";
    
    // Настраиваем контекст с бесконечным начальным радиусом
    KDTreeSimple::QueryContext<GameUnit> nn_ctx{ query_point, std::numeric_limits<float>::infinity() };
    const GameUnit* kd_best_unit = nullptr;
    int visited_nodes_count = 0;

    KDTreeSimple::query(tree_nodes, nn_ctx,
        [&](const GameUnit& unit, auto& ctx) {
            visited_nodes_count++;
            
            // Клиент сам знает, что это 2D, делает быстрый x - x
            float dx = unit.x - ctx.point.x;
            float dy = unit.y - ctx.point.y;
            float current_dist_sq = dx * dx + dy * dy;

            if (current_dist_sq < ctx.radiusSqr) {
                ctx.radiusSqr = current_dist_sq; // СУЖАЕМ РАДИУС НА ЛЕТУ!
                kd_best_unit = &unit;
            }
            return true; // Продолжаем обход
        }
    );

    // Верификация: ищем "в лоб" честным линейным перебором O(N) для проверки корректности
    const GameUnit* brute_best_unit = nullptr;
    float brute_best_dist_sq = std::numeric_limits<float>::infinity();
    for (const auto& node : tree_nodes) {
        float dx = node.x - query_point.x;
        float dy = node.y - query_point.y;
        float d_sq = dx * dx + dy * dy;
        if (d_sq < brute_best_dist_sq) {
            brute_best_dist_sq = d_sq;
            brute_best_unit = &node;
        }
    }

    std::cout << "-> KD-Tree found Unit ID: " << (kd_best_unit ? kd_best_unit->id : -1) 
              << " at dist: " << std::sqrt(nn_ctx.radiusSqr) << "\n";
    std::cout << "-> Brute Force found ID: " << brute_best_unit->id 
              << " at dist: " << std::sqrt(brute_best_dist_sq) << "\n";
    std::cout << "-> Visited " << visited_nodes_count << " nodes out of " << NUM_POINTS << " (Эффективность отсечения!)\n";
    
    // Математическая проверка совпадения результатов
    assert(kd_best_unit != nullptr && brute_best_unit != nullptr);
    assert(kd_best_unit->id == brute_best_unit->id);
    std::cout << "[SUCCESS] Nearest Neighbor test passed successfully!\n\n";


    // -------------------------------------------------------------------------
    // СЦЕНАРИЙ 2: Сбор всех объектов в фиксированном радиусе (Range Query) + Верификация
    // -------------------------------------------------------------------------
    std::cout << "[TEST 2] Gathering all units within radius 15.0...\n";

    float target_radius = 15.0f;
    KDTreeSimple::QueryContext<GameUnit> range_ctx{ query_point, target_radius * target_radius };
    std::vector<GameUnit> units_in_range;
    int range_visited_nodes_count = 0;

    KDTreeSimple::query(tree_nodes, range_ctx,
        [&](const GameUnit& unit, auto& ctx) {
            range_visited_nodes_count++; // Считаем, сколько раз дерево вызвало callback

            float dx = unit.x - ctx.point.x;
            float dy = unit.y - ctx.point.y;
            float current_dist_sq = dx * dx + dy * dy;

            // Радиус НЕ поджимаем, так как нам нужны ВСЕ объекты в этой сфере
            if (current_dist_sq < ctx.radiusSqr) {
                units_in_range.push_back(unit);
            }
            return true; // Продолжаем обход, пока дерево не отсечет все ветки
        }
    );

    // Верификация: собираем объекты "в лоб" честным линейным перебором O(N)
    std::vector<GameUnit> brute_units_in_range;
    float r_sq = target_radius * target_radius;
    for (const auto& node : tree_nodes) {
        float dx = node.x - query_point.x;
        float dy = node.y - query_point.y;
        if ((dx * dx + dy * dy) < r_sq) {
            brute_units_in_range.push_back(node);
        }
    }

    // Сортируем оба массива по ID, чтобы сравнить их содержимое поэлементно
    auto sort_by_id = [](const GameUnit& a, const GameUnit& b) { return a.id < b.id; };
    std::sort(units_in_range.begin(), units_in_range.end(), sort_by_id);
    std::sort(brute_units_in_range.begin(), brute_units_in_range.end(), sort_by_id);

    std::cout << "-> KD-Tree found " << units_in_range.size() << " units inside radius 15.0.\n";
    std::cout << "-> Brute Force found " << brute_units_in_range.size() << " units inside radius 15.0.\n";
    std::cout << "-> Visited " << range_visited_nodes_count << " nodes out of " << NUM_POINTS
        << " (" << (100.0f * (NUM_POINTS - range_visited_nodes_count) / NUM_POINTS) << "% веток успешно отсечено!)\n";

    // Жесткая проверка на идентичность результатов
    assert(units_in_range.size() == brute_units_in_range.size());
    for (size_t i = 0; i < units_in_range.size(); ++i) {
        assert(units_in_range[i].id == brute_units_in_range[i].id);
    }

    std::cout << "[SUCCESS] Range query test passed successfully!\n\n";



    // -------------------------------------------------------------------------
    // СЦЕНАРИЙ 3: Ранний выход (Raycast / Проверка наличия хоть одной цели рядом)
    // -------------------------------------------------------------------------
    std::cout << "[TEST 3] Checking if ANY unit exists within radius 5.0 (Early Stop Test)...\n";
    
    float alert_radius = 5.0f;
    KDTreeSimple::QueryContext<GameUnit> alert_ctx{ query_point, alert_radius * alert_radius };
    bool any_unit_nearby = false;
    int early_stop_visits = 0;

    KDTreeSimple::query(tree_nodes, alert_ctx,
        [&](const GameUnit& unit, auto& ctx) {
            early_stop_visits++;
            float dx = unit.x - ctx.point.x;
            float dy = unit.y - ctx.point.y;
            float current_dist_sq = dx * dx + dy * dy;

            if (current_dist_sq < ctx.radiusSqr) {
                any_unit_nearby = true;
                return false; // КЛИЕНТ ОСТАНАВЛИВАЕТ ОБХОД МГНОВЕННО! Нам достаточно одного факта
            }
            return true;
        }
    );

    std::cout << "-> Is any unit nearby? " << (any_unit_nearby ? "YES" : "NO") << "\n";
    std::cout << "-> Visited only " << early_stop_visits << " nodes before breaking out.\n";
    std::cout << "[SUCCESS] Early stop test completed.\n";

    return 0;
}
