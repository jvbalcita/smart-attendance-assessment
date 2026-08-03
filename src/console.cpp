#include "smart_attendance/console.hpp"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

enum class Flow {
    Continue,
    Exit,
};

void displaySessionSummary(prompts::Prompt& prompt,
                           const std::vector<Student>& students,
                           const std::vector<Resource>& resources) {
    // Derive totals from current records instead of maintaining duplicate counters.
    const int presentStudents = countPresentStudents(students);
    const int resourcesInUse = countResourcesInUse(resources);

    prompt.panel("SESSION",
                 {{"Students present",
                   std::to_string(presentStudents) + " of "
                       + std::to_string(students.size())},
                  {"Resources available",
                   std::to_string(resources.size() - resourcesInUse) + " of "
                       + std::to_string(resources.size())}});
}

void displayMenu(prompts::Prompt& prompt,
                 const std::vector<Student>& students,
                 const std::vector<Resource>& resources) {
    prompt.clear();
    prompt.heading("SMART ATTENDANCE", "Attendance & Resource Management");
    displaySessionSummary(prompt, students, resources);
}

Flow logAttendance(prompts::Prompt& prompt, std::vector<Student>& students) {
    prompt.clear();
    prompt.heading("LOG ATTENDANCE", "Enter a student ID from the class roster");

    const auto studentId = prompt.text("Student ID");
    if (!studentId.has_value()) {
        return Flow::Exit;
    }

    Student* student = findStudentById(students, *studentId);
    if (student == nullptr) {
        prompt.message(prompts::MessageKind::Error,
                       "Student ID was not found in the class list.");
        prompt.pause();
        return Flow::Continue;
    }

    if (markAttendance(*student) == AttendanceResult::AlreadyLogged) {
        prompt.message(prompts::MessageKind::Notice,
                       "Attendance was already logged for " + student->name + ".");
        prompt.pause();
        return Flow::Continue;
    }

    prompt.message(prompts::MessageKind::Success,
                   "Attendance logged for " + student->name + ".");
    prompt.pause();
    return Flow::Continue;
}

void viewAttendanceList(prompts::Prompt& prompt, const std::vector<Student>& students) {
    prompt.clear();
    prompt.heading("ATTENDANCE LIST", "Current status for the class roster");

    std::ostream& output = prompt.output();
    output << '\n' << std::left << std::setw(14) << "Student ID"
           << std::setw(24) << "Student Name" << "Status\n";
    output << "----------------------------------------------------\n";

    for (const Student& student : students) {
        output << std::left << std::setw(14) << student.id
               << std::setw(24) << student.name
               << (student.isPresent ? "Present" : "Not yet logged") << '\n';
    }
    output << std::right;
    prompt.pause();
}

void displayResources(prompts::Prompt& prompt, const std::vector<Resource>& resources) {
    std::ostream& output = prompt.output();
    output << '\n' << std::left << std::setw(14) << "Resource ID"
           << std::setw(22) << "Resource"
           << std::setw(14) << "Status" << "Current User\n";
    output << "------------------------------------------------------------------\n";

    for (const Resource& resource : resources) {
        output << std::left << std::setw(14) << resource.id()
               << std::setw(22) << resource.name()
               << std::setw(14) << (resource.isInUse() ? "In Use" : "Available")
               << (resource.isInUse() ? resource.currentUserId() : "-") << '\n';
    }
    output << std::right;
}

std::vector<std::string> resourceOptions(const std::vector<Resource>& resources) {
    std::vector<std::string> options;
    options.reserve(resources.size());

    // Build choices from live state so the menu agrees with the resource table.
    for (const Resource& resource : resources) {
        options.push_back(resource.id() + " — " + resource.name() + " ("
                          + (resource.isInUse() ? "In Use" : "Available") + ")");
    }
    return options;
}

Flow manageResourceUsage(prompts::Prompt& prompt,
                         std::vector<Resource>& resources,
                         std::vector<Student>& students) {
    prompt.clear();
    prompt.heading("MANAGE RESOURCES", "Check out or return classroom equipment");
    displayResources(prompt, resources);

    const auto selected = prompt.select("Choose a resource", resourceOptions(resources));
    if (!selected.has_value()) {
        return Flow::Exit;
    }

    Resource& resource = resources[*selected];
    if (resource.isInUse()) {
        const auto shouldReturn = prompt.confirm(
            resource.name() + " is in use by " + resource.currentUserId()
                + ". Return it to Available?",
            false);
        if (!shouldReturn.has_value()) {
            return Flow::Exit;
        }

        if (*shouldReturn) {
            resource.returnResource();
            prompt.message(prompts::MessageKind::Success,
                           resource.name() + " is now Available.");
        } else {
            prompt.message(prompts::MessageKind::Info,
                           "No changes were made to the resource status.");
        }
        prompt.pause();
        return Flow::Continue;
    }

    const auto studentId = prompt.text("Student ID using this resource");
    if (!studentId.has_value()) {
        return Flow::Exit;
    }

    Student* student = findStudentById(students, *studentId);
    if (student == nullptr) {
        prompt.message(prompts::MessageKind::Alert,
                       "Unauthorized usage detected. The resource remains Available.");
        prompt.pause();
        return Flow::Continue;
    }

    const ResourceAssignmentResult result = assignResourceToStudent(resource, *student);
    if (result == ResourceAssignmentResult::AttendanceRequired) {
        prompt.message(prompts::MessageKind::Notice,
                       "Attendance must be logged before a resource can be assigned. "
                       "The resource remains Available.");
    } else if (result == ResourceAssignmentResult::ResourceAlreadyInUse) {
        prompt.message(prompts::MessageKind::Error, "This resource is already in use.");
    } else {
        prompt.message(prompts::MessageKind::Success,
                       resource.name() + " is now In Use by " + student->name + ".");
    }

    prompt.pause();
    return Flow::Continue;
}

}  // namespace

void runConsole(std::vector<Student> students, std::vector<Resource> resources) {
    runConsole(std::move(students), std::move(resources), std::cin, std::cout,
               prompts::detectEnvironment());
}

void runConsole(std::vector<Student> students,
                std::vector<Resource> resources,
                std::istream& input,
                std::ostream& output,
                prompts::Environment environment) {
    prompts::Prompt prompt(input, output, environment);

    while (true) {
        displayMenu(prompt, students, resources);
        const auto choice = prompt.select(
            "What would you like to do?",
            {"Log student attendance", "View attendance list",
             "Manage resource usage", "Exit"});

        if (!choice.has_value()) {
            // End-of-file is a normal exit when input is redirected or closed.
            return;
        }

        Flow flow = Flow::Continue;
        switch (*choice) {
            case 0:
                flow = logAttendance(prompt, students);
                break;
            case 1:
                viewAttendanceList(prompt, students);
                break;
            case 2:
                flow = manageResourceUsage(prompt, resources, students);
                break;
            case 3: {
                const auto shouldExit = prompt.confirm("Exit the program?", false);
                if (!shouldExit.has_value() || *shouldExit) {
                    prompt.message(prompts::MessageKind::Info,
                                   "Goodbye! Thank you for using Smart Attendance.");
                    return;
                }
                break;
            }
            default:
                break;
        }

        if (flow == Flow::Exit) {
            return;
        }
    }
}
