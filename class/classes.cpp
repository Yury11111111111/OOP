#include <iostream>
#include <string>
#include <vector>

using namespace std;

class Course {
private:
    string name;
public:
    Course(string name) : name(name) {}
    string getName() {
        return name;
    }
};

class User {
protected:
    string name;
    string email;
public:
    User(string name, string email) : name(name), email(email) {};
    User(const User&) = delete;
    User& operator=(const User&) = delete;

    virtual ~User() = default;
    virtual void getRole() = 0;
};

class Instructor : public User {
private:
    vector<Course*> courses;
public:
    Instructor(string name, string email) : User(name, email) {};

    ~Instructor() {
        for (Course* course : courses) {
            delete course;
        }
    }

    void createCourse(string courseName) {
        Course* course = new Course(courseName);
        courses.push_back(course);
    }

    void getCourses() {
        for (Course* course : courses) {
            cout << course->getName() << endl;
        }
    }

    void getRole() override {
        cout << "Instructor" << endl;
    }
};

class Student : public User {
private:
    vector<Course*> courses;
public:
    Student(string name, string email) : User(name, email) {};

    void enroll(Course* course) {
        courses.push_back(course);
    }

    void getCourses() {
        for (Course* course : courses) {
            cout << course->getName() << endl;
        }
    }

    void getRole() override {
        cout << "Student" << endl;
    }
};

int main() {
    Instructor instructor1("instructor1", "instructor1@email.com");
    Student student1("student1", "student1@email.com");

    vector<User*> users;
    users.push_back(&instructor1);
    users.push_back(&student1);

    for (User* user : users) {
        user->getRole();
    }

    return 0;
}