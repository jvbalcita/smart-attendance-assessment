#include "smart_attendance/domain.hpp"

#include <utility>

Resource::Resource(std::string id, std::string name)
    : id_(std::move(id)), name_(std::move(name)) {}

bool Resource::checkout(const std::string& studentId) {
    if (isInUse()) {
        return false;
    }

    currentUserId_ = studentId;
    return true;
}

void Resource::returnResource() {
    currentUserId_.clear();
}

bool Resource::isInUse() const {
    // A non-empty user ID is the single source of truth for availability.
    return !currentUserId_.empty();
}

const std::string& Resource::id() const {
    return id_;
}

const std::string& Resource::name() const {
    return name_;
}

const std::string& Resource::currentUserId() const {
    return currentUserId_;
}

Student* findStudentById(std::vector<Student>& students, const std::string& studentId) {
    for (Student& student : students) {
        if (student.id == studentId) {
            return &student;
        }
    }

    return nullptr;
}

AttendanceResult markAttendance(Student& student) {
    if (student.isPresent) {
        return AttendanceResult::AlreadyLogged;
    }

    student.isPresent = true;
    return AttendanceResult::Logged;
}

int countPresentStudents(const std::vector<Student>& students) {
    int presentStudents = 0;

    for (const Student& student : students) {
        if (student.isPresent) {
            ++presentStudents;
        }
    }

    return presentStudents;
}

Resource* findResourceById(std::vector<Resource>& resources, const std::string& resourceId) {
    for (Resource& resource : resources) {
        if (resource.id() == resourceId) {
            return &resource;
        }
    }

    return nullptr;
}

ResourceAssignmentResult assignResourceToStudent(Resource& resource, const Student& student) {
    // Do not change resource state until the student is confirmed present.
    if (!student.isPresent) {
        return ResourceAssignmentResult::AttendanceRequired;
    }

    if (!resource.checkout(student.id)) {
        return ResourceAssignmentResult::ResourceAlreadyInUse;
    }

    return ResourceAssignmentResult::CheckedOut;
}

int countResourcesInUse(const std::vector<Resource>& resources) {
    int resourcesInUse = 0;

    for (const Resource& resource : resources) {
        if (resource.isInUse()) {
            ++resourcesInUse;
        }
    }

    return resourcesInUse;
}

std::vector<Student> createStudents() {
    return {
        {"2026-001", "Ana Reyes", false},
        {"2026-002", "Ben Santos", false},
        {"2026-003", "Carla Cruz", false},
        {"2026-004", "Daniel Lim", false},
    };
}

std::vector<Resource> createResources() {
    return {
        {"R-001", "Epson Projector"},
        {"R-002", "Lab PC 01"},
        {"R-003", "Lab PC 02"},
    };
}
