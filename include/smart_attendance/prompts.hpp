#ifndef SMART_ATTENDANCE_PROMPTS_HPP
#define SMART_ATTENDANCE_PROMPTS_HPP

#include <cstddef>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace prompts {

struct Environment {
    bool interactive;
    bool styled;
};

enum class MessageKind {
    Success,
    Notice,
    Error,
    Alert,
    Info,
};

Environment detectEnvironment();

class Prompt {
public:
    Prompt(std::istream& input, std::ostream& output, Environment environment);

    std::optional<std::size_t> select(const std::string& label,
                                      const std::vector<std::string>& options);
    std::optional<std::string> text(const std::string& label, bool required = true);
    std::optional<bool> confirm(const std::string& label, bool defaultValue);

    void heading(const std::string& title, const std::string& subtitle = {});
    void panel(const std::string& title,
               const std::vector<std::pair<std::string, std::string>>& rows);
    void message(MessageKind kind, const std::string& text);
    void clear();
    void pause();

    std::ostream& output();

private:
    std::optional<std::string> readLine();
    static std::string trim(const std::string& value);
    std::string decorate(const std::string& value, const std::string& style) const;

    std::istream& input_;
    std::ostream& output_;
    Environment environment_;
};

}  // namespace prompts

#endif
