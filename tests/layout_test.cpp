#include "btop_layout.hpp"

#include <cassert>

namespace {
	void check_geometry(const Layout::Rows& rows, bool processes, int width, int height) {
		const auto panels = Layout::arrange(rows, processes, width, height);
		int area = 0;
		for (size_t i = 0; i < panels.size(); ++i) {
			const auto& panel = panels[i];
			const auto minimum = Layout::minimum(panel.name);
			assert(panel.x >= 1 and panel.y >= 1 + Layout::bar_rows);
			assert(panel.x + panel.width <= width + 1);
			assert(panel.y + panel.height <= height + 1);
			assert(panel.width >= minimum[0] and panel.height >= minimum[1]);
			area += panel.width * panel.height;
			if (panel.name == "proc") {
				assert(panel.y == 1 + Layout::bar_rows and panel.height == height - Layout::bar_rows);
				assert(panel.x + panel.width == width + 1);
			}
			for (size_t j = 0; j < i; ++j) {
				const auto& other = panels[j];
				assert(panel.x + panel.width <= other.x or other.x + other.width <= panel.x
					or panel.y + panel.height <= other.y or other.y + other.height <= panel.y);
			}
		}
		if (not panels.empty()) assert(area == width * (height - Layout::bar_rows));
	}
}

int main() {
	const auto dashboard = Layout::parse(Layout::dashboard);
	assert((dashboard == Layout::Rows{{"cpu", "gpu"}, {"mem", "disk"}, {"net"}}));
	assert((Layout::min_size(dashboard, false) == std::array<int, 2>{100, 25}));
	assert((Layout::min_size(dashboard, true) == std::array<int, 2>{144, 25}));
	const auto panels = Layout::arrange(dashboard, true, 144, 25);
	assert(panels[0].name == "proc" and panels[0].x == 101);
	assert(panels[1].name == "cpu" and panels[1].y == 2);
	assert(panels[2].name == "gpu" and panels[2].y == 2);
	assert(panels[3].name == "mem" and panels[3].y == 10);
	assert(panels[4].name == "disk" and panels[4].y == 10);
	assert(panels[5].name == "net" and panels[5].y == 20);

	for (const auto& invalid : {"", "/", "cpu/", "/gpu", "cpu,,gpu", "cpu,",
		"cpu/cpu", "cpu,unknown", "proc", "cpu proc", "cpu:0:default"}) {
		bool rejected = false;
		try {
			Layout::parse(invalid);
		}
		catch (const std::invalid_argument&) {
			rejected = true;
		}
		assert(rejected);
	}
	assert((Layout::visible(dashboard, "gpu net") == Layout::Rows{{"gpu"}, {"net"}}));
	assert((Layout::visible(Layout::parse("cpu/net"), "cpu mem gpu net proc")
		== Layout::Rows{{"cpu"}, {"net"}, {"mem"}, {"gpu"}}));
	assert(Layout::visible(dashboard, "proc").empty());

	const std::array<std::string, 6> names = {"cpu", "gpu", "mem", "disk", "net", "proc"};
	for (unsigned mask = 0; mask < 64; ++mask) {
		std::string boxes;
		for (size_t i = 0; i < names.size(); ++i)
			if (mask & (1u << i)) boxes += names[i] + " ";
		for (const auto& layout : {dashboard, Layout::parse("net,gpu/cpu/mem,disk"),
			Layout::parse("cpu/net"), Layout::parse("cpu,gpu,mem,disk,net")}) {
			const auto rows = Layout::visible(layout, boxes);
			const bool processes = mask & (1u << 5);
			const auto size = Layout::min_size(rows, processes);
			for (int extra = 0; extra < 25; ++extra)
				check_geometry(rows, processes, size[0] + extra, size[1] + extra);
		}
	}
	bool rejected_small_terminal = false;
	try {
		Layout::arrange(dashboard, true, 143, 25);
	}
	catch (const std::invalid_argument&) {
		rejected_small_terminal = true;
	}
	assert(rejected_small_terminal);
}
