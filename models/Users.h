#ifndef USERS_H
#define USERS_H

#include <iostream>
#include <string>
#include <vector>
using namespace std;

// ===================== User (abstract base class) =====================
class User {
protected:
    int id;
    string name;
    string email;
    string password;          // saved after hashing, never as plain text
    int failedAttempts;
    long long lockedUntil;    // FR1: time when the lock ends
    bool active;

public:
    User(int id, string name, string email, string password);
    virtual ~User() {}

    // Pure virtual functions: every role must write its own version.
    virtual string getRole() const = 0;
    virtual vector<string> getMenu() const = 0;

    // Only students and faculty/staff park, so the default is "" (no zone).
    virtual string getZoneType() const { return ""; }
    virtual string getUniversityId() const { return ""; }

    // Getters and setters
    int getId() const { return id; }
    string getName() const { return name; }
    string getEmail() const { return email; }
    string getPassword() const { return password; }
    int getFailedAttempts() const { return failedAttempts; }
    long long getLockedUntil() const { return lockedUntil; }
    bool isActive() const { return active; }
    void setPassword(string hashed) { password = hashed; }
    void setFailedAttempts(int n) { failedAttempts = n; }
    void setLockedUntil(long long t) { lockedUntil = t; }
    void setActive(bool a) { active = a; }

    // FR1
    bool checkPassword(string pass) const;
    bool isLocked() const;
    bool addFailedAttempt();        // returns true if the account is locked now
    void resetAttempts();

    static string hashPassword(string pass);

    friend ostream& operator<<(ostream& out, const User& user);
};

// ===================== University members =====================
class UniversityMember : public User {
protected:
    string universityId;

public:
    UniversityMember(int id, string name, string email, string password, string universityId)
        : User(id, name, email, password), universityId(universityId) {}

    string getUniversityId() const override { return universityId; }
    vector<string> getMenu() const override;
};

class Student : public UniversityMember {
public:
    Student(int id, string name, string email, string password, string universityId)
        : UniversityMember(id, name, email, password, universityId) {}

    string getRole() const override { return "Student"; }
    string getZoneType() const override { return "Student"; }      // BR2
};

class FacultyStaff : public UniversityMember {
public:
    FacultyStaff(int id, string name, string email, string password, string universityId)
        : UniversityMember(id, name, email, password, universityId) {}

    string getRole() const override { return "Faculty/Staff"; }
    string getZoneType() const override { return "FacultyStaff"; }  // BR2
    vector<string> getMenu() const override;                        // adds visitor passes (FR7)
};

// ===================== Staff roles =====================
class ParkingAdministrator : public User {
public:
    ParkingAdministrator(int id, string name, string email, string password)
        : User(id, name, email, password) {}
    string getRole() const override { return "Parking Administrator"; }
    vector<string> getMenu() const override;
};

class SecurityOfficer : public User {
public:
    SecurityOfficer(int id, string name, string email, string password)
        : User(id, name, email, password) {}
    string getRole() const override { return "Security Officer"; }
    vector<string> getMenu() const override;
};

class FinanceStaff : public User {
public:
    FinanceStaff(int id, string name, string email, string password)
        : User(id, name, email, password) {}
    string getRole() const override { return "Finance Staff"; }
    vector<string> getMenu() const override;
};

class SystemAdministrator : public User {
public:
    SystemAdministrator(int id, string name, string email, string password)
        : User(id, name, email, password) {}
    string getRole() const override { return "System Administrator"; }
    vector<string> getMenu() const override;
};

class UniversityManagement : public User {
public:
    UniversityManagement(int id, string name, string email, string password)
        : User(id, name, email, password) {}
    string getRole() const override { return "University Management"; }
    vector<string> getMenu() const override;
};

// Creates the right object for a role name (returns NULL for a wrong role).
User* makeUser(string role, int id, string name, string email, string password, string universityId);

#endif
