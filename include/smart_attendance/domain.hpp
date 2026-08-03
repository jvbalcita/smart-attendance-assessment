#ifndef SMART_ATTENDANCE_DOMAIN_HPP
#define SMART_ATTENDANCE_DOMAIN_HPP

#include <string>
#include <vector>

struct Student {
    std::string id;
    std::string name;
    bool isPresent;
};

enum class AttendanceResult {
    Logged,
    AlreadyLogged,
};

enum class ResourceAssignmentResult {
    CheckedOut,
    AttendanceRequired,
    ResourceAlreadyInUse,
};

class Resource {
public:
    Resource(std::string id, std::string name);

    bool checkout(const std::string& studentId);
    void returnResource();
    bool isInUse() const;

    const std::string& id() const;
    const std::string& name() const;
    const std::string& currentUserId() const;

private:
    std::string id_;
    std::string name_;
    std::string currentUserId_;
};

Student* findStudentById(std::vector<Student>& students, const std::string& studentId);
AttendanceResult markAttendance(Student& student);
int countPresentStudents(const std::vector<Student>& students);

Resource* findResourceById(std::vector<Resource>& resources, const std::string& resourceId);
ResourceAssignmentResult assignResourceToStudent(Resource& resource, const Student& student);
int countResourcesInUse(const std::vector<Resource>& resources);

std::vector<Student> createStudents();
std::vector<Resource> createResources();

#endif
