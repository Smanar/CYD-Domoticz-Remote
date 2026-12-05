//      Trace functions
//
//  These functions are substitute for Serial.print*
//
//  By default, they write messages to Serial, as their "standard" version does.
//  They can also sens messages to syslog, should a server name be defined.
//

#ifdef USE_SYSLOG

#include "Arduino.h"
#include "../conf/global_config.h"
#include "WiFi.h"
#include "trace.h"

PicoSyslog::Logger syslog(
    "CYD-DOMOTICZ",
    "",
    PicoSyslog::LogLevel::information);

// Check if we should use syslog
void checkSyslog(void){
    if (global_config.syslogServer[0] && WiFi.status() == WL_CONNECTED) {
        if (strcmp(syslog.server.c_str(), global_config.syslogServer)) {
            syslog.server = global_config.syslogServer;
            syslog.printf("Setting syslog server to %s\n", syslog.server.c_str());
        }
    } else {
        if (syslog.server != "") {
            syslog.server = "";
            Serial.println("Resetting syslog server");
        }
    }
}

#endif // USE_SYSLOG
