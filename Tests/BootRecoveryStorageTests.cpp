#include "BootRecoveryStorage.h"
#include <filesystem>
#include <cstdlib>
#include <chrono>
using namespace infinity;
static void check(bool ok) { if (!ok) std::abort(); }
static bool flushOk(std::FILE*) { return true; } // host test only
static bool flushFail(std::FILE*) { return false; }
int main() {
    namespace fs=std::filesystem;
    const fs::path root=fs::temp_directory_path()/
        ("infinity-boot-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(fs::create_directory(root));
    const std::string path=root.string();
    BootRecovery state;
    state.stable="0.3.96";
    check(!saveBootStorage(path,state,flushOk));
    check(saveBootStorage(path,state,flushOk,true));
    BootJournalEntry entry;
    check(loadBootStorage(path,entry)==0 && entry.generation==1);
    check(state.stage("0.3.97"));
    check(state.begin()==BootCandidate);
    check(saveBootStorage(path,state,flushOk));
    check(loadBootStorage(path,entry)==1 && entry.state.pending);
    check(entry.state.begin()==BootStable);
    check(!saveBootStorage(path,entry.state,flushFail));
    // Simulate a torn write to the alternate slot.
    std::FILE* f=std::fopen((path+"/boot-a.dat").c_str(),"wb");
    check(f!=0);
    std::fputs("torn",f);
    std::fclose(f);
    check(loadBootStorage(path,entry)==1 && entry.state.pending);
    check(entry.state.begin()==BootStable);
    check(saveBootStorage(path,entry.state,flushOk));
    check(loadBootStorage(path,entry)==0 && !entry.state.pending);
    fs::remove_all(root);
}
