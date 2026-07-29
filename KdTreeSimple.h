#pragma once

#include <algorithm>
#include <span>

namespace KDTreeSimple {

	namespace detail {

		template <typename T>
		std::span<Node<T>> get_left(std::span<Node<T>> elements, size_t median_i) {
			return elements.subspan(0, median_i);
		}

		template <typename T>
		std::span<Node<T>> get_right(std::span<Node<T>> elements, size_t median_i) {
			return elements.subspan(median_i + 1, elements.size() - 1 - median_i);
		}

		template <typename T>
		void build_recursive(std::span<Node<T>> elements, int depth) {
			if (elements.empty()) return;

			size_t mid = elements.size() / 2;

			std::nth_element(elements.begin(), elements.begin() + mid, elements.end(),
				[](const Node<T>& a, const Node<T>& b) { return a.get_by_depth(depth) < b.get_by_depth(depth); });

			// Рекурсивно нарезаем и строим левую и правую части span
			build_recursive(get_left(elements, mid), depth + 1);
			build_recursive(get_right(elements, mid), depth + 1);
		}

	} // namespace detail

	// Публичный интерфейс принимает готовый span
	template <typename T>
	void build(std::span<Node<T>> elements) {
		detail::build_recursive(elements, 0);
	}

	template<T>
	struct QueryContext {
		T point;
		float radius2; // Клиент динамически сужает его в callback
	};

	namespace detail {

		template <typename T, typename F>
		bool query_recursive(std::span<const Node<T>> elements, int depth, QueryContext<T>& ctx, F& callback) {
			if (elements.empty()) return true;

			size_t mid = elements.size() / 2;

			const auto& current_node = elements[mid];

			if (!callback(current_node.data, ctx)) {
				return false; // Прерывание по требованию клиента
			}

			float q_val = ctx.point.detBydepth(depth);
			float node_val = current_node.detBydepth(depth);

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

			if (dist_to_plane * dist_to_plane < ctx.radius2) {
				if (!query_recursive(second_span, depth + 1, ctx, callback)) {
					return false;
				}
			}

			return true;
		}

	} // namespace detail

	// Публичный интерфейс query принимает константный span
	template <typename T, typename F>
	void query(std::span<const Node<T>> elements, QueryContext& ctx, F&& callback) {
		detail::query_recursive(elements, 0, ctx, callback);
	}

}
