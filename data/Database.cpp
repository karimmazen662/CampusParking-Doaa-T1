#include "Database.h"
#include "../models/Clock.h"
#include <fstream>

Database::Database(string folder) : folder(folder) {
    for (int i = 0; i < Violation::TYPES; i++) {
        fineRules[i].amount = 0;
        fineRules[i].severe = false;
    }
}

Database::~Database() {
    for (int i = 0; i < (int)users.size(); i++)
        delete users[i];
}

// ===================== demo data (first run) =====================
void Database::loadDemoData() {
    users.push_back(makeUser("System Administrator", 1, "Sara System", "sysadmin@uni.edu", "pass123", ""));
    users.push_back(makeUser("Parking Administrator", 2, "Omar Parking", "parking@uni.edu", "pass123", ""));
    users.push_back(makeUser("Security Officer", 3, "Hassan Guard", "officer@uni.edu", "pass123", ""));
    users.push_back(makeUser("Finance Staff", 4, "Nour Finance", "finance@uni.edu", "pass123", ""));
    users.push_back(makeUser("University Management", 5, "Dean Office", "management@uni.edu", "pass123", ""));
    users.push_back(makeUser("Student", 6, "Ali Student", "student1@uni.edu", "pass123", "20250001"));
    users.push_back(makeUser("Student", 7, "Mai Student", "student2@uni.edu", "pass123", "20250002"));
    users.push_back(makeUser("Faculty/Staff", 8, "Dr. Hany", "staff1@uni.edu", "pass123", "S-1001"));

    zones.push_back(Zone(1, "Zone A", 30, "FacultyStaff"));
    zones.push_back(Zone(2, "Zone B", 50, "Student"));
    zones.push_back(Zone(3, "Zone V", 10, "Visitor"));

    ZoneFee feeA = {1, 600, 1000};
    ZoneFee feeB = {2, 300, 500};
    fees.push_back(feeA);
    fees.push_back(feeB);

    double amounts[Violation::TYPES] = {200, 100, 150, 250, 500};      // BR9
    for (int i = 0; i < Violation::TYPES; i++) {
        fineRules[i].amount = amounts[i];
        fineRules[i].severe = (i == 4);                                // BR12: Disabled Space
    }
}

// ===================== saving (CSV files) =====================
void Database::save() {
    if (folder == "") return;
    ofstream file;

    file.open((folder + "/users.csv").c_str());
    for (int i = 0; i < (int)users.size(); i++) {
        User* u = users[i];
        file << u->getRole() << "," << u->getId() << "," << u->getName() << "," << u->getEmail() << ","
             << u->getPassword() << "," << u->getUniversityId() << "," << u->getFailedAttempts() << ","
             << u->getLockedUntil() << "," << u->isActive() << "\n";
    }
    file.close();

    file.open((folder + "/vehicles.csv").c_str());
    for (int i = 0; i < (int)vehicles.size(); i++) {
        Vehicle& v = vehicles[i];
        file << v.getId() << "," << v.getOwnerId() << "," << v.getPlate() << "," << v.getMake() << ","
             << v.getModel() << "," << v.getColor() << "\n";
    }
    file.close();

    file.open((folder + "/zones.csv").c_str());
    for (int i = 0; i < (int)zones.size(); i++) {
        Zone& z = zones[i];
        file << z.getId() << "," << z.getName() << "," << z.getCapacity() << "," << z.getAllowedType() << ","
             << z.getOccupied() << "," << z.getLastUpdate() << "\n";
    }
    file.close();

    file.open((folder + "/payments.csv").c_str());
    for (int i = 0; i < (int)payments.size(); i++) {
        Payment& p = payments[i];
        file << p.getId() << "," << p.getAmount() << "," << p.getPurpose() << "," << p.getReceipt() << ","
             << p.getRecordedBy() << "," << p.getPaidAt() << "," << p.isRefundPending() << "\n";
    }
    file.close();

    file.open((folder + "/permits.csv").c_str());
    for (int i = 0; i < (int)permits.size(); i++) {
        Permit& p = permits[i];
        file << p.getId() << "," << p.getOwnerId() << "," << p.getVehicleId() << "," << p.getPlate() << ","
             << p.getType() << "," << p.getZoneId() << "," << p.getFee() << "," << p.getPaymentId() << ","
             << p.getRequestedAt() << "," << p.getStatus() << "," << p.getStartDate() << "," << p.getExpiryDate()
             << "," << p.getQrCode() << "," << p.getRejectReason() << "," << p.isSuspendedForSevere() << "\n";
    }
    file.close();

    file.open((folder + "/visitor_passes.csv").c_str());
    for (int i = 0; i < (int)visitorPasses.size(); i++) {
        VisitorPass& v = visitorPasses[i];
        file << v.getId() << "," << v.getHostId() << "," << v.getVisitorName() << "," << v.getPlate() << ","
             << v.getContact() << "," << v.getStartDate() << "," << v.getEndDate() << "," << v.getZoneId() << ","
             << v.getRequestedAt() << "," << v.getStatus() << "," << v.getQrCode() << "\n";
    }
    file.close();

    file.open((folder + "/access_logs.csv").c_str());
    for (int i = 0; i < (int)accessLogs.size(); i++) {
        AccessLog& a = accessLogs[i];
        file << a.getId() << "," << a.getPlate() << "," << a.getGate() << "," << a.isGoingIn() << ","
             << a.isAllowed() << "," << a.getReason() << "," << a.getOfficerId() << "," << a.getZoneId() << ","
             << a.getTime() << "," << a.isOverridden() << "," << a.getOverrideReason() << "\n";
    }
    file.close();

    file.open((folder + "/violations.csv").c_str());
    for (int i = 0; i < (int)violations.size(); i++) {
        Violation& v = violations[i];
        file << v.getId() << "," << v.getPlate() << "," << v.getType() << "," << v.getLocation() << ","
             << v.getOfficerId() << "," << v.getVehicleId() << "," << v.getOwnerId() << "," << v.getNotes() << ","
             << v.getTime() << "\n";
    }
    file.close();

    file.open((folder + "/fines.csv").c_str());
    for (int i = 0; i < (int)fines.size(); i++) {
        Fine& f = fines[i];
        file << f.getId() << "," << f.getViolationId() << "," << f.getOwnerId() << "," << f.getAmount() << ","
             << f.getIssuedAt() << "," << f.getStatus() << "," << f.getPaymentId() << "\n";
    }
    file.close();

    file.open((folder + "/appeals.csv").c_str());
    for (int i = 0; i < (int)appeals.size(); i++) {
        Appeal& a = appeals[i];
        file << a.getId() << "," << a.getFineId() << "," << a.getOwnerId() << "," << a.getReason() << ","
             << a.getSubmittedAt() << "," << a.getStatus() << "," << a.getReviewerNote() << "\n";
    }
    file.close();

    file.open((folder + "/audit_log.csv").c_str());
    for (int i = 0; i < (int)auditLog.size(); i++)
        file << auditLog[i].id << "," << auditLog[i].time << "," << auditLog[i].userId << ","
             << auditLog[i].action << "," << auditLog[i].details << "\n";
    file.close();

    file.open((folder + "/notifications.csv").c_str());
    for (int i = 0; i < (int)notifications.size(); i++)
        file << notifications[i].id << "," << notifications[i].to << "," << notifications[i].message << ","
             << notifications[i].time << "\n";
    file.close();

    file.open((folder + "/settings.csv").c_str());
    for (int i = 0; i < (int)fees.size(); i++)
        file << "FEE," << fees[i].zoneId << "," << fees[i].semesterFee << "," << fees[i].annualFee << "\n";
    for (int i = 0; i < Violation::TYPES; i++)
        file << "FINE," << i << "," << fineRules[i].amount << "," << fineRules[i].severe << "\n";
    file.close();
}

// ===================== loading =====================
vector<string> Database::split(string line) {
    vector<string> parts;
    string part = "";
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == ',') {
            parts.push_back(part);
            part = "";
        } else if (line[i] != '\r') {
            part += line[i];
        }
    }
    parts.push_back(part);
    return parts;
}

void Database::clearAll() {
    for (int i = 0; i < (int)users.size(); i++) delete users[i];
    users.clear(); vehicles.clear(); zones.clear(); payments.clear(); permits.clear();
    visitorPasses.clear(); accessLogs.clear(); violations.clear(); fines.clear(); appeals.clear();
    auditLog.clear(); notifications.clear(); fees.clear();
    for (int i = 0; i < Violation::TYPES; i++) { fineRules[i].amount = 0; fineRules[i].severe = false; }
}

// A damaged file or an empty users file counts as "no saved data": the program starts from the demo data.
bool Database::load() {
    if (folder == "") return false;
    try {
        if (!loadFiles() || users.empty()) {
            clearAll();
            return false;
        }
    } catch (...) {
        clearAll();
        return false;
    }
    return true;
}

bool Database::loadFiles() {
    ifstream file((folder + "/users.csv").c_str());
    if (!file) return false;            // first run: no files yet

    string line;
    vector<string> p;

    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 9) continue;
        User* u = makeUser(p[0], stoi(p[1]), p[2], p[3], "", p[5]);
        if (u == NULL) continue;
        u->setPassword(p[4]);           // the file has the hashed password
        u->setFailedAttempts(stoi(p[6]));
        u->setLockedUntil(stoll(p[7]));
        u->setActive(p[8] == "1");
        users.push_back(u);
    }
    file.close();

    file.open((folder + "/vehicles.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 6) continue;
        vehicles.push_back(Vehicle(stoi(p[0]), stoi(p[1]), p[2], p[3], p[4], p[5]));
    }
    file.close();

    file.open((folder + "/zones.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 6) continue;
        Zone z(stoi(p[0]), p[1], stoi(p[2]), p[3]);
        z.setOccupied(stoi(p[4]));
        z.setLastUpdate(stoll(p[5]));
        zones.push_back(z);
    }
    file.close();

    file.open((folder + "/payments.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 7) continue;
        Payment pay(stoi(p[0]), stod(p[1]), p[2], p[3], stoi(p[4]));
        pay.setPaidAt(stoll(p[5]));
        pay.setRefundPending(p[6] == "1");
        payments.push_back(pay);
    }
    file.close();

    file.open((folder + "/permits.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 15) continue;
        Permit permit(stoi(p[0]), stoi(p[1]), stoi(p[2]), p[3], p[4], stoi(p[5]), stod(p[6]), stoi(p[7]));
        permit.setSavedData(stoll(p[8]), p[9], stoi(p[10]), stoi(p[11]), p[12], p[13], p[14] == "1");
        permits.push_back(permit);
    }
    file.close();

    file.open((folder + "/visitor_passes.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 11) continue;
        VisitorPass pass(stoi(p[0]), stoi(p[1]), p[2], p[3], p[4], stoi(p[5]), stoi(p[6]), stoi(p[7]));
        pass.setSavedData(stoll(p[8]), p[9], p[10]);
        visitorPasses.push_back(pass);
    }
    file.close();

    file.open((folder + "/access_logs.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 11) continue;
        AccessLog log(stoi(p[0]), p[1], p[2], p[3] == "1", p[4] == "1", p[5], stoi(p[6]), stoi(p[7]));
        log.setSavedData(stoll(p[8]), p[9] == "1", p[10]);
        accessLogs.push_back(log);
    }
    file.close();

    file.open((folder + "/violations.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 9) continue;
        Violation v(stoi(p[0]), p[1], stoi(p[2]), p[3], stoi(p[4]), stoi(p[5]), stoi(p[6]), p[7]);
        v.setTime(stoll(p[8]));
        violations.push_back(v);
    }
    file.close();

    file.open((folder + "/fines.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 7) continue;
        Fine f(stoi(p[0]), stoi(p[1]), stoi(p[2]), stod(p[3]));
        f.setSavedData(stoll(p[4]), p[5], stoi(p[6]));
        fines.push_back(f);
    }
    file.close();

    file.open((folder + "/appeals.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 7) continue;
        Appeal a(stoi(p[0]), stoi(p[1]), stoi(p[2]), p[3]);
        a.setSavedData(stoll(p[4]), p[5], p[6]);
        appeals.push_back(a);
    }
    file.close();

    file.open((folder + "/audit_log.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 5) continue;
        AuditEntry e = {stoi(p[0]), stoll(p[1]), stoi(p[2]), p[3], p[4]};
        auditLog.push_back(e);
    }
    file.close();

    file.open((folder + "/notifications.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 4) continue;
        Notification n = {stoi(p[0]), p[1], p[2], stoll(p[3])};
        notifications.push_back(n);
    }
    file.close();

    file.open((folder + "/settings.csv").c_str());
    while (getline(file, line)) {
        p = split(line);
        if (p.size() < 4) continue;
        if (p[0] == "FEE") {
            ZoneFee fee = {stoi(p[1]), stod(p[2]), stod(p[3])};
            fees.push_back(fee);
        } else if (p[0] == "FINE") {
            int type = stoi(p[1]);
            if (type >= 0 && type < Violation::TYPES) {
                fineRules[type].amount = stod(p[2]);
                fineRules[type].severe = (p[3] == "1");
            }
        }
    }
    file.close();
    return true;
}

// ===================== search =====================
User* Database::findUser(int id) {
    for (int i = 0; i < (int)users.size(); i++)
        if (users[i]->getId() == id) return users[i];
    return NULL;
}

User* Database::findUserByEmail(string email) {
    for (int i = 0; i < (int)users.size(); i++)
        if (users[i]->getEmail() == email) return users[i];
    return NULL;
}

Vehicle* Database::findVehicle(int id) {
    for (int i = 0; i < (int)vehicles.size(); i++)
        if (vehicles[i].getId() == id) return &vehicles[i];
    return NULL;
}

Vehicle* Database::findVehicleByPlate(string plate) {
    for (int i = 0; i < (int)vehicles.size(); i++)
        if (vehicles[i].getPlate() == plate) return &vehicles[i];
    return NULL;
}

Zone* Database::findZone(int id) {
    for (int i = 0; i < (int)zones.size(); i++)
        if (zones[i].getId() == id) return &zones[i];
    return NULL;
}

Zone* Database::findZoneByName(string name) {
    for (int i = 0; i < (int)zones.size(); i++)
        if (zones[i].getName() == name) return &zones[i];
    return NULL;
}

Payment* Database::findPayment(int id) {
    for (int i = 0; i < (int)payments.size(); i++)
        if (payments[i].getId() == id) return &payments[i];
    return NULL;
}

Permit* Database::findPermit(int id) {
    for (int i = 0; i < (int)permits.size(); i++)
        if (permits[i].getId() == id) return &permits[i];
    return NULL;
}

VisitorPass* Database::findVisitorPass(int id) {
    for (int i = 0; i < (int)visitorPasses.size(); i++)
        if (visitorPasses[i].getId() == id) return &visitorPasses[i];
    return NULL;
}

AccessLog* Database::findAccessLog(int id) {
    for (int i = 0; i < (int)accessLogs.size(); i++)
        if (accessLogs[i].getId() == id) return &accessLogs[i];
    return NULL;
}

Violation* Database::findViolation(int id) {
    for (int i = 0; i < (int)violations.size(); i++)
        if (violations[i].getId() == id) return &violations[i];
    return NULL;
}

Fine* Database::findFine(int id) {
    for (int i = 0; i < (int)fines.size(); i++)
        if (fines[i].getId() == id) return &fines[i];
    return NULL;
}

Appeal* Database::findAppeal(int id) {
    for (int i = 0; i < (int)appeals.size(); i++)
        if (appeals[i].getId() == id) return &appeals[i];
    return NULL;
}

ZoneFee* Database::findFee(int zoneId) {
    for (int i = 0; i < (int)fees.size(); i++)
        if (fees[i].zoneId == zoneId) return &fees[i];
    return NULL;
}

int Database::nextUserId() {
    int biggest = 0;
    for (int i = 0; i < (int)users.size(); i++)
        if (users[i]->getId() > biggest) biggest = users[i]->getId();
    return biggest + 1;
}

int Database::nextVehicleId() {
    int biggest = 0;      // vehicles can be removed, so we can't use size() + 1
    for (int i = 0; i < (int)vehicles.size(); i++)
        if (vehicles[i].getId() > biggest) biggest = vehicles[i].getId();
    return biggest + 1;
}

// ',' separates the values in the CSV files, so it can't be inside a text.
string Database::noCommas(string text) {
    for (int i = 0; i < (int)text.size(); i++)
        if (text[i] == ',') text[i] = ';';
    return text;
}

void Database::addAudit(int userId, string action, string details) {
    details = noCommas(details);
    AuditEntry e = {(int)auditLog.size() + 1, Clock::now(), userId, action, details};
    auditLog.push_back(e);
}

void Database::notify(string to, string message) {
    message = noCommas(message);
    Notification n = {(int)notifications.size() + 1, to, message, Clock::now()};
    notifications.push_back(n);
}
