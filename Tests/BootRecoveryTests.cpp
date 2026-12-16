#include "BootRecoveryJournal.h"
#include <cstdlib>
using namespace infinity;
static void check(bool ok) { if (!ok) std::abort(); }
int main() {
    BootRecovery b;
    check(b.begin() == BootRecoveryRequired);
    b.stable = "0.3.96";
    check(b.begin() == BootStable);
    check(!b.stage("../bad"));
    check(!b.stage("0.3.96"));
    check(b.stage("0.3.97"));
    check(!b.stage("0.3.98"));
    check(b.begin() == BootCandidate);
    check(!b.confirm("0.3.98"));
    check(b.begin() == BootStable);
    check(b.stable == "0.3.96" && b.candidate.empty());
    check(b.stage("0.3.97"));
    check(b.begin() == BootCandidate);
    check(b.confirm("0.3.97"));
    check(b.stable == "0.3.97" && b.begin() == BootStable);
    b.candidate = "bad";
    check(b.begin() == BootRecoveryRequired);
    BootRecovery staged;
    staged.stable = "0.3.96";
    check(staged.stage("0.3.97"));
    check(staged.begin() == BootCandidate);
    const std::string record = encodeBootRecord(staged);
    BootRecovery restarted;
    check(decodeBootRecord(record, restarted));
    check(restarted.pending && restarted.attempts == 1);
    check(restarted.begin() == BootStable);
    check(restarted.stable == "0.3.96");
    check(!decodeBootRecord(record + "extra", restarted));
    check(!decodeBootRecord("INFINITY-BOOT-1\n0.3.96\n\n1\n", restarted));
    check(!decodeBootRecord(record.substr(0, record.size()-1), restarted));
    check(restarted.stable == "0.3.96" && !restarted.pending);
    BootJournalEntry a, newer, selected;
    a.generation = 1;
    a.state.stable = "0.3.96";
    newer = a;
    newer.generation = 2;
    check(newer.state.stage("0.3.97"));
    check(newer.state.begin() == BootCandidate);
    const std::string first = encodeBootJournal(a);
    const std::string second = encodeBootJournal(newer);
    check(selectBootJournal(first, second, selected) == 1);
    check(selected.state.pending);
    check(selectBootJournal(first, second.substr(0,second.size()-1), selected) == 0);
    check(selectBootJournal("bad", "bad", selected) == -1);
    newer.generation = 1;
    check(selectBootJournal(first, encodeBootJournal(newer), selected) == -1);
    return 0;
}
