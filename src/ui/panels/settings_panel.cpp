#include "lvgl.h"
#include "panel.h"
#include "../../core/screen_driver.h"
#include "../../core/helper.h"
#include "../../conf/global_config.h"
#include "../main_ui.h"
#include "../../ui/navigation.h"
#include "../../debug/trace.h"
#include "ArduinoJson.h"

void Init_data_widget_page();

int y_offset = 0;
int pageToChange = 0;
lv_obj_t * pageName;
lv_obj_t * pageIsProtected;
lv_obj_t * pageDeviceList;
#ifdef USE_SYSLOG
lv_obj_t * syslogServer;
#endif

const int y_element_size = 50;
const int y_seperator_size = 1;
const int y_seperator_x_padding = 50;
const int panel_width = LCD_WIDTH - 40;
const int y_element_x_padding = 30;
const static lv_point_t line_points[] = { {0, 0}, {panel_width - y_seperator_x_padding, 0} };
static lv_obj_t * settings_panel;

// ───  helpers ───────────────────────────────────────────────────────

bool isAllDigits(const char* str) {
    if (str == nullptr || str[0] == '\0') return false;
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isdigit((unsigned char)str[i])) return false;
    }
    return true;
}

static int GetIntTok(const char* str, int t, const char c)
{
    if (!str) return 0;

    int v = 0, tot = 0;
    bool negative = false;
    bool in_token = (t == 0);

    for (int i = 0; str[i] != '\0'; i++)
    {
        if (str[i] == c)
        {
            if (tot == t) break;
            tot++;
            negative = false;
            v = 0;
            in_token = (tot == t);
        }
        else if (in_token)
        {
            if (str[i] == '-' && v == 0 && !negative) negative = true;
            else if (str[i] >= '0' && str[i] <= '9') v = v * 10 + (str[i] - '0');
        }
    }

    return negative ? -v : v;
}

// ─── Keyboard helpers ───────────────────────────────────────────────────────

static lv_obj_t * kb = nullptr;

static void kb_show(lv_obj_t* ta) {
    if (!kb) {
        kb = lv_keyboard_create(lv_scr_act());
        lv_obj_set_style_max_height(kb, LV_HOR_RES * 2 / 3, 0);
    }
    lv_obj_update_layout(settings_panel);
    lv_obj_set_height(settings_panel, LV_VER_RES - lv_obj_get_height(kb));
    lv_indev_wait_release(lv_indev_get_act());
    lv_obj_scroll_to_view_recursive(ta, LV_ANIM_OFF);
    lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_keyboard_set_textarea(kb, ta);
}

static void kb_hide(lv_obj_t* ta) {
    lv_obj_set_height(settings_panel, LV_VER_RES);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    if (ta) {
        lv_obj_clear_state(ta, LV_STATE_FOCUSED);
        lv_indev_reset(NULL, ta); /*To forget the last clicked object to make it focusable again*/
    }
}

//────────────────────────────────────────────────────────────────────────────────

static void invert_color_switch(lv_event_t * e){
    global_config.invertColors = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    WriteGlobalConfig();
    set_invert_display();
}

static void reset_calibration_click(lv_event_t * e){
    global_config.screenCalibrated = false;
    WriteGlobalConfig();
    ESP.restart();
}

static void reset_wifi_click(lv_event_t * e){
    global_config.wifiConfigured = false;
    global_config.ipConfigured = false;
    WriteGlobalConfig();
    ESP.restart();
}

static void exit_click(lv_event_t * e){
    navigation_screen(TOOL_PANEL);
}

static void light_mode_switch(lv_event_t * e){
    global_config.lightMode = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    WriteGlobalConfig();
    set_color_scheme();
}

static void theme_dropdown(lv_event_t * e){
    const lv_obj_t * dropdown = lv_event_get_target(e);
    auto selected = lv_dropdown_get_selected(dropdown);
    global_config.color_scheme = selected;
    set_color_scheme();
    WriteGlobalConfig();
}

const char* brightness_options = "100%\n75%\n50%\n25%";
const char  brightness_options_values[] = { 255, 192, 128, 64 };

static void brightness_dropdown(lv_event_t * e){
    const lv_obj_t * dropdown = lv_event_get_target(e);
    auto selected = lv_dropdown_get_selected(dropdown);
    global_config.brightness = brightness_options_values[selected];
    set_screen_brightness();
    WriteGlobalConfig();
}

const char* wake_timeout_options = "Off\n1m\n2m\n5m\n10m\n15m\n30m\n1h\n2h\n4h";
const char  wake_timeout_options_values[] = { 0, 1, 2, 5, 10, 15, 30, 60, 120, 240 };

static void wake_timeout_dropdown(lv_event_t * e){
    const lv_obj_t * dropdown = lv_event_get_target(e);
    auto selected = lv_dropdown_get_selected(dropdown);
    global_config.screenTimeout = wake_timeout_options_values[selected];
    WriteGlobalConfig();
    set_screen_timer_period();
}

static void home_timeout_dropdown(lv_event_t * e){
    const lv_obj_t * dropdown = lv_event_get_target(e);
    auto selected = lv_dropdown_get_selected(dropdown);
    global_config.homeTimeout = wake_timeout_options_values[selected];
    WriteGlobalConfig();
    set_home_timer_period();
}

static void page_dropdown(lv_event_t * e){
    const lv_obj_t * dropdown = lv_event_get_target(e);
    auto selected = lv_dropdown_get_selected(dropdown);

    if (selected >= 0 && selected < PAGES) {
        pageToChange = selected;
        if (global_pages[pageToChange].isProtected) {
            lv_obj_add_state(pageIsProtected, LV_STATE_CHECKED);
        } else {
            lv_obj_clear_state(pageIsProtected, LV_STATE_CHECKED);
        }
        lv_textarea_set_text(pageName, global_pages[pageToChange].name);
        lv_textarea_set_text(pageDeviceList, loadDeviceList(pageToChange, true));
    }
}

static void rotate_screen_switch(lv_event_t* e){
    auto state = lv_obj_get_state(lv_event_get_target(e));
    global_config.rotateScreen = ((state & LV_STATE_CHECKED) == LV_STATE_CHECKED);
    global_config.screenCalibrated = false;
    WriteGlobalConfig();
    ESP.restart();
}

static void protect_xxx_cb(lv_event_t* e){
    bool checked = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    int ptr =  (int) lv_event_get_user_data(e);
    switch (ptr) {
        case 1: global_config.protectTool = checked; break;
        case 2: global_config.protectSetting = checked; break;
        case 3: global_config.protectGroup = checked; break;
        case 4: global_config.protectInfo = checked; break;
    };
    WriteGlobalConfig();
}

static void add_header_cb(lv_event_t* e){
    global_config.addHeader = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    WriteGlobalConfig();
    setHeaderHeight();
}

static void edit_device_list_switch(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);
    //int pagePtr =  (int) lv_event_get_user_data(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);

        // Convert string to json list (adding [])
        size_t textLen = strlen(lv_textarea_get_text(ta));
        char* jsonText = (char*)malloc(textLen + 3);
        if (jsonText)
        {
            jsonText[0] = '[';
            strcpy(&jsonText[1], lv_textarea_get_text(ta));
            jsonText[textLen+1] = ']';
            jsonText[textLen+2] = 0;

            // Decode json
            JsonDocument jsonDoc;
            DeserializationError error = deserializeJson(jsonDoc, jsonText);
            if (error) {
                syslog.printf("%s parsing %s\n", error.c_str(), jsonText);
                char title[100];
                lv_snprintf(title, sizeof(title), "%s parsing data. New input ignored", error.c_str());
                lv_obj_t* msgbox = lv_msgbox_create(NULL, title, jsonText, NULL, true);
                lv_obj_set_size(msgbox, LV_PCT(70), LV_PCT(70));
                lv_obj_align(msgbox, LV_ALIGN_CENTER, 0, 0);
                return;
            }
            for (uint i=0; i<TOTAL_ICONX*TOTAL_ICONY; i++) {
                const char* idxData = jsonDoc[i] | "";
                if (*idxData) {
                    global_pages[pageToChange].ListDevices[i] = jsonDoc[i]["idx"].as<int>();
                    global_pages[pageToChange].width[i] = jsonDoc[i]["width"].as<int>();
                    global_pages[pageToChange].height[i] = jsonDoc[i]["height"].as<int>();
                    global_pages[pageToChange].longText[i] = decodeLongText(jsonDoc[i]["longText"].as<const char*>());
                    syslog.printf("%d: idx=%d, width=%d, height=%d, longText=%d\n", i,
                        global_pages[pageToChange].ListDevices[i], global_pages[pageToChange].width[i],
                        global_pages[pageToChange].height[i], global_pages[pageToChange].longText[i]);
                } else {
                    global_pages[pageToChange].ListDevices[i] = jsonDoc[i].as<int>();
                    global_pages[pageToChange].width[i] = 1;
                    global_pages[pageToChange].height[i] = 1;
                    global_pages[pageToChange].longText[i] = LV_LABEL_LONG_WRAP;
                }
            }
            
            free(jsonText);
        }

        WriteGlobalConfig();
        Init_data_widget_page();
    }
}

static void edit_command_idx_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);

        global_config.commandIdx = atoi(lv_textarea_get_text(ta));
        WriteGlobalConfig();
        Init_data_widget_page();    // To force scanning changes on this device
    }
}


static void edit_response_idx_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);

        global_config.responseIdx = atoi(lv_textarea_get_text(ta));
        WriteGlobalConfig();
    }
}

static void edit_header_idx_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);

        global_config.headerIdx = atoi(lv_textarea_get_text(ta));
        WriteGlobalConfig();
    }
}

static void edit_page_name(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);
    //int pagePtr =  (int) lv_event_get_user_data(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);

        strncpy(global_pages[pageToChange].name, lv_textarea_get_text(ta), sizeof(global_pages[pageToChange].name));

        WriteGlobalConfig();
        Init_data_widget_page();
     }
}

#ifdef USE_SYSLOG
static void edit_syslogServer(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);

        strncpy(global_config.syslogServer, lv_textarea_get_text(ta), sizeof(global_config.syslogServer));
        checkSyslog();

        WriteGlobalConfig();
     }
}
#endif

static void edit_protect_password_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED)
    {
        kb_show(ta);
    }
    else if (code == LV_EVENT_DEFOCUSED)
    {
        kb_hide(nullptr);
    }
    else if(code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        kb_hide(ta);
        if (isAllDigits(lv_textarea_get_text(ta)))
        {
            strncpy(global_config.protectionPassword, lv_textarea_get_text(ta), sizeof(global_config.protectionPassword));
            WriteGlobalConfig();
        }
     }
}

static void invert_page_isProtected(lv_event_t * e){
    //int pagePtr =  (int) lv_event_get_user_data(e);
    global_pages[pageToChange].isProtected = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    WriteGlobalConfig();
}

void create_settings_widget(const char* label_text, lv_obj_t* object, lv_obj_t* root_panel){
    lv_obj_t * panel = lv_obj_create(root_panel);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_align(panel, LV_ALIGN_TOP_MID, 0, y_offset);
    lv_obj_set_size(panel, panel_width - y_element_x_padding, y_element_size);

    lv_obj_t * line = lv_line_create(panel);
    lv_line_set_points(line, line_points, 2);
    lv_obj_set_style_line_width(line, y_seperator_size, 0);
    lv_obj_set_style_line_color(line, lv_color_hex(0xAAAAAA), 0);
    lv_obj_align(line, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t * label = lv_label_create(panel);
    lv_label_set_text(label, label_text);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, 0, 0);

    if (object)
    {
        lv_obj_set_parent(object, panel);
        lv_obj_align(object, LV_ALIGN_RIGHT_MID, 0, 0);
    }
    y_offset += y_element_size;
}

void settings_panel_init(lv_obj_t* panel)
{
    y_offset = 0;
    kb = nullptr;
    settings_panel = panel;

    lv_obj_add_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * btn = lv_btn_create(panel);
    lv_obj_add_event_cb(btn, reset_wifi_click, LV_EVENT_CLICKED, NULL);
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text_static(label, "Restart");
    lv_obj_center(label);
    create_settings_widget("Configure Network", btn, panel);

    btn = lv_btn_create(panel);
    lv_obj_add_event_cb(btn, reset_calibration_click, LV_EVENT_CLICKED, NULL);
    label = lv_label_create(btn);
    lv_label_set_text_static(label, "Restart");
    lv_obj_center(label);
    create_settings_widget("Calibrate Touch", btn, panel);

    lv_obj_t * toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, invert_color_switch, LV_EVENT_VALUE_CHANGED, NULL);
    if (global_config.invertColors)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Invert Colors", toggle, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, light_mode_switch, LV_EVENT_VALUE_CHANGED, NULL);
    if (global_config.lightMode)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Light Mode", toggle, panel);

    lv_obj_t * dropdown = lv_dropdown_create(panel);
    lv_dropdown_set_options(dropdown, "Blue\nGreen\nGrey\nYellow\nOrange\nRed\nPurple");
    lv_dropdown_set_selected(dropdown, global_config.color_scheme);
    lv_obj_add_event_cb(dropdown, theme_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
    create_settings_widget("Theme", dropdown, panel);

    dropdown = lv_dropdown_create(panel);
    lv_dropdown_set_options(dropdown, brightness_options);
    lv_obj_add_event_cb(dropdown, brightness_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
    for (int i = 0; i < SIZEOF(brightness_options_values); i++){
        if (brightness_options_values[i] == global_config.brightness){
            lv_dropdown_set_selected(dropdown, i);
            break;
        }
    }
    create_settings_widget("Brightness", dropdown, panel);

    dropdown = lv_dropdown_create(panel);
    lv_dropdown_set_options(dropdown, wake_timeout_options);
    lv_obj_add_event_cb(dropdown, wake_timeout_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
    for (int i = 0; i < SIZEOF(wake_timeout_options_values); i++){
        if (wake_timeout_options_values[i] == global_config.screenTimeout){
            lv_dropdown_set_selected(dropdown, i);
            break;
        }
    }
    lv_obj_set_width(dropdown, lv_pct(35));
    create_settings_widget("Wake Timeout", dropdown, panel);

    dropdown = lv_dropdown_create(panel);
    lv_dropdown_set_options(dropdown, wake_timeout_options);
    lv_obj_add_event_cb(dropdown, home_timeout_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
    for (int i = 0; i < SIZEOF(wake_timeout_options_values); i++){
        if (wake_timeout_options_values[i] == global_config.homeTimeout){
            lv_dropdown_set_selected(dropdown, i);
            break;
        }
    }
    lv_obj_set_width(dropdown, lv_pct(35));
    create_settings_widget("Back home Timeout", dropdown, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, rotate_screen_switch, LV_EVENT_VALUE_CHANGED, NULL);
    if (global_config.rotateScreen)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Rotate Screen", toggle, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, add_header_cb, LV_EVENT_VALUE_CHANGED, NULL);
    if (global_config.addHeader)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Display header", toggle, panel);

#ifdef USE_SYSLOG
    syslogServer = lv_textarea_create(panel);
    lv_obj_add_event_cb(syslogServer, edit_syslogServer, LV_EVENT_ALL, NULL);
    lv_textarea_add_text(syslogServer, global_config.syslogServer);
    lv_textarea_set_one_line(syslogServer, true);
    lv_obj_set_width(syslogServer, lv_pct(70));
    create_settings_widget("Syslog server", syslogServer, panel);
#endif

    dropdown = lv_dropdown_create(panel);
    String pageList = "";
    for (int p=0; p<PAGES; p++) {
        pageList += "\nPage " + String(p+1);
    }
    lv_dropdown_set_options(dropdown, pageList.substring(1).c_str());
    lv_dropdown_set_selected(dropdown, pageToChange);
    lv_obj_set_width(dropdown, lv_pct(40));
    lv_obj_add_event_cb(dropdown, page_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
    create_settings_widget("Page to change", dropdown, panel);

    pageName = lv_textarea_create(panel);
    lv_obj_add_event_cb(pageName, edit_page_name, LV_EVENT_ALL, NULL);
    lv_textarea_add_text(pageName, global_pages[pageToChange].name);
    lv_textarea_set_one_line(pageName, true);
    lv_obj_set_width(pageName, lv_pct(70));
    create_settings_widget("... name", pageName, panel);

    pageIsProtected = lv_switch_create(panel);
    lv_obj_add_event_cb(pageIsProtected, invert_page_isProtected, LV_EVENT_VALUE_CHANGED, NULL);
    if (global_pages[pageToChange].isProtected) lv_obj_add_state(pageIsProtected, LV_STATE_CHECKED);
    create_settings_widget("... protected", pageIsProtected, panel);

    pageDeviceList = lv_textarea_create(panel);
    lv_obj_add_event_cb(pageDeviceList, edit_device_list_switch, LV_EVENT_ALL, NULL);
    // Recreate IDX list
    JsonDocument jsonDoc;
    for (uint i=0; i<TOTAL_ICONX*TOTAL_ICONY; i++) {
        if (global_pages[pageToChange].width[i] == 1 &&
                global_pages[pageToChange].height[i] == 1 &&
                global_pages[pageToChange].longText[i] == LV_LABEL_LONG_WRAP) {
            jsonDoc[i] = global_pages[pageToChange].ListDevices[i];
        } else {
            jsonDoc[i]["idx"] = global_pages[pageToChange].ListDevices[i];
            jsonDoc[i]["width"] = global_pages[pageToChange].width[i];
            jsonDoc[i]["height"] = global_pages[pageToChange].height[i];
            jsonDoc[i]["longText"] = encodeLongText(global_pages[pageToChange].longText[i]);
        }
    }
    size_t jsonLen = measureJson(jsonDoc);
    char jsonText[jsonLen+1];
    serializeJson(jsonDoc, jsonText, sizeof(jsonText));
    lv_textarea_add_text(pageDeviceList, jsonText);
    lv_textarea_set_one_line(pageDeviceList, true);
    lv_obj_set_width(pageDeviceList, lv_pct(70));
    create_settings_widget("... devices", pageDeviceList, panel);

    lv_obj_t * text = lv_textarea_create(panel);
    lv_obj_add_event_cb(text, edit_protect_password_cb, LV_EVENT_ALL, NULL);
    lv_textarea_add_text(text, global_config.protectionPassword);
    lv_textarea_set_one_line(text, true);
    lv_obj_set_width(text, lv_pct(60));
    create_settings_widget("Password", text, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, protect_xxx_cb, LV_EVENT_VALUE_CHANGED, (void*) 1);
    if (global_config.protectTool)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Protect tool page", toggle, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, protect_xxx_cb, LV_EVENT_VALUE_CHANGED, (void*) 2);
    if (global_config.protectSetting)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Protect setting page", toggle, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, protect_xxx_cb, LV_EVENT_VALUE_CHANGED, (void*) 3);
    if (global_config.protectGroup)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Protect group page", toggle, panel);

    toggle = lv_switch_create(panel);
    lv_obj_add_event_cb(toggle, protect_xxx_cb, LV_EVENT_VALUE_CHANGED, (void*) 4);
    if (global_config.protectInfo)
    lv_obj_add_state(toggle, LV_STATE_CHECKED);
    create_settings_widget("Protect info page", toggle, panel);

    char formatText[10];

    #ifdef INTERACTION

        text = lv_textarea_create(panel);
        lv_obj_add_event_cb(text, edit_command_idx_cb, LV_EVENT_ALL, NULL);
        snprintf(formatText, sizeof(formatText),"%d", global_config.commandIdx);
        lv_textarea_set_accepted_chars(text, "0123456789");
        lv_textarea_set_max_length(text, 5);
        lv_textarea_add_text(text, formatText);
        lv_textarea_set_one_line(text, true);
        lv_obj_set_width(text, lv_pct(60));
        create_settings_widget("Comd IDX", text, panel);

        text = lv_textarea_create(panel);
        lv_obj_add_event_cb(text, edit_response_idx_cb, LV_EVENT_ALL, NULL);
        snprintf(formatText, sizeof(formatText),"%d", global_config.responseIdx);
        lv_textarea_set_accepted_chars(text, "0123456789");
        lv_textarea_set_max_length(text, 5);
        lv_textarea_add_text(text, formatText);
        lv_textarea_set_one_line(text, true);
        lv_obj_set_width(text, lv_pct(60));
        create_settings_widget("Resp IDX", text, panel);
    #endif

    text = lv_textarea_create(panel);
    lv_obj_add_event_cb(text, edit_header_idx_cb, LV_EVENT_ALL, NULL);
    snprintf(formatText, sizeof(formatText),"%d", global_config.headerIdx);
    lv_textarea_set_accepted_chars(text, "0123456789");
    lv_textarea_set_max_length(text, 5);
    lv_textarea_add_text(text, formatText);
    lv_textarea_set_one_line(text, true);
    lv_obj_set_width(text, lv_pct(60));
    create_settings_widget("Header IDX", text, panel);

    create_settings_widget("", NULL, panel);
    btn = lv_btn_create(panel);
    lv_obj_add_event_cb(btn, exit_click, LV_EVENT_CLICKED, NULL);
    label = lv_label_create(btn);
    lv_label_set_text_static(label, "Quit");
    lv_obj_center(label);
    create_settings_widget("Exit Option", btn, panel);
}
