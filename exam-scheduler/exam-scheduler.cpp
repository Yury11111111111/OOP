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

class Lesson {
    int groupId, teacherId, timeSlotId;
    string name;
public:
    Lesson(const string& name, int groupId, int teacherId, int tsId)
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
    vector<Lesson> lessons;
    vector<Classroom> classrooms;
    vector<TimeSlot> timeSlots;
    vector<Group> groups;
    vector<Teacher> teachers;

    DistanceMap distanceMap;

    vector<int> lessonOrder;
    vector<int> previouslesson;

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
    void addLesson(const Lesson& e) { lessons.push_back(e); }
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
        for (size_t i = 0; i < lessons.size(); i++) {
            const TimeSlot* s1 = findTimeSlot(lessons[i].getTimeSlotId());
            const Group* g = findGroup(lessons[i].getGroupId());
            const Teacher* t = findTeacher(lessons[i].getTeacherId());
            if (!s1 || !g || !t) {
                cout << "Ошибка: некорректные данные экзамена " << lessons[i].getName() << "\n";
                return false;
            }
            for (size_t j = i + 1; j < lessons.size(); j++) {
                const TimeSlot* s2 = findTimeSlot(lessons[j].getTimeSlotId());
                if (!s2) return false;
                if (!s1->overlaps(*s2)) continue;
                if (lessons[i].getGroupId() == lessons[j].getGroupId()) {
                    cout << "Конфликт группы: " << g->getName() << "\n";
                    return false;
                }
                if (lessons[i].getTeacherId() == lessons[j].getTeacherId()) {
                    cout << "Конфликт преподавателя: " << t->getName() << "\n";
                    return false;
                }
            }
        }
        return true;
    }

    void preparelessonOrder() {
        lessonOrder.resize(lessons.size());
        for (size_t i = 0; i < lessons.size(); i++) lessonOrder[i] = (int)i;

        sort(lessonOrder.begin(), lessonOrder.end(), [&](int a, int b) {
            const TimeSlot* s1 = findTimeSlot(lessons[a].getTimeSlotId());
            const TimeSlot* s2 = findTimeSlot(lessons[b].getTimeSlotId());
            return s1->getStart() < s2->getStart();
            });

        previouslesson.assign(lessons.size(), -1);
        map<int, int> lastByGroup;
        for (int exIdx : lessonOrder) {
            int gid = lessons[exIdx].getGroupId();
            auto it = lastByGroup.find(gid);
            if (it != lastByGroup.end()) previouslesson[exIdx] = it->second;
            lastByGroup[gid] = exIdx;
        }
    }

    bool canAssign(int lessonIndex, int roomIndex) const {
        const lesson& lesson = lessons[lessonIndex];
        const Classroom& room = classrooms[roomIndex];
        const Group* g = findGroup(lesson.getGroupId());
        const TimeSlot* slot = findTimeSlot(lesson.getTimeSlotId());
        if (!g || !slot) return false;
        if (room.getCapacity() < g->getSize()) return false;

        for (size_t i = 0; i < lessons.size(); i++) {
            if (currentAssignment[i] != roomIndex) continue;
            const TimeSlot* other = findTimeSlot(lessons[i].getTimeSlotId());
            if (!other) return false;
            if (slot->overlaps(*other)) return false;
        }
        return true;
    }

    int calculateTransitionCost(int lessonIndex, int roomIndex) const {
        int prev = previouslesson[lessonIndex];
        if (prev == -1) return 0;

        int prevRoom = currentAssignment[prev];
        if (prevRoom == -1) return INF;

        const TimeSlot* prevSlot = findTimeSlot(lessons[prev].getTimeSlotId());
        const TimeSlot* curSlot = findTimeSlot(lessons[lessonIndex].getTimeSlotId());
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
        currentAssignment.assign(lessons.size(), -1);
        int totalCost = 0;

        for (int exIdx : lessonOrder) {
            int bestRoom = -1, bestT = INF;
            for (size_t r = 0; r < classrooms.size(); r++) {
                if (!canAssign(exIdx, (int)r)) continue;
                int t = calculateTransitionCost(exIdx, (int)r);
                if (t < bestT) { bestT = t; bestRoom = (int)r; }
            }
            if (bestRoom == -1) {
                currentAssignment.assign(lessons.size(), -1);
                return;
            }
            currentAssignment[exIdx] = bestRoom;
            totalCost += bestT;
        }

        if (totalCost < bestCost) {
            bestCost = totalCost;
            bestAssignment = currentAssignment;
        }
        currentAssignment.assign(lessons.size(), -1);
    }

    void backtrack(int position, int currentCost) {
        ++nodesExplored;

        if (currentCost >= bestCost) return;

        if (position == (int)lessonOrder.size()) {
            bestCost = currentCost;
            bestAssignment = currentAssignment;
            return;
        }

        int exIdx = lessonOrder[position];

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
        if (lessons.empty() || classrooms.empty()) {
            cout << "\nНедостаточно данных для построения расписания.\n";
            return;
        }

        preparelessonOrder();

        currentAssignment.assign(lessons.size(), -1);
        bestAssignment.assign(lessons.size(), -1);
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
        for (int exIdx : lessonOrder) {
            const lesson& lesson = lessons[exIdx];
            int roomIdx = bestAssignment[exIdx];
            const Group* g = findGroup(lesson.getGroupId());
            const TimeSlot* slot = findTimeSlot(lesson.getTimeSlotId());
            const Teacher* t = findTeacher(lesson.getTeacherId());
            cout << "\nЭкзамен: " << lesson.getName() << "\n";
            cout << "Группа: " << g->getName() << "\n";
            cout << "Преподаватель: " << t->getName() << "\n";
            cout << "Аудитория: " << classrooms[roomIdx].getName() << "\n";
            cout << "Время: " << slot->toString() << "\n";
        }
        cout << "\n================================\n";
        cout << "Суммарное расстояние: " << bestCost << " м\n";

        cout << "\nПереходы (ненулевые):\n";
        bool any = false;
        for (int exIdx : lessonOrder) {
            int prev = previouslesson[exIdx];
            if (prev == -1) continue;
            int pRoom = bestAssignment[prev];
            int cRoom = bestAssignment[exIdx];
            if (pRoom < 0 || cRoom < 0) continue;
            int dist = distanceMap.getDistance(
                classrooms[pRoom].getLocationId(),
                classrooms[cRoom].getLocationId());
            if (dist > 0) {
                any = true;
                const Group* g = findGroup(lessons[exIdx].getGroupId());
                cout << "Группа " << g->getName() << ": "
                    << classrooms[pRoom].getName() << " -> "
                    << classrooms[cRoom].getName()
                    << ", " << dist << " м\n";
            }
        }
        if (!any) cout << "Нет ненулевых переходов.\n";
    }
};

struct Road { int from, to, dist; };

void runTest(const string& title, int groupCount, int groupSize,
             const vector<vector<int>>& slotGroups,
             const vector<vector<int>>& slotSubjects,
             const vector<Road>& roads) {
    cout << "\n\n========== " << title << " ==========\n";

    Scheduler scheduler(6);

    scheduler.addTeacher(Teacher(1001, "Преподаватель математики"));
    scheduler.addTeacher(Teacher(1002, "Преподаватель программирования"));
    scheduler.addTeacher(Teacher(1003, "Преподаватель физики"));
    scheduler.addTeacher(Teacher(1004, "Преподаватель истории"));

    for (int gi = 0; gi < groupCount; gi++) {
        scheduler.addGroup(Group(gi + 1, "ИВТ-" + to_string(21 + gi), groupSize));
    }

    scheduler.addClassroom(Classroom("101", 25, 0));
    scheduler.addClassroom(Classroom("102", 25, 1));
    scheduler.addClassroom(Classroom("201", 25, 2));
    scheduler.addClassroom(Classroom("202", 25, 3));

    int slotCount = (int)slotGroups.size();
    for (int i = 0; i < slotCount; i++) {
        int start = 8 * 60 + 30 + i * 100;
        scheduler.addTimeSlot(TimeSlot(i + 1, start, start + 90));
    }

    const vector<string> lessonNames = {
        "Математика", "Программирование", "Физика", "История"
    };
    const vector<int> teacherIds = { 1001, 1002, 1003, 1004 };

    for (int slot = 0; slot < slotCount; slot++) {
        for (int subj = 0; subj < 4; subj++) {
            int gi = slotGroups[slot][subj];
            int si = slotSubjects[slot][subj];
            scheduler.addlesson(lesson(
                lessonNames[si],
                gi + 1,
                teacherIds[si],
                slot + 1
            ));
        }
    }

    for (const auto& r : roads) {
        scheduler.addRoad(r.from, r.to, r.dist);
    }

    scheduler.calculateShortestPaths();
    scheduler.solve();
}
int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    runTest("ТЕСТ 1: 8 групп, 4 слота — 4-раскраска существует, оптимум 0 м",
            8, 20,
            {{0,1,2,3}, {4,5,6,7}, {0,2,4,6}, {1,3,5,7}},
            {{0,1,2,3}, {1,2,3,0}, {2,3,0,1}, {3,0,1,2}},
            {{0,4,350}, {1,4,350}, {2,4,550}, {2,5,250}, {3,5,300}, {4,5,1000}});

    runTest("ТЕСТ 2: 6 групп, 3 слота — переходы неизбежны, оптимум 1250 м",
            6, 20,
            {{0,1,2,3}, {2,3,4,5}, {0,1,4,5}},
            {{0,1,2,3}, {0,1,2,3}, {2,3,0,1}},
            {{0,4,350}, {1,4,350}, {2,4,550}, {2,5,250}, {3,5,300}, {4,5,1000}});

    runTest("ТЕСТ 3: группа 30 студентов, аудитория 25 — нет решения",
            6, 30,
            {{0,1,2,3}, {2,3,4,5}, {0,1,4,5}},
            {{0,1,2,3}, {0,1,2,3}, {2,3,0,1}},
            {{0,4,350}, {1,4,350}, {2,4,550}, {2,5,250}, {3,5,300}, {4,5,1000}});

    runTest("ТЕСТ 4: все дороги 500 м, переход > 800 м — нет решения",
            6, 20,
            {{0,1,2,3}, {2,3,4,5}, {0,1,4,5}},
            {{0,1,2,3}, {0,1,2,3}, {2,3,0,1}},
            {{0,4,500}, {1,4,500}, {2,4,500}, {2,5,500}, {3,5,500}, {4,5,500}});

    return 0;
}