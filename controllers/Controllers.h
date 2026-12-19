#ifndef CONTROLLERS_H
#define CONTROLLERS_H

#include <string>
#include <vector>
#include "../data/Database.h"
using namespace std;

// ===================== Base class of all controllers =====================
// Every action returns true/false, and the message to show is kept in "message".
class Controller {
protected:
    Database* db;
    string message;
    int lastId;              // id of the object the last action created or changed

    bool success(string msg, int id = 0) {
        message = msg;
        lastId = id;
        return true;
    }
    bool failure(string msg) {
        message = msg;
        lastId = 0;
        return false;
    }

public:
    Controller(Database* db) : db(db), message(""), lastId(0) {}
    virtual ~Controller() {}

    string getMessage() const { return message; }
    int getLastId() const { return lastId; }

    static string clean(string text);          // removes spaces at the ends and ',' (used in the files)
    static string cleanPlate(string plate);    // "abc  1234" -> "ABC 1234"
    static string money(double amount);        // 300 -> "300.00"
};

// ===================== Payment (BR4: no real money) =====================
class PaymentMethod {                          // abstract class
public:
    virtual ~PaymentMethod() {}
    virtual string pay(double amount) = 0;     // returns the receipt number, "" if it failed
};

class SimulatedPayment : public PaymentMethod {
private:
    static int receiptCount;
public:
    string pay(double amount) override;
};

// ===================== FR1: log in and accounts =====================
class AuthController : public Controller {
private:
    User* loggedIn;
public:
    AuthController(Database* db) : Controller(db), loggedIn(NULL) {}
    User* getLoggedIn() const { return loggedIn; }
    void logout() { loggedIn = NULL; }

    bool login(string email, string password);
    bool createAccount(User* admin, string role, string name, string email, string password, string universityId);
    bool deactivateAccount(User* admin, int userId);
};

// ===================== FR2: vehicles =====================
class VehicleController : public Controller {
private:
    bool hasOpenPermit(int vehicleId);
public:
    VehicleController(Database* db) : Controller(db) {}
    vector<Vehicle> getMyVehicles(User* user);
    bool addVehicle(User* user, string plate, string make, string model, string color);
    bool editVehicle(User* user, int vehicleId, string plate, string make, string model, string color);
    bool removeVehicle(User* user, int vehicleId);
};

// ===================== FR3 + FR4: permits =====================
class PermitController : public Controller {
private:
    PaymentMethod* payment;
public:
    PermitController(Database* db, PaymentMethod* payment) : Controller(db), payment(payment) {}
    void setPaymentMethod(PaymentMethod* p) { payment = p; }

    vector<Zone> getAllowedZones(User* user);
    bool requestPermit(User* user, int vehicleId, string type, int zoneId, bool paymentConfirmed);
    bool approve(User* admin, int permitId);
    bool reject(User* admin, int permitId, string reason);
    void checkExpiredPermits();
};

// ===================== FR5 + FR6: gate and free spaces =====================
class GateController : public Controller {
private:
    bool hasValidPermit(string plate, string& reason, int& zoneId);
    bool isInside(string plate, int& zoneId);
public:
    GateController(Database* db) : Controller(db) {}
    bool checkAccess(User* officer, string plate, string gate, bool goingIn);
    bool overrideDecision(User* officer, int logId, string reason);
    bool correctFreeSpaces(User* officer, int zoneId, int freeSpaces);
};

// ===================== FR7: visitor passes =====================
class VisitorController : public Controller {
public:
    VisitorController(Database* db) : Controller(db) {}
    bool requestPass(User* host, string visitorName, string plate, string contact, int startDay, int endDay);
    bool decidePass(User* admin, int passId, bool approve);
};

// ===================== FR8 + FR9: violations, fines, appeals =====================
class FineController : public Controller {
private:
    PaymentMethod* payment;
    bool markPaid(Fine* fine, string receipt, int recordedBy);
    void liftSevereSuspension(Fine* cancelled);
public:
    FineController(Database* db, PaymentMethod* payment) : Controller(db), payment(payment) {}

    bool recordViolation(User* officer, string plate, int type, string location, string notes);
    bool payFine(User* user, int fineId);
    bool recordCashPayment(User* finance, int fineId, string receipt);
    bool submitAppeal(User* user, int fineId, string reason);
    bool decideAppeal(User* admin, int appealId, bool accept, string note);
    int countOutstandingFines(int ownerId);
    void updateSuspensions(int ownerId);       // BR11
};

// ===================== FR10: settings and reports =====================
struct Report {
    int fromDay, toDay;
    int carsAllowed, carsDenied, overrides, violations;
    double permitFees, refunds, finesPaid, finesUnpaid;
};

class AdminController : public Controller {
private:
    Report report;
public:
    AdminController(Database* db) : Controller(db) {}
    bool addZone(User* admin, string name, int capacity, string allowedType);
    bool changeCapacity(User* admin, int zoneId, int capacity);
    bool setPermitFee(User* admin, int zoneId, double semesterFee, double annualFee);
    bool setFine(User* admin, int type, double amount, bool severe);
    bool makeReport(User* user, int fromDay, int toDay);
    Report getReport() const { return report; }
    bool canSeeAuditLog(User* user);
};

#endif
