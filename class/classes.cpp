
#include <iostream>
#include <string>
#include <vector>

using namespace std;

class Course {
private:
    string name;
    string status;

public:
    Course(string name) : name(name), status("Draft") {}

    string getName() {
        return name;
    }

    void publish() {
        status = "Published";
    }

    void archive() {
        status = "Archived";
    }

    void showStatus() {
        cout << "Course: " << name << endl;
        cout << "Status: " << status << endl;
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

    void showData() {
        cout << name << " " << email << endl;
    }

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

class Admin : public User {
public:
    Admin(string name, string email) : User(name, email) {};

    void getRole() override {
        cout << "Admin" << endl;
    }
};

int main() {
    Instructor instructor1("instructor1", "instructor1@email.com");
    Student student1("student1", "student1@email.com");
    Admin admin1("admin1", "admin1@email.com");

    vector<User*> users;
    users.push_back(&instructor1);
    users.push_back(&student1);
    users.push_back(&admin1);

    for (User* user : users) {
        user->getRole();
    }

    Course course1("C++ Programming");

    cout << "Initial:" << endl;
    course1.showStatus();

    course1.publish();

    cout << "Publishing:" << endl;
    course1.showStatus();

    course1.archive();

    cout << "Archiving:" << endl;
    course1.showStatus();

    return 0;
}
