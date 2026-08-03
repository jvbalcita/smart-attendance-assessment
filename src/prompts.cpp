#include "smart_attendance/prompts.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <string>
#include <unistd.h>

namespace prompts {
namespace {

constexpr const char* Reset = "\033[0m";
constexpr const char* BoldCyan = "\033[1;36m";
constexpr const char* Dim = "\033[2m";
constexpr const char* Green = "\033[32m";
constexpr const char* Yellow = "\033[33m";
constexpr const char* Red = "\033[31m";
constexpr const char* BoldRed = "\033[1;31m";
constexpr const char* Cyan = "\033[36m";

struct MessageStyle {
    const char* label;
    const char* ansi;
};

MessageStyle styleFor(MessageKind kind) {
    switch (kind) {
        case MessageKind::Success:
            return {"SUCCESS", Green};
        case MessageKind::Notice:
            return {"NOTICE", Yellow};
        case MessageKind::Error:
            return {"ERROR", Red};
        case MessageKind::Alert:
            return {"ALERT", BoldRed};
        case MessageKind::Info:
            return {"INFO", Cyan};
    }
    return {"INFO", Cyan};
}

}  // namespace

Environment detectEnvironment() {
    // Redirected streams are used by automated checks, avoid terminal-only output there.
    const bool interactive = ::isatty(::fileno(stdin)) && ::isatty(::fileno(stdout));
    return {interactive, interactive && std::getenv("NO_COLOR") == nullptr};
}

Prompt::Prompt(std::istream& input, std::ostream& output, Environment environment)
    : input_(input), output_(output), environment_(environment) {}

std::optional<std::size_t> Prompt::select(const std::string& label,
                                          const std::vector<std::string>& options) {
    if (options.empty()) {
        return std::nullopt;
    }

    output_ << '\n' << decorate(label, BoldCyan) << "\n\n";
    for (std::size_t index = 0; index < options.size(); ++index) {
        output_ << "  " << decorate("[" + std::to_string(index + 1) + "]", Cyan)
                << ' ' << options[index] << '\n';
    }

    while (true) {
        output_ << "\n" << decorate("›", Cyan) << " Enter your choice: ";
        const auto line = readLine();
        if (!line.has_value()) {
            return std::nullopt;
        }

        const std::string value = trim(*line);
        try {
            std::size_t consumed = 0;
            // Reject inputs such as "1abc" instead of accepting their numeric prefix.
            const unsigned long choice = std::stoul(value, &consumed);
            if (consumed == value.size() && choice >= 1 && choice <= options.size()) {
                return static_cast<std::size_t>(choice - 1);
            }
        } catch (const std::exception&) {
            // Fall through to the same user-facing validation message.
        }

        message(MessageKind::Error,
                "Enter a number from 1 to " + std::to_string(options.size()) + ".");
    }
}

std::optional<std::string> Prompt::text(const std::string& label, bool required) {
    while (true) {
        output_ << '\n' << decorate("›", Cyan) << ' ' << label << ": ";
        const auto line = readLine();
        if (!line.has_value()) {
            return std::nullopt;
        }

        std::string value = trim(*line);
        if (!required || !value.empty()) {
            return value;
        }

        message(MessageKind::Error, "A value is required.");
    }
}

std::optional<bool> Prompt::confirm(const std::string& label, bool defaultValue) {
    const std::string choices = defaultValue ? "[Y/n]" : "[y/N]";

    while (true) {
        output_ << '\n' << decorate("?", Yellow) << ' ' << label << ' ' << choices << ": ";
        const auto line = readLine();
        if (!line.has_value()) {
            return std::nullopt;
        }

        std::string value = trim(*line);
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });

        if (value.empty()) {
            return defaultValue;
        }
        if (value == "y" || value == "yes") {
            return true;
        }
        if (value == "n" || value == "no") {
            return false;
        }

        message(MessageKind::Error, "Enter Y or N.");
    }
}

void Prompt::heading(const std::string& title, const std::string& subtitle) {
    output_ << '\n' << decorate(title, BoldCyan) << '\n';
    if (!subtitle.empty()) {
        output_ << decorate(subtitle, Dim) << '\n';
    }
}

void Prompt::panel(const std::string& title,
                   const std::vector<std::pair<std::string, std::string>>& rows) {
    std::size_t labelWidth = 0;
    for (const auto& row : rows) {
        labelWidth = std::max(labelWidth, row.first.size());
    }

    output_ << '\n' << decorate(title, BoldCyan) << '\n';
    for (const auto& row : rows) {
        output_ << "  " << std::left << std::setw(static_cast<int>(labelWidth + 2))
                << row.first << row.second << '\n';
    }
    output_ << std::right;
}

void Prompt::message(MessageKind kind, const std::string& text) {
    const MessageStyle style = styleFor(kind);
    output_ << '\n' << decorate(std::string(style.label) + ":", style.ansi)
            << ' ' << text << '\n';
}

void Prompt::clear() {
    if (environment_.interactive) {
        output_ << "\033[2J\033[H";
    }
}

void Prompt::pause() {
    if (!environment_.interactive) {
        // Scripted input should be consumed only by real prompts, never by a pause.
        return;
    }

    output_ << '\n' << decorate("Press Enter to continue...", Dim);
    std::string ignored;
    std::getline(input_, ignored);
}

std::ostream& Prompt::output() {
    return output_;
}

std::optional<std::string> Prompt::readLine() {
    std::string input;
    if (!std::getline(input_, input)) {
        return std::nullopt;
    }
    return input;
}

std::string Prompt::trim(const std::string& value) {
    // cctype functions require unsigned-char values for non-ASCII input.
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char character) {
        return std::isspace(character) != 0;
    });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char character) {
        return std::isspace(character) != 0;
    }).base();

    if (first >= last) {
        return {};
    }
    return std::string(first, last);
}

std::string Prompt::decorate(const std::string& value, const std::string& style) const {
    if (!environment_.styled) {
        return value;
    }
    return style + value + Reset;
}

}  // namespace prompts
