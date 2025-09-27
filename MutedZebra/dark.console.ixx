module;
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

export module dark.console;

import std;
import <print>;
import <ranges>;

export namespace dark::console {

	class ConsoleHandle {

	public:
		ConsoleHandle() : handle_(GetStdHandle(STD_OUTPUT_HANDLE)) {

			if (handle_ == INVALID_HANDLE_VALUE) [[unlikely]] {
				throw std::runtime_error(std::format("Failed to get console handle: {}", GetLastError().message()));
			}

			// Save original state for RAII restoration.
			if (!GetConsoleScreenBufferInfo(handle_, &original_buffer_info_)) {
				throw std::runtime_error(std::format("Failed to get original buffer info: {}", GetLastError().message()));
			}

			auto mode_result = GetMode();
			if (mode_result.has_value()) {
				original_mode_ = mode_result.value();
			} else {
				throw std::runtime_error(std::format("Failed to get original console mode: {}", mode_result.error().message()));
			}

			auto font_result = GetFontEx();
			if (font_result.has_value()) {
				original_font_ = font_result.value();
			} // else: non-fatal, just means we can't restore the font.

		}

		~ConsoleHandle() {

			// Restore original state.
			SetConsoleTextAttribute(handle_, original_buffer_info_.wAttributes);
			SetMode(original_mode_);

			if (original_font_.has_value()) {
				SetFontEx(original_font_.value(), false);
			}

		}

		[[nodiscard]] auto Get() const -> HANDLE { return handle_; }

		// Helper to enable virtual terminal (ANSI support).
		auto EnableVirtualTerminal() -> bool {

			auto mode_result = GetMode();
			if (!mode_result.has_value()) return false;

			DWORD mode = mode_result.value();

			return SetConsoleMode(handle_, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

		}

		auto pause() -> std::expected<void, std::error_code> {

			auto handle = GetStdHandle(STD_INPUT_HANDLE);

			std::print("Press ENTER to continue...");

			if (handle == INVALID_HANDLE_VALUE) [[unlikely]] {
				// Fix: Use std::unexpected(GetLastError()) without explicit template argument
				return std::unexpected(std::error_code(GetLastError().value(), std::iostream_category()));
			}

			// Flush any stray input so only ENTER counts
			FlushConsoleInputBuffer(handle);

			// Wait for one line of input
			auto mode_result = GetMode();
			if (!mode_result.has_value()) [[unlikely]] {
				return std::unexpected(mode_result.error());
			}
			else [[likely]] {
				SetConsoleMode(handle, mode_result.value() & ~(ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT));
			}

			char buf[2]{};
			DWORD read;
			ReadConsoleA(handle, &buf, 1, &read, nullptr);

			std::println();

			return {};

		}

	private:
		HANDLE handle_;
		CONSOLE_SCREEN_BUFFER_INFO original_buffer_info_{};
		DWORD original_mode_{};
		std::optional<CONSOLE_FONT_INFOEX> original_font_;

		auto GetLastError() const -> std::error_code {
			return std::error_code(::GetLastError(), std::system_category());
		}

		auto GetMode() const -> std::expected<DWORD, std::error_code> {

			DWORD mode{};

			if (!GetConsoleMode(handle_, &mode)) {
				return std::unexpected(GetLastError());
			}

			return mode;

		}

		auto SetMode(DWORD mode) const -> bool {
			return SetConsoleMode(handle_, mode);
		}

		auto GetFontEx() const -> std::expected<CONSOLE_FONT_INFOEX, std::error_code> {

			CONSOLE_FONT_INFOEX font_info{};
			font_info.cbSize = sizeof(font_info);

			if (GetCurrentConsoleFontEx(handle_, FALSE, &font_info)) {
				return font_info;
			}

			return std::unexpected(GetLastError());

		}

		auto SetFontEx(CONSOLE_FONT_INFOEX const& font_info, bool max_window) -> bool {
			return SetCurrentConsoleFontEx(handle_, max_window ? TRUE : FALSE, const_cast<PCONSOLE_FONT_INFOEX>(&font_info));
		}

	}; // class ConsoleHandle

} // namespace dark::console
