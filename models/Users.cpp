#include "Users.h"
#include "Clock.h"

User::User(int id, string name, string email, string password)
    : id(id), name(name), email(email), password(hashPassword(password)),
      failedAttempts(0), lockedUntil(0), active(true) {}

// A simple hash so the real password is not saved in the file.
string User::hashPassword(string pass) {
    unsigned long long hash = 5381;          // 64 bits on every system (unsigned long is 32 bits on Windows)
    for (int i = 0; i < (int)pass.size(); i++)
        hash = hash * 33 + (unsigned char)pass[i];
    return to_string(hash);
}

bool User::checkPassword(string pass) const {
    return hashPassword(pass) == password;
}

bool User::isLocked() const {
    return Clock::now() < lockedUntil;
}

bool User::addFailedAttempt() {
    failedAttempts++;
    if (failedAttempts >= 5) {                     // FR1: 5 wrong tries
        lockedUntil = Clock::now() + 15 * 60;      // lock for 15 minutes
        failedAttempts = 0;
        return true;
    }
    return false;
}

void User::resetAttempts() {
    failedAttempts = 0;
    lockedUntil = 0;
}

ostream& operator<<(ostream& out, const User& user) {
    out << "#" << user.id << "  " << user.name << "  " << user.email << "  (" << user.getRole() << ")";
    if (!user.active) out << "  [deactivated]";
    return out;
}

// ===================== Menus (each role has its own) =====================
vector<string> UniversityMember::getMenu() const {
    vector<string> menu;
    menu.push_back("My vehicles");
    menu.push_back("Request a permit");
    menu.push_back("My permits");
    menu.push_back("Parking availability");
    menu.push_back("My fines");
    menu.push_back("My notifications");
    return menu;
}

vector<string> FacultyStaff::getMenu() const {
    vector<string> menu = UniversityMember::getMenu();     // reuse the base menu
    menu.push_back("Request a visitor pass");
    menu.push_back("My visitor passes");
    return menu;
}

vector<string> ParkingAdministrator::getMenu() const {
    vector<string> menu;
    menu.push_back("Review permit requests");
    menu.push_back("Review visitor passes");
    menu.push_back("Review appeals");
    menu.push_back("Manage zones");
    menu.push_back("Manage fees and fines");
    menu.push_back("Reports");
    menu.push_back("Audit log");
    return menu;
}

vector<string> SecurityOfficer::getMenu() const {
    vector<string> menu;
    menu.push_back("Gate check");
    menu.push_back("Record a violation");
    menu.push_back("Correct free spaces");
    menu.push_back("Parking availability");
    return menu;
}

vector<string> FinanceStaff::getMenu() const {
    vector<string> menu;
    menu.push_back("View all fines");
    menu.push_back("Record a cash payment");
    return menu;
}

vector<string> SystemAdministrator::getMenu() const {
    vector<string> menu;
    menu.push_back("Create an account");
    menu.push_back("List accounts");
    menu.push_back("Deactivate an account");
    menu.push_back("Audit log");
    return menu;
}

vector<string> UniversityManagement::getMenu() const {
    vector<string> menu;
    menu.push_back("Reports");
    menu.push_back("Parking availability");
    return menu;
}

User* makeUser(string role, int id, string name, string email, string password, string universityId) {
    if (role == "Student") return new Student(id, name, email, password, universityId);
    if (role == "Faculty/Staff") return new FacultyStaff(id, name, email, password, universityId);
    if (role == "Parking Administrator") return new ParkingAdministrator(id, name, email, password);
    if (role == "Security Officer") return new SecurityOfficer(id, name, email, password);
    if (role == "Finance Staff") return new FinanceStaff(id, name, email, password);
    if (role == "System Administrator") return new SystemAdministrator(id, name, email, password);
    if (role == "University Management") return new UniversityManagement(id, name, email, password);
    return NULL;
}
