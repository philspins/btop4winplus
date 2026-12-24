#pragma once

#include <algorithm>
#include <array>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace Layout {
	using Rows = std::vector<std::vector<std::string>>;
	inline const std::string dashboard = "cpu,gpu/mem,disk/net";
	//? Rows reserved at the very top for the menu / preset / refresh title bar
	inline constexpr int bar_rows = 1;

	struct Panel {
		std::string name;
		int x, y, width, height;
	};

	inline std::array<int, 2> minimum(const std::string& name) {
		if (name == "cpu") return {50, 8};
		if (name == "gpu") return {50, 8};
		if (name == "mem") return {36, 10};
		if (name == "disk") return {36, 6};
		if (name == "net") return {36, 6};
		if (name == "proc") return {44, 16};
		throw std::invalid_argument("Unknown layout panel: " + name);
	}

	inline Rows parse(const std::string& value) {
		Rows rows;
		std::vector<std::string> seen;
		size_t start = 0;
		do {
			const auto end = value.find('/', start);
			const auto row = value.substr(start, end == std::string::npos ? end : end - start);
			std::vector<std::string> columns;
			size_t column = 0;
			do {
				const auto next = row.find(',', column);
				const auto name = row.substr(column, next == std::string::npos ? next : next - column);
				if (name == "proc")
					throw std::invalid_argument("Proc is a sidebar; toggle it with key 4.");
				minimum(name);
				if (std::find(seen.begin(), seen.end(), name) != seen.end())
					throw std::invalid_argument("Duplicate layout panel: " + name);
				seen.push_back(name);
				columns.push_back(name);
				if (next == std::string::npos) break;
				column = next + 1;
			} while (true);
			rows.push_back(columns);
			if (end == std::string::npos) break;
			start = end + 1;
		} while (true);
		return rows;
	}

	inline Rows visible(const Rows& configured, const std::string& boxes) {
		std::istringstream input(boxes);
		std::vector<std::string> enabled;
		for (std::string name; input >> name;) enabled.push_back(name);
		Rows rows;
		std::vector<std::string> placed;
		for (const auto& row : configured) {
			std::vector<std::string> columns;
			for (const auto& name : row) {
				if (std::find(enabled.begin(), enabled.end(), name) != enabled.end()) {
					columns.push_back(name);
					placed.push_back(name);
				}
			}
			if (not columns.empty()) rows.push_back(columns);
		}
		for (const auto& name : enabled) {
			minimum(name);
			if (name != "proc" and std::find(placed.begin(), placed.end(), name) == placed.end())
				rows.push_back({name});
		}
		return rows;
	}

	inline std::array<int, 2> min_size(const Rows& rows, bool processes) {
		int width = 0, height = 0;
		for (const auto& row : rows) {
			int row_width = 0, row_height = 0;
			for (const auto& name : row) {
				const auto size = minimum(name);
				row_width += size[0];
				row_height = std::max(row_height, size[1]);
			}
			width = std::max(width, row_width);
			height += row_height;
		}
		if (processes) {
			width += minimum("proc")[0];
			height = std::max(height, minimum("proc")[1]);
		}
		return {width, height + bar_rows};
	}

	//? How much of any spare terminal height a row gets: graph heavy rows (cpu, gpu) take the most, then net, then the rest
	inline int row_weight(const std::vector<std::string>& row) {
		int weight = 2;
		for (const auto& name : row) {
			if (name == "cpu" or name == "gpu") return 4;
			if (name == "net") weight = 3;
		}
		return weight;
	}

	inline std::vector<Panel> arrange(const Rows& rows, bool processes, int width, int height) {
		const auto required = min_size(rows, processes);
		if (width < required[0] or height < required[1])
			throw std::invalid_argument("Terminal too small for layout.");
		std::vector<Panel> panels;
		const int usable = height - bar_rows;
		const int top = 1 + bar_rows;
		const int sidebar = processes ? (rows.empty() ? width : std::max(44, width / 3)) : 0;
		const int main_width = std::max(width - sidebar, required[0] - (processes ? 44 : 0));
		if (processes) panels.push_back({"proc", main_width + 1, top, width - main_width, usable});
		// With only processes visible, the sidebar occupies the whole terminal.
		if (rows.empty()) {
			if (processes) panels[0] = {"proc", 1, top, width, usable};
			return panels;
		}
		const int extra_height = height - min_size(rows, false)[1];
		std::vector<int> bonus;
		int total_weight = 0, handed_out = 0;
		for (const auto& row : rows) total_weight += row_weight(row);
		for (const auto& row : rows) {
			bonus.push_back(extra_height * row_weight(row) / total_weight);
			handed_out += bonus.back();
		}
		for (size_t i = 0; handed_out < extra_height; i = (i + 1) % bonus.size(), ++handed_out) bonus[i]++;
		int y = top, row_index = 0;
		for (const auto& row : rows) {
			int row_min_width = 0, row_min_height = 0;
			for (const auto& name : row) {
				const auto size = minimum(name);
				row_min_width += size[0];
				row_min_height = std::max(row_min_height, size[1]);
			}
			const int row_height = row_min_height + bonus[row_index++];
			int x = 1, column = 0;
			const int extra = main_width - row_min_width;
			//? Panels in a row share the width equally so columns line up between rows, unless one would end up under its minimum
			const int count = static_cast<int>(row.size());
			bool equal = true;
			for (const auto& name : row)
				if (main_width / count < minimum(name)[0]) equal = false;
			for (const auto& name : row) {
				const int panel_width = equal
					? main_width / count + (column++ < main_width % count ? 1 : 0)
					: minimum(name)[0] + extra / count + (column++ < extra % count ? 1 : 0);
				panels.push_back({name, x, y, panel_width, row_height});
				x += panel_width;
			}
			y += row_height;
		}
		return panels;
	}
}
