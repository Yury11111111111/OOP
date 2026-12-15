#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <map>

#define NOMINMAX
#include <windows.h>

using namespace std;

const int INF = numeric_limits<int>::max() / 2;
const int WALKING_SPEED = 80;

class Teacher {
    int id;
    string name;
public:
    Teacher(int id, const string& name) : id(id), name(name) {}
    int getId() const { return id; }
    string getName() const { return name; }
};

class TimeSlot {
    int id, start, end;
public:
    TimeSlot(int id, int start, int end) : id(id), start(start), end(end) {}
    int getId() const { return id; }
    int getStart() const { return start; }
    int getEnd() const { return end; }
    bool overlaps(const TimeSlot& other) const {
        return start < other.end && other.start < end;
    }
    string toString() const {
        auto f = [](int m) {
            string r;
            r += (m / 60 < 10 ? "0" : "") + to_string(m / 60);
            r += ":";
            r += (m % 60 < 10 ? "0" : "") + to_string(m % 60);
            return r;
            };
        return f(start) + " - " + f(end);
    }
};

class Group {
    int id;
    string name;
    int size;
public:
    Group(int id, const string& name, int size)
        : id(id), name(name), size(size) {
    }
    int getId() const { return id; }
    string getName() const { return name; }
    int getSize() const { return size; }
};

class Classroom {
    int capacity, locationId;
    string name;
public:
    Classroom(const string& name, int capacity, int locationId)
        : name(name), capacity(capacity), locationId(locationId) {
    }
    string getName() const { return name; }
    int getCapacity() const { return capacity; }
    int getLocationId() const { return locationId; }
};

class Exam {
    int groupId, teacherId, timeSlotId;
    string name;
public:
    Exam(const string& name, int groupId, int teacherId, int tsId)
        : name(name), groupId(groupId), teacherId(teacherId), timeSlotId(tsId) {
    }
    string getName() const { return name; }
    int getGroupId() const { return groupId; }
    int getTeacherId() const { return teacherId; }
    int getTimeSlotId() const { return timeSlotId; }
};

class DistanceMap {
    vector<vector<int>> distances;
public:
    DistanceMap(int n) {
        distances.assign(n, vector<int>(n, INF));
        for (int i = 0; i < n; i++) distances[i][i] = 0;
    }
    void addRoad(int from, int to, int d) {
        distances[from][to] = min(distances[from][to], d);
        distances[to][from] = min(distances[to][from], d);
    }
    void calculateShortestPaths() {
        int n = (int)distances.size();
        for (int k = 0; k < n; k++)
            for (int i = 0; i < n; i++)
                for (int j = 0; j < n; j++)
                    if (distances[i][k] != INF && distances[k][j] != INF)
                        distances[i][j] = min(distances[i][j],
                            distances[i][k] + distances[k][j]);
    }
    int getDistance(int from, int to) const {
        if (from < 0 || to < 0 || from >= (int)distances.size() ||
            to >= (int)distances.size()) return INF;
        return distances[from][to];
    }
};

class Scheduler {
    vector<Exam> exams;
    vector<Classroom> classrooms;
    vector<TimeSlot> timeSlots;
    vector<Group> groups;
    vector<Teacher> teachers;

    DistanceMap distanceMap;

    vector<int> examOrder;
    vector<int> previousExam;

    vector<int> currentAssignment;
    vector<int> bestAssignment;
    int bestCost = INF;
    long long nodesExplored = 0;

public:
    Scheduler(int locations) : distanceMap(locations) {}

    void addTeacher(const Teacher& t) { teachers.push_back(t); }
    void addGroup(const Group& g) { groups.push_back(g); }
    void addClassroom(const Classroom& c) { classrooms.push_back(c); }
    void addTimeSlot(const TimeSlot& t) { timeSlots.push_back(t); }
    void addExam(const Exam& e) { exams.push_back(e); }
    void addRoad(int f, int t, int d) { distanceMap.addRoad(f, t, d); }
    void calculateShortestPaths() { distanceMap.calculateShortestPaths(); }

private:
    const Group* findGroup(int id) const {
        for (const auto& g : groups) if (g.getId() == id) return &g;
        return nullptr;
    }
    const Teacher* findTeacher(int id) const {
        for (const auto& t : teachers) if (t.getId() == id) return &t;
        return nullptr;
    }
    const TimeSlot* findTimeSlot(int id) const {
        for (const auto& s : timeSlots) if (s.getId() == id) return &s;
        return nullptr;
    }

    bool validateTimeConflicts() const {
        for (size_t i = 0; i < exams.size(); i++) {
            const TimeSlot* s1 = findTimeSlot(exams[i].getTimeSlotId());
            const Group* g = findGroup(exams[i].getGroupId());
            const Teacher* t = findTeacher(exams[i].getTeacherId());
            if (!s1 || !g || !t) {
                cout << "Ошибка: некорректные данные экзамена " << exams[i].getName() << "\n";
                return false;
            }
            for (size_t j = i + 1; j < exams.size(); j++) {
                const TimeSlot* s2 = findTimeSlot(exams[j].getTimeSlotId());
                if (!s2) return false;
                if (!s1->overlaps(*s2)) continue;
                if (exams[i].getGroupId() == exams[j].getGroupId()) {
                    cout << "Конфликт группы: " << g->getName() << "\n";
                    return false;
                }
                if (exams[i].getTeacherId() == exams[j].getTeacherId()) {
                    cout << "Конфликт преподавателя: " << t->getName() << "\n";
                    return false;
                }
            }
        }
        return true;
    }

    void prepareExamOrder() {
        examOrder.resize(exams.size());
        for (size_t i = 0; i < exams.size(); i++) examOrder[i] = (int)i;

        sort(examOrder.begin(), examOrder.end(), [&](int a, int b) {
            const TimeSlot* s1 = findTimeSlot(exams[a].getTimeSlotId());
            const TimeSlot* s2 = findTimeSlot(exams[b].getTimeSlotId());
            return s1->getStart() < s2->getStart();
            });

        previousExam.assign(exams.size(), -1);
        map<int, int> lastByGroup;
        for (int exIdx : examOrder) {
            int gid = exams[exIdx].getGroupId();
            auto it = lastByGroup.find(gid);
            if (it != lastByGroup.end()) previousExam[exIdx] = it->second;
            lastByGroup[gid] = exIdx;
        }
    }

    bool canAssign(int examIndex, int roomIndex) const {
        const Exam& exam = exams[examIndex];
        const Classroom& room = classrooms[roomIndex];
        const Group* g = findGroup(exam.getGroupId());
        const TimeSlot* slot = findTimeSlot(exam.getTimeSlotId());
        if (!g || !slot) return false;
        if (room.getCapacity() < g->getSize()) return false;

        for (size_t i = 0; i < exams.size(); i++) {
            if (currentAssignment[i] != roomIndex) continue;
            const TimeSlot* other = findTimeSlot(exams[i].getTimeSlotId());
            if (!other) return false;
            if (slot->overlaps(*other)) return false;
        }
        return true;
    }

    int calculateTransitionCost(int examIndex, int roomIndex) const {
        int prev = previousExam[examIndex];
        if (prev == -1) return 0;

        int prevRoom = currentAssignment[prev];
        if (prevRoom == -1) return INF;

        const TimeSlot* prevSlot = findTimeSlot(exams[prev].getTimeSlotId());
        const TimeSlot* curSlot = findTimeSlot(exams[examIndex].getTimeSlotId());
        if (!prevSlot || !curSlot) return INF;

        int availTime = curSlot->getStart() - prevSlot->getEnd();
        if (availTime < 0) return INF;

        int dist = distanceMap.getDistance(
            classrooms[prevRoom].getLocationId(),
            classrooms[roomIndex].getLocationId());
        if (dist == INF) return INF;
        if (dist > availTime * WALKING_SPEED) return INF;
        return dist;
    }

    void initializeGreedy() {
        currentAssignment.assign(exams.size(), -1);
        int totalCost = 0;

        for (int exIdx : examOrder) {
            int bestRoom = -1, bestT = INF;
            for (size_t r = 0; r < classrooms.size(); r++) {
                if (!canAssign(exIdx, (int)r)) continue;
                int t = calculateTransitionCost(exIdx, (int)r);
                if (t < bestT) { bestT = t; bestRoom = (int)r; }
            }
            if (bestRoom == -1) {
                currentAssignment.assign(exams.size(), -1);
                return;
            }
            currentAssignment[exIdx] = bestRoom;
            totalCost += bestT;
        }

        if (totalCost < bestCost) {
            bestCost = totalCost;
            bestAssignment = currentAssignment;
        }
        currentAssignment.assign(exams.size(), -1);
    }

    void backtrack(int position, int currentCost) {
        ++nodesExplored;

        if (currentCost >= bestCost) return;

        if (position == (int)examOrder.size()) {
            bestCost = currentCost;
            bestAssignment = currentAssignment;
            return;
        }

        int exIdx = examOrder[position];

        vector<pair<int, int>> candidates;
        for (size_t r = 0; r < classrooms.size(); r++) {
            if (!canAssign(exIdx, (int)r)) continue;
            int t = calculateTransitionCost(exIdx, (int)r);
            if (t == INF) continue;
            candidates.push_back({ t, (int)r });
        }
        sort(candidates.begin(), candidates.end());

        for (const auto& c : candidates) {
            int newCost = currentCost + c.first;
            if (newCost >= bestCost) continue;
            currentAssignment[exIdx] = c.second;
            backtrack(position + 1, newCost);
            currentAssignment[exIdx] = -1;
        }
    }

public:
    void solve() {
        if (!validateTimeConflicts()) {
            cout << "\nРасписание содержит конфликты.\n";
            return;
        }
        if (exams.empty() || classrooms.empty()) {
            cout << "\nНедостаточно данных для построения расписания.\n";
            return;
        }

        prepareExamOrder();

        currentAssignment.assign(exams.size(), -1);
        bestAssignment.assign(exams.size(), -1);
        bestCost = INF;
        nodesExplored = 0;

        initializeGreedy();
        cout << "Жадное решение: " << bestCost << " м\n";

        backtrack(0, 0);

        cout << "Узлов исследовано: " << nodesExplored << "\n";

        if (bestCost == INF) {
            cout << "\nНе удалось построить допустимое расписание.\n";
            return;
        }

        printResult();
    }

    void printResult() const {
        cout << "\n========== РЕЗУЛЬТАТ ==========\n";
        for (int exIdx : examOrder) {
            const Exam& exam = exams[exIdx];
            int roomIdx = bestAssignment[exIdx];
            const Group* g = findGroup(exam.getGroupId());
            const TimeSlot* slot = findTimeSlot(exam.getTimeSlotId());
            const Teacher* t = findTeacher(exam.getTeacherId());
            cout << "\nЭкзамен: " << exam.getName() << "\n";
            cout << "Группа: " << g->getName() << "\n";
            cout << "Преподаватель: " << t->getName() << "\n";
            cout << "Аудитория: " << classrooms[roomIdx].getName() << "\n";
            cout << "Время: " << slot->toString() << "\n";
        }
        cout << "\n================================\n";
        cout << "Суммарное расстояние: " << bestCost << " м\n";

        cout << "\nПереходы (ненулевые):\n";
        bool any = false;
        for (int exIdx : examOrder) {
            int prev = previousExam[exIdx];
            if (prev == -1) continue;
            int pRoom = bestAssignment[prev];
            int cRoom = bestAssignment[exIdx];
            if (pRoom < 0 || cRoom < 0) continue;
            int dist = distanceMap.getDistance(
                classrooms[pRoom].getLocationId(),
                classrooms[cRoom].getLocationId());
            if (dist > 0) {
                any = true;
                const Group* g = findGroup(exams[exIdx].getGroupId());
                cout << "Группа " << g->getName() << ": "
                    << classrooms[pRoom].getName() << " -> "
                    << classrooms[cRoom].getName()
                    << ", " << dist << " м\n";
            }
        }
        if (!any) cout << "Нет ненулевых переходов.\n";
    }
};

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    Scheduler scheduler(6);

    scheduler.addTeacher(Teacher(1001, "Преподаватель математики"));
    scheduler.addTeacher(Teacher(1002, "Преподаватель программирования"));
    scheduler.addTeacher(Teacher(1003, "Преподаватель физики"));
    scheduler.addTeacher(Teacher(1004, "Преподаватель истории"));

    const int GROUP_COUNT = 6;
    const int STUDENTS_PER_GROUP = 20;

    for (int gi = 0; gi < GROUP_COUNT; gi++) {
        scheduler.addGroup(Group(gi + 1, "ИВТ-" + to_string(21 + gi), STUDENTS_PER_GROUP));
    }

    scheduler.addClassroom(Classroom("101", 25, 0));
    scheduler.addClassroom(Classroom("102", 25, 1));
    scheduler.addClassroom(Classroom("201", 25, 2));
    scheduler.addClassroom(Classroom("202", 25, 3));

    for (int i = 0; i < 3; i++) {
        int start = 8 * 60 + 30 + i * 100;
        scheduler.addTimeSlot(TimeSlot(i + 1, start, start + 90));
    }

    const vector<string> examNames = {
        "Математика", "Программирование", "Физика", "История"
    };
    const vector<int> teacherIds = { 1001, 1002, 1003, 1004 };

    vector<vector<int>> slotGroups = {
        { 0, 1, 2, 3 },
        { 2, 3, 4, 5 },
        { 0, 1, 4, 5 }
    };

    vector<vector<int>> slotSubjects = {
        { 0, 1, 2, 3 },
        { 0, 1, 2, 3 },
        { 2, 3, 0, 1 }
    };

    for (int slot = 0; slot < 3; slot++) {
        for (int subj = 0; subj < 4; subj++) {
            int gi = slotGroups[slot][subj];
            int si = slotSubjects[slot][subj];
            scheduler.addExam(Exam(
                examNames[si],
                gi + 1,
                teacherIds[si],
                slot + 1
            ));
        }
    }

    scheduler.addRoad(0, 4, 350);
    scheduler.addRoad(1, 4, 350);
    scheduler.addRoad(2, 4, 550);
    scheduler.addRoad(2, 5, 250);
    scheduler.addRoad(3, 5, 300);
    scheduler.addRoad(4, 5, 150);
    scheduler.calculateShortestPaths();

    scheduler.solve();
    return 0;
}