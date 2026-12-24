/* Copyright 2021 Aristocratos (jakob@qvantnet.com)

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

	   http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.

indent = tab
tab-size = 4
*/

#pragma warning (disable : 4455)

#include <array>
#include <algorithm>
#include <cmath>
#include <ranges>

#include <btop_draw.hpp>
#include <btop_layout.hpp>
#include <btop_config.hpp>
#include <btop_theme.hpp>
#include <btop_shared.hpp>
#include <btop_tools.hpp>
#include <btop_input.hpp>
#include <btop_menu.hpp>


using 	std::round, std::views::iota, std::string_literals::operator""s, std::clamp, std::array, std::floor, std::max, std::min,
		std::to_string, std::cmp_equal, std::cmp_less, std::cmp_greater, std::cmp_less_equal;

using namespace Tools;
namespace rng = std::ranges;

namespace Symbols {
	const string meter = "■";

	const array<string, 10> superscript = { "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹" };

	const unordered_flat_map<string, vector<string>> graph_symbols = {
		{ "braille_up", {
			" ", "⢀", "⢠", "⢰", "⢸",
			"⡀", "⣀", "⣠", "⣰", "⣸",
			"⡄", "⣄", "⣤", "⣴", "⣼",
			"⡆", "⣆", "⣦", "⣶", "⣾",
			"⡇", "⣇", "⣧", "⣷", "⣿"
		}},
		{"braille_down", {
			" ", "⠈", "⠘", "⠸", "⢸",
			"⠁", "⠉", "⠙", "⠹", "⢹",
			"⠃", "⠋", "⠛", "⠻", "⢻",
			"⠇", "⠏", "⠟", "⠿", "⢿",
			"⡇", "⡏", "⡟", "⡿", "⣿"
		}},
		{"block_up", {
			" ", " ", " ", "▐", "▐",
			" ", "▄", "▄", "▐", "▐",
			" ", "▄", "▄", "▐", "▐",
			"▌", "▌", "▌", "█", "█",
			"▌", "▌", "▌", "█", "█"
		}},
		{"block_down", {
			" ", " ", " ", "▐", "▐",
			" ", "▀", "▀", "▐", "▐",
			" ", "▀", "▀", "▐", "▐",
			"▌", "▌", "▌", "█", "█",
			"▌", "▌", "▌", "█", "█"
		}},
		{"tty_up", {
			" ", "░", "░", "▒", "▒",
			"░", "░", "▒", "▒", "█",
			"░", "▒", "▒", "▒", "█",
			"▒", "▒", "▒", "█", "█",
			"▒", "█", "█", "█", "█"
		}},
		{"tty_down", {
			" ", "░", "░", "▒", "▒",
			"░", "░", "▒", "▒", "█",
			"░", "▒", "▒", "▒", "█",
			"▒", "▒", "▒", "█", "█",
			"▒", "█", "█", "█", "█"
		}}
	};

}

namespace Draw {

	string banner_gen(int y, int x, bool centered, bool redraw) {
		static string banner;
		static size_t width = 0;
		if (redraw) banner.clear();
		if (banner.empty()) {
			string b_color, bg, fg, oc, letter;
			auto& lowcolor = Config::getB("lowcolor");
			auto& tty_mode = Config::getB("tty_mode");
			for (size_t z = 0; const auto& line : Global::Banner_src) {
				if (const auto w = ulen(line[1]); w > width) width = w;
				if (tty_mode) {
					fg = (z > 2) ? "\x1b[31m" : "\x1b[91m";
					bg = (z > 2) ? "\x1b[90m" : "\x1b[37m";
				}
				else {
					fg = Theme::hex_to_color(line[0], lowcolor);
					int bg_i = 120 - z * 12;
					bg = Theme::dec_to_color(bg_i, bg_i, bg_i, lowcolor);
				}
				for (size_t i = 0; i < line[1].size(); i += 3) {
					if (line[1][i] == ' ') {
						letter = ' ';
						i -= 2;
					}
					else
						letter = line[1].substr(i, 3);

					b_color = (letter == "█") ? fg : bg;
					if (b_color != oc) banner += b_color;
					banner += letter;
					oc = b_color;
				}
				if (++z < Global::Banner_src.size()) banner += Mv::l(ulen(line[1])) + Mv::d(1);
			}
			banner += Mv::u(5) + Mv::r(5) + Global::fg_green + "(4win)";
			banner += Mv::d(5) + Mv::r(7 - Global::Version.size())
					+ (Theme::colors.contains("main_fg") ? Theme::c("main_fg") : Fx::fg_grey) + Fx::b + Fx::i + "v" + Global::Version + Fx::reset;
		}
		if (redraw) return "";
		return (centered ? Mv::to(y, Term::width / 2 - width / 2) : Mv::to(y, x)) + banner;
	}

	TextEdit::TextEdit() {}
	TextEdit::TextEdit(string text, bool numeric) : numeric(numeric), text(text) {
		pos = this->text.size();
		upos = ulen(this->text);
	}

	bool TextEdit::command(const string& key) {
		if (key == "left" and upos > 0) {
			upos--;
			pos = uresize(text, upos).size();
		}
		else if (key == "right" and pos < text.size()) {
			upos++;
			pos = uresize(text, upos).size();
		}
		else if (key == "home" and pos > 0) {
			pos = upos = 0;
		}
		else if (key == "end" and pos < text.size()) {
			pos = text.size();
			upos = ulen(text);
		}
		else if (key == "backspace" and pos > 0) {
			if (pos == text.size()) {
				text = uresize(text, --upos);
				pos = text.size();
			}
			else {
				const string first = uresize(text, --upos);
				pos = first.size();
				text = first + luresize(text.substr(pos), ulen(text) - upos - 1);
			}
		}
		else if (key == "delete" and pos < text.size()) {
			const string first = uresize(text, upos + 1);
			text = uresize(first, ulen(first) - 1) + text.substr(first.size());
		}
		else if (key == "space" and not numeric) {
			text.insert(pos++, 1, ' ');
			upos++;
		}
		else if (ulen(key) == 1 and text.size() < text.max_size() - 20) {
			if (numeric and not isint(key)) return false;
			if (key.size() == 1) {
				text.insert(pos++, 1, key.at(0));
				upos++;
			}
			else {
				const string first = uresize(text, upos) + key;
				text = first + text.substr(pos);
				upos++;
				pos = first.size();
			}
		}
		else
			return false;

		return true;
	}

	string TextEdit::operator()(const size_t limit) {
		if (limit > 0 and ulen(text) + 1 > limit) {
			try {
				const size_t half = (size_t)round((double)limit / 2);
				string first;

				if (upos + half > ulen(text))
					first = luresize(text.substr(0, pos), limit - (ulen(text) - upos));
				else if (upos - half < 1)
					first = text.substr(0, pos);
				else
					first = luresize(text.substr(0, pos), half);

				return first + Fx::bl + "█" + Fx::ubl + uresize(text.substr(pos), limit - ulen(first));
			}
			catch (const std::exception& e) {
				Logger::error("In TextEdit::operator() : " + (string)e.what());
			}
		}
		return text.substr(0, pos) + Fx::bl + "█" + Fx::ubl + text.substr(pos);
	}

	void TextEdit::clear() {
		this->text.clear();
	}

	string createBox(const int x, const int y, const int width, const int height, string line_color, const bool fill, const string title, const string title2, const int num) {
		string out;
		if (line_color.empty()) line_color = Theme::c("div_line");
		const auto& tty_mode = Config::getB("tty_mode");
		const auto& rounded = Config::getB("rounded_corners");
		const string numbering = (num == 0) ? "" : Theme::c("hi_fg") + (tty_mode ? std::to_string(num) : Symbols::superscript.at(clamp(num, 0, 9)));
		const auto& right_up = (tty_mode or not rounded ? Symbols::right_up : Symbols::round_right_up);
		const auto& left_up = (tty_mode or not rounded ? Symbols::left_up : Symbols::round_left_up);
		const auto& right_down = (tty_mode or not rounded ? Symbols::right_down : Symbols::round_right_down);
		const auto& left_down = (tty_mode or not rounded ? Symbols::left_down : Symbols::round_left_down);

		out = Fx::reset + line_color;

		//? Draw horizontal lines
		for (const int& hpos : {y, y + height - 1}) {
			out += Mv::to(hpos, x) + Symbols::h_line * (width - 1);
		}

		//? Draw vertical lines and fill if enabled
		for (const int& hpos : iota(y + 1, y + height - 1)) {
			out += Mv::to(hpos, x) + Symbols::v_line
				+  ((fill) ? string(width - 2, ' ') : Mv::r(width - 2))
				+  Symbols::v_line;
		}

		//? Draw corners
		out += 	Mv::to(y, x) + left_up
			+	Mv::to(y, x + width - 1) + right_up
			+	Mv::to(y + height - 1, x) +left_down
			+	Mv::to(y + height - 1, x + width - 1) + right_down;

		//? Draw titles if defined
		if (not title.empty()) {
			out += Mv::to(y, x + 2) + Symbols::title_left + Fx::b + numbering + Theme::c("title") + title
				+  Fx::ub + line_color + Symbols::title_right;
		}
		if (not title2.empty()) {
			out += Mv::to(y + height - 1, x + 2) + Symbols::title_left_down + Fx::b + numbering + Theme::c("title") + title2
				+  Fx::ub + line_color + Symbols::title_right_down;
		}

		return out + Fx::reset + Mv::to(y + 1, x + 1);
	}

	string bar_clock, bar_battery;
	int bar_clock_len = 0, bar_battery_len = 0;

	bool update_clock(bool force) {
		const auto& clock_format = Config::getS("clock_format");
		const bool in_bar = (bar_height > 0);
		if (clock_format.empty() or (not in_bar and (not Cpu::shown or Cpu::width < 90))) {
			Global::clock.clear();
			bar_clock.clear();
			bar_clock_len = 0;
			return false;
		}

		static const unordered_flat_map<string, string> clock_custom_format = {
			{"/user", Tools::username()},
			{"/host", Tools::hostname()},
			{"/uptime", ""}
		};
		static uint64_t c_time = 0;
		static size_t clock_len = 0;
		static string clock_str;

		if (auto n_time = time_ms() / 1000; not force and n_time == c_time)
			return false;
		else {
			c_time = n_time;
			const auto new_clock = Tools::strf_time(clock_format);
			if (not force and new_clock == clock_str) return false;
			clock_str = new_clock;
		}

		auto& out = Global::clock;
		const bool cpu_bottom = Config::getB("cpu_bottom") and not (Config::getB("row_layout") or Gpu::shown or Disk::shown);
		const auto& x = Cpu::x;
		const auto y = (cpu_bottom ? Cpu::y + Cpu::height - 1 : Cpu::y);
		const auto& width = Cpu::width;
		const auto& title_left = (cpu_bottom ? Symbols::title_left_down : Symbols::title_left);
		const auto& title_right = (cpu_bottom ? Symbols::title_right_down : Symbols::title_right);


		for (const auto& [c_format, replacement] : clock_custom_format) {
			if (s_contains(clock_str, c_format)) {
				if (c_format == "/uptime") {
					string upstr = sec_to_dhms(system_uptime());
					if (upstr.size() > 8) upstr.resize(upstr.size() - 3);
					clock_str = s_replace(clock_str, c_format, upstr);
				}
				else {
					clock_str = s_replace(clock_str, c_format, replacement);
				}
			}

		}

		if (in_bar) {
			clock_str = uresize(clock_str, std::max(10, Term::width - 85));
			const int old_len = bar_clock_len;
			bar_clock_len = (int)ulen(clock_str);
			bar_clock = Theme::c("title") + Fx::b + clock_str + Fx::ub;
			out.clear();
			if (old_len > bar_clock_len) out = Mv::to(1, Term::width - old_len) + string(old_len, ' ');
			out += Mv::to(1, Term::width - bar_clock_len) + bar_clock + Fx::reset;
			return true;
		}
		clock_str = uresize(clock_str, std::max(10, width - 66 - (Term::width >= 100 and Config::getB("show_battery") and Cpu::has_battery ? 22 : 0)));
		out.clear();

		if (clock_str.size() != clock_len) {
			if (not Global::resized and clock_len > 0)
				out = Mv::to(y, x+(width / 2)-(clock_len / 2)) + Fx::ub + Theme::c("cpu_box") + Symbols::h_line * clock_len;
			clock_len = clock_str.size();
		}

		out += Mv::to(y, x+(width / 2)-(clock_len / 2)) + Fx::ub + Theme::c("cpu_box") + title_left
			+ Theme::c("title") + Fx::b + clock_str + Theme::c("cpu_box") + Fx::ub + title_right;

		return true;
	}

	//* Meter class ------------------------------------------------------------------------------------------------------------>
	Meter::Meter() {}

	Meter::Meter(const int width, const string& color_gradient, const bool invert) : width(width), color_gradient(color_gradient), invert(invert) {}

	string Meter::operator()(int value) {
		if (width < 1) return "";
		value = clamp(value, 0, 100);
		if (not cache.at(value).empty()) return cache.at(value);
		auto& out = cache.at(value);
		for (const int& i : iota(1, width + 1)) {
			int y = round((double)i * 100.0 / width);
			if (value >= y)
				out += Theme::g(color_gradient).at(invert ? 100 - y : y) + Symbols::meter;
			else {
				out += Theme::c("meter_bg") + Symbols::meter * (width + 1 - i);
				break;
			}
		}
		out += Fx::reset;
		return out;
	}

	//* Graph class ------------------------------------------------------------------------------------------------------------>
	void Graph::_create(const deque<long long>& data, int data_offset) {
		const bool mult = (data.size() - data_offset > 1);
		const auto& graph_symbol = Symbols::graph_symbols.at(symbol + '_' + (invert ? "down" : "up"));
		array<int, 2> result;
		const float mod = (height == 1) ? 0.3 : 0.1;
		long long data_value = 0;
		if (mult and data_offset > 0) {
			last = data.at(data_offset - 1);
			if (max_value > 0) last = clamp((last + offset) * 100 / max_value, 0ll, 100ll);
		}

		//? Horizontal iteration over values in <data>
		for (const int& i : iota(data_offset, (int)data.size())) {
			// if (tty_mode and mult and i % 2 != 0) continue;
			if (not tty_mode and mult) current = not current;
			if (i < 0) {
				data_value = 0;
				last = 0;
			}
			else {
				data_value = data.at(i);
				if (max_value > 0) data_value = clamp((data_value + offset) * 100 / max_value, 0ll, 100ll);
			}

			//? Vertical iteration over height of graph
			for (const int& horizon : iota(0, height)) {
				const int cur_high = (height > 1) ? round(100.0 * (height - horizon) / height) : 100;
				const int cur_low = (height > 1) ? round(100.0 * (height - (horizon + 1)) / height) : 0;
				//? Calculate previous + current value to fit two values in 1 braille character
				for (int ai = 0; const auto& value : {last, data_value}) {
					const int clamp_min = (no_zero and horizon == height - 1 and not (mult and i == data_offset and ai == 0)) ? 1 : 0;
					if (value >= cur_high)
						result[ai++] = 4;
					else if (value <= cur_low)
						result[ai++] = clamp_min;
					else {
						result[ai++] = clamp((int)round((float)(value - cur_low) * 4 / (cur_high - cur_low) + mod), clamp_min, 4);
					}
				}
				//? Generate graph symbol from 5x5 2D vector
				if (height == 1) {
					if (result.at(0) + result.at(1) == 0) graphs.at(current).at(horizon) += Mv::r(1);
					else {
						if (not color_gradient.empty()) graphs.at(current).at(horizon) += Theme::g(color_gradient).at(clamp(max(last, data_value), 0ll, 100ll));
						graphs.at(current).at(horizon) += graph_symbol.at((result.at(0) * 5 + result.at(1)));
					}
				}
				else graphs.at(current).at(horizon) += graph_symbol.at((result.at(0) * 5 + result.at(1)));
			}
			if (mult and i >= 0) last = data_value;
		}
		last = data_value;
		out.clear();
		if (height == 1) {
			if (not color_gradient.empty())
				out += (last < 1 and not color_gradient.empty() ? Theme::c("inactive_fg") : Theme::g(color_gradient).at(clamp(last, 0ll, 100ll)));
			out += graphs.at(current).at(0);
		}
		else {
			for (const int& i : iota(1, height + 1)) {
				if (i > 1) out += Mv::d(1) + Mv::l(width);
				if (not color_gradient.empty())
					out += (invert) ? Theme::g(color_gradient).at(i * 100 / height) : Theme::g(color_gradient).at(100 - ((i - 1) * 100 / height));
				out += (invert) ? graphs.at(current).at(height - i) : graphs.at(current).at(i-1);
			}
		}
		if (not color_gradient.empty()) out += Fx::reset;
	}

	Graph::Graph() {}

	Graph::Graph(int width, int height, const string& color_gradient, const deque<long long>& data, const string& symbol, bool invert, bool no_zero, long long max_value, long long offset)
	: width(width), height(height), color_gradient(color_gradient), invert(invert), no_zero(no_zero), offset(offset) {
		if (Config::getB("tty_mode") or symbol == "tty") this->symbol = "tty";
		else if (symbol != "default") this->symbol = symbol;
		else this->symbol = Config::getS("graph_symbol");
		if (this->symbol == "tty") tty_mode = true;

		if (max_value == 0 and offset > 0) max_value = 100;
		this->max_value = max_value;
		const int value_width = (tty_mode ? data.size() : ceil((double)data.size() / 2));
		int data_offset = (value_width > width) ? data.size() - width * (tty_mode ? 1 : 2) : 0;

		if (not tty_mode and (data.size() - data_offset) % 2 != 0) {
			data_offset--;
		}

		//? Populate the two switching graph vectors and fill empty space if data size < width
		for (const int& i : iota(0, height * 2)) {
			if (tty_mode and bool(i % 2) != current) continue;
			graphs[(i % 2 != 0)].push_back((value_width < width) ? ((height == 1) ? Mv::r(1) : " "s) * (width - value_width) : "");
		}
		if (data.size() == 0) return;
		this->_create(data, data_offset);
	}

	string& Graph::operator()(const deque<long long>& data, const bool data_same) {
		if (data_same) return out;

		//? Make room for new characters on graph
		if (not tty_mode) current = not current;
		for (const int& i : iota(0, height)) {
			if (height == 1 and graphs.at(current).at(i).at(1) == '[') {
				if (graphs.at(current).at(i).at(3) == 'C') graphs.at(current).at(i).erase(0, 4);
				else graphs.at(current).at(i).erase(0, graphs.at(current).at(i).find_first_of('m') + 4);
			}
			else if (graphs.at(current).at(i).at(0) == ' ') graphs.at(current).at(i).erase(0, 1);
			else graphs.at(current).at(i).erase(0, 3);
		}
		this->_create(data, (int)data.size() - 1);
		return out;
	}

	string& Graph::operator()() {
		return out;
	}
	//*------------------------------------------------------------------------------------------------------------------------->

}

namespace Draw {
	int bar_height = 0;

	string titleItems(const int y, const int x, const bool boxed, const string& left, const string& right) {
		string out;
		int col = x;
		auto item = [&](const string& body, const int len, const string& key, const int key_offset, const int key_len) {
			out += Mv::to(y, col) + left + body + right;
			if (not key.empty()) Input::mouse_mappings[key] = {y, col + (boxed ? 1 : 0) + key_offset, 1, key_len};
			col += len + 2;
		};
		const string hi = Theme::c("hi_fg"), title = Theme::c("title");
		item(hi + Fx::b + 'm' + title + "enu" + Fx::ub, 4, "m", 0, 4);
		const string preset = (Config::current_preset < 0 ? "*" : to_string(Config::current_preset));
		item(hi + Fx::b + 'p' + title + "reset " + preset + Fx::ub, 7 + (int)preset.size(), "p", 0, 7 + (int)preset.size());
		if (Cpu::shown) {
			const string& view = Config::getS("cpu_core_view");
			item(hi + Fx::b + 'x' + title + " cores " + view + Fx::ub, 8 + (int)view.size(), "x", 0, 8 + (int)view.size());
		}
		const string update = to_string(Config::getI("update_ms")) + "ms";
		const int len = 4 + (int)update.size();
		item(Fx::b + hi + "- " + title + update + hi + " +" + Fx::ub, len, "", 0, 0);
		Input::mouse_mappings["-"] = {y, col - len - 2 + (boxed ? 1 : 0), 1, 2};
		Input::mouse_mappings["+"] = {y, col - 4 + (boxed ? 1 : 0), 1, 2};
		return out;
	}

	string titleBar() {
		if (bar_height < 1) return "";
		string out = Mv::to(1, 1) + Fx::reset + Theme::c("main_fg") + string(Term::width, ' ') + titleItems(1, 2, false);
		int left_edge = Term::width + 1;
		if (bar_clock_len > 0) {
			left_edge = Term::width - bar_clock_len;
			out += Mv::to(1, left_edge) + bar_clock + Fx::reset;
		}
		if (bar_battery_len > 0 and left_edge - 2 - bar_battery_len > 50)
			out += Mv::to(1, left_edge - 2 - bar_battery_len) + bar_battery + Fx::reset;
		return out;
	}
}

namespace Cpu {
	int width_p = 45, height_p = 32;
	int min_width = 60, min_height = 8;
	int x = 1, y = 1, width = 20, height;
	int b_columns, b_column_size, b_col_width, core_graph_width;
	int b_x, b_y, b_width, b_height;
	int graph_up_height, graph_area_height;
	bool cores_hidden = false;
	bool shown = true, redraw = true, mid_line = false;
	string box;
	Draw::Graph graph_upper;
	Draw::Graph graph_lower;
	Draw::Meter cpu_meter;
	vector<Draw::Graph> core_graphs;
	vector<Draw::Graph> temp_graphs;

	string draw(const cpu_info& cpu, const bool force_redraw, const bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		const bool show_temps = (Config::getB("check_temp") and got_sensors);
		auto& single_graph = Config::getB("cpu_single_graph");
		const bool hide_cores = show_temps and (cpu_temp_only or not Config::getB("show_coretemp"));
		const auto graph_up_field = (Config::getS("cpu_graph_upper") == "gpu" ? "total"s : Config::getS("cpu_graph_upper"));
		const auto graph_lo_field = (Config::getS("cpu_graph_lower") == "gpu" ? "total"s : Config::getS("cpu_graph_lower"));
		auto& tty_mode = Config::getB("tty_mode");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_cpu"));
		auto& graph_bg = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(6);
		auto& temp_scale = Config::getS("temp_scale");
		const bool cpu_bottom = Config::getB("cpu_bottom") and not (Config::getB("row_layout") or Gpu::shown or Disk::shown);
		const string& title_left = Theme::c("cpu_box") + (cpu_bottom ? Symbols::title_left_down : Symbols::title_left);
		const string& title_right = Theme::c("cpu_box") + (cpu_bottom ? Symbols::title_right_down : Symbols::title_right);
		static int bat_pos = 0, bat_len = 0;
		if (cpu.cpu_percent.at("total").empty() or cpu.core_percent.at(0).empty() or (show_temps and cpu.temp.at(0).empty())) return box;
		string out;
		out.reserve(width * height);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			mid_line = (not single_graph and graph_up_field != graph_lo_field and height - 2 - b_height >= 3);
			//? The core/detail box sits beneath the graphs, the graphs get whatever height is left above it
			graph_area_height = height - 2 - b_height;
			graph_up_height = (single_graph ? graph_area_height : ceil((double)graph_area_height / 2) - (mid_line and graph_area_height % 2 != 0 ? 1 : 0));
			const int graph_low_height = graph_area_height - graph_up_height - (mid_line ? 1 : 0);
			const int button_y = cpu_bottom ? y + height - 1 : y;
			out += box;

			//? Buttons on title, only in the legacy layout. Otherwise they live in the title bar row above all boxes.
			if (Draw::bar_height == 0)
				out += Draw::titleItems(button_y, x + 10, true, title_left, title_right);

			//? Graphs & meters
			graph_upper = Draw::Graph{width - 2, graph_up_height, "cpu", cpu.cpu_percent.at(graph_up_field), graph_symbol, false, true};
			cpu_meter = Draw::Meter{b_width - 11, "cpu"};  //? overall temperature lives in the title row only
			if (not single_graph)
				graph_lower = Draw::Graph{width - 2, graph_low_height, "cpu", cpu.cpu_percent.at(graph_lo_field), graph_symbol, Config::getB("cpu_invert_lower"), true};
			if (mid_line) {
				auto upper_text = (graph_up_field == "total" and graph_lo_field == "gpu" ? "cpu"s : graph_up_field);
				out += Mv::to(y + graph_up_height + 1, x) + Fx::ub + Theme::c("cpu_box") + Symbols::div_left + Theme::c("div_line")
					+ Symbols::h_line * (width - 2) + Symbols::div_right
					+ Mv::to(y + graph_up_height + 1, x + (width / 2) - ((upper_text.size() + graph_lo_field.size()) / 2) - 4)
					+ Theme::c("main_fg") + upper_text + Mv::r(1) + "▲▼" + Mv::r(1) + graph_lo_field;
			}
			if (core_graph_width > 0) {
				core_graphs.clear();
				for (const auto& core_data : cpu.core_percent) {
					core_graphs.emplace_back(core_graph_width, 1, "cpu", core_data, graph_symbol);
				}
			}
			if (show_temps) {
				temp_graphs.clear();
				temp_graphs.emplace_back(5, 1, "", cpu.temp.at(0), graph_symbol, false, false, cpu.temp_max, -23);
				if (not hide_cores and b_column_size > 1) {
					for (const auto& i : iota((size_t)1, cpu.temp.size())) {
						temp_graphs.emplace_back(5, 1, "temp", cpu.temp.at(i), graph_symbol, false, false, cpu.temp_max, -23);
					}
				}
			}

		}

		//? Draw battery if enabled and present
		if (Draw::bar_height > 0) {
			//? Battery goes into the title bar, just left of the clock
			Draw::bar_battery.clear();
			Draw::bar_battery_len = 0;
			if (Config::getB("show_battery") and has_battery and Term::width >= 100) {
				static Draw::Meter bar_bat_meter {10, "cpu", true};
				static const unordered_flat_map<string, string> bat_symbols = {
					{"charging", "▲"}, {"discharging", "▼"}, {"full", "■"}, {"unknown", "○"}
				};
				const auto& [percent, seconds, status] = current_bat;
				const string str_time = (seconds > 0 ? sec_to_dhms(seconds, true, true) : "");
				const string str_percent = to_string(percent) + '%';
				const auto& bat_symbol = bat_symbols.at((bat_symbols.contains(status) ? status : "unknown"));
				Draw::bar_battery = Theme::c("title") + Fx::b + "BAT" + bat_symbol + ' ' + str_percent + Fx::ub + ' ' + bar_bat_meter(percent) + Fx::b
					+ (not str_time.empty() ? ' ' + Theme::c("title") + str_time : "") + Fx::ub;
				Draw::bar_battery_len = 3 + 1 + 1 + (int)str_percent.size() + 1 + 10 + (str_time.empty() ? 0 : 1 + (int)ulen(str_time));
			}
		}
		else if (Config::getB("show_battery") and has_battery and width >= 100) {
			static int old_percent = 0;
			static long old_seconds = 0;
			static string old_status;
			static Draw::Meter bat_meter {10, "cpu", true};
			static const unordered_flat_map<string, string> bat_symbols = {
				{"charging", "▲"},
				{"discharging", "▼"},
				{"full", "■"},
				{"unknown", "○"}
			};

			const auto& [percent, seconds, status] = current_bat;

			if (redraw or percent != old_percent or seconds != old_seconds or status != old_status) {
				old_percent = percent;
				old_seconds = seconds;
				old_status = status;
				const string str_time = (seconds > 0 ? sec_to_dhms(seconds, true, true) : "");
				const string str_percent = to_string(percent) + '%';
				const auto& bat_symbol = bat_symbols.at((bat_symbols.contains(status) ? status : "unknown"));
				const int current_len = 11 + str_time.size() + str_percent.size();
				const int current_pos = x + width - current_len - 4 - 32; //? Leaves room for the clock/temperature field in the corner

				if ((bat_pos != current_pos or bat_len != current_len) and bat_pos > 0 and not redraw)
					out += Mv::to(y, bat_pos) + Fx::ub + Theme::c("cpu_box") + Symbols::h_line * (bat_len + 4);
				bat_pos = current_pos;
				bat_len = current_len;

				out += Mv::to(y, bat_pos) + title_left + Theme::c("title") + Fx::b + "BAT" + bat_symbol + ' ' + str_percent
					+ Fx::ub + ' ' + bat_meter(percent) + Fx::b
					+ (not str_time.empty() ? ' ' + Theme::c("title") + str_time : " ") + Fx::ub + title_right;
			}
		}
		else if (bat_pos > 0) {
			out += Mv::to(y, bat_pos) + Fx::ub + Theme::c("cpu_box") + Symbols::h_line * (bat_len + 4);
			bat_pos = bat_len = 0;
		}

		try {
		//? Cpu graphs
		out += Fx::ub + Mv::to(y + 1, x + 1) + graph_upper(cpu.cpu_percent.at(graph_up_field), (data_same or redraw));
		if (not single_graph)
			out += Mv::to( y + graph_up_height + 1 + (mid_line ? 1 : 0), x + 1) + graph_lower(cpu.cpu_percent.at(graph_lo_field), (data_same or redraw));

		//? Uptime
		if (Config::getB("show_uptime")) {
			string upstr = sec_to_dhms(system_uptime());
			if (upstr.size() > 8) {
				upstr.resize(upstr.size() - 3);
				upstr = trans(upstr);
			}
			out += Mv::to(y + (single_graph or not Config::getB("cpu_invert_lower") ? 1 : graph_area_height), x + 2)
				+ Theme::c("graph_text") + "up" + Mv::r(1) + upstr;
		}

		//? Cpu meter
		out += Mv::to(b_y + 1, b_x + 1) + Theme::c("main_fg") + Fx::b + "CPU " + cpu_meter(cpu.cpu_percent.at("total").back())
			+ Theme::g("cpu").at(clamp(cpu.cpu_percent.at("total").back(), 0ll, 100ll)) + rjust(to_string(cpu.cpu_percent.at("total").back()), 4) + Theme::c("main_fg") + '%';
		out += Theme::c("div_line") + Symbols::v_line;

		} catch (const std::exception& e) { throw std::runtime_error("graphs, clock, meter : " + (string)e.what()); }

		//? Core text and graphs
		int cx = 0, cy = 1, cc = 0, core_width = (b_column_size == 0 ? 2 : 3);
		if (Shared::coreCount >= 100) core_width++;
		for (const auto& n : iota(0, (cores_hidden ? 0 : Shared::coreCount))) {
			out += Mv::to(b_y + cy + 1, b_x + cx + 1) + Theme::c("main_fg") + (Shared::coreCount < 100 ? Fx::b + 'C' + Fx::ub : "")
				+ ljust(to_string(n), core_width);
			if (core_graph_width > 0)
				out += Theme::c("inactive_fg") + graph_bg * core_graph_width + Mv::l(core_graph_width)
					+ core_graphs.at(n)(cpu.core_percent.at(n), data_same or redraw);
			
			out += Theme::g("cpu").at(clamp(cpu.core_percent.at(n).back(), 0ll, 100ll));
			out += rjust(to_string(cpu.core_percent.at(n).back()), (b_column_size < 2 ? 3 : 4)) + Theme::c("main_fg") + '%';

			if (show_temps and not hide_cores) {
				const auto [temp, unit] = celsius_to(cpu.temp.at(n+1).back(), temp_scale);
				const auto& temp_color = Theme::g("temp").at(clamp(cpu.temp.at(n+1).back() * 100 / cpu.temp_max, 0ll, 100ll));
				if (b_column_size > 1)
					out += ' ' + Theme::c("inactive_fg") + graph_bg * 5 + Mv::l(5)
						+ temp_graphs.at(n+1)(cpu.temp.at(n+1), data_same or redraw);
				out += temp_color + rjust(to_string(temp), 4) + Theme::c("main_fg") + unit;
			}

			out += Theme::c("div_line") + Symbols::v_line;

			if ((++cy > ceil((double)Shared::coreCount / b_columns) or cy == b_height - 2) and n != Shared::coreCount - 1) {
				if (++cc >= b_columns) break;
				cy = 1; cx = b_col_width * cc;
			}
		}

		//? Load average
		if (not cores_hidden and cy < b_height - 2 and cc <= b_columns) {
			string lavg_pre;
			int sep = 1;
			if (b_column_size == 2) { lavg_pre = "Load AVG:"; sep = 3; }
			else if (b_column_size == 1) { lavg_pre = "LAV:"; }
			string lavg;
			for (const auto& val : cpu.load_avg) {
				lavg += string(sep, ' ') + (lavg_pre.size() < 3 ? to_string((int)round(val)) : to_string(val).substr(0, 4));
			}
			out += Mv::to(b_y + b_height - 2, b_x + cx + 1) + Theme::c("main_fg") + lavg_pre + lavg;
			cy++;
		}

		//? Overall clock speed and temperature in the upper right of the title row, matching the gpu box
		if (not cpuHz.empty() or show_temps) {
			const int info_y = cpu_bottom ? y + height - 1 : y;
			const int field_w = min(30, width - 14);
			string clock_text, temp_text_c;
			int clock_len = 0, temp_len = 0;
			if (not cpuHz.empty()) {
				clock_text = Theme::c("title") + Fx::b + "Clock " + Theme::c("main_fg") + Fx::ub + cpuHz;
				clock_len = 6 + (int)cpuHz.size();
			}
			if (show_temps) {
				const auto [temp, unit] = celsius_to(cpu.temp.at(0).back(), temp_scale);
				const string temp_text = to_string(temp) + unit;
				temp_text_c = Theme::c("title") + Fx::b + "Temp " + Fx::ub
					+ Theme::g("temp").at(clamp(cpu.temp.at(0).back() * 100 / cpu.temp_max, 0ll, 100ll)) + temp_text;
				temp_len = 5 + (int)ulen(temp_text);
			}
			//? Both fit, otherwise the clock is dropped first (narrow boxes keep the temperature)
			string text;
			int text_len = 2;
			if (clock_len > 0 and temp_len > 0 and field_w < 2 + clock_len + 2 + temp_len) { clock_text.clear(); clock_len = 0; }
			if (clock_len > 0) { text += clock_text; text_len += clock_len; }
			if (temp_len > 0) {
				if (not text.empty()) { text += "  "; text_len += 2; }
				text += temp_text_c;
				text_len += temp_len;
			}
			if (field_w >= text_len) {
				out += Mv::to(info_y, x + width - 1 - field_w) + Theme::c("cpu_box") + Fx::ub + Symbols::h_line * field_w
					+ Mv::to(info_y, x + width - 1 - text_len) + title_left + text + title_right;
			}
		}

		redraw = false;
		return out + Fx::reset;
	}

}

namespace Gpu {
	int x = 1, y = 1, width = 0, height = 0;
	bool shown = false, redraw = true;
	string box;
	Draw::Graph load_graph;
	Draw::Meter load_meter;

	string draw(const Cpu::cpu_info& cpu, const Mem::mem_info& mem, const bool force_redraw, const bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		const auto& usage = cpu.cpu_percent.at("gpu");
		if (not Config::getB("show_gpu") or not Cpu::has_gpu or usage.empty() or cpu.gpu_temp.empty()) {
			redraw = true;
			const string message = not Config::getB("show_gpu") ? "GPU monitoring disabled" : "GPU unavailable (requires LHM)";
			return box + Mv::to(y + 2, x + 2) + Theme::c("main_fg") + uresize(message, width - 4) + Fx::reset;
		}
		//? Statistics box sits beneath the load graph as a single row: load on the left, VRAM on the right.
		//? Clock and temperature live in the top border, next to the panel title.
		const int stats_height = 3;
		const int stats_width = width - 2;
		const int stats_x = x + 1;
		const int stats_y = y + height - 1 - stats_height;
		const int graph_height = height - 2 - stats_height;
		const int col_width = (stats_width - 2) / 2;
		string out;
		if (redraw) {
			out = box;
			const string symbol = Config::getB("tty_mode") ? "tty" : Config::getS("graph_symbol_gpu");
			load_graph = Draw::Graph{width - 2, graph_height, "cpu", usage, symbol};
			load_meter = Draw::Meter{max(3, col_width - 11), "cpu"}; //? One column of air before the VRAM text
		}
		out += Mv::to(y + 1, x + 1) + load_graph(usage, data_same or redraw);
		// Redraw the compact statistics box so shorter VRAM strings cannot leave stale text.
		out += Draw::createBox(stats_x, stats_y, stats_width, stats_height, "", true, uresize(Cpu::gpu_name, stats_width - 4));

		//? Clock and temperature in the upper right of the top border. The field is wiped first so a shorter reading leaves nothing behind.
		const auto [temp, unit] = celsius_to(cpu.gpu_temp.back(), Config::getS("temp_scale"));
		const bool has_temp = cpu.gpu_temp.back() > 0;
		const int field_w = min(30, width - 14);
		if (field_w >= 12) {
			const string clock = Cpu::gpu_clock.empty() ? "N/A" : Cpu::gpu_clock;
			const string temp_text = has_temp ? to_string(temp) + unit : "N/A";
			int text_len = 2 + 6 + (int)ulen(clock) + 2 + 5 + (int)ulen(temp_text);
			const bool show_clock = text_len <= field_w;
			if (not show_clock) text_len = 2 + 5 + (int)ulen(temp_text);
			out += Mv::to(y, x + width - 1 - field_w) + Theme::c("cpu_box") + Fx::ub + Symbols::h_line * field_w;
			out += Mv::to(y, x + width - 1 - text_len) + Theme::c("cpu_box") + Symbols::title_left;
			if (show_clock) out += Theme::c("title") + Fx::b + "Clock " + Theme::c("main_fg") + Fx::ub + clock + "  ";
			out += Theme::c("title") + Fx::b + "Temp " + Fx::ub
				+ (has_temp ? Theme::g("temp").at(clamp(cpu.gpu_temp.back(), 0ll, 100ll)) : Theme::c("main_fg")) + temp_text
				+ Theme::c("cpu_box") + Symbols::title_right;
		}

		const int load = static_cast<int>(clamp(usage.back(), 0ll, 100ll));
		const auto total = mem.stats.at("gpu_total");
		const string vram = total == 0 ? "N/A" : floating_humanizer(mem.stats.at("gpu_used"), true)
			+ " / " + floating_humanizer(total, true);
		out += Theme::c("main_fg") + Mv::to(stats_y + 1, stats_x + 2) + "Load " + load_meter(load) + rjust(to_string(load) + "%", 5)
			+ Mv::to(stats_y + 1, stats_x + 2 + col_width) + "VRAM " + uresize(vram, col_width - 6);
		redraw = false;
		return out + Fx::reset;
	}
}

namespace Disk {
	int x = 1, y = 1, width = 0, height = 0;
	bool shown = false, redraw = true;
	string box;
	string selected = "All";

	namespace {
		Draw::Graph read_graph, write_graph;
		long long io_scale = 0;
		string io_key;

		//? Sum every disk's history element wise, aligned on the newest sample
		deque<long long> combine(const Mem::mem_info& mem, const bool write) {
			deque<long long> total;
			for (const auto& mount : mem.disks_order) {
				if (not mem.disks.contains(mount)) continue;
				const auto& history = write ? mem.disks.at(mount).io_write : mem.disks.at(mount).io_read;
				if (history.size() > total.size()) total.insert(total.begin(), history.size() - total.size(), 0);
				for (size_t i = 0; i < history.size(); i++)
					total[total.size() - 1 - i] += history[history.size() - 1 - i];
			}
			return total;
		}

		//? Read/write graphs in the style of the net box: reads above, writes mirrored below, details box on the right
		string draw_io(const int rx, const int ry, const int rw, const int rh, const deque<long long>& rd, const deque<long long>& wr,
				const uint64_t total_read, const uint64_t total_write, const bool force, const bool data_same) {
			if (rw < 6 or rh < 2 or rd.empty() or wr.empty()) return "";
			string out;
			const string symbol = Config::getB("tty_mode") ? "tty" : Config::getS("graph_symbol_disk");
			const bool details = rh >= 4 and rw >= 34;
			const int b_height = rh >= 9 ? 9 : rh;
			//? Just wide enough for "▼ 999 Byte/s" (or "▼ Total: 999 GiB" when the Top/Total lines are shown), plus the borders and a little air
			const int b_width = details ? (b_height - 2 >= 4 ? 20 : 16) : 0;
			const int graph_width = rw - b_width;
			const int up_height = (rh + 1) / 2, down_height = rh - up_height;

			//? Scale both graphs together, only rebuilding them when the peak moves far enough to matter
			const long long floor_scale = 1ll << 20;
			const long long peak = max({ *rng::max_element(rd), *rng::max_element(wr), floor_scale });
			const bool invert = Config::getB("disk_invert_lower");
			const string key = to_string(rx) + ',' + to_string(ry) + ',' + to_string(rw) + ',' + to_string(rh) + selected + symbol + (invert ? "i" : "n");
			const bool rebuild = force or key != io_key or peak > io_scale or peak * 4 < io_scale;
			if (rebuild) {
				io_key = key;
				io_scale = peak;
				read_graph = Draw::Graph{graph_width, up_height, "download", rd, symbol, false, true, io_scale};
				write_graph = Draw::Graph{graph_width, down_height, "upload", wr, symbol, invert, true, io_scale};
			}

			out += Fx::ub + Mv::to(ry, rx) + read_graph(rd, data_same or rebuild)
				+ Mv::to(ry + up_height, rx) + write_graph(wr, data_same or rebuild);
			out += Mv::to(ry, rx) + Theme::c("graph_text") + floating_humanizer(io_scale, true)
				+ Mv::to(ry + rh - 1, rx) + floating_humanizer(io_scale, true);

			const string read_speed = floating_humanizer(rd.back(), false, 0, false, true);
			const string write_speed = floating_humanizer(wr.back(), false, 0, false, true);
			if (not details) {
				//? Too narrow for the details box, overlay the current speeds on the graphs instead
				const string r = "▼ " + read_speed, w = "▲ " + write_speed;
				out += Theme::c("main_fg") + Mv::to(ry, rx + rw - (int)ulen(r)) + r + Mv::to(ry + rh - 1, rx + rw - (int)ulen(w)) + w;
				return out;
			}

			const int b_x = rx + rw - b_width, b_y = ry + (rh - b_height) / 2;
			out += Draw::createBox(b_x, b_y, b_width, b_height, "", false, "read", "write");
			const int content = b_height - 2, text_width = b_width - 2;
			const int lines = content >= 6 ? 3 : (content >= 4 ? 2 : 1);
			int cy = 0;
			for (const bool is_write : {false, true}) {
				const auto& history = is_write ? wr : rd;
				const string symbol_char = is_write ? "▲ " : "▼ ";
				const string top = floating_humanizer(*rng::max_element(history), false, 0, false, true);
				const string total = floating_humanizer(is_write ? total_write : total_read);
				out += Theme::c("main_fg") + Fx::ub + Mv::to(b_y + 1 + cy++, b_x + 1)
					+ uresize(symbol_char + (is_write ? write_speed : read_speed), text_width);
				if (lines == 3) out += Mv::to(b_y + 1 + cy++, b_x + 1) + uresize(symbol_char + "Top: " + rjust(top, text_width - 8), text_width);
				if (lines >= 2) out += Mv::to(b_y + 1 + cy++, b_x + 1) + uresize(symbol_char + "Total: " + rjust(total, text_width - 10), text_width);
			}
			return out;
		}

		//? List disks with usage meters, using as many lines per disk as will fit
		string draw_usage_list(const Mem::mem_info& mem, const int lx, const int ly, const int lw, const int lh) {
			string out;
			vector<string> mounts;
			for (const auto& mount : mem.disks_order) if (mem.disks.contains(mount)) mounts.push_back(mount);
			if (mounts.empty()) return Mv::to(ly, lx) + Theme::c("main_fg") + "No disks detected";
			const int n = mounts.size();
			const int per_disk = (3 * n <= lh ? 3 : (2 * n <= lh ? 2 : 1));
			int line = 0;
			for (const auto& mount : mounts) {
				if (line + per_disk > lh) break;
				const auto& disk = mem.disks.at(mount);
				const string pct = rjust(to_string(disk.used_percent) + "%", 5);
				if (per_disk == 1) {
					Draw::Meter meter{max(1, lw - 4 - 5), "used"};
					out += Mv::to(ly + line++, lx) + Theme::c("title") + Fx::b + ljust(uresize(mount, 4), 4) + Fx::ub
						+ meter(disk.used_percent) + Theme::c("main_fg") + pct;
					continue;
				}
				out += Mv::to(ly + line++, lx) + Theme::c("title") + Fx::b
					+ ljust(uresize(mount + " " + disk.name, lw - 9), lw - 9) + rjust(floating_humanizer(disk.total, true), 9) + Fx::ub;
				Draw::Meter meter{max(1, lw - 5 - 5), "used"};
				out += Mv::to(ly + line++, lx) + Theme::c("main_fg") + "Used " + meter(disk.used_percent) + Theme::c("main_fg") + pct;
				if (per_disk == 3)
					out += Mv::to(ly + line++, lx) + Theme::c("main_fg") + uresize("Free " + floating_humanizer(disk.free, true), lw);
			}
			return out;
		}
	}

	string draw(const Mem::mem_info& mem, const bool force_redraw, const bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		if (selected != "All" and not mem.disks.contains(selected)) selected = "All";
		const bool all = (selected == "All");

		string out = box;
		const int inner_w = width - 2, inner_h = height - 2;

		//? Disk selector in the title
		const string label = (all ? "All" : selected);
		const int label_len = 2 + (int)ulen(label);
		if (width > label_len + 14) {
			const int pos = x + width - label_len - 3;
			out += Mv::to(y, pos) + Theme::c("mem_box") + Symbols::title_left + Theme::c("hi_fg") + Fx::b + "v"
				+ Theme::c("title") + ' ' + label + Fx::ub + Theme::c("mem_box") + Symbols::title_right;
			Input::mouse_mappings["v"] = {y, pos + 1, 1, label_len};
		}

		if (mem.disks_order.empty()) {
			out += Mv::to(y + 2, x + 2) + Theme::c("main_fg") + "No disks detected";
			redraw = false;
			return out + Fx::reset;
		}

		deque<long long> read_history, write_history;
		uint64_t total_read = 0, total_write = 0;
		if (all) {
			read_history = combine(mem, false);
			write_history = combine(mem, true);
			for (const auto& [mount, disk] : mem.disks) {
				total_read += disk.old_io.at(0);
				total_write += disk.old_io.at(1);
			}
		}
		else {
			const auto& disk = mem.disks.at(selected);
			read_history = disk.io_read;
			write_history = disk.io_write;
			total_read = disk.old_io.at(0);
			total_write = disk.old_io.at(1);
		}

		if (all and inner_w >= 56) {
			//? Condensed view: usage on the left, combined I/O graphs on the right
			const int left_w = inner_w / 2 - 1;
			const int divider = x + 1 + left_w;
			out += Mv::to(y, divider) + Theme::c("mem_box") + Symbols::div_up + Mv::to(y + height - 1, divider) + Symbols::div_down + Theme::c("div_line");
			for (const auto i : iota(1, height - 1)) out += Mv::to(y + i, divider) + Symbols::v_line;
			out += draw_usage_list(mem, x + 2, y + 1, left_w - 1, inner_h);
			out += draw_io(divider + 1, y + 1, x + width - 1 - (divider + 1), inner_h, read_history, write_history, total_read, total_write, redraw, data_same);
		}
		else if (all) {
			//? Too narrow to sit side by side, stack them
			const int list_h = max(1, min((int)mem.disks_order.size() * 2, inner_h / 2));
			out += draw_usage_list(mem, x + 2, y + 1, inner_w - 2, list_h);
			out += draw_io(x + 1, y + 1 + list_h, inner_w, inner_h - list_h, read_history, write_history, total_read, total_write, redraw, data_same);
		}
		else {
			//? Single disk: usage on top, its read/write graphs beneath
			const auto& disk = mem.disks.at(selected);
			const int usage_h = (inner_h >= 8 ? 3 : 2);
			const string pct = rjust(to_string(disk.used_percent) + "%", 5);
			Draw::Meter meter{max(1, inner_w - 2 - 5 - 5), "used"};
			out += Mv::to(y + 1, x + 2) + Theme::c("title") + Fx::b
				+ ljust(uresize(selected + " " + disk.name, inner_w - 13), inner_w - 13) + rjust(floating_humanizer(disk.total, true), 9) + Fx::ub;
			out += Mv::to(y + 2, x + 2) + Theme::c("main_fg") + "Used " + meter(disk.used_percent) + Theme::c("main_fg") + pct;
			if (usage_h == 3)
				out += Mv::to(y + 3, x + 2) + Theme::c("main_fg") + uresize("Free " + floating_humanizer(disk.free, true), inner_w - 2);
			out += draw_io(x + 1, y + 1 + usage_h, inner_w, inner_h - usage_h, read_history, write_history, total_read, total_write, redraw, data_same);
		}
		redraw = false;
		return out + Fx::reset;
	}
}

namespace Mem {
	int width_p = 45, height_p = 36;
	int min_width = 36, min_height = 10;
	int x = 1, y, width = 20, height;
	int mem_width, disks_width, divider, item_height, mem_size, mem_meter, graph_height, disk_meter, mem_extra = 0;
	int disks_io_h = 0;
	int disks_io_half = 0;
	bool shown = true, redraw = true;
	string box;
	unordered_flat_map<string, Draw::Meter> mem_meters;
	unordered_flat_map<string, Draw::Graph> mem_graphs;
	unordered_flat_map<string, Draw::Meter> disk_meters_used;
	unordered_flat_map<string, Draw::Meter> disk_meters_free;
	unordered_flat_map<string, Draw::Graph> io_graphs;

	string draw(const mem_info& mem, const bool force_redraw, const bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		auto& show_swap = Config::getB("show_page");
		const bool show_disks = Config::getB("show_disks") and not Disk::shown;
		auto& show_io_stat = Config::getB("show_io_stat");
		auto& io_mode = Config::getB("io_mode");
		auto& io_graph_combined = Config::getB("io_graph_combined");
		const string& view = Config::getS("mem_view");
		const bool bar_view = (view == "bar" and mem_size > 2);
		const bool combined = (view == "combined");
		const bool lines_view = (view == "default" or view == "block");
		const bool use_graphs = Config::getB("mem_graphs") or bar_view;
		auto& tty_mode = Config::getB("tty_mode");
		const string graph_symbol = (tty_mode ? "tty"s : (view == "block" ? "block"s : Config::getS("graph_symbol_mem")));
		const int bar_width = max(3, mem_width - 29);
		//? Spare rows that do not divide evenly between the items go to the first items as extra graph rows
		auto extra_for = [&](const string& name) {
			if (mem_size <= 2 or not use_graphs or mem_extra <= 0 or combined) return 0;
			int idx = 0;
			for (const string n : { "used", "available", "cached", "commit", "page_used" }) {
				const bool enabled = (n == "page_used" ? (show_swap and has_swap) : Config::getB("mem_show_" + n));
				if (n == name) return (enabled and idx < mem_extra) ? 1 : 0;
				if (enabled) idx++;
			}
			return 0;
		};
		auto& graph_bg = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(6);
		string out;
		out.reserve(height * width);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			out += box;
			mem_meters.clear();
			mem_graphs.clear();
			disk_meters_free.clear();
			disk_meters_used.clear();
			io_graphs.clear();

			//? Mem graphs and meters
			
			const int history_width = (bar_view ? mem_width - 2 : mem_meter);
			for (const string name : { "used", "available", "cached", "commit" }) {
				const string color = (name == "commit" ? "available" : name == "available" ? "free" : name);
				if (use_graphs)
					mem_graphs[name] = Draw::Graph{history_width, graph_height + extra_for(name), color, mem.percent.at(name), graph_symbol};
				if (not use_graphs or bar_view)
					mem_meters[name] = Draw::Meter{ bar_view ? bar_width : mem_meter, color };
			}

			if (show_swap and has_swap) {
				if (use_graphs)
					mem_graphs["page_used"] = Draw::Graph{history_width, graph_height + extra_for("page_used"), "cpu", mem.percent.at("page_used"), graph_symbol};
				if (not use_graphs or bar_view)
					mem_meters["page_used"] = Draw::Meter{bar_view ? bar_width : mem_meter, "cpu"};
			}

			//? Disk meters and io graphs
			if (show_disks) {
				if (show_io_stat or io_mode) {
					unordered_flat_map<string, int> custom_speeds;
					int half_height = 0;
					if (io_mode) {
						disks_io_h = max((int)floor((double)(height - 2 - (disk_ios * 2)) / max(1, disk_ios)), (io_graph_combined ? 1 : 2));
						half_height = ceil((double)disks_io_h / 2);

						if (not Config::getS("io_graph_speeds").empty()) {
							auto split = ssplit(Config::getS("io_graph_speeds"));
							for (const auto& entry : split) {
								auto vals = ssplit(entry, '\\');
								if (vals.size() == 2 and mem.disks.contains(vals.at(0) + "\\") and isint(vals.at(1)))
									try {
										custom_speeds[vals.at(0) + "\\"] = std::stoi(vals.at(1));
									}
									catch (const std::out_of_range&) { continue; }
							}
						}
					}

					for (const auto& [name, disk] : mem.disks) {
						if (disk.io_read.empty()) continue;

						io_graphs[name + "_activity"] = Draw::Graph{disks_width - 6, 1, "available", disk.io_activity, graph_symbol};

						if (io_mode) {
							//? Create one combined graph for IO read/write if enabled
							long long speed = static_cast<long long>(custom_speeds.contains(name) ? custom_speeds.at(name) : 100) << 20;
							if (io_graph_combined) {
								deque<long long> combined(disk.io_read.size(), 0);
								rng::transform(disk.io_read, disk.io_write, combined.begin(), std::plus<long long>());
								io_graphs[name] = Draw::Graph{disks_width - (io_mode ? 0 : 6), disks_io_h, "available", combined, graph_symbol, false, true, speed};
							}
							else {
								io_graphs[name + "_read"] = Draw::Graph{disks_width, half_height, "free", disk.io_read, graph_symbol, false, true, speed};
								io_graphs[name + "_write"] = Draw::Graph{disks_width, disks_io_h - half_height, "used", disk.io_write, graph_symbol, true, true, speed};
							}
						}
					}
				}

				for (int i = 0; const auto& [name, ignored] : mem.disks) {
					if (i * 2 > height - 2) break;
					
					bool big_d = show_io_stat and cmp_less_equal(mem.disks.size() * 3 + disk_ios, height - 1);
					if (big_d) disk_meters_used[name] = Draw::Meter{disk_meter, "used"};
					 disk_meters_free[name] = Draw::Meter{disk_meter, (big_d ? "free" : "cpu"), not big_d};
				}

				out += Mv::to(y, x + width - 6) + Fx::ub + Theme::c("mem_box") + Symbols::title_left + (io_mode ? Fx::b : "") + Theme::c("hi_fg")
				+ 'i' + Theme::c("title") + 'o' + Fx::ub + Theme::c("mem_box") + Symbols::title_right;
				Input::mouse_mappings["i"] = {y, x + width - 5, 1, 2};
			}

		}

		//? Memory
		const bool show_total = Config::getB("mem_show_total");
		int cx = 1, cy = (show_total ? 1 : 0);
		string divider = (graph_height > 0 ? Mv::l(2) + Theme::c("mem_box") + Symbols::div_left + Theme::c("div_line") + Symbols::h_line * (mem_width - 1)
						+ (show_disks ? "" : Theme::c("mem_box")) + Symbols::div_right + Mv::l(mem_width - 1) + Theme::c("main_fg") : "");
		string up = (graph_height >= 2 ? Mv::l(mem_width - 2) + Mv::u(graph_height - 1) : "");
		bool big_mem = mem_width > 21;

		if (show_total)
			out += Mv::to(y + 1, x + 2) + Theme::c("title") + Fx::b + "Total:" + rjust(floating_humanizer(Mem::totalMem), mem_width - 9) + Fx::ub + Theme::c("main_fg");
		vector<string> comb_names;
		for (const string name : { "used", "available", "cached", "commit" })
			if (Config::getB("mem_show_" + name)) comb_names.push_back(name);
		if (show_swap and has_swap) comb_names.insert(comb_names.end(), { "page_used" });
		if (combined) comb_names.clear();
		const bool separators = (graph_height > 0 and mem_size > 2 and lines_view);
		for (const auto& name : comb_names) {
			if (cy > height - 4) break;
			string title;
			if (name == "page_used" and bar_view) {
				//? Bar view treats the page file like any other item: one label row with the bar, then its graph
				title = "Page+Virt";
			}
			else if (name == "page_used") {
				if (cy > height - 5) break;
				if (cy > 0 and (mem_size > 2 or height - cy > 6)) {
					if (graph_height > 0 and lines_view) out += Mv::to(y + 1 + cy, x + 1 + cx) + divider;
					cy += 1;
				}
				out += Mv::to(y + 1 + cy, x + 1 + cx) + Theme::c("title") + Fx::b + (mem.pagevirt ? "Page+Virt:" : "Pagefiles:")
					+ rjust(floating_humanizer(mem.stats.at("page_total")), mem_width - 13) + Theme::c("main_fg") + Fx::ub;
				cy += 1;
				title = "Used";
			}
			else
				title = capitalize(name);

			const string humanized = floating_humanizer(mem.stats.at(name));
			const int offset = max(0, divider.empty() ? 9 - (int)humanized.size() : 0);
			const string graphics = (use_graphs ? mem_graphs.at(name)(mem.percent.at(name), redraw or data_same) : mem_meters.at(name)(mem.percent.at(name).back()));
			const int gh = (graph_height > 0 ? graph_height + extra_for(name) : 0);
			const string up_i = (gh >= 2 ? Mv::l(mem_width - 2) + Mv::u(gh - 1) : "");
			const string bar = (bar_view ? mem_meters.at(name)(mem.percent.at(name).back()) : "");
			if (mem_size > 2) {
				//? Separator sits on its own row above the label so it never runs through the text
				if (separators and name != "page_used" and cy > 0) {
					out += Mv::to(y+1+cy, x+1+cx) + divider;
					cy++;
				}
				out += Mv::to(y+1+cy, x+1+cx) + title.substr(0, big_mem ? 10 : 5) + ":"
					+ Mv::to(y+1+cy, x+cx + mem_width - 2 - humanized.size()) + (divider.empty() ? Mv::l(offset) + string(" ") * offset + humanized : trans(humanized))
					+ (bar_view
						? Mv::to(y+1+cy, x+12+cx) + bar + Theme::c("main_fg") + rjust(to_string(mem.percent.at(name).back()) + "%", 5)
							+ Mv::to(y+2+cy, x+1+cx) + graphics
						: Mv::to(y+2+cy, x+cx + (gh >= 2 ? 0 : 1)) + graphics + up_i + rjust(to_string(mem.percent.at(name).back()) + "%", 4));
				cy += (gh == 0 ? 2 : gh + 1);
			}
			else {
				out += Mv::to(y+1+cy, x+1+cx) + ljust(title, (mem_size > 1 ? 5 : 1)) + (gh >= 2 ? "" : " ")
					+ graphics + Theme::c("title") + rjust(humanized, (mem_size > 1 ? 9 : 7));
				cy += (gh == 0 ? 1 : gh);
			}
		}
		if (graph_height > 0 and not separators and lines_view and not combined and cy < height - 2)
			out += Mv::to(y+1+cy, x+1+cx) + divider;
		if (combined and mem_size > 2) {
			//? One stacked history graph (used + cached) with a legend underneath
			std::vector<std::pair<string, string>> items;
			for (const string name : { "used", "available", "cached", "commit" })
				if (Config::getB("mem_show_" + name)) items.emplace_back(name, name);
			if (show_swap and has_swap) items.emplace_back("page_used", "page_used");
			const bool two_cols = (mem_width >= 44);
			const int legend_rows = (two_cols ? ((int)items.size() + 1) / 2 : (int)items.size());
			const int avail_rows = height - 2 - cy;
			int g_rows = max(2, avail_rows - legend_rows - 1);
			const int g_cols = mem_width - 1;
			auto to_bg = [](string c) { auto i = c.find("38;"); if (i != string::npos) c.replace(i, 3, "48;"); return c; };
			const string col_used = Theme::g("used").at(75), col_cached = Theme::g("cached").at(75);
			const string bg_used = to_bg(col_used), bg_cached = to_bg(col_cached);
			const auto& hu = mem.percent.at("used");
			const auto& hc = mem.percent.at("cached");
			const bool show_used = Config::getB("mem_show_used"), show_cached = Config::getB("mem_show_cached");
			const bool fine_blocks = Config::getB("mem_fine_blocks");
			static const array<string, 9> eighths = { " ", "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█" };
			//? "block" draws half/eighth blocks with a background colour for the cached part, other symbols use the graph symbol tables
			const string sym = (graph_symbol == "default" ? Config::getS("graph_symbol") : graph_symbol);
			const bool halves = (sym == "block");
			const auto& table = Symbols::graph_symbols.at(sym + "_up");
			//? One stack: used at the bottom, then cached, then the page file, all on one scale (memory + page file capacity)
			struct Seg { const deque<long long>* h; double mul; string col; };
			vector<Seg> segs;
			if (show_used) segs.push_back({&hu, 1.0, col_used});
			if (show_cached) segs.push_back({&hc, 1.0, col_cached});
			const bool page_on = (show_swap and has_swap and Mem::totalMem > 0);
			double cap = 100.0;
			if (page_on) {
				const double pmul = (double)mem.stats.at("page_total") / (double)Mem::totalMem;
				cap += 100.0 * pmul;
				segs.push_back({&mem.percent.at("page_used"), pmul, Theme::g("cpu").at(75)});
			}
			//? Cumulative levels (0..cap) of every segment at a history index
			auto cumul = [&](int idx, double* cl) {
				double acc = 0;
				for (size_t k = 0; k < segs.size(); k++) {
					const auto& h = *segs[k].h;
					double v = (idx >= 0 and idx < (int)h.size()) ? h[idx] * segs[k].mul : 0.0;
					if (k == 1 and show_used and show_cached) v = max(0.0, min(v, 100.0 - acc));
					acc += v;
					cl[k] = acc;
				}
			};
			const int g_h = hu.size();
			for (int row = 0; row < g_rows and not segs.empty(); row++) {
				string line = Mv::to(y + 1 + cy + row, x + 1);
				string cur_fg, cur_bg;
				const int base_row = g_rows - 1 - row;
				for (int col = 0; col < g_cols; col++) {
					if (not halves) {
						const int base = base_row * 4;
						int ft[2];
						double part[8] = {0};
						for (int k = 0; k < 2; k++) {
							double cl[4];
							cumul(g_h - 2 * g_cols + 2 * col + k, cl);
							double prev = 0;
							for (size_t s = 0; s < segs.size(); s++) {
								const int lo = max(0, min(4, (int)round(prev / cap * g_rows * 4) - base));
								const int hi = max(0, min(4, (int)round(cl[s] / cap * g_rows * 4) - base));
								part[s] += max(0, hi - lo);
								prev = cl[s];
							}
							ft[k] = max(0, min(4, (int)round(cl[segs.size() - 1] / cap * g_rows * 4) - base));
						}
						size_t best = 0;
						for (size_t s = 1; s < segs.size(); s++) if (part[s] > part[best]) best = s;
						if (ft[0] + ft[1] > 0 and segs[best].col != cur_fg) { line += segs[best].col; cur_fg = segs[best].col; }
						line += table.at(ft[0] * 5 + ft[1]);
						continue;
					}
					double cl[4];
					cumul(g_h - g_cols + col, cl);
					const int base = base_row * 8;
					int lv[4];
					for (size_t s = 0; s < segs.size(); s++) {
						lv[s] = max(0, min(8, (int)round(cl[s] / cap * g_rows * 8) - base));
						if (not fine_blocks) lv[s] = (lv[s] + 2) / 4 * 4;  //? half blocks only, the eighth blocks are missing from some fonts
					}
					string fg = cur_fg, bg = Term::bg, ch = " ";
					//? Lowest segment reaching into the cell is drawn as the glyph, the next one above it as the background
					int prev = 0;
					bool have_fg = false;
					for (size_t s = 0; s < segs.size(); s++) {
						if (lv[s] <= prev) continue;
						if (not have_fg) { fg = segs[s].col; ch = (lv[s] == 8 ? "█" : eighths[lv[s]]); have_fg = true; }
						else { bg = to_bg(segs[s].col); break; }
						prev = lv[s];
					}
					if (bg != cur_bg) { line += bg; cur_bg = bg; }
					if (fg != cur_fg and ch != " ") { line += fg; cur_fg = fg; }
					line += ch;
				}
				out += line + Fx::reset;
			}
			cy += g_rows;
			if (cy < height - 2 and legend_rows > 0) {
				const int col_w = two_cols ? (mem_width - 2) / 2 : mem_width - 2;
				for (size_t i = 0; i < items.size(); i++) {
					const auto& name = items[i].first;
					const int lrow = two_cols ? (int)(i / 2) : (int)i;
					const int lcol = two_cols ? (int)(i % 2) * col_w : 0;
					if (cy + 1 + lrow > height - 3 + 1) break;
					const string color = (name == "used" ? col_used : name == "cached" ? col_cached
						: name == "available" ? Theme::g("free").at(75) : name == "commit" ? Theme::g("available").at(75) : Theme::g("cpu").at(75));
					const string label = (name == "used" ? "Used:" : name == "available" ? "Avail:" : name == "cached" ? "Cached:" : name == "commit" ? "Commit:" : "Page:");
					const string val = floating_humanizer(mem.stats.at(name));
					const string pct = to_string(mem.percent.at(name).back()) + "%";
					const string text = label + rjust(val, col_w - 4 - (int)label.size() - (int)pct.size() - 1) + " " + pct;
					out += Mv::to(y + 1 + cy + lrow, x + 1 + lcol) + color + "■ " + Theme::c("main_fg") + uresize(text, col_w - 2);
				}
			}
		}

		//? Disks
		if (show_disks) {
			const auto& disks = mem.disks;
			cx = mem_width; cy = 0;
			const bool big_disk = disks_width >= 25;
			divider = Mv::l(1) + Theme::c("div_line") + Symbols::div_left + Symbols::h_line * disks_width + Theme::c("mem_box") + Fx::ub + Symbols::div_right + Mv::l(disks_width);
			const string hu_div = Theme::c("div_line") + Symbols::h_line + Theme::c("main_fg");
			if (io_mode) {
				for (const auto& mount : mem.disks_order) {
					if (not disks.contains(mount)) continue;
					if (cy > height - 3) break;
					const auto& disk = disks.at(mount);
					if (disk.io_read.empty()) continue;
					const string total = floating_humanizer(disk.total, not big_disk);
					out += Mv::to(y+1+cy, x+1+cx) + divider + Theme::c("title") + Fx::b + uresize(mount.front() + ": "s + disk.name, disks_width - 8) + Mv::to(y + 1 + cy, x + cx + disks_width - total.size())
						+ trans(total) + Fx::ub;
					if (big_disk) {
						const string used_percent = to_string(disk.used_percent);
						out += Mv::to(y+1+cy, x+1+cx + round((double)disks_width / 2) - round((double)used_percent.size() / 2) - 1) + hu_div + used_percent + '%' + hu_div;
					}
					out += Mv::to(y+2+cy++, x+1+cx) + (big_disk ? " IO% " : " IO   " + Mv::l(2)) + Theme::c("inactive_fg") + graph_bg * (disks_width - 6)
						+ Mv::l(disks_width - 6) + io_graphs.at(mount + "_activity")(disk.io_activity, redraw or data_same) + Theme::c("main_fg");
					if (++cy > height - 3) break;
					if (io_graph_combined) {
						auto comb_val = disk.io_read.back() + disk.io_write.back();
						const string humanized = (disk.io_write.back() > 0 ? "▼"s : ""s) + (disk.io_read.back() > 0 ? "▲"s : ""s)
												+ (comb_val > 0 ? Mv::r(1) + floating_humanizer(comb_val, true) : "RW");
						if (disks_io_h == 1) out += Mv::to(y+1+cy, x+1+cx) + string(5, ' ');
						out += Mv::to(y+1+cy, x+1+cx) + io_graphs.at(mount)({comb_val}, redraw or data_same)
							+ Mv::to(y+1+cy, x+1+cx) + Theme::c("main_fg") + humanized;
						cy += disks_io_h;
					}
					else {
						const string human_read = (disk.io_read.back() > 0 ? "▲" + floating_humanizer(disk.io_read.back(), true) : "R");
						const string human_write = (disk.io_write.back() > 0 ? "▼" + floating_humanizer(disk.io_write.back(), true) : "W");
						if (disks_io_h <= 3) out += Mv::to(y+1+cy, x+1+cx) + string(5, ' ') + Mv::to(y+cy + disks_io_h, x+1+cx) + string(5, ' ');
						out += Mv::to(y+1+cy, x+1+cx) + io_graphs.at(mount + "_read")(disk.io_read, redraw or data_same) + Mv::l(disks_width)
							+ Mv::d(1) + io_graphs.at(mount + "_write")(disk.io_write, redraw or data_same)
							+ Mv::to(y+1+cy, x+1+cx) + human_read + Mv::to(y+cy + disks_io_h, x+1+cx) + human_write;
						cy += disks_io_h;
					}
				}
			}
			else {
				for (const auto& mount : mem.disks_order) {
					if (not disks.contains(mount)) continue;
					if (cy > height - 3) break;
					const auto& disk = disks.at(mount);
					auto comb_val = (not disk.io_read.empty() ? disk.io_read.back() + disk.io_write.back() : 0ll);
					const string human_io = (comb_val > 0 ? (disk.io_write.back() > 0 and big_disk ? "▼"s : ""s) + (disk.io_read.back() > 0 and big_disk ? "▲"s : ""s)
											+ floating_humanizer(comb_val, true) : "");
					const string human_total = floating_humanizer(disk.total, not big_disk);
					const string human_used = floating_humanizer(disk.used, not big_disk);
					const string human_free = floating_humanizer(disk.free, not big_disk);

					out += Mv::to(y+1+cy, x+1+cx) + divider + Theme::c("title") + Fx::b + uresize(mount.front() + ": "s + disk.name, disks_width - 8) + Mv::to(y + 1 + cy, x + cx + disks_width - human_total.size())
						+ trans(human_total) + Fx::ub + Theme::c("main_fg");
					if (big_disk and not human_io.empty())
						out += Mv::to(y+1+cy, x+1+cx + round((double)disks_width / 2) - round((double)human_io.size() / 2) - 1) + hu_div + human_io + hu_div;
					if (++cy > height - 3) break;
					if (show_io_stat and io_graphs.contains(mount + "_activity")) {
						out += Mv::to(y+1+cy, x+1+cx) + (big_disk ? " IO% " : " IO   " + Mv::l(2)) + Theme::c("inactive_fg") + graph_bg * (disks_width - 6) + Theme::g("available").at(clamp(disk.io_activity.back(), 50ll, 100ll))
							+ Mv::l(disks_width - 6) + io_graphs.at(mount + "_activity")(disk.io_activity, redraw or data_same) + Theme::c("main_fg");
						if (not big_disk) out += Mv::to(y+1+cy, x+cx+1) + Theme::c("main_fg") + human_io;
						if (++cy > height - 3) break;
					}

					out += Mv::to(y + 1 + cy, x + 1 + cx) + (big_disk ? " Free:" + rjust(to_string(disk.free_percent) + '%', 4) : "F") + ' '
						+ disk_meters_free.at(mount)(disk.free_percent) + rjust(human_free, (big_disk ? 9 : 5));
					if (++cy > height - 3) break;

					if (cmp_less_equal(disks.size() * 3 + (show_io_stat ? disk_ios : 0), height - 1)) {
						out += Mv::to(y + 1 + cy, x + 1 + cx) + (big_disk ? " Used:" + rjust(to_string(disk.used_percent) + '%', 4) : "U") + ' '
							+ disk_meters_used.at(mount)(disk.used_percent) + rjust(human_used, (big_disk ? 9 : 5));
						cy++;
						if (cmp_less_equal(disks.size() * 4 + (show_io_stat ? disk_ios : 0), height - 1)) cy++;
					}

				}
			}
			if (cy < height - 2) out += Mv::to(y+1+cy, x+1+cx) + divider;
		}



		redraw = false;
		return out + Fx::reset;
	}

}

namespace Net {
	int width_p = 45, height_p = 32;
	int min_width = 36, min_height = 6;
	int x = 1, y, width = 20, height;
	int b_x, b_y, b_width, b_height, d_graph_height, u_graph_height;
	bool shown = true, redraw = true;
	string old_ip;
	unordered_flat_map<string, Draw::Graph> graphs;
	string box;

	string draw(const net_info& net, const bool force_redraw, const bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		auto& net_sync = Config::getB("net_sync");
		auto& net_auto = Config::getB("net_auto");
		auto& tty_mode = Config::getB("tty_mode");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_net"));
		string ip_addr = (net.ipv4.empty() ? net.ipv6 : net.ipv4);
		if (ip_addr.size() > width - 28) ip_addr.resize(15);
		const int ip_size = ip_addr.size();
		if (old_ip != ip_addr) {
			old_ip = ip_addr;
			redraw = true;
		}
		string out;
		out.reserve(width * height);
		const string title_left = Theme::c("net_box") + Fx::ub + Symbols::title_left;
		const string title_right = Theme::c("net_box") + Fx::ubul + Symbols::title_right;
		const int i_size = min((int)selected_iface.size(), width - ip_size - 19);
		const long long down_max = (net_auto ? graph_max.at("download") : ((long long)(Config::getI("net_download")) << 20) / 8);
		const long long up_max = (net_auto ? graph_max.at("upload") : ((long long)(Config::getI("net_upload")) << 20) / 8);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			out = box;
			//? Graphs
			graphs.clear();
			if (net.bandwidth.at("download").empty() or net.bandwidth.at("upload").empty())
				return out + Fx::reset;
			graphs["download"] = Draw::Graph{width - b_width - 2, u_graph_height, "download", net.bandwidth.at("download"), graph_symbol, false, true, down_max};
			graphs["upload"] = Draw::Graph{width - b_width - 2, d_graph_height, "upload", net.bandwidth.at("upload"), graph_symbol, Config::getB("net_invert_lower"), true, up_max};

			//? Interface selector and buttons

			out += Mv::to(y, x + width - i_size - 9) + title_left + Fx::b + Theme::c("hi_fg") + "<b " + Theme::c("title")
				+ uresize(selected_iface, i_size) + Theme::c("hi_fg") + " n>" + title_right;
			Input::mouse_mappings["b"] = { y, x + width - i_size - 8, 1, 3 };
			Input::mouse_mappings["n"] = { y, x + width - 6, 1, 3 };
			if (width - i_size - ip_size - 20 > 4) {
				out += Mv::to(y, x + width - i_size - 15) + title_left + Theme::c("hi_fg") + (net.stat.at("download").offset + net.stat.at("upload").offset > 0 ? Fx::bul : "") + 'z'
					+ Theme::c("title") + "ero" + title_right;
				Input::mouse_mappings["z"] = { y, x + width - i_size - 14, 1, 4 };
			}
			if (width - i_size - ip_size - 20 > 10) {
				out += Mv::to(y, x+width - i_size - 21) + title_left + Theme::c("hi_fg") + (net_auto ? Fx::bul : "") + 'a' + Theme::c("title") + "uto" + title_right;
				Input::mouse_mappings["a"] = {y, x+width - i_size - 20, 1, 4};
			}
			if (width - i_size - ip_size - 20 > 16) {
				out += Mv::to(y, x+width - i_size - 27) + title_left + Theme::c("title") + (net_sync ? Fx::bul : "") + 's' + Theme::c("hi_fg")
					+ 'y' + Theme::c("title") + "nc" + title_right;
				Input::mouse_mappings["y"] = {y, x+width - i_size - 26, 1, 4};
			}
		}

		//? IP or device address
		if (not ip_addr.empty()) {
			out += Mv::to(y, x + 8) + title_left + Theme::c("title") + Fx::b + ip_addr + title_right;
		}

		//? Graphs and stats
		int cy = 0;
		for (const string dir : {"download", "upload"}) {
			out += Mv::to(y+1 + (dir == "upload" ? u_graph_height : 0), x + 1) + graphs.at(dir)(net.bandwidth.at(dir), redraw or data_same or not net.connected)
				+ Mv::to(y+1 + (dir == "upload" ? height - 3: 0), x + 1) + Fx::ub + Theme::c("graph_text")
				+ floating_humanizer((dir == "upload" ? up_max : down_max), true);
			const string speed = floating_humanizer(net.stat.at(dir).speed, false, 0, false, true);
			const string speed_bits = (b_width >= 20 ? floating_humanizer(net.stat.at(dir).speed, false, 0, true, true) : "");
			const string top = floating_humanizer(net.stat.at(dir).top, false, 0, true, true);
			const string total = floating_humanizer(net.stat.at(dir).total);
			const string symbol = (dir == "upload" ? "▲" : "▼");
			out += Mv::to(b_y+1+cy, b_x+1) + Fx::ub + Theme::c("main_fg") + symbol + ' ' + ljust(speed, 10) + (b_width >= 20 ? rjust('(' + speed_bits + ')', 13) : "");
			cy += (b_height == 5 ? 2 : 1);
			if (b_height >= 8) {
				out += Mv::to(b_y+1+cy, b_x+1) + symbol + ' ' + "Top: " + rjust('(' + top, (b_width >= 20 ? 17 : 9)) + ')';
				cy++;
			}
			if (b_height >= 6) {
				out += Mv::to(b_y+1+cy, b_x+1) + symbol + ' ' + "Total: " + rjust(total, (b_width >= 20 ? 16 : 8));
				cy += (b_height > 6 and b_height % 2 ? 2 : 1);
			}
		}


		redraw = false;
		return out + Fx::reset;
	}

}

namespace Proc {
	int width_p = 55, height_p = 68;
	int min_width = 44, min_height = 16;
	int x, y, width = 20, height;
	int start, selected, select_max;
	bool shown = true, redraw = true;
	int selected_pid = 0, selected_depth = 0;
	string selected_name;
	string selected_status;
	unordered_flat_map<size_t, Draw::Graph> p_graphs;
	unordered_flat_map<size_t, bool> p_wide_cmd;
	unordered_flat_map<size_t, int> p_counters;
	int counter = 0;
	Draw::TextEdit filter;
	Draw::Graph detailed_cpu_graph;
	Draw::Graph detailed_mem_graph;
	int user_size, thread_size, prog_size, cmd_size, tree_size;
	int dgraph_x, dgraph_width, d_width, d_x, d_y;

	string box;

	int selection(const string& cmd_key) {
		auto start = Config::getI("proc_start");
		auto selected = Config::getI("proc_selected");
		auto last_selected = Config::getI("proc_last_selected");
		const int select_max = (Config::getB("show_detailed") ? Proc::select_max - 8 : Proc::select_max);
		auto& vim_keys = Config::getB("vim_keys");

		int numpids = Proc::numpids;
		if ((cmd_key == "up" or (vim_keys and cmd_key == "k")) and selected > 0) {
			if (start > 0 and selected == 1) start--;
			else selected--;
			if (Config::getI("proc_last_selected") > 0) Config::set("proc_last_selected", 0);
		}
		else if (cmd_key == "mouse_scroll_up" and start > 0) {
			start = max(0, start - 3);
		}
		else if (cmd_key == "mouse_scroll_down" and start < numpids - select_max) {
			start = min(numpids - select_max, start + 3);
		}
		else if (cmd_key == "down" or (vim_keys and cmd_key == "j")) {
			if (start < numpids - select_max and selected == select_max) start++;
			else if (selected == 0 and last_selected > 0) {
				selected = last_selected;
				Config::set("proc_last_selected", 0);
			}
			else selected++;
		}
		else if (cmd_key == "page_up") {
			if (selected > 0 and start == 0) selected = 0;
			else start = max(0, start - select_max);
		}
		else if (cmd_key == "page_down") {
			if (selected > 0 and start >= numpids - select_max) selected = select_max;
			else start = clamp(start + select_max, 0, max(0, numpids - select_max));
		}
		else if (cmd_key == "home" or (vim_keys and cmd_key == "g")) {
			start = 0;
			if (selected > 0) selected = 1;
		}
		else if (cmd_key == "end" or (vim_keys and cmd_key == "G")) {
			start = max(0, numpids - select_max);
			if (selected > 0) selected = select_max;
		}
		else if (cmd_key.starts_with("mousey")) {
			int mouse_y = std::stoi(cmd_key.substr(6));
			start = clamp((int)round((double)mouse_y * (numpids - select_max - 2) / (select_max - 2)), 0, max(0, numpids - select_max));
		}

		bool changed = false;
		if (start != Config::getI("proc_start")) {
			Config::set("proc_start", start);
			changed = true;
		}
		if (selected != Config::getI("proc_selected")) {
			Config::set("proc_selected", selected);
			changed = true;
		}
		return (not changed ? -1 : selected);
	}

	string draw(const vector<proc_info>& plist, const bool force_redraw, const bool data_same) {
		if (Runner::stopping) return "";
		auto& services = Config::getB("proc_services");
		const bool proc_tree = (not services and Config::getB("proc_tree"));
		const bool show_detailed = (Config::getB("show_detailed") and cmp_equal(Proc::detailed.last_pid, Config::getI("detailed_pid")));
		const bool proc_gradient = (Config::getB("proc_gradient") and not Config::getB("lowcolor") and Theme::gradients.contains("proc"));
		auto& proc_colors = Config::getB("proc_colors");
		auto& tty_mode = Config::getB("tty_mode");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_proc"));
		auto& graph_bg = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(6);
		auto& mem_bytes = Config::getB("proc_mem_bytes");
		auto& vim_keys = Config::getB("vim_keys");
		auto& sorting = (services ? Config::getS("services_sorting") : Config::getS("proc_sorting"));
		start = Config::getI("proc_start");
		selected = Config::getI("proc_selected");
		const int y = show_detailed ? Proc::y + 8 : Proc::y;
		const int height = show_detailed ? Proc::height - 8 : Proc::height;
		const int select_max = show_detailed ? Proc::select_max - 8 : Proc::select_max;
		int numpids = Proc::numpids;
		if (force_redraw) redraw = true;
		string out;
		out.reserve(width * height);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			out = box;
			const string title_left = Theme::c("proc_box") + Symbols::title_left;
			const string title_right = Theme::c("proc_box") + Symbols::title_right;
			const string title_left_down = Theme::c("proc_box") + Symbols::title_left_down;
			const string title_right_down = Theme::c("proc_box") + Symbols::title_right_down;
			for (const auto& key : {"T", "K", "S", "enter"})
				if (Input::mouse_mappings.contains(key)) Input::mouse_mappings.erase(key);

			//? Adapt sizes of text fields
			user_size = (width < 75 ? 5 : 10);
			thread_size = (services or width < 75 ? - 1 : 4);
			prog_size = (width > 70 ? 16 : ( width > 55 ? 8 : width - user_size - thread_size - 33));
			cmd_size = (width > 55 ? width - prog_size - user_size - thread_size - 33 : -1);
			tree_size = width - user_size - thread_size - 23;

			//? Detailed box
			if (show_detailed) {
				const bool alive = detailed.status != "Stopped";
				dgraph_x = x;
				dgraph_width = max(width / 3, width - 121);
				d_width = width - dgraph_width - 1;
				d_x = x + dgraph_width + 1;
				d_y = Proc::y;

				//? Create cpu and mem graphs if process is alive
				if (alive) {
					detailed_cpu_graph = Draw::Graph{dgraph_width - 1, 7, "cpu", detailed.cpu_percent, graph_symbol, false, true};
					detailed_mem_graph = Draw::Graph{d_width / 3, 1, "", detailed.mem_bytes, graph_symbol, false, false, detailed.first_mem};
				}
				else if (detailed.cpu_percent.size() < 2) {
					detailed_cpu_graph = Draw::Graph{ dgraph_width - 1, 7, "cpu", {0}, graph_symbol, false, false};
					detailed_mem_graph = Draw::Graph{ d_width / 3, 1, "", {0}, graph_symbol, false, false, detailed.first_mem};
				}

				//? Draw structure of details box
				const string pid_str = to_string(detailed.entry.pid);
				out += Mv::to(y, x) + Theme::c("proc_box") + Symbols::div_left + Symbols::h_line + title_left + Theme::c("hi_fg") + Fx::b
				+ (tty_mode ? "4" : Symbols::superscript.at(4)) + Theme::c("title") + "proc"
					+ Fx::ub + title_right + Symbols::h_line * (width - 10) + Symbols::div_right
					+ Mv::to(d_y, dgraph_x + 2) + title_left + Fx::b + Theme::c("title") + pid_str + Fx::ub + title_right
					+ title_left + Fx::b + Theme::c("title") + uresize(detailed.entry.name, dgraph_width - pid_str.size() - 7, true) + Fx::ub + title_right;

				out += Mv::to(d_y, d_x - 1) + Theme::c("proc_box") + Symbols::div_up + Mv::to(y, d_x - 1) + Symbols::div_down + Theme::c("div_line");
				for (const int& i : iota(1, 8)) out += Mv::to(d_y + i, d_x - 1) + Symbols::v_line;

				const string& t_color = ((not services and not alive) or selected > 0 ? Theme::c("inactive_fg") : Theme::c("title"));
				const string& hi_color = ((not services and not alive) or selected > 0 ? t_color : Theme::c("hi_fg"));
				const string hide = (selected > 0 ? t_color + "hide " : Theme::c("title") + "hide " + Theme::c("hi_fg"));
				int mouse_x = d_x + 2;
				out += Mv::to(d_y, d_x + 1);
				if (services) {
					if (detailed.can_stop and detailed.status != "Stopped") {
						out += Fx::ub + title_left + Fx::b + t_color + 's' + hi_color + 't' + t_color + "op" + Fx::ub + title_right;
						if (alive and selected == 0) Input::mouse_mappings["t"] = { d_y, mouse_x, 1, 4 };
						mouse_x += 6;
					}
					else if (detailed.status == "Stopped") {
						out += Fx::ub + title_left + Fx::b + t_color + 's' + hi_color + 't' + t_color + "art" + Fx::ub + title_right;
						if (alive and selected == 0) Input::mouse_mappings["t"] = { d_y, mouse_x, 1, 5 };
						mouse_x += 7;
					}

					if (detailed.can_pause and detailed.status == "Running") {
						out += Fx::ub + title_left + Fx::b + t_color + "pa" + hi_color + 'u' + t_color + "se" + Fx::ub + title_right;
						if (alive and selected == 0) Input::mouse_mappings["u"] = { d_y, mouse_x, 1, 5 };
						mouse_x += 7;
					}
					else if (detailed.status == "Paused") {
						out += Fx::ub + title_left + Fx::b + t_color + "contin" + hi_color + 'u' + t_color + 'e' + Fx::ub + title_right;
						if (alive and selected == 0) Input::mouse_mappings["u"] = { d_y, mouse_x, 1, 8 };
						mouse_x += 10;
					}
					
					out += Fx::ub + title_left + Fx::b + hi_color + 'S' + t_color + "tart-type" + Fx::ub + title_right;
					if (selected == 0) Input::mouse_mappings["s"] = { d_y, mouse_x, 1, 10 };
					mouse_x += 12;
				}
				else {
					out += Fx::ub + title_left + hi_color + Fx::b + 't' + t_color + "erminate" + Fx::ub + title_right;
					if (alive and selected == 0) Input::mouse_mappings["t"] = { d_y, mouse_x, 1, 9 };
					mouse_x += 11;
				}
				
				/*out += title_left + hi_color + Fx::b + (vim_keys ? 'K' : 'k') + t_color + "ill" + Fx::ub + title_right
					+ title_left + hi_color + Fx::b + 's' + t_color + "ignals" + Fx::ub + title_right
					+ Mv::to(d_y, d_x + d_width - 10) + title_left + t_color + Fx::b + hide + Symbols::enter + Fx::ub + title_right;
				if (alive and selected == 0) {
					Input::mouse_mappings["k"] = {d_y, mouse_x, 1, 4};
					mouse_x += 6;
					Input::mouse_mappings["s"] = {d_y, mouse_x, 1, 7};
				}*/
				out += Mv::to(d_y, d_x + d_width - 10) + title_left + t_color + Fx::b + hide + Symbols::enter + Fx::ub + title_right;
				if (selected == 0) Input::mouse_mappings["enter"] = {d_y, d_x + d_width - 9, 1, 6};

				//? Labels
				const int item_fit = floor((double)(d_width - 2) / 10);
				const int item_width = floor((double)(d_width - 2) / min(item_fit, 7));
				out += Mv::to(d_y + 1, d_x + 1) + Fx::b + Theme::c("title")
										+ cjust("Status:", item_width)
										+ cjust("Elapsed:", item_width);
				if (item_fit >= 3) out += cjust("IO/R:", item_width);
				if (item_fit >= 4) out += cjust("IO/W:", item_width);
				if (item_fit >= 5) out += cjust((services ? "Start:" : "Parent :"), item_width);
				if (item_fit >= 6) out += cjust((services ? "Owner:" : "User:"), item_width);
				if (item_fit >= 7) out += cjust("Threads:", item_width);
				//if (item_fit >= 8) out += cjust("Nice:", item_width);


				//? Command line
				for (int i = 0; const auto& l : (services ? array<const char, 3>{'D', 'S', 'C'} : array<const char, 3>{'C', 'M', 'D'}))
				out += Mv::to(d_y + 5 + i++, d_x + 1) + l;

				out += Theme::c("main_fg") + Fx::ub;
				const string& text = (services ? detailed.description : detailed.entry.cmd);
				const int txt_size = ulen(text, true);
				for (int num_lines = min(3, (int)ceil((double)txt_size / (d_width - 5))), i = 0; i < num_lines; i++) {
					out += Mv::to(d_y + 5 + (num_lines == 1 ? 1 : i), d_x + 3)
						+ cjust(luresize(text, txt_size - (d_width - 5) * i, true), d_width - 5, true, true);
				}

			}

			//? Filter
			auto& filtering = Config::getB("proc_filtering"); // ? filter(20) : Config::getS("proc_filter"))
			const auto filter_text = (filtering) ? filter(max(6, width - 58)) : uresize(Config::getS("proc_filter"), max(6, width - 58));
			out += Mv::to(y, x+9) + title_left + (not filter_text.empty() ? Fx::b : "") + Theme::c("hi_fg") + 'f'
				+ Theme::c("title") + (not filter_text.empty() ? ' ' + filter_text : "ilter")
				+ (not filtering and not filter_text.empty() ? Theme::c("hi_fg") + " del" : "")
				+ (filtering ? Theme::c("hi_fg") + ' ' + Symbols::enter : "") + Fx::ub + title_right;
			if (not filtering) {
				int f_len = (filter_text.empty() ? 6 : ulen(filter_text) + 2);
				Input::mouse_mappings["f"] = {y, x + 10, 1, f_len};
				if (filter_text.empty() and Input::mouse_mappings.contains("delete"))
					Input::mouse_mappings.erase("delete");
				else if (not filter_text.empty())
					Input::mouse_mappings["delete"] = {y, x + 11 + f_len, 1, 3};
			}

			//? per-core, reverse, tree and sorting
			const int sort_len = sorting.size();
			const int sort_pos = x + width - sort_len - 8;

			if (width > 65 + sort_len) {
				out += Mv::to(y, sort_pos - 35) + title_left + (Config::getB("proc_per_core") ? Fx::bul : "") + Theme::c("title")
					+ "per-" + Theme::c("hi_fg") + 'c' + Theme::c("title") + "ore" + Fx::ubul + title_right;
				Input::mouse_mappings["c"] = {y, sort_pos - 34, 1, 8};
			}
			if (width > 55 + sort_len) {
				out += Mv::to(y, sort_pos - 25) + title_left + (Config::getB("proc_reversed") ? Fx::bul : "") + Theme::c("hi_fg")
					+ 'r' + Theme::c("title") + "everse" + Fx::ubul + title_right;
				Input::mouse_mappings["r"] = {y, sort_pos - 24, 1, 7};
			}
			if (width > 45 + sort_len) {
				out += Mv::to(y, sort_pos - 16) + title_left + (Config::getB("proc_tree") ? Fx::bul : "") + (services ? Theme::c("inactive_fg") : Theme::c("title")) + "tre"
					+ (services ? "" : Theme::c("hi_fg")) + 'e' + Fx::ubul + title_right;
				Input::mouse_mappings["e"] = {y, sort_pos - 15, 1, 4};
			}
			if (width > 35 + sort_len) {
				out += Mv::to(y, sort_pos - 10) + title_left + (Config::getB("proc_services") ? Fx::bul : "") + Theme::c("hi_fg") + 's' + Theme::c("title") + "ervices"
					+ Fx::ubul + title_right;
				Input::mouse_mappings["s"] = { y, sort_pos - 9, 1, 4 };
			}
			out += Mv::to(y, sort_pos) + title_left + Fx::b + Theme::c("hi_fg") + "< " + Theme::c("title") + sorting + Theme::c("hi_fg")
				+ " >" + Fx::ub + title_right;
				Input::mouse_mappings["left"] = {y, sort_pos + 1, 1, 2};
				Input::mouse_mappings["right"] = {y, sort_pos + sort_len + 3, 1, 2};

			//? select, info and signal buttons
			const string down_button = (selected == select_max and start == numpids - select_max ? Theme::c("inactive_fg") : Theme::c("hi_fg")) + Symbols::down;
			const string t_color = (selected == 0 ? Theme::c("inactive_fg") : Theme::c("title"));
			const string hi_color = (selected == 0 ? Theme::c("inactive_fg") : Theme::c("hi_fg"));
			int mouse_x = x + 14;
			out += Mv::to(y + height - 1, x + 1) + title_left_down + Fx::b + hi_color + Symbols::up + Theme::c("title") + " select " + down_button + Fx::ub + title_right_down
				+ title_left_down + Fx::b + t_color + "info " + hi_color + Symbols::enter + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings["enter"] = {y + height - 1, mouse_x, 1, 6};
				mouse_x += 8;
			
			if (services) {
				out += title_left_down + Fx::b + t_color + "s" + hi_color + 't' + t_color + "art/s" + hi_color + 't' + t_color + "op" + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings["t"] = { y + height - 1, mouse_x, 1, 10 };
				mouse_x += 12;
			}
			else {
				out += title_left_down + Fx::b + hi_color + 't' + t_color + "erminate" + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings["t"] = { y + height - 1, mouse_x, 1, 9 };
				mouse_x += 11;
			}
			
			/*if (width > 55) {
				out += title_left_down + Fx::b + hi_color + (vim_keys ? 'K' : 'k') + t_color + "ill" + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings["k"] = {y + height - 1, mouse_x, 1, 4};
				mouse_x += 6;
			}
			out += title_left_down + Fx::b + hi_color + 's' + t_color + "ignals" + Fx::ub + title_right_down;
			if (selected > 0) Input::mouse_mappings["s"] = {y + height - 1, mouse_x, 1, 7};*/

			//? Labels for fields in list
			if (not proc_tree)
				out += Mv::to(y+1, x+1) + Theme::c("title") + Fx::b
					+ (is_in(sorting, "pid", "service") ? Fx::ul : "") + rjust((services ? "Service:" : "Pid:"), 8) + (services ? "" : Fx::uul) + ' '
					+ (is_in(sorting, "name", "service") ? Fx::ul : "") + ljust((services ? "" : "Program:"), prog_size) + Fx::uul + ' '
					+ (cmd_size > 0 ? (is_in(sorting, "command", "caption") ? Fx::ul : "") + ljust((services ? "Caption:" : "Command:"), cmd_size) + Fx::uul : "") + ' ';
			else
				out += Mv::to(y+1, x+1) + Theme::c("title") + Fx::b
					+ (is_in(sorting, "pid", "name", "command") ? Fx::ul : "") + ljust("Tree:", tree_size) + Fx::uul + ' ';

			out += (thread_size > 0 ? Mv::l(4) + (sorting == "threads" ? Fx::ul : "") + "Threads: " + Fx::uul : "")
					+ (is_in(sorting, "user", "status") ? Fx::ul : "") + ljust((services ? "Status:" : "User:"), user_size) + Fx::uul + ' '
					+ (sorting == "memory" ? Fx::ul : "") + rjust((mem_bytes ? "MemB" : "Mem%"), 5) + Fx::uul + ' '
					+ (sorting.starts_with("cpu") ? Fx::ul : "") + rjust("Cpu%", 10) + Fx::uul + Fx::ub;
		}
		//* End of redraw block

		//? Draw details box if shown
		if (show_detailed) {
			const bool alive = detailed.status != "Stopped";
			const int item_fit = floor((double)(d_width - 2) / 10);
			const int item_width = floor((double)(d_width - 2) / min(item_fit, 7));

			//? Graph part of box
			string cpu_str = (alive ? to_string(detailed.entry.cpu_p) : "");
			if (alive) {
				cpu_str.resize((detailed.entry.cpu_p < 10 or detailed.entry.cpu_p >= 100 ? 3 : 4));
				cpu_str += '%';
			}
			out += Mv::to(d_y + 1, dgraph_x + 1) + Fx::ub + detailed_cpu_graph(detailed.cpu_percent, (redraw or data_same or not alive))
				+ Mv::to(d_y + 1, dgraph_x + 1) + Theme::c("title") + Fx::b + cpu_str;
			for (int i = 0; const auto& l : {'C', 'P', 'U'})
					out += Mv::to(d_y + 3 + i++, dgraph_x + 1) + l;

			//? Info part of box
			const string stat_color = (not alive ? Theme::c("inactive_fg") : (detailed.status == "Running" ? Theme::c("proc_misc") : Theme::c("main_fg")));
			out += Mv::to(d_y + 2, d_x + 1) + stat_color + Fx::ub
									+ cjust(detailed.status, item_width) + Theme::c("main_fg")
									+ cjust(detailed.elapsed, item_width);
			if (item_fit >= 3) out += cjust(detailed.io_read, item_width);
			if (item_fit >= 4) out += cjust(detailed.io_write, item_width);
			if (item_fit >= 5) out += cjust((services ? detailed.start : detailed.parent), item_width, true);
			if (item_fit >= 6) out += cjust((services ? detailed.owner : detailed.entry.user), item_width, true);
			if (item_fit >= 7) out += cjust(to_string(detailed.entry.threads), item_width);


			const double mem_p = detailed.mem_percent;
			string mem_str = to_string(mem_p);
			mem_str.resize((mem_p < 10 or mem_p >= 100 ? 3 : 4));
			out += Mv::to(d_y + 4, d_x + 1) + Theme::c("title") + Fx::b + rjust((item_fit > 4 ? "Memory: " : "M:") + mem_str + "% ", (d_width / 3) - 2)
				+ Theme::c("inactive_fg") + Fx::ub + graph_bg * (d_width / 3) + Mv::l(d_width / 3)
				+ Theme::c("proc_misc") + detailed_mem_graph(detailed.mem_bytes, (redraw or data_same or not alive)) + ' '
				+ Theme::c("title") + Fx::b + detailed.memory;
		}

		//? Check bounds of current selection and view
		if (start > 0 and numpids <= select_max)
			start = 0;
		if (start > numpids - select_max)
			start = max(0, numpids - select_max);
		if (selected > select_max)
			selected = select_max;
		if (selected > numpids)
			selected = numpids;

		//* Iteration over processes
		int lc = 0;
		for (int n=0; auto& p : plist) {
			if (p.filtered or (proc_tree and p.tree_index == plist.size()) or n++ < start) continue;
			bool is_selected = (lc + 1 == selected);
			
			if (is_selected) {
				selected_pid = (int)p.pid;
				selected_name = p.name;
				selected_depth = p.depth;
				if (services) selected_status = p.user;
			}

			//? Update graphs for processes with above 0.0% cpu usage, delete if below 0.1% 10x times
			const bool has_graph = p_counters.contains(p.pid);
			if ((p.cpu_p > 0 and not has_graph) or (not data_same and has_graph)) {
				if (not has_graph) {
					p_graphs[p.pid] = Draw::Graph{5, 1, "", {}, graph_symbol};
					p_counters[p.pid] = 0;
				}
				else if (p.cpu_p < 0.1 and ++p_counters[p.pid] >= 10) {
					p_graphs.erase(p.pid);
					p_counters.erase(p.pid);
				}
				else
					p_counters.at(p.pid) = 0;
			}

			out += Fx::reset;

			//? Set correct gradient colors if enabled
			string c_color, m_color, t_color, g_color, end;
			if (is_selected) {
				c_color = m_color = t_color = g_color = Fx::b;
				end = Fx::ub;
				out += Theme::c("selected_bg") + Theme::c("selected_fg") + Fx::b;
			}
			else {
				int calc = (selected > lc) ? selected - lc : lc - selected;
				if (proc_colors) {
					end = Theme::c("main_fg") + Fx::ub;
					array<string, 3> colors;
					for (int i = 0; int v : {(int)round(p.cpu_p), (int)round(p.mem * 100 / Mem::totalMem), (int)p.threads / 3}) {
						if (proc_gradient) {
							int val = (min(v, 100) + 100) - calc * 100 / select_max;
							if (val < 100) colors[i++] = Theme::g("proc_color").at(max(0, val));
							else colors[i++] = Theme::g("process").at(clamp(val - 100, 0, 100));
						}
						else
							colors[i++] = Theme::g("process").at(clamp(v, 0, 100));
					}
					c_color = colors.at(0); m_color = colors.at(1); t_color = colors.at(2);
				}
				else {
					c_color = m_color = t_color = Fx::b;
					end = Fx::ub;
				}
				if (proc_gradient) {
					g_color = Theme::g("proc").at(clamp(calc * 100 / select_max, 0, 100));
				}
			}

			if (not p_wide_cmd.contains(p.pid)) p_wide_cmd[p.pid] = ulen(p.cmd) != ulen(p.cmd, true);

			//? Normal view line
			if (not proc_tree) {
				out += Mv::to(y+2+lc, x+1)
					+ (services ? "" : g_color + rjust(to_string(p.pid), 8) + ' ')
					+ c_color + ljust(p.name, prog_size + (services ? 9 : 0), true) + ' ' + end
					+ (cmd_size > 0 ? g_color + ljust(p.cmd, cmd_size, true, p_wide_cmd[p.pid]) + Mv::to(y+2+lc, x+11+prog_size+cmd_size) + ' ' : "");
			}
			//? Tree view line
			else {
				const string prefix_pid = p.prefix + to_string(p.pid);
				int width_left = tree_size;
				out += Mv::to(y+2+lc, x+1) + g_color + uresize(prefix_pid, width_left) + ' ';
				width_left -= ulen(prefix_pid);
				if (width_left > 0) {
					out += c_color + uresize(p.name, width_left - 1) + end + ' ';
					width_left -= (ulen(p.name) + 1);
				}
				if (width_left > 7 and p.short_cmd != p.name) {
					out += g_color + '(' + uresize(p.short_cmd, width_left - 3, p_wide_cmd[p.pid]) + ") ";
					width_left -= (ulen(p.short_cmd, true) + 3);
				}
				out += string(max(0, width_left), ' ') + Mv::to(y+2+lc, x+2+tree_size);
			}
			//? Common end of line
			string cpu_str = to_string(p.cpu_p);
			if (p.cpu_p < 10 or (p.cpu_p >= 100 and p.cpu_p < 1000)) cpu_str.resize(3);
			else if (p.cpu_p >= 10'000) {
				cpu_str = to_string(p.cpu_p / 1000);
				cpu_str.resize(3);
				if (cpu_str.ends_with('.')) cpu_str.pop_back();
				cpu_str += "k";
			}
			string mem_str = (mem_bytes ? floating_humanizer(p.mem, true) : "");
			if (not mem_bytes) {
				double mem_p = clamp((double)p.mem * 100 / Mem::totalMem, 0.0, 100.0);
				mem_str = to_string(mem_p);
				if (mem_str.size() < 4)	mem_str = "0";
				else mem_str.resize((mem_p < 10 or mem_p >= 100 ? 3 : 4));
				mem_str += '%';
			}
			out += (thread_size > 0 ? t_color + rjust(to_string(min(p.threads, (size_t)9999)), thread_size) + ' ' + end : "" )
				+ g_color + ljust((cmp_greater(p.user.size(), user_size) ? p.user.substr(0, user_size - 1) + '+' : p.user), user_size, true) + ' '
				+ m_color + rjust(mem_str, 5) + end + ' '
				+ (is_selected ? "" : Theme::c("inactive_fg")) + graph_bg * 5
				+ (p_graphs.contains(p.pid) ? Mv::l(5) + c_color + p_graphs.at(p.pid)({(p.cpu_p >= 0.1 and p.cpu_p < 5 ? 5ll : (long long)round(p.cpu_p))}, data_same) : "") + end + ' '
				+ c_color + rjust(cpu_str, 4) + "  " + end;
			if (lc++ > height - 5) break;
		}

		out += Fx::reset;
		while (lc++ < height - 5) out += Mv::to(y+lc+1, x+1) + string(width - 2, ' ');

		//? Draw scrollbar if needed
		if (numpids > select_max) {
			const int scroll_pos = clamp((int)round((double)start * select_max / (numpids - select_max)), 0, height - 5);
			out += Mv::to(y + 1, x + width - 2) + Fx::b + Theme::c("main_fg") + Symbols::up
				+ Mv::to(y + height - 2, x + width - 2) + Symbols::down
				+ Mv::to(y + 2 + scroll_pos, x + width - 2) + "█";
		}

		//? Current selection and number of processes
		string location = to_string(start + selected) + '/' + to_string(numpids);
		string loc_clear = Symbols::h_line * max((size_t)0, 9 - location.size());
		out += Mv::to(y + height - 1, x+width - 3 - max(9, (int)location.size())) + Fx::ub + Theme::c("proc_box") + loc_clear
			+ Symbols::title_left_down + Theme::c("title") + Fx::b + location + Fx::ub + Theme::c("proc_box") + Symbols::title_right_down;

		//? Clear out left over graphs from dead processes at a regular interval
		if (not data_same and ++counter >= 100) {
			counter = 0;
			for (auto element = p_graphs.begin(); element != p_graphs.end();) {
				if (rng::find(plist, element->first, &proc_info::pid) == plist.end()) {
					element = p_graphs.erase(element);
					p_counters.erase(element->first);
				}
				else
					++element;
			}
			p_graphs.compact();
			p_counters.compact();

			for (auto element = p_wide_cmd.begin(); element != p_wide_cmd.end();) {
				if (rng::find(plist, element->first, &proc_info::pid) == plist.end()) {
					element = p_wide_cmd.erase(element);
				}
				else
					++element;
			}
			p_wide_cmd.compact();
		}

		if (selected == 0 and (selected_pid != 0 or not selected_name.empty())) {
			selected_pid = 0;
			selected_name.clear();
			selected_status.clear();
		}
		redraw = false;
		return out + Fx::reset;
	}

}

namespace Draw {
	void calcSizes() {
		atomic_wait(Runner::active);
		Config::unlock();
		auto& boxes = Config::getS("shown_boxes");
		auto& cpu_bottom = Config::getB("cpu_bottom");
		auto& cpu_wide = Config::getB("cpu_wide");
		auto& mem_below_net = Config::getB("mem_below_net");
		auto& proc_left = Config::getB("proc_left");

		Cpu::box.clear();
		Gpu::box.clear();
		Disk::box.clear();
		Mem::box.clear();
		Net::box.clear();
		Proc::box.clear();
		Global::clock.clear();
		Global::overlay.clear();
		Runner::pause_output = false;
		Runner::redraw = true;
		Proc::p_counters.clear();
		Proc::p_graphs.clear();
		if (Menu::active) Menu::redraw = true;

		Input::mouse_mappings.clear();

		Cpu::x = Mem::x = Net::x = Proc::x = 1;
		Cpu::y = Mem::y = Net::y = Proc::y = 1;
		Cpu::width = Mem::width = Net::width = Proc::width = 0;
		Cpu::height = Mem::height = Net::height = Proc::height = 0;
		Cpu::redraw = Mem::redraw = Net::redraw = Proc::redraw = true;
		Gpu::x = Disk::x = Gpu::y = Disk::y = 1;
		Gpu::width = Disk::width = Gpu::height = Disk::height = 0;
		Gpu::redraw = Disk::redraw = true;

		Cpu::shown = s_contains(boxes, "cpu");
		Mem::shown = s_contains(boxes, "mem");
		Net::shown = s_contains(boxes, "net");
		Proc::shown = s_contains(boxes, "proc");
		Gpu::shown = s_contains(boxes, "gpu");
		Disk::shown = s_contains(boxes, "disk");
		const bool rows_enabled = Config::getB("row_layout") or Gpu::shown or Disk::shown;
		Draw::bar_height = rows_enabled ? Layout::bar_rows : 0;
		if (rows_enabled) {
			const auto rows = Layout::visible(Layout::parse(Config::getS("layout_rows")), boxes);
			for (const auto& panel : Layout::arrange(rows, Proc::shown, Term::width, Term::height)) {
				if (panel.name == "cpu") {
					Cpu::x = panel.x; Cpu::y = panel.y; Cpu::width = panel.width; Cpu::height = panel.height;
				}
				else if (panel.name == "gpu") {
					Gpu::x = panel.x; Gpu::y = panel.y; Gpu::width = panel.width; Gpu::height = panel.height;
				}
				else if (panel.name == "mem") {
					Mem::x = panel.x; Mem::y = panel.y; Mem::width = panel.width; Mem::height = panel.height;
				}
				else if (panel.name == "disk") {
					Disk::x = panel.x; Disk::y = panel.y; Disk::width = panel.width; Disk::height = panel.height;
				}
				else if (panel.name == "net") {
					Net::x = panel.x; Net::y = panel.y; Net::width = panel.width; Net::height = panel.height;
				}
				else if (panel.name == "proc") {
					Proc::x = panel.x; Proc::y = panel.y; Proc::width = panel.width; Proc::height = panel.height;
				}
			}
		}

		//* Calculate and draw cpu box outlines
		if (Cpu::shown) {
			using namespace Cpu;
			if (not rows_enabled) {
				width = round((double)Term::width * (Proc::shown and not cpu_wide ? width_p : 100) / 100);
				height = max(8, (int)ceil((double)Term::height * (trim(boxes) == "cpu" ? 100 : height_p) / 100));
				x = 1;
				y = cpu_bottom ? Term::height - height + 1 : 1;
			}

			//? Core/detail box spans the bottom of the panel, beneath the graphs. As many cores as fit are shown,
			//? picking the roomiest column style that holds them all, else the most compact one.
			const int inner_w = width - 2, inner_h = height - 2;
			const bool show_temps = Config::getB("check_temp") and got_sensors;
			const bool core_temps = show_temps and not cpu_temp_only and Config::getB("show_coretemp");
			//? "auto" only lists cores while the graphs can keep about half of the box, "show" is greedier, "hide" drops them
			const string& core_view = Config::getS("cpu_core_view");
			const int min_graph = (core_view == "show" ? max(2, inner_h / 3) : max(4, (inner_h * 45 + 99) / 100));
			const int rows_avail = max(1, inner_h - min_graph - 3);
			cores_hidden = (core_view == "hide" or (core_view != "show" and rows_avail < 2));
			const int cores = max(1, (int)Shared::coreCount);
			const int style_width[3] = { core_temps ? 14 : 8, 20, 32 };
			b_column_size = 0;
			b_columns = max(1, min(cores, (inner_w - 1) / style_width[0]));
			for (const int size : {2, 1}) {
				const int fit = min(cores, (inner_w - 1) / style_width[size]);
				if (fit >= 1 and fit * rows_avail >= cores) {
					b_column_size = size;
					b_columns = fit;
					break;
				}
			}
			if (cores_hidden) { b_column_size = 0; b_columns = 1; }
			b_col_width = max(style_width[b_column_size], (inner_w - 1) / b_columns);
			if (b_col_width * b_columns + 1 > inner_w) b_col_width = max(1, (inner_w - 1) / b_columns);
			b_width = b_col_width * b_columns + 1;

			//? Width left over for the per core graph once fixed text (name, percent, separator, temperature) is accounted for
			const int fixed_text = (b_column_size == 2 ? 10 : (b_column_size == 1 ? 9 : 8));
			const int temp_text = (core_temps ? (b_column_size == 2 ? 12 : 6) : 0);
			core_graph_width = (cores_hidden ? 0 : max(0, b_col_width - fixed_text - temp_text));

			const int rows_needed = (int)ceil((double)cores / b_columns);
			b_height = (cores_hidden ? 3 : min(rows_needed, rows_avail) + 3 + (rows_needed < rows_avail ? 1 : 0));
			b_x = x + 1 + (inner_w - b_width) / 2;
			b_y = y + height - 1 - b_height;

			const bool bottom_title = cpu_bottom and not rows_enabled;
			box = createBox(x, y, width, height, Theme::c("cpu_box"), true, (bottom_title ? "" : "cpu"), (bottom_title ? "cpu" : ""), 1);

			auto& custom = Config::getS("custom_cpu_name");
			const string cpu_title = uresize((custom.empty() ? Cpu::cpuName : custom) , b_width - 14);
			box += createBox(b_x, b_y, b_width, b_height, "", false, cpu_title);
		}
		if (Gpu::shown) {
			Gpu::box = createBox(Gpu::x, Gpu::y, Gpu::width, Gpu::height, Theme::c("cpu_box"), true, "gpu", "", 5);
		}
		if (Disk::shown) {
			Disk::box = createBox(Disk::x, Disk::y, Disk::width, Disk::height, Theme::c("mem_box"), true, "disk", "", 6);
		}

		//* Calculate and draw mem box outlines
		if (Mem::shown) {
			using namespace Mem;
			const bool show_disks = Config::getB("show_disks") and not Disk::shown;
			auto& mem_graphs = Config::getB("mem_graphs");

			if (not rows_enabled) {
				width = round((double)Term::width * (Proc::shown ? width_p : 100) / 100);
				height = ceil((double)Term::height * (100 - Cpu::height_p * Cpu::shown - Net::height_p * Net::shown) / 100) + 1;
				if (height + Cpu::height > Term::height) height = Term::height - Cpu::height;
				x = (proc_left and Proc::shown) ? Term::width - width + 1: 1;
				if (mem_below_net and Net::shown)
					y = Term::height - height + 1 - (cpu_bottom ? Cpu::height : 0);
				else
					y = cpu_bottom ? 1 : Cpu::height + 1;
			}

			if (show_disks) {
				mem_width = ceil((double)(width - 3) / 2);
				mem_width += mem_width % 2;
				disks_width = width - mem_width - 2;
				divider = x + mem_width;
			}
			else
				mem_width = width - 1;

			//? Only the enabled memory items take up space. In the roomy layout every item gets a separator row above
			//? its label (when graphs are on), then its label row and its graph rows.
			const bool swap_on = Config::getB("show_page") and has_swap;
			const int main_items = Config::getB("mem_show_used") + Config::getB("mem_show_available")
				+ Config::getB("mem_show_cached") + Config::getB("mem_show_commit");
			item_height = max(1, main_items + (int)swap_on);
			const bool show_total = Config::getB("mem_show_total");
			const int rows_free = height - 2 - (show_total ? 1 : 0);
			const string& mem_view = Config::getS("mem_view");
			const bool graphs_on = mem_graphs or mem_view == "bar";
			const bool lines_view = (mem_view == "default" or mem_view == "block");
			const int sep_rows = (graphs_on and lines_view) ? 1 : 0;
			//? Without the total line there is nothing to separate the first item from, so its separator row is dropped
			const int fixed_rows = main_items * (1 + sep_rows) + (swap_on ? (mem_view == "bar" ? 1 : 3) : 0)
				- (not show_total ? (main_items > 0 ? sep_rows : (swap_on ? 1 : 0)) : 0);
			const int roomy_leftover = rows_free - fixed_rows - (main_items + (int)swap_on);
			if (roomy_leftover >= 0)
				mem_size = 3;
			else if (mem_width > 25)
				mem_size = 2;
			else
				mem_size = 1;

			mem_meter = max(0, mem_width - (mem_size > 2 ? 7 : 18));
			if (mem_size == 1) mem_meter += 6;

			if (mem_size == 3 and graphs_on) {
				graph_height = 1 + max(0, roomy_leftover / item_height);
				mem_extra = max(0, roomy_leftover % item_height);
				if (graph_height > 1) mem_meter += 6;
			}
			else if (mem_graphs) {
				mem_extra = 0;
				graph_height = max(1, (int)round((double)((height - (1 + swap_on * 2)) - item_height) / item_height));
				if (graph_height > 1) mem_meter += 6;
			}
			else {
				mem_extra = 0;
				graph_height = 0;
			}

			if (show_disks) {
				disk_meter = max(-14, width - mem_width - 23);
				if (disks_width < 25) disk_meter += 14;
			}

			box = createBox(x, y, width, height, Theme::c("mem_box"), true, "mem", "", 2);
			if (not Disk::shown) {
				box += Mv::to(y, (show_disks ? divider + 2 : x + width - 9)) + Theme::c("mem_box") + Symbols::title_left + (show_disks ? Fx::b : "")
					+ Theme::c("hi_fg") + 'd' + Theme::c("title") + "isks" + Fx::ub + Theme::c("mem_box") + Symbols::title_right;
				Input::mouse_mappings["d"] = {y, (show_disks ? divider + 3 : x + width - 8), 1, 5};
			}
			if (show_disks) {
				box += Mv::to(y, divider) + Symbols::div_up + Mv::to(y + height - 1, divider) + Symbols::div_down + Theme::c("div_line");
				for (auto i : iota(1, height - 1))
					box += Mv::to(y + i, divider) + Symbols::v_line;
			}
		}

		//* Calculate and draw net box outlines
		if (Net::shown) {
			using namespace Net;
			if (not rows_enabled) {
				width = round((double)Term::width * (Proc::shown ? width_p : 100) / 100);
				height = Term::height - Cpu::height - Mem::height;
				x = (proc_left and Proc::shown) ? Term::width - width + 1 : 1;
				if (mem_below_net and Mem::shown)
					y = cpu_bottom ? 1 : Cpu::height + 1;
				else
					y = Term::height - height + 1 - (cpu_bottom ? Cpu::height : 0);
			}

			b_width = (width > 45) ? 27 : 19;
			b_height = (height > 10) ? 9 : height - 2;
			b_x = x + width - b_width - 1;
			b_y = y + ((height - 2) / 2) - b_height / 2 + 1;
			d_graph_height = round((double)(height - 2) / 2);
			u_graph_height = height - 2 - d_graph_height;

			box = createBox(x, y, width, height, Theme::c("net_box"), true, "net", "", 3);
			box += createBox(b_x, b_y, b_width, b_height, "", false, "download", "upload");
		}

		//* Calculate and draw proc box outlines
		if (Proc::shown) {
			using namespace Proc;
			if (not rows_enabled) {
				width = Term::width - (Mem::shown ? Mem::width : (Net::shown ? Net::width : 0));
				height = Term::height - (cpu_wide ? Cpu::height : 0);
				x = proc_left ? 1 : Term::width - width + 1;
				y = (cpu_bottom and Cpu::shown or not cpu_wide) ? 1 : Cpu::height + 1;
			}
			select_max = height - 3;
			box = createBox(x, y, width, height, Theme::c("proc_box"), true, "proc", "", 4);
		}
	}
}
