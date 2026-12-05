#include "helper.h"
#include "lvgl.h"
#include "LittleFS.h"
#include "WiFi.h"
#include "conf/global_config.h"
#include "ip_engine.h"
#include "../ui/navigation.h"
#include "../debug/trace.h"
#include "esp_wifi.h"

extern unsigned long runningTime(void);

typedef struct _longText_t {
    char* name;
    uint8_t value;
} longText_t;

static char wrapText[] = "wrap";
static char dotText[] = "dot";
static char scrollText[] = "scroll";
static char circularText[] = "circular";
static char clipText[] = "clip";

longText_t longTextMapping[] = {
    {&wrapText[0], LV_LABEL_LONG_WRAP},
    {&dotText[0], LV_LABEL_LONG_DOT},
    {&scrollText[0], LV_LABEL_LONG_SCROLL},
    {&circularText[0], LV_LABEL_LONG_SCROLL_CIRCULAR},
    {&clipText[0], LV_LABEL_LONG_CLIP}
};

size_t longTextMappingLen = sizeof(longTextMapping) / sizeof(longText_t);

#define XQUOTE(x) #x
#define QUOTE(x) XQUOTE(x)

//  Load system and memory information into a char*
void loadInfo(char* textChar, size_t textSize) {

    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    uint32_t used_size = mon.total_size - mon.free_size;

    size_t usedBytes = LittleFS.usedBytes();
    size_t totalBytes = LittleFS.totalBytes();
    size_t remainingBytes = totalBytes - usedBytes;
    uint8_t macAddr[6];

    IPAddress localIp = WiFi.localIP();
    esp_wifi_get_mac(WIFI_IF_STA, macAddr);
  
    lv_snprintf(textChar, textSize,
        "HEAP memory usable %d kB, max %d kB, total %d kB\n",
        ESP.getMaxAllocHeap()/1024, ESP.getFreeHeap()/1024, ESP.getHeapSize()/1024);

    #ifdef BOARD_HAS_PSRAM
    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "PSRAM memory free %d kB, total %d kB\n",
        ESP.getFreePsram()/1024, ESP.getPsramSize()/1024);
    #endif

    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "LV Heap %d kB used (%d %%), %d%% frag, largest %d kB, max %d kB, total %d kB\n",
        used_size / 1024, mon.used_pct, mon.frag_pct, mon.free_biggest_size / 1024,
        mon.max_used / 1024, mon.total_size / 1024);

    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "Application Version: %s\n",
        APPLICATION_VERSION);

    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "Running time: %d-%02d:%02d:%02d\n",
        runningTime()/(3600*24), (runningTime()/3600)%24 ,
        (runningTime()/60)%60, runningTime()%60);

    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "Total data by WS: %d ko\n",
        total_WS_lenght());

    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "LittleFS %s, %d kB free (%d%%)\n",
        totalBytes?"ok":"*BAD*", remainingBytes / 1024, (100 * remainingBytes) / totalBytes);

    if (WiFi.isConnected()) {
        lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
            "WiFi %s, IP %d.%d.%d.%d, MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
            global_config.wifiSSID, localIp[0], localIp[1], localIp[2], localIp[3],
            macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
        lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
            "Websocket %s:%d %sconnected\n",
            global_config.ServerHost, global_config.ServerPort, WS_Running()? "" : "NOT ");
    } else {
        lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
            "WiFi %s NOT connected, MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
            global_config.wifiSSID,
            macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
    }

    #ifdef USE_SYSLOG
    if (global_config.syslogServer[0]) {
        lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
            "Syslog server: %s\n",
            global_config.syslogServer);
    }
    #endif
    
    lv_snprintf(textChar + strlen(textChar), textSize - strlen(textChar),
        "Compiled with:\n"
        #ifdef USER_SETUP_LOADED
            " -USER_SETUP_LOADED\n"
        #endif
        #ifdef FORCE_CONFIG
            " -FORCE_CONFIG\n"
        #endif
        #ifdef FORCECALIBRATE
            " -FORCECALIBRATE=" QUOTE(FORCECALIBRATE) "\n"
        #endif
        #ifdef OLD_DOMOTICZ
            " -OLD_DOMOTICZ\n"
        #endif
        #ifdef PAGES
            " -PAGES=" QUOTE(PAGES) "\n"
        #endif
        #ifdef FASTCLIC
            " -FASTCLIC\n"
        #endif
        #ifdef NO_INFO_PAGE
            " -NO_INFO_PAGE\n"
        #endif
        #ifdef NO_GROUP_PAGE
            " -NO_GROUP_PAGE\n"
        #endif
        #ifdef FONT_TO_USE
            " -FONT_TO_USE=" QUOTE(FONT_TO_USE) "\n"
        #endif
        #ifdef NOT_CONNECTED_MAX_MINUTES
            " -NOT_CONNECTED_MAX_MINUTES=" QUOTE(NOT_CONNECTED_MAX_MINUTES) "\n"
        #endif
        #ifdef USE_SYSLOG
            " -USE_SYSLOG\n"
        #endif
        #ifdef HIDE_PASSWORD
            " -HIDE_PASSWORD\n"
        #endif
        #ifdef AUTO_BRIGHTNESS
            " -AUTO_BRIGHTNESS\n"
        #endif
        #ifdef DIM_OFF_ICONS
            " -DIM_OFF_ICONS\n"
        #endif
        #ifdef LIGHTWS
            " -LIGHTWS\n"
        #endif
        #ifdef PUSHOTA
            " -PUSHOTA\n"
        #endif
        #ifdef PULLOTA
            " -PULLOTA\n"
        #endif
        #ifdef INTERACTION
            " -INTERACTION\n"
        #endif
        #ifdef CORE_DEBUG_LEVEL
            " -CORE_DEBUG_LEVEL\n"
        #endif
        #ifdef LV_USE_SNAPSHOT
            " -LV_USE_SNAPSHOT\n"
        #endif
        #ifdef DEBUG_LVGL
            " -DEBUG_LVGL\n"
        #endif
    );
}

//  Load a char* with text corresponding to a given internal type
void getType(unsigned short type, char* typeText, size_t textLen) {
    switch (type)
    {
        case TYPE_UNUSED: strncpy(typeText, "UNUSED", textLen); break;
        case TYPE_UNKNOWN: strncpy(typeText, "UNKNOWN", textLen); break;
        case TYPE_PLUG: strncpy(typeText, "PLUG", textLen); break;
        case TYPE_COLOR: strncpy(typeText, "COLOR", textLen); break;
        case TYPE_LIGHT: strncpy(typeText, "LIGHT", textLen); break;
        case TYPE_DIMMER: strncpy(typeText, "DIMMER", textLen); break;
        case TYPE_SWITCH: strncpy(typeText, "SWITCH", textLen); break;
        case TYPE_SPEAKER: strncpy(typeText, "SPEAKER", textLen); break;
        case TYPE_TEMPERATURE: strncpy(typeText, "TEMPERATURE", textLen); break;
        case TYPE_HUMIDITY: strncpy(typeText, "HUMIDITY", textLen); break;
        case TYPE_WARNING: strncpy(typeText, "WARNING", textLen); break;
        case TYPE_SELECTOR: strncpy(typeText, "SELECTOR", textLen); break;
        case TYPE_SWITCH_SENSOR: strncpy(typeText, "SWITCH_SENSOR", textLen); break;
        case TYPE_PERCENT_SENSOR: strncpy(typeText, "PERCENT_SENSOR", textLen); break;
        case TYPE_VALUE_SENSOR: strncpy(typeText, "VALUE_SENSOR", textLen); break;
        case TYPE_CONSUMPTION: strncpy(typeText, "CONSUMPTION", textLen); break;
        case TYPE_POWER: strncpy(typeText, "POWER", textLen); break;
        case TYPE_BLINDS: strncpy(typeText, "BLINDS", textLen); break;
        case TYPE_LUX: strncpy(typeText, "LUX", textLen); break;
        case TYPE_WEIGHT: strncpy(typeText, "WEIGHT", textLen); break;
        case TYPE_RAIN: strncpy(typeText, "RAIN", textLen); break;
        case TYPE_SETPOINT: strncpy(typeText, "SETPOINT", textLen); break;
        case TYPE_THERMOSTAT: strncpy(typeText, "THERMOSTAT", textLen); break;
        case TYPE_TEXT: strncpy(typeText, "TEXT", textLen); break;
        case TYPE_AIR_QUALITY: strncpy(typeText, "AIR_QUALITY", textLen); break;
        case TYPE_PUSH: strncpy(typeText, "PUSH", textLen); break;
        case TYPE_PAGE: strncpy(typeText, "PAGE", textLen); break;
        case TYPE_UV: strncpy(typeText, "UV", textLen); break;
        case TYPE_WIND: strncpy(typeText, "WIND", textLen); break;
        default: strncpy(typeText, "???", textLen);
    }
}

//  Load a char* with panel name of a widget page index
void getPanelName(int widgetPageIndex, char* pageText, size_t textLen) {
    switch (widgetPageIndex)
    {
        case TOOL_PANEL: strncpy(pageText, "TOOL", textLen); break;
        case HOMEPAGE_PANEL ... (LAST_PAGE_PANEL): strncpy(pageText, global_pages[widgetPageIndex - HOMEPAGE_PANEL].name, textLen); break;
        #ifndef NO_GROUP_PAGE
            case GROUP_PANEL: strncpy(pageText, "GROUP", textLen); break;
        #endif
        #ifndef NO_INFO_PAGE
            case INFO_PANEL: strncpy(pageText, "INFO", textLen); break;
        #endif
        case DEVICE_PANEL: strncpy(pageText, "DEVICE", textLen); break;
        case SETTING_PANEL: strncpy(pageText, "SETTING", textLen); break;
        case PASS_PANEL: strncpy(pageText, "PASS", textLen); break;
        default: strncpy(pageText, "???", textLen);
    }
}

//  Returns true if given widget page index corresponds to a widget page
bool isActivePanel(int widgetPageIndex) {
    return (widgetPageIndex >= HOMEPAGE_PANEL) && (widgetPageIndex <= LAST_PAGE_PANEL);
}

// Encode an URL (write destBuffer in place until full, always returns required buffer size)
size_t urlEncode(char *destBuffer, size_t destLen, const char *inpBuffer){
    const char *hex = "0123456789ABCDEF";
    size_t resultSize = 0;
    
    while (*inpBuffer != '\0') {
        if (('a' <= *inpBuffer && *inpBuffer <= 'z')
                || ('A' <= *inpBuffer && *inpBuffer <= 'Z')
                || ('0' <= *inpBuffer && *inpBuffer <= '9')
                || *inpBuffer == '-' || *inpBuffer == '_'
                || *inpBuffer == '.' || *inpBuffer == '~') {
            resultSize++;
            if (resultSize < destLen) {
                *destBuffer++ = *inpBuffer;
            }
        } else {
            resultSize += 3;
            if (resultSize < destLen) {
                *destBuffer++ = '%';
                *destBuffer++ = hex[(unsigned char)*inpBuffer >> 4];
                *destBuffer++ = hex[*inpBuffer & 0xf];
            }
        }
        inpBuffer++;
    }
    // Add an ending null
    if (destLen) {
        *destBuffer = 0;
    }
    return resultSize;
}

// Convert a longText string to LV label code value
uint8_t decodeLongText(const char* longTextCode) {
    for (uint8_t i = 0; i < longTextMappingLen; i++) {
        if (!strcmp(longTextCode, longTextMapping[i].name)) {
            return longTextMapping[i].value;
        }
    }
   syslog.printf("Bad longText code '%s'\n", longTextCode);
   return longTextMapping[0].value;
}

// Convert a LV label code value to a longText string
char* encodeLongText(uint8_t longTextCode) {
    for (uint8_t i = 0; i < longTextMappingLen; i++) {
        if (longTextCode == longTextMapping[i].value) {
            return longTextMapping[i].name;
        }
    }
   syslog.printf("Bad longText code '%d'\n", longTextCode);
   return longTextMapping[0].name;
}
