#pragma once

#include <algorithm>
#include <span>
#include <ranges>

namespace KDTreeSimple {

	namespace detail {

		template <typename T>
		std::span<T> get_left(std::span<T> elements, size_t median_i) {
			return elements.subspan(0, median_i);
		}

		template <typename T>
		std::span<T> get_right(std::span<T> elements, size_t median_i) {
			return elements.subspan(median_i + 1, elements.size() - 1 - median_i);
		}

		template <typename T>
		void build_recursive(std::span<T> elements, int depth) {
			if (elements.empty()) return;

			size_t mid = elements.size() / 2;

			std::nth_element(elements.begin(), elements.begin() + mid, elements.end(),
				[depth](const T& a, const T& b) { return a.get_by_depth(depth) < b.get_by_depth(depth); });

			// Рекурсивно нарезаем и строим левую и правую части span
			build_recursive(get_left(elements, mid), depth + 1);
			build_recursive(get_right(elements, mid), depth + 1);
		}

	} // namespace detail

	void build(std::ranges::contiguous_range auto&& elements) {
		// std::span автоматически создается из любого непрерывного контейнера
		detail::build_recursive(std::span{ elements }, 0);
	}

	template<class T>
	struct QueryContext {
		T point;
		float radiusSqr; // Клиент динамически сужает его в callback
	};

	namespace detail {

		template <typename T, typename F>
		bool query_recursive(std::span<const T> elements, int depth, QueryContext<T>& ctx, F& callback) {
			if (elements.empty()) return true;

			size_t mid = elements.size() / 2;

			const auto& current_node = elements[mid];

			if (!callback(current_node, ctx)) {
				return false; // Прерывание по требованию клиента
			}

			float q_val = ctx.point.get_by_depth(depth);
			float node_val = current_node.get_by_depth(depth);

			// Нарезаем span на левую и правую части с помощью хелперов
			auto left_span = get_left(elements, mid);
			auto right_span = get_right(elements, mid);

			// --- Шаг 2: ВЫБИРАЕМ ПРИОРИТЕТНУЮ ВЕТКУ ---
			auto first_span = (q_val < node_val) ? left_span : right_span;
			auto second_span = (q_val < node_val) ? right_span : left_span;

			// Идем в приоритетную ветку
			if (!query_recursive(first_span, depth + 1, ctx, callback)) {
				return false;
			}

			// --- Шаг 3: ПРОВЕРКА ВТОРОЙ ВЕТКИ НА ВХОЖДЕНИЕ ---
			float dist_to_plane = q_val - node_val;

			if (dist_to_plane * dist_to_plane < ctx.radiusSqr) {
				if (!query_recursive(second_span, depth + 1, ctx, callback)) {
					return false;
				}
			}

			return true;
		}

	} // namespace detail

	// Публичный интерфейс query принимает константный span
	template <typename T, typename F>
	void query(std::ranges::contiguous_range auto&& elements, QueryContext<T>& ctx, F&& callback) {
		detail::query_recursive(std::span<const T>{ elements }, 0, ctx, callback);
	}

}
