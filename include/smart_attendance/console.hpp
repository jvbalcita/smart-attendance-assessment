#ifndef SMART_ATTENDANCE_CONSOLE_HPP
#define SMART_ATTENDANCE_CONSOLE_HPP

#include "smart_attendance/domain.hpp"
#include "smart_attendance/prompts.hpp"

#include <istream>
#include <ostream>
#include <vector>

void runConsole(std::vector<Student> students, std::vector<Resource> resources);

void runConsole(std::vector<Student> students,
                std::vector<Resource> resources,
                std::istream& input,
                std::ostream& output,
                prompts::Environment environment);

#endif
