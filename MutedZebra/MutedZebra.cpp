import std;

import dark.console;
import dark.console.color;


static constexpr int SUCCESS = 0, PAUSE_FAILURE = -1;


auto main() -> int {

	dark::console::ConsoleHandle con;
	dark::console::color::ConsoleColor conColor(con);
	auto err = conColor.SetBackground(dark::console::color::Color::Red);
	err = conColor.SetForeground(dark::console::color::Color::BrightGreen);

	std::println("Hello, MutedZebra!");

	err = conColor.SetBackground(dark::console::color::Color::BrightWhite);
	err = conColor.SetForeground(dark::console::color::Color::Black);

	return con.pause().has_value() ? SUCCESS : PAUSE_FAILURE;

}
