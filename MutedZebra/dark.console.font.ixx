module;
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

export module dark.console.font;

#ifdef NODISABLE_DARK_CONSOLE_FONT

import dark.console;
import std;

export namespace dark::console::font {

	class ConsoleFont {

	public:
		explicit ConsoleFont(ConsoleHandle& handle) : handle_(handle) {}

		auto Set(std::wstring_view font_name, SHORT size_y, SHORT size_x = 0, DWORD weight = FW_REGULAR)
			-> std::expected<void, std::error_code> {

			auto current_font = GetCurrentFontEx();


		}

	private:
		ConsoleHandle& handle_;

		auto GetCurrentFontEx() const -> std::expected<CONSOLE_FONT_INFOEX, std::error_code> {

			CONSOLE_FONT_INFOEX font_info{};
			font_info.cbSize = sizeof(font_info);

			if (!GetCurrentConsoleFontEx(handle_.Get(), FALSE, &font_info)) {
				return std::unexpected(std::error_code(GetLastError().value(), std::system_category()));
			}

			return font_info;

		}

		auto GetLastError() const -> std::error_code {
			return std::error_code(::GetLastError(), std::system_category());
		}

	}; // class ConsoleFont

} // namespace dark::console::font
#endif
