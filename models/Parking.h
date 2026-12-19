#ifndef PARKING_H
#define PARKING_H

#include <iostream>
#include <string>
using namespace std;

// ===================== Vehicle (FR2) =====================
class Vehicle {
private:
    int id;
    int ownerId;
    string plate;
    string make;
    string model;
    string color;

public:
    Vehicle(int id, int ownerId, string plate, string make, string model, string color)
        : id(id), ownerId(ownerId), plate(plate), make(make), model(model), color(color) {}

    int getId() const { return id; }
    int getOwnerId() const { return ownerId; }
    string getPlate() const { return plate; }
    string getMake() const { return make; }
    string getModel() const { return model; }
    string getColor() const { return color; }

    void setDetails(string newPlate, string newMake, string newModel, string newColor) {
        plate = newPlate;
        make = newMake;
        model = newModel;
        color = newColor;
    }

    friend ostream& operator<<(ostream& out, const Vehicle& v) {
        out << "#" << v.id << "  " << v.plate << "  " << v.make << " " << v.model << " (" << v.color << ")";
        return out;
    }
};

// ===================== Zone (FR5, FR6, FR10) =====================
class Zone {
private:
    int id;
    string name;
    int capacity;
    int occupied;            // cars inside now
    string allowedType;      // "Student", "FacultyStaff" or "Visitor" (BR2)
    long long lastUpdate;

public:
    Zone(int id, string name, int capacity, string allowedType)
        : id(id), name(name), capacity(capacity), occupied(0), allowedType(allowedType), lastUpdate(0) {}

    int getId() const { return id; }
    string getName() const { return name; }
    int getCapacity() const { return capacity; }
    int getOccupied() const { return occupied; }
    int getFreeSpaces() const { return capacity - occupied; }
    string getAllowedType() const { return allowedType; }
    long long getLastUpdate() const { return lastUpdate; }
    bool isFull() const { return getFreeSpaces() <= 0; }

    void setOccupied(int n) { occupied = n; }
    void setLastUpdate(long long t) { lastUpdate = t; }

    void carEntered();
    void carExited();
    bool setFreeSpaces(int freeSpaces);     // false if not between 0 and capacity
    bool setCapacity(int newCapacity);      // false if less than the cars inside

    friend ostream& operator<<(ostream& out, const Zone& z);
};

// ===================== Payment (BR4: simulated) =====================
class Payment {
private:
    int id;
    double amount;
    string purpose;          // "Permit Fee" or "Fine"
    string receipt;
    int recordedBy;          // 0 = paid online, otherwise the Finance Staff id
    long long paidAt;
    bool refundPending;      // BR5

public:
    Payment(int id, double amount, string purpose, string receipt, int recordedBy);

    int getId() const { return id; }
    double getAmount() const { return amount; }
    string getPurpose() const { return purpose; }
    string getReceipt() const { return receipt; }
    int getRecordedBy() const { return recordedBy; }
    long long getPaidAt() const { return paidAt; }
    bool isRefundPending() const { return refundPending; }
    void setPaidAt(long long t) { paidAt = t; }
    void setRefundPending(bool r) { refundPending = r; }
};

// ===================== Permit (FR3, FR4) =====================
class Permit {
private:
    int id;
    int ownerId;
    int vehicleId;
    string plate;
    string type;             // "Semester" or "Annual"
    int zoneId;
    double fee;
    int paymentId;
    long long requestedAt;
    string status;           // Pending Approval, Active, Rejected, Suspended, Expired
    int startDate;           // day numbers (see Clock)
    int expiryDate;
    string qrCode;
    string rejectReason;
    bool suspendedForSevere; // BR12: paying fines doesn't remove this suspension

public:
    Permit(int id, int ownerId, int vehicleId, string plate, string type, int zoneId, double fee, int paymentId);

    int getId() const { return id; }
    int getOwnerId() const { return ownerId; }
    int getVehicleId() const { return vehicleId; }
    string getPlate() const { return plate; }
    string getType() const { return type; }
    int getZoneId() const { return zoneId; }
    double getFee() const { return fee; }
    int getPaymentId() const { return paymentId; }
    long long getRequestedAt() const { return requestedAt; }
    string getStatus() const { return status; }
    int getStartDate() const { return startDate; }
    int getExpiryDate() const { return expiryDate; }
    string getQrCode() const { return qrCode; }
    string getRejectReason() const { return rejectReason; }
    bool isSuspendedForSevere() const { return suspendedForSevere; }
    string getRequestNumber() const;

    void approve();
    void reject(string reason);
    void suspend(bool severe);
    void reactivate();
    void liftSevereSuspension();   // the administrator accepted the appeal of the severe violation
    void checkExpiry();
    bool isValidToday() const;
    bool isOpen() const;     // BR3: pending, active or suspended

    // used when loading from the file
    void setSavedData(long long requested, string st, int start, int expiry, string qr, string reason, bool severe);
};

// ===================== Visitor pass (FR7) =====================
class VisitorPass {
private:
    int id;
    int hostId;
    string visitorName;
    string plate;
    string contact;
    int startDate;
    int endDate;
    int zoneId;
    long long requestedAt;
    string status;           // Pending Approval, Approved, Rejected
    string qrCode;

public:
    VisitorPass(int id, int hostId, string visitorName, string plate, string contact,
                int startDate, int endDate, int zoneId);

    int getId() const { return id; }
    int getHostId() const { return hostId; }
    string getVisitorName() const { return visitorName; }
    string getPlate() const { return plate; }
    string getContact() const { return contact; }
    int getStartDate() const { return startDate; }
    int getEndDate() const { return endDate; }
    int getZoneId() const { return zoneId; }
    long long getRequestedAt() const { return requestedAt; }
    string getStatus() const { return status; }
    string getQrCode() const { return qrCode; }

    void approve();
    void reject() { status = "Rejected"; }
    bool isValidToday() const;
    void setSavedData(long long requested, string st, string qr);
};

// ===================== Gate access log (FR5) =====================
class AccessLog {
private:
    int id;
    string plate;
    string gate;
    bool goingIn;            // true = In, false = Out
    bool allowed;
    string reason;
    int officerId;
    int zoneId;              // 0 = unknown
    long long time;
    bool overridden;
    string overrideReason;

public:
    AccessLog(int id, string plate, string gate, bool goingIn, bool allowed, string reason, int officerId, int zoneId);

    int getId() const { return id; }
    string getPlate() const { return plate; }
    string getGate() const { return gate; }
    bool isGoingIn() const { return goingIn; }
    bool isAllowed() const { return allowed; }
    string getReason() const { return reason; }
    int getOfficerId() const { return officerId; }
    int getZoneId() const { return zoneId; }
    long long getTime() const { return time; }
    bool isOverridden() const { return overridden; }
    string getOverrideReason() const { return overrideReason; }

    void applyOverride(string why);
    void clearZone() { zoneId = 0; }      // used when an exception did not take a space
    void setSavedData(long long t, bool over, string why);
};

// ===================== Violation (FR8) =====================
class Violation {
private:
    int id;
    string plate;
    int type;                // 0..4, see typeName()
    string location;
    int officerId;
    int vehicleId;           // 0 = unregistered vehicle
    int ownerId;
    string notes;
    long long time;

public:
    Violation(int id, string plate, int type, string location, int officerId, int vehicleId, int ownerId, string notes);

    int getId() const { return id; }
    string getPlate() const { return plate; }
    int getType() const { return type; }
    string getLocation() const { return location; }
    int getOfficerId() const { return officerId; }
    int getVehicleId() const { return vehicleId; }
    int getOwnerId() const { return ownerId; }
    string getNotes() const { return notes; }
    long long getTime() const { return time; }
    bool isUnregistered() const { return vehicleId == 0; }
    void setTime(long long t) { time = t; }

    static const int TYPES = 5;
    static string typeName(int type);
};

// ===================== Fine (FR8, FR9) =====================
class Fine {
private:
    int id;
    int violationId;
    int ownerId;
    double amount;
    long long issuedAt;
    string status;           // Unpaid, Under Appeal, Paid, Cancelled
    int paymentId;

public:
    Fine(int id, int violationId, int ownerId, double amount);

    int getId() const { return id; }
    int getViolationId() const { return violationId; }
    int getOwnerId() const { return ownerId; }
    double getAmount() const { return amount; }
    long long getIssuedAt() const { return issuedAt; }
    string getStatus() const { return status; }
    int getPaymentId() const { return paymentId; }

    bool isOutstanding() const { return status == "Unpaid" || status == "Under Appeal"; }   // BR11
    bool canAppeal() const;                                                                 // BR10
    void pay(int payment) { status = "Paid"; paymentId = payment; }
    void startAppeal() { status = "Under Appeal"; }
    void cancel() { status = "Cancelled"; }
    void backToUnpaid() { status = "Unpaid"; }
    void setSavedData(long long issued, string st, int payment);
};

// ===================== Appeal (FR9) =====================
class Appeal {
private:
    int id;
    int fineId;
    int ownerId;
    string reason;
    long long submittedAt;
    string status;           // Pending, Accepted, Rejected
    string reviewerNote;

public:
    Appeal(int id, int fineId, int ownerId, string reason);

    int getId() const { return id; }
    int getFineId() const { return fineId; }
    int getOwnerId() const { return ownerId; }
    string getReason() const { return reason; }
    long long getSubmittedAt() const { return submittedAt; }
    string getStatus() const { return status; }
    string getReviewerNote() const { return reviewerNote; }

    void decide(bool accepted, string note);
    void setSavedData(long long submitted, string st, string note);
};

// ===================== Simple records (structures) =====================
struct AuditEntry {          // FR10: who changed what
    int id;
    long long time;
    int userId;
    string action;
    string details;
};

struct Notification {
    int id;
    string to;               // user id, or the visitor's phone/email
    string message;
    long long time;
};

struct ZoneFee {             // FR3: the fee depends on the zone and the permit type
    int zoneId;
    double semesterFee;
    double annualFee;
};

struct FineRule {            // BR9 and BR12
    double amount;
    bool severe;
};

#endif
