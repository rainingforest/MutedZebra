import std;

import dark.console;
import dark.console.color;


static auto pauseOrWarn(dark::console::ConsoleHandle cHandle) -> bool const {

	dark::console::ConsoleHandle console(cHandle);

	auto pError = console.pause();

	if (!pError.has_value()) {
		std::string error = pError.error().message();
		auto args = std::make_format_args(error);
		auto formatted = std::vformat("Error pausing.\nError:\n{}\n", args);
		std::cerr << formatted << std::endl;
		return false;
	}

	return true;

}

int main() {

	dark::console::ConsoleHandle con;
	dark::console::color::ConsoleColor conColor(con);
	auto err = conColor.SetBackground(dark::console::color::Color::Red);
	err = conColor.SetForeground(dark::console::color::Color::BrightGreen);

	std::println("Hello, MutedZebra!");

	auto pErr = pauseOrWarn(con);

	return pErr ? 0 : -1;

}
