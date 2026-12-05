//      Trace functions
//
//  By default, "syslog" is only an alias of Serial (no extra code, no extra RAM).
//  With -DUSE_SYSLOG, messages are also sent to a syslog server, if one is defined.
//

#pragma once
#include "Arduino.h"

#ifdef USE_SYSLOG
    #include "PicoSyslog.h"

    extern PicoSyslog::Logger syslog;
    void checkSyslog(void);
#else
    #define syslog Serial
    inline void checkSyslog(void) {}
#endif
