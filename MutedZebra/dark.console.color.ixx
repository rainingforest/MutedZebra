module;
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

export module dark.console.color;

import dark.console;
import std;

export namespace dark::console::color {

	enum class Color : WORD {

		Black = 0,
		Blue = 1,
		Green = 2,
		Cyan = 3,
		Red = 4,
		Magenta = 5,
		Yellow = 6,
		White = 7,

		BrightBlack = 8,
		BrightBlue = 9,
		BrightGreen = 10,
		BrightCyan = 11,
		BrightRed = 12,
		BrightMagenta = 13,
		BrightYellow = 14,
		BrightWhite = 15
		
	}; // enum class Color

	class ConsoleColor {

	public:
		explicit ConsoleColor(ConsoleHandle& handle) : handle_(handle) {}

		auto SetForeground(Color color) -> std::expected<void, std::error_code> {
			return SetAttribute(static_cast<WORD>(color), FOREGROUND_MASK);
		}

		auto SetBackground(Color color) -> std::expected<void, std::error_code> {
			return SetAttribute(static_cast<WORD>(color) << 4, BACKGROUND_MASK);
		}

		// Reset to default.
		auto Reset() -> void {
			SetConsoleTextAttribute(handle_.Get(), FOREGROUND_WHITE | BACKGROUND_BLACK);
		}

	private:
		static constexpr WORD FOREGROUND_MASK = 0x000Fuz;
		static constexpr WORD BACKGROUND_MASK = 0x00F0uz;

		static constexpr WORD FOREGROUND_WHITE = static_cast<WORD>(Color::White);  // White foreground
		static constexpr WORD BACKGROUND_BLACK = static_cast<WORD>(Color::Black) << 4;  // Black background

		ConsoleHandle& handle_;

		auto SetAttribute(WORD new_attr, WORD mask) -> std::expected<void, std::error_code> {

			CONSOLE_SCREEN_BUFFER_INFO info{};

			if (!GetConsoleScreenBufferInfo(handle_.Get(), &info)) {
				return std::unexpected(std::error_code(GetLastError(), std::system_category()));
			}

			WORD attrs = (info.wAttributes & -mask) | new_attr;
			if (!SetConsoleTextAttribute(handle_.Get(), attrs)) {
				return std::unexpected(std::error_code(GetLastError(), std::system_category()));
			}

			return {};

		}

	}; // class ConsoleColor

} // namespace dark::console::color
