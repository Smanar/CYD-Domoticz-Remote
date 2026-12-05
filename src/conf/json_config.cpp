#include "LittleFS.h"
#include "ArduinoJson.h"
#include "global_config.h"
#include "json_config.h"
#include "../core/helper.h"
#include "../debug/trace.h"

extern GLOBAL_CONFIG global_config;

//
//  Load settings from global config
//
JsonDocument loadJson() {

    JsonDocument settings;

    settings["version"] = CONFIG_VERSION;
    settings["screenCalibrated"] = global_config.screenCalibrated;
    settings["wifiConfigured"] = global_config.wifiConfigured;
    settings["ipConfigured"] = global_config.ipConfigured;
    settings["lightMode"] = global_config.lightMode;
    settings["invertColors"] = global_config.invertColors;
    settings["rotateScreen"] = global_config.rotateScreen;
    settings["addHeader"] = global_config.addHeader;
    settings["screenCalXOffset"] = global_config.screenCalXOffset;
    settings["screenCalXMult"] = global_config.screenCalXMult;
    settings["screenCalYOffset"] = global_config.screenCalYOffset;
    settings["screenCalYMult"] = global_config.screenCalYMult;
    settings["wifiSSID"] = global_config.wifiSSID;
    settings["wifiPassword"] = global_config.wifiPassword;
    settings["ServerHost"] = global_config.ServerHost;
    settings["ServerPort"] = global_config.ServerPort;
    settings["syslogServer"] = global_config.syslogServer;
    settings["color_scheme"] = global_config.color_scheme;
    settings["brightness"] = global_config.brightness;
    settings["screenTimeout"] = global_config.screenTimeout;
    settings["homeTimeout"] = global_config.homeTimeout;
    settings["protectionPassword"] = global_config.protectionPassword;
    settings["protectSetting"] = global_config.protectSetting;
    settings["protectTool"] = global_config.protectTool;
    settings["protectGroup"] = global_config.protectGroup;
    settings["protectInfo"] = global_config.protectInfo;
    settings["commandIdx"] = global_config.commandIdx;
    settings["responseIdx"] = global_config.responseIdx;
    settings["headerIdx"] = global_config.headerIdx;
    for (uint p=0; p<PAGES; p++) {
        settings["pages"][p]["name"] = global_pages[p].name;
        settings["pages"][p]["isProtected"] = global_pages[p].isProtected;
        settings["pages"][p]["number"] = p+1;
        for (uint i=0; i<TOTAL_ICONX*TOTAL_ICONY; i++) {
            if (global_pages[p].width[i] == 1 && global_pages[p].height[i] == 1 && global_pages[p].longText[i] == LV_LABEL_LONG_WRAP) {
                settings["pages"][p]["idx"][i] = global_pages[p].ListDevices[i];
            } else {
                settings["pages"][p]["idx"][i]["idx"] = global_pages[p].ListDevices[i];
                settings["pages"][p]["idx"][i]["width"] = global_pages[p].width[i];
                settings["pages"][p]["idx"][i]["height"] = global_pages[p].height[i];
                settings["pages"][p]["idx"][i]["longText"] = encodeLongText(global_pages[p].longText[i]);
            }
        }
    }

    return settings;
}

//
//  Write current preferences to settings file
//
void writeJsonConfig() {
    JsonDocument settings = loadJson();                             // Load JSON data
    File settingsFile = LittleFS.open(SETTINGS_FILE, "w");          // Open settings file
    if (!settingsFile) {                                            // Error opening?
        syslog.printf("Can't open %s for write\n", SETTINGS_FILE);
        return;
    }

    uint16_t bytes = serializeJsonPretty(settings, settingsFile);   // Write JSON structure to file
    if (!bytes) {                                                   // Error writting?
        syslog.printf("Can't write %s\n", SETTINGS_FILE);
    }
    settingsFile.flush();                                           // Flush file
    settingsFile.close();                                           // Close it
    syslog.printf("Settings written in %s\n", SETTINGS_FILE);
}

//
//  Check json config file
//  If file is ok, preferences will be modified, saved, and a new settings.json will be written.
//  Returns true if file is ok, false else
//
bool checkJsonConfig(const char* jsonFile) {
    if (readJsonConfig(jsonFile)) {
        WriteGlobalConfig();
        return true;
    } else {
        return false;
    }
}

//
//  Load a global config structure from a JSON file
//      Returns true if file is ok, false else
//

bool readJsonConfig(const char* jsonFile) {

    JsonDocument settings;

    File settingsFile = LittleFS.open(jsonFile, "r");               // Open settings file
    if (!settingsFile) {                                            // Error opening?
        syslog.printf("Can't open %s for read\n", jsonFile);
        return false;
    }

    auto error = deserializeJson(settings, settingsFile);           // Read settings
    settingsFile.close();                                           // Close file
    if (error) {                                                    // Error reading JSON?
        syslog.printf("Failed to parse %s", jsonFile);
        return false;
    }

    const char* charPtr;                                            // Pointer for char data

    // Load all settings into corresponding variables
    global_config.version = settings["version"].as<unsigned char>();
    global_config.screenCalibrated = settings["screenCalibrated"].as<bool>();
    global_config.wifiConfigured = settings["wifiConfigured"].as<bool>();
    global_config.ipConfigured = settings["ipConfigured"].as<bool>();
    global_config.lightMode = settings["lightMode"].as<bool>();
    global_config.invertColors = settings["invertColors"].as<bool>();
    global_config.rotateScreen = settings["rotateScreen"].as<bool>();
    global_config.addHeader = settings["addHeader"].as<bool>();
    global_config.screenCalXOffset = settings["screenCalXOffset"].as<float>();
    global_config.screenCalXMult = settings["screenCalXMult"].as<float>();
    global_config.screenCalYOffset = settings["screenCalYOffset"].as<float>();
    global_config.screenCalYMult = settings["screenCalYMult"].as<float>();
    charPtr = settings["wifiSSID"].as<const char*>();
    if (charPtr) strncpy(global_config.wifiSSID, charPtr, sizeof(global_config.wifiSSID));
    charPtr = settings["wifiPassword"].as<const char*>();
    if (charPtr) strncpy(global_config.wifiPassword, charPtr, sizeof(global_config.wifiPassword));
    charPtr = settings["ServerHost"].as<const char*>();
    if (charPtr) strncpy(global_config.ServerHost, charPtr,sizeof(global_config.ServerHost));
    global_config.ServerPort = settings["ServerPort"].as<unsigned short>();
    charPtr = settings["syslogServer"].as<const char*>();
    if (charPtr) strncpy(global_config.syslogServer, charPtr,sizeof(global_config.syslogServer));
    for (uint p=0; p<PAGES; p++) {
        charPtr = settings["pages"][p]["name"].as<const char*>();
        if (charPtr) strncpy(global_pages[p].name, charPtr, sizeof(global_pages[p].name));
        global_pages[p].isProtected = settings["pages"][p]["isProtected"].as<bool>();
        for (uint i=0; i<TOTAL_ICONX*TOTAL_ICONY; i++) {
            global_pages[p].ListDevices[i] = settings["pages"][p]["idx"][i]["idx"].as<int>();
            if (global_pages[p].ListDevices[i]) {
                global_pages[p].width[i] = settings["pages"][p]["idx"][i]["width"].as<int>();
                global_pages[p].height[i] = settings["pages"][p]["idx"][i]["height"].as<int>();
                global_pages[p].longText[i] = decodeLongText(settings["pages"][p]["idx"][i]["longText"].as<const char*>());
                syslog.printf("%d: idx=%d, width=%d, height=%d, longText=%d\n", i,
                    global_pages[p].ListDevices[i], global_pages[p].width[i],
                    global_pages[p].height[i], global_pages[p].longText[i]);
            } else {
                global_pages[p].ListDevices[i] = settings["pages"][p]["idx"][i].as<int>();
                global_pages[p].width[i] = 1;
                global_pages[p].height[i] = 1;
                global_pages[p].longText[i] = LV_LABEL_LONG_WRAP;
            }
        }
    }
    global_config.color_scheme = settings["color_scheme"].as<unsigned char>();
    global_config.brightness = settings["brightness"].as<unsigned char>();
    global_config.screenTimeout = settings["screenTimeout"].as<unsigned char>();
    global_config.homeTimeout = settings["homeTimeout"].as<unsigned char>();
    charPtr = settings["protectionPassword"].as<const char*>();
    if (charPtr) strncpy(global_config.protectionPassword, charPtr,sizeof(global_config.protectionPassword));
    global_config.protectSetting = settings["protectSetting"].as<bool>();
    global_config.protectTool = settings["protectTool"].as<bool>();
    global_config.protectGroup = settings["protectGroup"].as<bool>();
    global_config.protectInfo = settings["protectInfo"].as<bool>();
    global_config.commandIdx = settings["commandIdx"].as<int>();
    global_config.responseIdx = settings["responseIdx"].as<int>();
    global_config.headerIdx = settings["headerIdx"].as<int>();
    return true;
}

//
//  Dump global config on Serial
//

void dumpConfig() {
    String buffer;
    JsonDocument settings = loadJson();                                          // Load JSON data
    serializeJsonPretty(settings, buffer);
    syslog.printf("%s", buffer.c_str());
}

void JsonSetting_Init(void)
{
    bool lastStatus;
    lastStatus = LittleFS.begin();
    if (!lastStatus) {
        syslog.println("Formattiong LittleFS!");
        lastStatus = LittleFS.begin(true);
    }
    size_t usedBytes = LittleFS.usedBytes();
    size_t totalBytes = LittleFS.totalBytes();
    size_t remainingBytes = totalBytes - usedBytes;
    syslog.printf("LittleFS %s, %d kB free (%d%%)\n", lastStatus?"ok":"*BAD*", remainingBytes / 1024, (100 * remainingBytes) / totalBytes);

    // List content of LittleFS
    #ifdef DUMP_FILE_SYSTEM
        String path = "/";
        File dir = LittleFS.open(path);
        syslog.println("Files saved:");
        File entry = dir.openNextFile();
        short fileCount = 0;
        while(entry){
            String fileName = String(entry.name());
            fileName = path + fileName;
            syslog.printf("\t%s\n", fileName.c_str());
            fileCount++;
            entry = dir.openNextFile();
        }
        syslog.printf("\t%d file%s found\n", fileCount, fileCount != 1?"s":"");
        dir.close();
    #endif
}
