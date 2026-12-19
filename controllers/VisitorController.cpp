#include "Controllers.h"
#include "../models/Clock.h"

// ===================== FR7: visitor passes =====================
static string passZoneName(Database* db, int zoneId) {
    Zone* zone = db->findZone(zoneId);
    if (zone == NULL) return "visitor zone";
    return zone->getName();
}

bool VisitorController::requestPass(User* host, string visitorName, string plate, string contact,
                                    int startDay, int endDay) {
    if (host->getRole() != "Faculty/Staff")              // students can't host visitors
        return failure("Access denied");
    visitorName = clean(visitorName);
    plate = cleanPlate(plate);
    contact = clean(contact);
    if (visitorName == "" || plate == "" || contact == "" || startDay < 0 || endDay < 0)
        return failure("All fields are required (name, plate, phone/email, dates)");
    if (startDay < Clock::today() || endDay < startDay)
        return failure("Wrong dates: the visit must start today or later");
    if (endDay - startDay + 1 > 3)                        // BR7
        return failure("Visit is longer than 3 days");

    int requestsToday = 0;                                // BR8
    for (int i = 0; i < (int)db->visitorPasses.size(); i++) {
        VisitorPass& v = db->visitorPasses[i];
        if (v.getHostId() == host->getId() && Clock::dayOf(v.getRequestedAt()) == Clock::today())
            requestsToday++;
    }
    if (requestsToday >= 3)
        return failure("Daily limit reached (3 visitor passes per day)");

    Zone* zone = NULL;                                    // the first zone made for visitors
    for (int i = 0; i < (int)db->zones.size(); i++)
        if (db->zones[i].getAllowedType() == "Visitor") {
            zone = &db->zones[i];
            break;
        }
    if (zone == NULL)
        return failure("There is no visitor zone");

    int id = db->visitorPasses.size() + 1;
    db->visitorPasses.push_back(VisitorPass(id, host->getId(), visitorName, plate, contact, startDay, endDay, zone->getId()));
    db->save();
    return success("Visitor pass request #" + to_string(id) + " sent. Status: Pending Approval", id);
}

bool VisitorController::decidePass(User* admin, int passId, bool approve) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    VisitorPass* pass = db->findVisitorPass(passId);
    if (pass == NULL || pass->getStatus() != "Pending Approval")
        return failure("No pending visitor pass with this number");

    if (approve) {
        pass->approve();
        db->notify(pass->getContact(), "Your visitor pass: " + Clock::dateText(pass->getStartDate()) + " to " +
                   Clock::dateText(pass->getEndDate()) + ", " + passZoneName(db, pass->getZoneId()) +
                   ". QR: " + pass->getQrCode());
    } else {
        pass->reject();
    }
    db->notify(to_string(pass->getHostId()), "Visitor pass #" + to_string(passId) + " was " + pass->getStatus());
    db->addAudit(admin->getId(), "Visitor Pass", "#" + to_string(passId) + " " + pass->getStatus());
    db->save();
    return success("Visitor pass #" + to_string(passId) + " " + pass->getStatus(), passId);
}
