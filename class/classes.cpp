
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

class ICourseCreator {
public:
    virtual void createCourse(string courseName) = 0;
    virtual ~ICourseCreator() = default;
};

class ICourseManager {
public:
    virtual void publishCourse(Course* course) = 0;
    virtual void archiveCourse(Course* course) = 0;
    virtual ~ICourseManager() = default;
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

class Instructor : public User, public ICourseCreator {
private:
    vector<Course*> courses;

public:
    Instructor(string name, string email) : User(name, email) {};

    ~Instructor() {
        for (Course* course : courses) {
            delete course;
        }
    }

    void createCourse(string courseName) override {
        Course* course = new Course(courseName);
        courses.push_back(course);
        cout << "Course created: " << courseName << endl;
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

class Admin : public User, public ICourseManager {
public:
    Admin(string name, string email) : User(name, email) {};

    void publishCourse(Course* course) override {
        course->publish();
        cout << "Published." << endl;
    }

    void archiveCourse(Course* course) override {
        course->archive();
        cout << "Archived." << endl;
    }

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

    admin1.publishCourse(&course1);

    cout << "Publishing:" << endl;
    course1.showStatus();

    admin1.archiveCourse(&course1);

    cout << "Archiving:" << endl;
    course1.showStatus();

    instructor1.createCourse("Object-Oriented Programming");

    return 0;
}
