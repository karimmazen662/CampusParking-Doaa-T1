#include "Controllers.h"

// ===================== FR8: record a violation =====================
bool FineController::recordViolation(User* officer, string plate, int type, string location, string notes) {
    if (officer->getRole() != "Security Officer")
        return failure("Access denied");
    plate = cleanPlate(plate);
    location = clean(location);
    if (plate == "" || location == "")
        return failure("Plate number and location are required");
    if (type < 0 || type >= Violation::TYPES)
        return failure("Wrong violation type");

    Vehicle* vehicle = db->findVehicleByPlate(plate);
    int violationId = db->violations.size() + 1;

    // FR8: a car that isn't registered is still saved, as "Unregistered Vehicle".
    if (vehicle == NULL) {
        db->violations.push_back(Violation(violationId, plate, type, location, officer->getId(), 0, 0, clean(notes)));
        db->save();
        return success("Violation #" + to_string(violationId) + " saved as Unregistered Vehicle", violationId);
    }

    int ownerId = vehicle->getOwnerId();
    db->violations.push_back(Violation(violationId, plate, type, location, officer->getId(), vehicle->getId(),
                                       ownerId, clean(notes)));

    // Every violation creates a fine with the fixed amount (BR9).
    double amount = db->fineRules[type].amount;
    int fineId = db->fines.size() + 1;
    db->fines.push_back(Fine(fineId, violationId, ownerId, amount));
    db->notify(to_string(ownerId), "New fine #" + to_string(fineId) + ": " + Violation::typeName(type) +
               " (" + money(amount) + ")");

    // BR12: a severe violation suspends the permits at once.
    if (db->fineRules[type].severe) {
        for (int i = 0; i < (int)db->permits.size(); i++)
            if (db->permits[i].getOwnerId() == ownerId)
                db->permits[i].suspend(true);
        db->notify(to_string(ownerId), "Your permit was suspended because of a severe violation");
    }
    updateSuspensions(ownerId);       // BR11
    db->save();
    return success("Violation #" + to_string(violationId) + " recorded. Fine #" + to_string(fineId) + ": " +
                   money(amount) + " (Unpaid)", violationId);
}

// ===================== BR11: 3 outstanding fines =====================
int FineController::countOutstandingFines(int ownerId) {
    int count = 0;
    for (int i = 0; i < (int)db->fines.size(); i++)
        if (db->fines[i].getOwnerId() == ownerId && db->fines[i].isOutstanding())
            count++;
    return count;
}

// Suspend all permits at 3 outstanding fines, and give them back when the user goes below 3.
void FineController::updateSuspensions(int ownerId) {
    int count = countOutstandingFines(ownerId);
    for (int i = 0; i < (int)db->permits.size(); i++) {
        Permit& p = db->permits[i];
        if (p.getOwnerId() != ownerId) continue;
        if (count >= 3 && p.getStatus() == "Active") {
            p.suspend(false);
            db->notify(to_string(ownerId), "Permit " + p.getRequestNumber() + " suspended: you have " +
                       to_string(count) + " unpaid fines");
        } else if (count < 3 && p.getStatus() == "Suspended" && !p.isSuspendedForSevere()) {
            p.reactivate();
            db->notify(to_string(ownerId), "Permit " + p.getRequestNumber() + " is active again");
        }
    }
}

// ===================== FR9: pay =====================
bool FineController::markPaid(Fine* fine, string receipt, int recordedBy) {
    int paymentId = db->payments.size() + 1;
    db->payments.push_back(Payment(paymentId, fine->getAmount(), "Fine", receipt, recordedBy));
    fine->pay(paymentId);
    updateSuspensions(fine->getOwnerId());
    db->save();
    return success("Fine #" + to_string(fine->getId()) + " paid (receipt " + receipt + ")", fine->getId());
}

bool FineController::payFine(User* user, int fineId) {
    Fine* fine = db->findFine(fineId);
    if (fine == NULL || fine->getOwnerId() != user->getId())
        return failure("Fine not found");
    if (fine->getStatus() == "Under Appeal")
        return failure("This fine is under appeal and can't be paid until it is decided");
    if (fine->getStatus() != "Unpaid")
        return failure("This fine is already " + fine->getStatus());

    string receipt = payment->pay(fine->getAmount());
    if (receipt == "")
        return failure("Payment failed");
    return markPaid(fine, receipt, 0);
}

// Finance Staff records a fine that was paid in cash.
bool FineController::recordCashPayment(User* finance, int fineId, string receipt) {
    if (finance->getRole() != "Finance Staff")
        return failure("Access denied");
    Fine* fine = db->findFine(fineId);
    if (fine == NULL)
        return failure("Fine not found");
    receipt = clean(receipt);
    if (receipt == "")
        return failure("Receipt number is required");
    if (fine->getStatus() == "Under Appeal")
        return failure("This fine is under appeal and can't be paid until it is decided");
    if (fine->getStatus() != "Unpaid")
        return failure("This fine is already " + fine->getStatus());

    db->addAudit(finance->getId(), "Cash Payment", "Fine #" + to_string(fineId) + " receipt " + receipt);
    return markPaid(fine, receipt, finance->getId());
}

// If the cancelled fine was for a severe violation and the user has no other severe fine, the permits are freed.
void FineController::liftSevereSuspension(Fine* cancelled) {
    Violation* v = db->findViolation(cancelled->getViolationId());
    if (v == NULL || !db->fineRules[v->getType()].severe)
        return;
    int ownerId = cancelled->getOwnerId();
    for (int i = 0; i < (int)db->fines.size(); i++) {
        Fine& f = db->fines[i];
        if (f.getOwnerId() != ownerId || f.getStatus() == "Cancelled") continue;
        Violation* other = db->findViolation(f.getViolationId());
        if (other != NULL && db->fineRules[other->getType()].severe)
            return;                        // another severe violation still counts
    }
    for (int i = 0; i < (int)db->permits.size(); i++)
        if (db->permits[i].getOwnerId() == ownerId && db->permits[i].isSuspendedForSevere())
            db->permits[i].liftSevereSuspension();
    db->notify(to_string(ownerId), "The severe-violation suspension of your permit was lifted");
}

// ===================== FR9: appeals =====================
bool FineController::submitAppeal(User* user, int fineId, string reason) {
    Fine* fine = db->findFine(fineId);
    if (fine == NULL || fine->getOwnerId() != user->getId())
        return failure("Fine not found");
    reason = clean(reason);
    if (reason == "")
        return failure("Please write the reason of the appeal");
    for (int i = 0; i < (int)db->appeals.size(); i++)
        if (db->appeals[i].getFineId() == fineId)
            return failure("You already appealed this fine");
    if (fine->getStatus() != "Unpaid")
        return failure("Only unpaid fines can be appealed");
    if (!fine->canAppeal())                                // BR10
        return failure("The 7 days for the appeal have ended");

    int appealId = db->appeals.size() + 1;
    db->appeals.push_back(Appeal(appealId, fineId, user->getId(), reason));
    fine->startAppeal();
    db->save();
    return success("Appeal #" + to_string(appealId) + " sent. The fine is now Under Appeal", appealId);
}

bool FineController::decideAppeal(User* admin, int appealId, bool accept, string note) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    Appeal* appeal = db->findAppeal(appealId);
    if (appeal == NULL || appeal->getStatus() != "Pending")
        return failure("No pending appeal with this number");
    note = clean(note);
    if (note == "")
        return failure("Please write a note for your decision");

    Fine* fine = db->findFine(appeal->getFineId());
    appeal->decide(accept, note);
    if (accept) {
        fine->cancel();
        liftSevereSuspension(fine);        // BR12: a cancelled severe violation no longer suspends the permit
    } else {
        fine->backToUnpaid();
    }
    updateSuspensions(fine->getOwnerId());
    db->notify(to_string(fine->getOwnerId()), "Your appeal #" + to_string(appealId) + " was " +
               appeal->getStatus() + ": " + note);
    db->addAudit(admin->getId(), "Appeal Decision", "#" + to_string(appealId) + " " + appeal->getStatus());
    db->save();
    return success("Appeal #" + to_string(appealId) + " " + appeal->getStatus() + ". Fine is now " +
                   fine->getStatus(), appealId);
}
