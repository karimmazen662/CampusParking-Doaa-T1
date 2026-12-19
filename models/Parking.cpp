#include "Parking.h"
#include "Clock.h"
#include <cstdlib>

static string makeQrCode(string start) {
    return start + "-" + to_string(100000 + rand() % 900000);
}

// ===================== Zone =====================
void Zone::carEntered() {
    if (!isFull()) occupied++;
    lastUpdate = Clock::now();
}

void Zone::carExited() {
    if (occupied > 0) occupied--;          // free spaces can't go above the capacity
    lastUpdate = Clock::now();
}

bool Zone::setFreeSpaces(int freeSpaces) {
    if (freeSpaces < 0 || freeSpaces > capacity) return false;
    occupied = capacity - freeSpaces;
    lastUpdate = Clock::now();
    return true;
}

bool Zone::setCapacity(int newCapacity) {
    if (newCapacity <= 0 || newCapacity < occupied) return false;     // FR10 rule 1
    capacity = newCapacity;
    return true;
}

ostream& operator<<(ostream& out, const Zone& z) {
    out << "#" << z.id << "  " << z.name << "  capacity " << z.capacity << "  free " << z.getFreeSpaces();
    if (z.isFull()) out << "  FULL";
    else out << "  Available";
    if (z.lastUpdate != 0) out << "  (updated " << Clock::timeText(z.lastUpdate) << ")";
    return out;
}

// ===================== Payment =====================
Payment::Payment(int id, double amount, string purpose, string receipt, int recordedBy)
    : id(id), amount(amount), purpose(purpose), receipt(receipt), recordedBy(recordedBy),
      paidAt(Clock::now()), refundPending(false) {}

// ===================== Permit =====================
Permit::Permit(int id, int ownerId, int vehicleId, string plate, string type, int zoneId, double fee, int paymentId)
    : id(id), ownerId(ownerId), vehicleId(vehicleId), plate(plate), type(type), zoneId(zoneId), fee(fee),
      paymentId(paymentId), requestedAt(Clock::now()), status("Pending Approval"), startDate(0), expiryDate(0),
      suspendedForSevere(false) {}

string Permit::getRequestNumber() const {
    string number = to_string(id);
    while (number.size() < 4) number = "0" + number;
    return "REQ-" + number;
}

void Permit::approve() {
    status = "Active";
    startDate = Clock::today();
    if (type == "Semester")
        expiryDate = startDate + 120;
    else
        expiryDate = startDate + 365;
    qrCode = makeQrCode("PRM");
}

void Permit::reject(string reason) {
    status = "Rejected";
    rejectReason = reason;
}

void Permit::suspend(bool severe) {
    if (status == "Active" || status == "Suspended") {
        status = "Suspended";
        if (severe) suspendedForSevere = true;
    }
}

void Permit::reactivate() {
    if (status == "Suspended" && !suspendedForSevere)
        status = "Active";
}

void Permit::liftSevereSuspension() {
    suspendedForSevere = false;
    if (status == "Suspended") status = "Active";
}

void Permit::checkExpiry() {
    if ((status == "Active" || status == "Suspended") && Clock::today() > expiryDate)
        status = "Expired";
}

bool Permit::isValidToday() const {
    int today = Clock::today();
    return status == "Active" && today >= startDate && today <= expiryDate;
}

bool Permit::isOpen() const {
    return status == "Pending Approval" || status == "Active" || status == "Suspended";
}

void Permit::setSavedData(long long requested, string st, int start, int expiry, string qr, string reason, bool severe) {
    requestedAt = requested;
    status = st;
    startDate = start;
    expiryDate = expiry;
    qrCode = qr;
    rejectReason = reason;
    suspendedForSevere = severe;
}

// ===================== VisitorPass =====================
VisitorPass::VisitorPass(int id, int hostId, string visitorName, string plate, string contact,
                         int startDate, int endDate, int zoneId)
    : id(id), hostId(hostId), visitorName(visitorName), plate(plate), contact(contact), startDate(startDate),
      endDate(endDate), zoneId(zoneId), requestedAt(Clock::now()), status("Pending Approval") {}

void VisitorPass::approve() {
    status = "Approved";
    qrCode = makeQrCode("VIS");
}

bool VisitorPass::isValidToday() const {
    int today = Clock::today();
    return status == "Approved" && today >= startDate && today <= endDate;
}

void VisitorPass::setSavedData(long long requested, string st, string qr) {
    requestedAt = requested;
    status = st;
    qrCode = qr;
}

// ===================== AccessLog =====================
AccessLog::AccessLog(int id, string plate, string gate, bool goingIn, bool allowed, string reason, int officerId, int zoneId)
    : id(id), plate(plate), gate(gate), goingIn(goingIn), allowed(allowed), reason(reason), officerId(officerId),
      zoneId(zoneId), time(Clock::now()), overridden(false) {}

void AccessLog::applyOverride(string why) {
    allowed = true;
    overridden = true;
    overrideReason = why;
}

void AccessLog::setSavedData(long long t, bool over, string why) {
    time = t;
    overridden = over;
    overrideReason = why;
}

// ===================== Violation =====================
Violation::Violation(int id, string plate, int type, string location, int officerId, int vehicleId, int ownerId, string notes)
    : id(id), plate(plate), type(type), location(location), officerId(officerId), vehicleId(vehicleId),
      ownerId(ownerId), notes(notes), time(Clock::now()) {}

string Violation::typeName(int type) {
    switch (type) {
    case 0: return "No Permit";
    case 1: return "Wrong Zone";
    case 2: return "Expired Permit";
    case 3: return "Blocking";
    case 4: return "Disabled Space Misuse";
    }
    return "Unknown";
}

// ===================== Fine =====================
Fine::Fine(int id, int violationId, int ownerId, double amount)
    : id(id), violationId(violationId), ownerId(ownerId), amount(amount), issuedAt(Clock::now()),
      status("Unpaid"), paymentId(0) {}

bool Fine::canAppeal() const {
    return Clock::now() - issuedAt <= 7 * 24 * 3600LL;      // BR10: 7 days
}

void Fine::setSavedData(long long issued, string st, int payment) {
    issuedAt = issued;
    status = st;
    paymentId = payment;
}

// ===================== Appeal =====================
Appeal::Appeal(int id, int fineId, int ownerId, string reason)
    : id(id), fineId(fineId), ownerId(ownerId), reason(reason), submittedAt(Clock::now()), status("Pending") {}

void Appeal::decide(bool accepted, string note) {
    if (accepted) status = "Accepted";
    else status = "Rejected";
    reviewerNote = note;
}

void Appeal::setSavedData(long long submitted, string st, string note) {
    submittedAt = submitted;
    status = st;
    reviewerNote = note;
}
