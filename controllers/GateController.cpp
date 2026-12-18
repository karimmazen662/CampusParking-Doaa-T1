#include "Controllers.h"

// ===================== FR5: gate =====================
// Is there a valid permit or visitor pass for this plate?
bool GateController::hasValidPermit(string plate, string& reason, int& zoneId) {
    zoneId = 0;
    Vehicle* vehicle = db->findVehicleByPlate(plate);

    if (vehicle != NULL) {
        bool suspended = false, expired = false, pending = false;
        for (int i = 0; i < (int)db->permits.size(); i++) {
            Permit& p = db->permits[i];
            if (p.getVehicleId() != vehicle->getId()) continue;
            p.checkExpiry();
            if (p.isValidToday()) {
                reason = "Valid permit";
                zoneId = p.getZoneId();
                return true;
            }
            if (p.getStatus() == "Suspended") suspended = true;
            if (p.getStatus() == "Expired") expired = true;
            if (p.getStatus() == "Pending Approval") pending = true;
        }
        if (suspended) reason = "Permit suspended";
        else if (expired) reason = "Permit expired";
        else if (pending) reason = "Permit is still pending approval";
        else reason = "No permit";
        return false;
    }

    for (int i = 0; i < (int)db->visitorPasses.size(); i++) {
        VisitorPass& v = db->visitorPasses[i];
        if (v.getPlate() == plate && v.isValidToday()) {
            reason = "Valid visitor pass";
            zoneId = v.getZoneId();
            return true;
        }
    }
    reason = "Unregistered vehicle";
    return false;
}

bool GateController::checkAccess(User* officer, string plate, string gate, bool goingIn) {
    if (officer->getRole() != "Security Officer")
        return failure("Access denied");
    plate = cleanPlate(plate);
    if (plate == "")
        return failure("Plate number is required");
    gate = clean(gate);
    if (gate == "") gate = "G1";

    int logId = db->accessLogs.size() + 1;

    // FR5: exit is always allowed
    if (!goingIn) {
        int zoneId = 0;
        for (int i = (int)db->accessLogs.size() - 1; i >= 0; i--) {     // the zone the car went into
            AccessLog& l = db->accessLogs[i];
            if (l.getPlate() == plate && l.isGoingIn() && l.isAllowed()) {
                zoneId = l.getZoneId();
                break;
            }
        }
        Zone* zone = db->findZone(zoneId);
        if (zone != NULL) zone->carExited();
        db->accessLogs.push_back(AccessLog(logId, plate, gate, false, true, "Exit allowed", officer->getId(), zoneId));
        db->save();
        return success("ALLOW - Exit allowed", logId);
    }

    string reason;
    int zoneId;
    bool allowed = hasValidPermit(plate, reason, zoneId);
    Zone* zone = db->findZone(zoneId);
    if (allowed && zone != NULL && zone->isFull()) {               // BR6
        allowed = false;
        reason = zone->getName() + " is full";
    }
    if (allowed && zone != NULL)
        zone->carEntered();                                         // FR6

    db->accessLogs.push_back(AccessLog(logId, plate, gate, true, allowed, reason, officer->getId(), zoneId));
    db->save();
    if (allowed)
        return success("ALLOW - " + reason, logId);
    return success("DENY - " + reason, logId);
}

// The officer allows an exception: a reason is required and it is saved with his id.
bool GateController::overrideDecision(User* officer, int logId, string reason) {
    if (officer->getRole() != "Security Officer")
        return failure("Access denied");
    AccessLog* log = db->findAccessLog(logId);
    if (log == NULL || !log->isGoingIn() || log->isAllowed())
        return failure("Only a denied entry can be overridden");
    reason = clean(reason);
    if (reason == "")
        return failure("You must write a reason");

    log->applyOverride(reason);
    Zone* zone = db->findZone(log->getZoneId());
    if (zone != NULL && !zone->isFull())
        zone->carEntered();
    db->addAudit(officer->getId(), "Gate Override", log->getPlate() + ": " + reason);
    db->save();
    return success("Exception allowed for " + log->getPlate() + " (saved with your id)", logId);
}

// ===================== FR6: correct free spaces =====================
bool GateController::correctFreeSpaces(User* officer, int zoneId, int freeSpaces) {
    if (officer->getRole() != "Security Officer")
        return failure("Access denied");
    Zone* zone = db->findZone(zoneId);
    if (zone == NULL)
        return failure("Zone not found");

    int oldValue = zone->getFreeSpaces();
    if (!zone->setFreeSpaces(freeSpaces))
        return failure("Free spaces must be between 0 and " + to_string(zone->getCapacity()));
    db->addAudit(officer->getId(), "Manual Space Edit",
                 zone->getName() + ": " + to_string(oldValue) + " -> " + to_string(freeSpaces));
    db->save();
    return success(zone->getName() + " free spaces changed from " + to_string(oldValue) + " to " +
                   to_string(freeSpaces), zoneId);
}
