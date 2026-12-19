#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include "../models/Users.h"
#include "../models/Parking.h"
using namespace std;

// All the data of the system. It is kept in vectors while the program runs,
// and saved to CSV files in a folder after every change (data persistence).
class Database {
private:
    string folder;            // "" = don't save (used by the tests)

    static vector<string> split(string line);     // "a,b,c" -> {"a","b","c"}
    static string noCommas(string text);
    bool loadFiles();         // the real loading (may throw if a file is damaged)
    void clearAll();

public:
    vector<User*> users;      // pointers, so each user keeps its real class (polymorphism)
    vector<Vehicle> vehicles;
    vector<Zone> zones;
    vector<Payment> payments;
    vector<Permit> permits;
    vector<VisitorPass> visitorPasses;
    vector<AccessLog> accessLogs;
    vector<Violation> violations;
    vector<Fine> fines;
    vector<Appeal> appeals;
    vector<AuditEntry> auditLog;
    vector<Notification> notifications;

    // Settings of the Parking Administrator (FR10)
    vector<ZoneFee> fees;
    FineRule fineRules[Violation::TYPES];

    Database(string folder);
    ~Database();              // deletes the users made with new

    void loadDemoData();
    bool load();              // false if there are no saved files yet
    void save();

    // Search functions: they return NULL if nothing is found.
    User* findUser(int id);
    User* findUserByEmail(string email);
    Vehicle* findVehicle(int id);
    Vehicle* findVehicleByPlate(string plate);
    Zone* findZone(int id);
    Zone* findZoneByName(string name);
    Payment* findPayment(int id);
    Permit* findPermit(int id);
    VisitorPass* findVisitorPass(int id);
    AccessLog* findAccessLog(int id);
    Violation* findViolation(int id);
    Fine* findFine(int id);
    Appeal* findAppeal(int id);
    ZoneFee* findFee(int zoneId);

    int nextUserId();         // biggest id + 1
    int nextVehicleId();

    void addAudit(int userId, string action, string details);
    void notify(string to, string message);
};

#endif
