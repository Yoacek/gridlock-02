#define WinMain GridlockUnusedGuiEntry
#include "../../gridlock.cpp"
#include "taxi_fixture.inc"
#include "taxi_cancel_fixture.inc"
#include "taxi_dispatch_fixture.inc"
int main(){try{TrafficTest::initCity();TaxiDispatchTest::run();TrafficTest::run([](const std::string&s){fprintf(stdout,"%s\n",s.c_str());fflush(stdout);});TaxiEarlyStopTest::run();return 0;}catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());return 2;}}
