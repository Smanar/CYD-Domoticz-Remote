#include <lvgl.h>

#include "panel.h"
#include "../main_ui.h"
#include "../../debug/trace.h"
#include "../../core/data_setup.h"
#include "../../conf/global_config.h"
#include "../../core/ip_engine.h"
#include "../navigation.h"
#include "../../conf/global_config.h"
#include "../../debug/lvgl_debug.h"
#include "WiFi.h"

extern lv_style_t style_shadow;
extern lv_style_t style_pressed;

extern Device myDevices[];

// Data for header
static lv_obj_t* wifi_label = NULL;
static lv_obj_t* domoticz_label = NULL;
static lv_obj_t* user_label = NULL;

//Calculate values to use to display the homepage (even number)
#define TOTAL_OFFSET_X 10
#define TOTAL_OFFSET_Y 10

//Icon size
//int Size_icon = 35;

static const lv_font_t fonts[] = {big_font_bold, medium_font, small_font};  // Available fonts sort by decreasing size

static void go_page_cb(int pagrPtr);

static void btn_event_cb_group(lv_event_t * e)
{
    int idx = (int)lv_event_get_user_data(e);
    lv_obj_t * btn = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    //syslog.printf("Clic sur boutton: %d with code %d\n", idx, code);
    
    char buff[256] = {};

    if(code == LV_EVENT_CLICKED) {
        lv_snprintf(buff, 256, "/json.htm?type=command&param=switchscene&idx=%d&switchcmd=%s", idx, "On");
    }
    else if(code == LV_EVENT_VALUE_CHANGED) {
        if (lv_obj_has_state(btn, LV_STATE_CHECKED))
        {
            lv_obj_set_style_opa(btn, LV_OPA_50, 0);
            lv_snprintf(buff, 256, "/json.htm?type=command&param=switchscene&idx=%d&switchcmd=%s", idx, "Off");
        }
        else
        {
            lv_obj_set_style_opa(btn, LV_OPA_100, 0);
            lv_snprintf(buff, 256, "/json.htm?type=command&param=switchscene&idx=%d&switchcmd=%s", idx, "On");
        }
    }

    HTTPGETRequest(buff);
}

static void btn_event_cb(lv_event_t * e)
{
    //lv_event_code_t code = lv_event_get_code(e);
    //lv_obj_t * btn = lv_event_get_target(e);
    //int *d = (int*)lv_event_get_param(e);
    Device * d2 = (Device *)lv_event_get_user_data(e);

    #ifdef FASTCLIC
        if ((d2->type == TYPE_PUSH) || (d2->type == TYPE_LIGHT) || (d2->type == TYPE_SWITCH) || (d2->type == TYPE_PLUG))
        {
            char buff[256] = {};
            lv_snprintf(buff, 256, "/json.htm?type=command&param=switchlight&idx=%d&switchcmd=%s", d2->idx, "Toggle");
            HTTPGETRequest(buff);
            return;
        }
    #endif
    if (d2->type == TYPE_PAGE) {                                // Clicked on a page button?
        unsigned int pagePtr = -d2->idx -1;                     // Get back to page index (0 - PAGES -1)
        if (pagePtr < PAGES) {                                  // Withion range?
            navigation_screen(checkAdminRights(pagePtr + HOMEPAGE_PANEL, GetActivePanel()));
        }
        return;
    }
    
    //syslog.printf("Clic sur boutton: %d", * btn_no);
    Select_deviceMemorised(d2);
}

static void Widget_button(lv_obj_t* panel, char* desc, int x, int y, int w, int h, lv_color_t color, Device *d, const lv_img_dsc_t* icon, uint8_t long_text)
{
    /*Create a container with ROW flex direction*/
    lv_obj_t * Button_icon = lv_obj_create(panel);
    lv_obj_set_size(Button_icon, w, h);
    //lv_obj_align(Button_icon, LV_ALIGN_CENTER, x, y);
    lv_obj_set_pos(Button_icon, x, y);
    lv_obj_add_style(Button_icon, &style_shadow, LV_PART_MAIN);
    //lv_obj_set_drag(Button_icon, false);
    //lv_obj_set_flex_flow(Button_icon, LV_FLEX_FLOW_ROW);
    lv_obj_clear_flag( Button_icon, LV_OBJ_FLAG_SCROLLABLE );                                // Remove scrollbar
    //lv_obj_set_style_pad_all(Button_icon, 0, 0);                                           // Remove padding
    lv_obj_add_event_cb(Button_icon, btn_event_cb, LV_EVENT_CLICKED, (void *)d);             // Assign a callback to the button

    lv_obj_t *img = lv_img_create(Button_icon);
    //lv_img_set_src(img, LV_SYMBOL_OK "Accept");
    lv_img_set_src(img, icon);
    //lv_img_set_zoom(img,512); // Work only for 256 color image or any non True color
    lv_obj_align(img, LV_ALIGN_TOP_MID , 0, -10);
    //lv_obj_set_size(img, Size_icon, Size_icon);
    lv_obj_set_style_img_recolor_opa(img, 50, 0);

    // Display a "on" icon
    if (d->type < TYPE_SWITCH)
    {   
        if (d->data && (strcmp(d->data, "On") == 0 || strcmp(d->data, "Open") == 0))
        {
            //lv_obj_set_style_img_recolor(img, color, 0);
            lv_obj_t * label = lv_label_create(Button_icon);
            lv_obj_set_style_text_color(label, color, 0);
#if DEVICE_SIZE == 1
            lv_obj_align_to(label, img,  LV_ALIGN_OUT_RIGHT_BOTTOM, 4, 0);
#else
            lv_obj_align_to(label, img,  LV_ALIGN_OUT_RIGHT_BOTTOM, 10, 0);
#endif

            //lv_obj_set_style_border_width(label, 5, 0); // To make it visible
            lv_label_set_text(label, d->data);
            lv_obj_set_style_img_recolor(img, color, 0);    // Use given color
        }
        else {
            #ifdef DIM_OFF_ICONS
                lv_obj_set_style_img_recolor(img, ICON_GREYED_COLOR, 0);  // Set color to grey
            #else
                lv_obj_set_style_img_recolor(img, color, 0);    // Use given color
            #endif
        }
    }
    else
    {
        lv_obj_set_style_img_recolor(img, color, 0);    // Use given color
    }

#if 0
    // Display a open/clode state for covering
    if (d->type == TYPE_BLINDS)
    {
        lv_obj_t * label = lv_label_create(Button_icon);
        lv_obj_set_style_text_color(label, color, 0);
        lv_obj_align_to(label, img,  LV_ALIGN_OUT_RIGHT_BOTTOM, 0, 0);
        if (strcmp(d->data, "Closed") == 0)
        {
            lv_label_set_text(label, " Closed");
        }
        else if (strcmp(d->data, "Open") == 0)
        {
            lv_label_set_text(label, " Open");
        }
        else
        {
            lv_label_set_text_fmt(label, " %d %%",d->level );
        }
    }
#endif

    /*Create description*/
    lv_obj_t * label2 = lv_label_create(Button_icon);               /*Add a label to the button*/
    lv_label_set_long_mode(label2, long_text);
    lv_obj_set_style_text_font(label2, &small_font, 0);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, 0);
    //lv_label_set_recolor(label2, true);                           /*Activate coloring*/
    lv_label_set_text(label2, desc);                                /*Set the labels text*/
    //lv_obj_center(label2);
    //lv_obj_set_size(label2, w-10, 30);
    lv_obj_set_width(label2, w);
    lv_obj_align_to(label2, Button_icon,  LV_ALIGN_BOTTOM_MID, 0, 10); 

}

static void Widget_sensor(lv_obj_t* panel, char* desc, char* value, int x, int y, int w, int h, lv_color_t color, Device *d, const lv_img_dsc_t *icon, uint8_t long_text)
{

    /*Create a container*/
    lv_obj_t * Button_icon = lv_obj_create(panel);
    lv_obj_set_size(Button_icon, w, h);
    //lv_obj_align(Button_icon, LV_ALIGN_CENTER, x, y);
    lv_obj_set_pos(Button_icon, x, y);
    lv_obj_add_style(Button_icon, &style_shadow, LV_PART_MAIN);
    lv_obj_clear_flag( Button_icon, LV_OBJ_FLAG_SCROLLABLE );
    //lv_obj_set_style_pad_all(Button_icon, 0, 0);
    lv_obj_add_event_cb(Button_icon, btn_event_cb, LV_EVENT_CLICKED, (void *)d);              /*Assign a callback to the button*/
    //lv_obj_add_event_cb(Button_icon,button_draw_event_cb,LV_EVENT_DRAW_PART_END,NULL); // To bypass drawing

    /*Create icon*/
    lv_obj_t *img = lv_img_create(Button_icon);
    //lv_img_set_src(img, LV_SYMBOL_OK "Accept");
    lv_img_set_src(img, icon);
    //lv_img_set_zoom(img,200);                         // Not working for this image type
    lv_obj_align(img, LV_ALIGN_TOP_LEFT , -10, -10);
    //lv_obj_set_size(img, Size_icon, Size_icon);
    lv_obj_set_style_img_recolor_opa(img, 50, 0);
    lv_obj_set_style_img_recolor(img, color, 0);

     /*Create Value*/
     // Does _local_ is working here ?
    lv_obj_t * label = lv_label_create(Button_icon);
    lv_obj_set_style_text_font(label, &big_font_bold, 0);
    #ifdef DIM_OFF_ICONS
        if (d->data && (strcmp("Off", d->data) == 0) || (strcmp("Closed", d->data) == 0))
        {
            lv_obj_set_style_text_color(label, ICON_GREYED_COLOR, 0);  // Set color to grey
        }
        else
        {
            lv_obj_set_style_text_color(label, color, 0);
        }
    #else
        lv_obj_set_style_text_color(label, color, 0);
    #endif
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
#if DEVICE_SIZE == 1
    lv_obj_set_height(label, 30);
    lv_obj_set_width(label, w /2);
#else
    lv_obj_set_height(label, 57);
    lv_obj_set_width(label, 2* w /3);
#endif
    lv_obj_align_to(label, img,  LV_ALIGN_OUT_RIGHT_TOP, 0, 0);
    //lv_obj_set_style_border_width(label, 5, 0); // To make it visible
    lv_label_set_text(label, value);

    /*Create description*/
    lv_obj_t * label2 = lv_label_create(Button_icon);
    lv_label_set_long_mode(label2, long_text);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label2, &small_font, 0);
    lv_label_set_text(label2, desc);
    //lv_obj_set_size(label2, w-10, 30);
    lv_obj_set_width(label2, w);
    lv_obj_align_to(label2, Button_icon,  LV_ALIGN_BOTTOM_MID, 0, 10); 
}

static void Widget_text(lv_obj_t* panel, char* desc, char* value, int x, int y, int w, int h, lv_color_t color, Device *d, const lv_img_dsc_t *icon, uint8_t long_text)
{

    /*Create a container*/
    lv_obj_t * Button_icon = lv_obj_create(panel);
    lv_obj_set_size(Button_icon, w, h);
    lv_obj_set_pos(Button_icon, x, y);
    lv_obj_add_style(Button_icon, &style_shadow, LV_PART_MAIN);
    lv_obj_clear_flag( Button_icon, LV_OBJ_FLAG_SCROLLABLE );
    lv_obj_add_event_cb(Button_icon, btn_event_cb, LV_EVENT_CLICKED, (void *)d);              /*Assign a callback to the button*/

     /*Create Value*/
    lv_obj_t * label = lv_label_create(Button_icon);
    lv_obj_set_style_text_font(label, &big_font_bold, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_label_set_long_mode(label, long_text);
    //lv_label_set_text(label, value);

    int value_height = 0; // It's the total height for value so "h" (padding alreading removed) minus the description height
    int desc_height = 0;
    lv_point_t textSize;

    //No description for short text (eg time)
    if (strlen(d->data) < 6)
    {
        value_height = h ; // So all the height available
    }
    else
    {
        /*Create description*/
        lv_obj_t * label2 = lv_label_create(Button_icon);
        lv_label_set_long_mode(label2, long_text);
        lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(label2, &small_font, 0);
        lv_label_set_text(label2, desc);
        lv_obj_set_width(label2, w);
        lv_obj_align_to(label2, Button_icon,  LV_ALIGN_BOTTOM_MID, 0, 10);

        //lv_obj_update_layout(label2);   // Recompute all label2 parameters
        // not possible use v_obj_get_y() because there is empty part, it give the label Y coordinate, not the text Y coordinate.
        lv_txt_get_size(&textSize, desc, &small_font, 0, 0, w, LV_TEXT_FLAG_NONE); // Get text size
        desc_height = textSize.y;

        value_height = h - desc_height;

        ////lv_obj_set_style_outline_width(label2, 1, 0);
        ////lv_obj_set_style_outline_color(label2, LV_COLOR_MAKE(0xFF, 0x00, 0x00), 0); ////
    }

    lv_obj_set_size(label, w, value_height);

    // Try to reduce font size to display as much as text as possible
    for (uint8_t i = 0; i < sizeof(fonts) / sizeof(lv_font_t); i++) {
        lv_txt_get_size(&textSize, value, &fonts[i], 0, 0, w, LV_TEXT_FLAG_NONE); // Get text size
        lv_obj_set_style_text_font(label, &fonts[i], 0);    // Set current font
        if (textSize.y <= value_height) {    // Does text fit in label?
            break;  // Don't try other fonts
        }
    }

    if (textSize.y > value_height) { // Dont oversize label if too long
        textSize.y = value_height;
    }
    lv_obj_set_height(label, textSize.y);

    lv_obj_align_to(label, Button_icon,  LV_ALIGN_CENTER, 0, -(desc_height/2)); // Horizontal align for widget
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0); // Horizontal align for text inside the widget
    lv_label_set_text(label, value);
    ////lv_obj_set_style_outline_width(label, 1, 0);
    ////lv_obj_set_style_outline_color(label, LV_COLOR_MAKE(0x00, 0xFF, 0x00), 0);

    #ifdef DEBUG_LVGL
        char name[50];
        lv_snprintf(name, sizeof(name), "Button_icon %d-%d", x, y);
        dumpTreeObject(Button_icon, name, 0, true);
    #endif
}

static void Widget_button_group(lv_obj_t* panel, char* desc, int x, int y, int w, int h, lv_color_t color, int idx, const lv_img_dsc_t* icon, bool state, bool group)
{

    /*Create a container with ROW flex direction*/
    lv_obj_t * Button_icon = lv_obj_create(panel);
    lv_obj_set_size(Button_icon, w, h);
    lv_obj_set_pos(Button_icon, x, y);
    lv_obj_add_style(Button_icon, &style_shadow, LV_PART_MAIN); // Normal style
    lv_obj_add_style(Button_icon, &style_pressed, LV_STATE_PRESSED); // Pressed style
    lv_obj_clear_flag( Button_icon, LV_OBJ_FLAG_SCROLLABLE );         // Remove scrollbar
    //lv_obj_add_flag( Button_icon, LV_OBJ_FLAG_CLICKABLE );
    //lv_obj_add_style(Button_icon, &style_pr, LV_STATE_PRESSED);     // Set a style when pressed

    if (group)
    {
        lv_obj_add_event_cb(Button_icon, btn_event_cb_group, LV_EVENT_VALUE_CHANGED, (void *)idx);
        lv_obj_add_flag(Button_icon, LV_OBJ_FLAG_CHECKABLE);
        if (!state)
        {
            lv_obj_set_style_opa(Button_icon, LV_OPA_50, 0);
            lv_obj_add_state(Button_icon, LV_STATE_CHECKED);
        }
    }
    else
    {
        lv_obj_add_event_cb(Button_icon, btn_event_cb_group, LV_EVENT_CLICKED, (void *)idx);
    }

    lv_obj_t *img = lv_img_create(Button_icon);
    lv_img_set_src(img, icon);
    lv_obj_align(img, LV_ALIGN_TOP_MID , 0, -10);
    lv_obj_set_style_img_recolor_opa(img, 50, 0);
    lv_obj_set_style_img_recolor(img, color, 0);

    /*Create description*/
    lv_obj_t * label2 = lv_label_create(Button_icon);               /*Add a label to the button*/
    lv_label_set_long_mode(label2, LV_LABEL_LONG_WRAP);             /*Break the long lines*/
    lv_obj_set_style_text_font(label2, &small_font, 0);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label2, desc);                                /*Set the labels text*/
    lv_obj_set_width(label2, w);
    lv_obj_align_to(label2, Button_icon,  LV_ALIGN_BOTTOM_MID, 0, 10); 

}

// Display a header on top of page
void loadHeader(lv_obj_t* panel) {
    // Create a container
    lv_obj_t * container = lv_obj_create(panel);
    lv_obj_remove_style_all(container);
    lv_obj_set_size(container, LCD_WIDTH, header_height);
    lv_obj_set_pos(container, 0, 0);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    // Create red style
    static lv_style_t red_style;
    lv_style_init(&red_style);
    lv_style_set_bg_opa(&red_style, LV_OPA_50);
    lv_style_set_bg_color(&red_style, lv_color_hex(0x0000FF));
    lv_style_set_bg_grad_color(&red_style, lv_color_hex(0x0000FF));
    lv_style_set_text_font(&red_style, &small_font);
    lv_style_set_text_opa(&red_style, LV_OPA_100);
    lv_style_set_text_color(&red_style, lv_color_hex(0xFFFFFF));

    // Create green style
    static lv_style_t green_style;
    lv_style_init(&green_style);
    lv_style_set_bg_opa(&green_style, LV_OPA_50);
    lv_style_set_bg_color(&green_style, lv_color_hex(0x00FF00));
    lv_style_set_bg_grad_color(&green_style, lv_color_hex(0x00FF00));
    lv_style_set_text_font(&green_style, &small_font);
    lv_style_set_text_color(&green_style, lv_color_hex(0x000000));
    lv_style_set_text_opa(&green_style, LV_OPA_100);

    // WiFi label
    wifi_label = lv_label_create(container);
    lv_obj_remove_style_all(wifi_label);
    lv_obj_add_style(wifi_label, WiFi.isConnected()? &green_style : &red_style, LV_PART_MAIN);
    lv_label_set_long_mode(wifi_label, LV_LABEL_LONG_CLIP);
    const char* wifiText = " WiFi ";
    lv_label_set_text(wifi_label, wifiText);
    lv_obj_align_to(wifi_label, NULL, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_update_layout(wifi_label);

    // Domoticz label
    domoticz_label = lv_label_create(container);
    lv_obj_remove_style_all(domoticz_label);
    lv_obj_add_style(domoticz_label, WS_Running() ? &green_style : &red_style, LV_PART_MAIN);
    lv_label_set_long_mode(domoticz_label, LV_LABEL_LONG_CLIP);
    const char* domoticzText = " Domoticz ";
    lv_label_set_text(domoticz_label, domoticzText);
    lv_obj_align_to(domoticz_label, NULL, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_update_layout(domoticz_label);

    // User label
    user_label = lv_label_create(container);
    lv_obj_remove_style_all(user_label);
    lv_obj_set_style_text_font(user_label, &small_font, 0);
    size_t remaining_space = lv_obj_get_x(domoticz_label) - (lv_obj_get_width(wifi_label)+10);
    lv_obj_set_width(user_label, remaining_space);
    lv_obj_set_x(user_label, lv_obj_get_width(wifi_label)+5);
    lv_label_set_long_mode(user_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(user_label, getHeaderMessage());
    lv_obj_set_style_text_align(user_label, LV_TEXT_ALIGN_CENTER, 0);
}

void widget_panel_init(lv_obj_t* panel, bool dont_load_data)
{
    short x,y;
    short cx,cy;
    short i = 0;

    if (!dont_load_data) Init_data_widget_page();

    setHeaderHeight();
    if (global_config.addHeader) {
        loadHeader(panel);
    }

    for (y=0; y<TOTAL_ICONY; y=y+1)
    {
        for (x=0; x<TOTAL_ICONX; x=x+1)
        {
            const lv_color_t device_color = Getcolor(myDevices[i].type);
            const lv_img_dsc_t *icon = Geticon(myDevices[i].type);
            int Size_w = int(LCD_WIDTH / TOTAL_ICONX) -  TOTAL_OFFSET_X;
            int Size_h = (int(LCD_HEIGHT - header_height) / TOTAL_ICONY) - TOTAL_OFFSET_Y;
        
            cx = TOTAL_OFFSET_X / 2 + (Size_w + TOTAL_OFFSET_X) * x;
            cy = (TOTAL_OFFSET_Y / 2 + (Size_h + TOTAL_OFFSET_Y) * y) + header_height;

            int Widget_w = (int(LCD_WIDTH / TOTAL_ICONX) * myDevices[i].width) -  TOTAL_OFFSET_X;
            int Widget_h = (int((LCD_HEIGHT - header_height) / TOTAL_ICONY) * myDevices[i].height) - TOTAL_OFFSET_Y;

            switch (myDevices[i].type)
            {
                case TYPE_UNUSED:  // Not used device
                break;
                case TYPE_TEMPERATURE:
                case TYPE_HUMIDITY:
                case TYPE_CONSUMPTION:
                case TYPE_POWER:
                case TYPE_SWITCH_SENSOR:
                case TYPE_LUX:
                case TYPE_WEIGHT:
                case TYPE_RAIN:
                case TYPE_UV:
                case TYPE_WIND:
                case TYPE_VALUE_SENSOR:
                case TYPE_SETPOINT:
                case TYPE_THERMOSTAT:
                case TYPE_AIR_QUALITY:
                case TYPE_PERCENT_SENSOR:
                {
                    Widget_sensor(panel, myDevices[i].name, myDevices[i].data,
                        cx, cy,
                        Widget_w, Widget_h, 
                        device_color, &myDevices[i], icon, myDevices[i].longText);
                }
                break;
                case TYPE_TEXT:
                {
                    Widget_text(panel, myDevices[i].name, myDevices[i].data,
                        cx, cy,
                        Widget_w, Widget_h, 
                        device_color, &myDevices[i], icon, myDevices[i].longText);
                }
                break;
                case TYPE_UNKNOWN: // Unknown type
                case TYPE_SWITCH:
                case TYPE_SPEAKER:
                case TYPE_SELECTOR:
                case TYPE_DIMMER:
                case TYPE_PLUG:
                case TYPE_COLOR:
                case TYPE_LIGHT:
                case TYPE_BLINDS:
                case TYPE_PUSH:
                case TYPE_WARNING: // This one is a sensor, but too much text to be displayed on homepage
                case TYPE_PAGE:
                {
                    Widget_button(panel, myDevices[i].name,
                        cx, cy,
                        Widget_w, Widget_h, 
                        device_color, &myDevices[i], icon, myDevices[i].longText);
                }
                break;
                default:
                    syslog.printf("Undefined widget for HomePage: %d\n", myDevices[i].type);
                break;
            }

            i++;
        }
    }
}

struct _Group
{
    bool scene;
    bool on;
};

void group_panel_init(lv_obj_t* panel)
{
    //Hide scrollbar
    lv_obj_set_scrollbar_mode(panel, LV_SCROLLBAR_MODE_OFF);

    JsonDocument doc;

#ifdef OLD_DOMOTICZ
    if (!HTTPGETRequestWithReturn("/json.htm?type=scenes", &doc)) return;
#else
    if (!HTTPGETRequestWithReturn("/json.htm?type=command&param=getscenes", &doc)) return;
#endif

    JsonArray JS;
    JS = doc["result"];

    if (JS.isNull())
    {
        syslog.println("Json not available\n");
        return;
    }
    
    short x = 0, y = 0;
    short cx,cy;
    int idx = 0;
    const char *name;
    const char *type;
    const char *status = nullptr;
    lv_color_t device_color;
    
    int Size_w = int(LCD_WIDTH/TOTAL_ICONX) -  TOTAL_OFFSET_X;
    int Size_h = int((LCD_HEIGHT - header_height) /TOTAL_ICONY) - TOTAL_OFFSET_Y;

    for (auto i : JS)
    {
        cx = TOTAL_OFFSET_X / 2 + (Size_w + TOTAL_OFFSET_X) * x;
        cy = (TOTAL_OFFSET_Y / 2 + (Size_h + TOTAL_OFFSET_Y) * y) + header_height;

        name = i["Name"];
        //if (i.containsKey("idx")) idx = atoi(i["idx"]);
        idx = i["idx"].as<int>();

        device_color = lv_color_make(0xFF, 0x2F, 0x2F);
        if (strcmp(i["Type"], "Group") == 0) device_color = lv_color_make(0x2F, 0x2F, 0xFF);

        Widget_button_group(panel, (char*)name, cx, cy, Size_w , Size_h, device_color, idx, Geticon(TYPE_LIGHT), strcmp(i["Status"], "On") == 0,  strcmp(i["Type"], "Group") == 0);

        x += 1;
        if (x >= TOTAL_ICONX)
        {
            x = 0;
            y += 1;
        }
        if (y >= TOTAL_ICONY) break;
    }

}

void Update_scene_data(void)
{
#ifndef NO_GROUP_PAGE
    RefreshScenePanel();
#endif
}
