#include "Controllers.h"
#include "../models/Clock.h"

// ===================== FR10: settings (Parking Administrator) =====================
bool AdminController::addZone(User* admin, string name, int capacity, string allowedType) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    name = clean(name);
    if (name == "" || capacity <= 0)
        return failure("Zone name and a capacity above 0 are required");
    if (allowedType != "Student" && allowedType != "FacultyStaff" && allowedType != "Visitor")
        return failure("Type must be Student, FacultyStaff or Visitor");
    if (db->findZoneByName(name) != NULL)
        return failure("There is already a zone with this name");

    int id = db->zones.size() + 1;
    db->zones.push_back(Zone(id, name, capacity, allowedType));
    db->addAudit(admin->getId(), "Settings Change", "New zone " + name);
    db->save();
    return success(name + " added", id);
}

bool AdminController::changeCapacity(User* admin, int zoneId, int capacity) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    Zone* zone = db->findZone(zoneId);
    if (zone == NULL)
        return failure("Zone not found");
    int oldCapacity = zone->getCapacity();
    if (!zone->setCapacity(capacity))                      // FR10 rule 1
        return failure("Capacity can't be less than the " + to_string(zone->getOccupied()) + " cars inside");

    db->addAudit(admin->getId(), "Settings Change",
                 zone->getName() + " capacity " + to_string(oldCapacity) + " -> " + to_string(capacity));
    db->save();
    return success(zone->getName() + " capacity is now " + to_string(capacity), zoneId);
}

// Old permits keep the fee they were issued with; only new requests use the new fee.
bool AdminController::setPermitFee(User* admin, int zoneId, double semesterFee, double annualFee) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    if (db->findZone(zoneId) == NULL || semesterFee <= 0 || annualFee <= 0)
        return failure("Choose a zone and fees above 0");

    ZoneFee* fee = db->findFee(zoneId);
    if (fee != NULL) {
        fee->semesterFee = semesterFee;
        fee->annualFee = annualFee;
    } else {
        ZoneFee newFee = {zoneId, semesterFee, annualFee};
        db->fees.push_back(newFee);
    }
    db->addAudit(admin->getId(), "Settings Change", "Fees of zone " + to_string(zoneId) + ": " +
                 money(semesterFee) + " / " + money(annualFee));
    db->save();
    return success("Fees updated");
}

bool AdminController::setFine(User* admin, int type, double amount, bool severe) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    if (type < 0 || type >= Violation::TYPES)
        return failure("Wrong violation type");
    if (amount <= 0)
        return failure("Amount must be above 0");

    db->fineRules[type].amount = amount;
    db->fineRules[type].severe = severe;
    db->addAudit(admin->getId(), "Settings Change", Violation::typeName(type) + " fine = " + money(amount));
    db->save();
    return success(Violation::typeName(type) + " fine is now " + money(amount));
}

// ===================== FR10: reports (view only) =====================
bool AdminController::makeReport(User* user, int fromDay, int toDay) {
    string role = user->getRole();
    if (role != "Parking Administrator" && role != "System Administrator" && role != "University Management")
        return failure("Access denied");
    if (fromDay > toDay)
        return failure("The start date must be before the end date");

    report.fromDay = fromDay;
    report.toDay = toDay;
    report.carsAllowed = report.carsDenied = report.overrides = report.violations = 0;
    report.permitFees = report.refunds = report.finesPaid = report.finesUnpaid = 0;

    for (int i = 0; i < (int)db->accessLogs.size(); i++) {
        AccessLog& l = db->accessLogs[i];
        int day = Clock::dayOf(l.getTime());
        if (!l.isGoingIn() || day < fromDay || day > toDay) continue;
        if (l.isAllowed()) report.carsAllowed++;
        else report.carsDenied++;
        if (l.isOverridden()) report.overrides++;
    }
    for (int i = 0; i < (int)db->payments.size(); i++) {
        Payment& p = db->payments[i];
        int day = Clock::dayOf(p.getPaidAt());
        if (day < fromDay || day > toDay) continue;
        if (p.isRefundPending()) report.refunds += p.getAmount();
        else if (p.getPurpose() == "Permit Fee") report.permitFees += p.getAmount();
        else report.finesPaid += p.getAmount();
    }
    for (int i = 0; i < (int)db->fines.size(); i++) {
        Fine& f = db->fines[i];
        int day = Clock::dayOf(f.getIssuedAt());
        if (day >= fromDay && day <= toDay && f.getStatus() == "Unpaid")
            report.finesUnpaid += f.getAmount();
    }
    for (int i = 0; i < (int)db->violations.size(); i++) {
        int day = Clock::dayOf(db->violations[i].getTime());
        if (day >= fromDay && day <= toDay)
            report.violations++;
    }
    return success("Report ready");
}

bool AdminController::canSeeAuditLog(User* user) {
    return user->getRole() == "Parking Administrator" || user->getRole() == "System Administrator";
}
