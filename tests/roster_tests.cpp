#include "roster.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace rosterflow;

// Always-on test assertion: unlike CHECK(), it still evaluates conditions in
// Release builds where NDEBUG is defined.
#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::cerr << "CHECK failed: " #condition " at " << __FILE__ << ":"  \
                      << __LINE__ << "\n";                                      \
            std::exit(1);                                                       \
        }                                                                       \
    } while (false)


namespace {

Player player(int number, const std::string& name, int priority = 5) {
    return {number, name, 22, "Testland", "Midfielder", priority};
}

// ---------------------------------------------------------------------------
// Existing behaviour must not regress.
// ---------------------------------------------------------------------------

void testDoublyLinkedRoster() {
    DoublyLinkedRoster roster;
    CHECK(roster.empty());
    CHECK(roster.add(player(1, "One")));
    CHECK(roster.add(player(2, "Two")));
    CHECK(!roster.add(player(1, "Duplicate")));
    CHECK(roster.insertAt(player(3, "Inserted"), 1));
    CHECK(roster.size() == 3);
    const auto values = roster.toVector();
    CHECK(values[0].number == 1 && values[1].number == 3 && values[2].number == 2);
    CHECK(roster.findByNumber(3) != nullptr);
    CHECK(roster.findByNumber(99) == nullptr);
    CHECK(roster.removeByNumber(3));
    CHECK(!roster.removeByNumber(99));
    CHECK(roster.size() == 2);
    roster.clear();
    CHECK(roster.empty());
}

void testPriorityQueue() {
    PriorityQueue queue;
    CHECK(queue.enqueue(player(1, "Low", 5)));
    CHECK(queue.enqueue(player(2, "High", 1)));
    CHECK(queue.enqueue(player(3, "Medium", 3)));
    CHECK(!queue.enqueue(player(2, "Duplicate", 2)));
    CHECK(queue.peek() && queue.peek()->number == 2);
    // Out-of-range priorities must be rejected by the queue itself, so the
    // invariant "every stored priority is valid" can never be broken.
    CHECK(!queue.updatePriority(1, 0));
    CHECK(!queue.updatePriority(1, 11));
    CHECK(queue.peek() && queue.peek()->number == 2);
    CHECK(queue.updatePriority(1, 1)); // valid in-range update; ties keep insertion order
    CHECK(queue.peek() && queue.peek()->number == 2);
    CHECK(!queue.updatePriority(3, 0)); // still rejected by the queue's own rule
    CHECK(!queue.updatePriority(99, 1));
    Player result;
    CHECK(queue.dequeue(result) && result.number == 2); // priority 1 (inserted first among ties)
    CHECK(queue.dequeue(result) && result.number == 1); // promoted to priority 1, tie -> later
    CHECK(queue.dequeue(result) && result.number == 3);
    CHECK(!queue.dequeue(result));
    CHECK(queue.empty());
}

void testPriorityQueueRemove() {
    PriorityQueue queue;
    queue.enqueue(player(1, "A", 2));
    queue.enqueue(player(2, "B", 1));
    queue.enqueue(player(3, "C", 3));
    CHECK(queue.removeByNumber(2));
    CHECK(!queue.removeByNumber(99));
    CHECK(queue.size() == 2);
    CHECK(queue.peek()->number == 1); // order preserved without full drain
}

void testActionStack() {
    ActionStack stack;
    CHECK(stack.empty());
    stack.push(player(1, "First"));
    stack.push(player(2, "Second"));
    CHECK(stack.peek() && stack.peek()->number == 2);
    Player result;
    CHECK(stack.pop(result) && result.number == 2);
    CHECK(stack.pop(result) && result.number == 1);
    CHECK(!stack.pop(result));
    CHECK(stack.empty());
}

void testServiceValidationAndOperations() {
    RosterService service;
    std::string error;
    CHECK(service.addPlayer(player(10, "Valid", 2), error));
    CHECK(!service.addPlayer(player(10, "Duplicate", 3), error));
    CHECK(!service.addPlayer({0, "Invalid Number", 20, "Testland", "Forward", 2}, error));
    CHECK(!service.addPlayer({11, "Invalid Age", 12, "Testland", "Forward", 2}, error));
    CHECK(!service.addPlayer({12, "Invalid Priority", 20, "Testland", "Forward", 0}, error));
    CHECK(service.findPlayer(10) != nullptr);
    CHECK(service.findPlayer(99) == nullptr);
    CHECK(service.updatePriority(10, 1, error));
    CHECK(service.nextPriorityPlayer() && service.nextPriorityPlayer()->priority == 1);
    CHECK(!service.updatePriority(10, 11, error));
    CHECK(!service.updatePriority(99, 2, error));
    CHECK(service.addPlayer(player(11, "Second", 3), error));
    CHECK(service.lastAddedPlayer() && service.lastAddedPlayer()->number == 11);
    CHECK(service.undoLastAddition(error));
    CHECK(service.findPlayer(11) == nullptr);
    CHECK(service.undoLastAddition(error));
    CHECK(service.findPlayer(10) == nullptr);
    CHECK(!service.undoLastAddition(error));
    CHECK(!service.removePlayer(10, error));
    CHECK(service.size() == 0);
}

// Regression: a rejected add must never desynchronise the roster and queue.
void testRejectedAddKeepsStructuresInSync() {
    RosterService service;
    std::string error;
    CHECK(service.addPlayer(player(5, "Keeper", 1), error));
    CHECK(!service.addPlayer(player(5, "Ghost", 2), error));
    CHECK(service.size() == 1);
    CHECK(service.priorityQueue().size() == 1);
    CHECK(service.integrityIssues().empty());
}

// ---------------------------------------------------------------------------
// New features.
// ---------------------------------------------------------------------------

void testCsvQuotingRoundTrip() {
    // Names containing commas previously corrupted the CSV file.
    Player tricky{7, "St. Clair, Junior", 24, "France, Metro", "Forward \"the one\"", 2};
    const std::string line = playerToCsv(tricky);
    const auto fields = splitCsvLine(line);
    CHECK(fields.size() == 6);
    CHECK(csvUnescape(fields[1]) == "St. Clair, Junior");
    CHECK(csvUnescape(fields[4]) == "Forward \"the one\"");

    const std::string path = (std::filesystem::temp_directory_path() / "rosterflow_quoting_test.csv").string();
    std::remove(path.c_str());
    RosterService source;
    std::string error;
    CHECK(source.addPlayer(tricky, error));
    CHECK(source.saveCsv(path, error));
    RosterService restored;
    CHECK(restored.loadCsv(path, error));
    CHECK(restored.size() == 1);
    const auto* loaded = restored.findPlayer(7);
    CHECK(loaded && loaded->name == "St. Clair, Junior");
    CHECK(loaded && loaded->position == "Forward \"the one\"");
    std::remove(path.c_str());
}

void testPersistence() {
    const std::string path = (std::filesystem::temp_directory_path() / "rosterflow_unit_test.csv").string();
    std::remove(path.c_str());
    RosterService source;
    std::string error;
    CHECK(source.addPlayer(player(7, "Persisted One", 1), error));
    CHECK(source.addPlayer(player(8, "Persisted Two", 2), error));
    CHECK(source.saveCsv(path, error));

    RosterService restored;
    CHECK(restored.loadCsv(path, error));
    CHECK(restored.size() == 2);
    CHECK(restored.findPlayer(7) && restored.findPlayer(7)->name == "Persisted One");
    CHECK(restored.nextPriorityPlayer() && restored.nextPriorityPlayer()->number == 7);

    std::ofstream invalid(path);
    invalid << "number,name,age,nationality,position,priority\n";
    invalid << "not-a-number,Broken,20,Testland,Forward,1\n";
    invalid.close();
    CHECK(!restored.loadCsv(path, error));
    // Regression: a corrupt file must not wipe the live roster.
    CHECK(restored.size() == 2);
    CHECK(restored.findPlayer(7) != nullptr);

    std::remove(path.c_str());
    CHECK(!restored.loadCsv(path, error));
}

void testSearchAndFilter() {
    RosterService service;
    std::string error;
    service.addPlayer({9, "Robert Lewandowski", 35, "Poland", "Forward", 4}, error);
    service.addPlayer({8, "Pedri", 21, "Spain", "Midfielder", 3}, error);
    service.addPlayer({11, "Raphinha", 27, "Brazil", "Forward", 5}, error);

    CHECK(service.search("forward").size() == 2);       // position, case-insensitive
    CHECK(service.search("PEDRI").size() == 1);          // name
    CHECK(service.search("spain").size() == 1);          // nationality
    CHECK(service.search("defender").empty());           // no match -> empty state
    CHECK(service.search("").empty());                   // blank query is safe
    CHECK(service.filterByPosition("Forward").size() == 2);
    CHECK(service.filterByPosition("Midfielder").size() == 1);
}

void testUpdatePlayer() {
    RosterService service;
    std::string error;
    CHECK(service.addPlayer(player(10, "Old Name", 2), error));
    Player edited = *service.findPlayer(10);
    edited.name = "New Name";
    edited.age = 30;
    edited.priority = 1;
    CHECK(service.updatePlayer(edited, error));
    const auto* stored = service.findPlayer(10);
    CHECK(stored && stored->name == "New Name" && stored->age == 30 && stored->priority == 1);
    CHECK(service.priorityQueue().front().number == 10);
    CHECK(service.size() == 1);
    CHECK(service.integrityIssues().empty());

    CHECK(!service.updatePlayer({99, "Ghost", 20, "Nowhere", "Forward", 1}, error));
    CHECK(!service.updatePlayer({10, "", 20, "Nowhere", "Forward", 1}, error)); // invalid name
    CHECK(service.findPlayer(10) && service.findPlayer(10)->name == "New Name"); // still intact
}

void testStatsAndReports() {
    std::vector<Player> players = {
        {1, "GK", 32, "Germany", "Goalkeeper", 2},
        {4, "DEF", 25, "Uruguay", "Defender", 1},
        {9, "FWD", 35, "Poland", "Forward", 4},
        {11, "FWD2", 27, "Brazil", "Forward", 5},
    };
    const auto stats = computeStats(players);
    CHECK(stats.totalPlayers == 4);
    CHECK(stats.byPosition.size() == 3);
    CHECK(stats.byPosition.front().position == "Forward" && stats.byPosition.front().count == 2);
    CHECK(stats.nationalities.size() == 4);
    CHECK(stats.youngestNumber == 4 && stats.oldestNumber == 9);

    const auto report = buildTextReport(players, "TEST-STAMP");
    CHECK(report.find("ROSTERFLOW SQUAD REPORT") != std::string::npos);
    CHECK(report.find("TEST-STAMP") != std::string::npos);
    CHECK(report.find("Forward: 2") != std::string::npos);

    const auto csv = buildCsvReport(players);
    CHECK(csv.find("number,name,age,nationality,position,priority") != std::string::npos);
    CHECK(csv.find("#1,") == std::string::npos); // plain numbers only, no decoration

    const auto emptyReport = buildTextReport({}, "TEST-STAMP");
    CHECK(emptyReport.find("roster is empty") != std::string::npos); // empty state handled
}

void testIntegrityCheck() {
    RosterService service;
    std::string error;
    service.addPlayer(player(1, "A"), error);
    service.addPlayer(player(2, "B"), error);
    CHECK(service.integrityIssues().empty());
}

void testValidationHelpers() {
    CHECK(isValidNumber(1));
    CHECK(!isValidNumber(0));
    CHECK(!isValidNumber(-3));
    CHECK(isValidName("Ok"));
    CHECK(!isValidName("   "));
    CHECK(isValidAge(rules::kMinAge));
    CHECK(isValidAge(rules::kMaxAge));
    CHECK(!isValidAge(rules::kMaxAge + 1));
    CHECK(isValidPriority(rules::kMinPriority));
    CHECK(!isValidPriority(rules::kMaxPriority + 1));
    CHECK(validatePlayer(player(1, "Fine")).empty());
    CHECK(!validatePlayer({-1, "Bad", 20, "X", "Y", 1}).empty());
}

} // namespace

int main() {
    testDoublyLinkedRoster();
    testPriorityQueue();
    testPriorityQueueRemove();
    testActionStack();
    testServiceValidationAndOperations();
    testRejectedAddKeepsStructuresInSync();
    testCsvQuotingRoundTrip();
    testPersistence();
    testSearchAndFilter();
    testUpdatePlayer();
    testStatsAndReports();
    testIntegrityCheck();
    testValidationHelpers();
    std::cout << "All RosterFlow unit tests passed.\n";
    return 0;
}
