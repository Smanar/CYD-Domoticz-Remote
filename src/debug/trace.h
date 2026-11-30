//      Trace functions
//
//  These functions are substitute for Serial.print*
//
//  By default, they write messages to Serial, as their "standard" version does.
//  They can also sens messages to syslog, should a server name be defined.
//

#pragma once
#include "PicoSyslog.h"

extern PicoSyslog::Logger syslog;

void checkSyslog(void);