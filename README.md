Small project to control your home-automation using Domoticz and a CYD (Cheap touchscreen).

There is a video here https://www.youtube.com/watch?v=1Lc6MlZjePM

## Description   

To make short I was searching a small wall mounted touchscreen to control my home, with low consumption enough to be powered all the time.   
It use Wifi connection to connect directly to domoticz, to ask information and use the websocket connection to have real time event, so nothing to add. Just power the device using USB, give the Domoticz IP the WiFi password and it's all.   
The project is still WIP so domes settings are hard coded on the device, for example which one devices will be displayed on the homepage, but it already work in stand alone mode.   

<p align="center">
  <img src="https://github.com/Smanar/Ressources/blob/main/pictures/CYD_1.jpg">
</br>
  <img src="https://github.com/Smanar/Ressources/blob/main/pictures/Display_4x4_level.jpg">
</br>
  <img src="https://github.com/Smanar/Ressources/blob/main/pictures/domoticz_dashboard.jpg">
</p>

You can found more recent captures on the official topic here https://www.domoticz.com/forum/viewtopic.php?t=41232


## Installation   

There is different way to install the code on the device, but I think this one is the easier.   

- Buy a CYD on Ali Express, you can found different one, different size, different form, different technologies, you can found domes of them here https://github.com/rzeldent/platformio-espressif32-sunton
- Install device drivers, for example here https://www.wch-ic.com/downloads/CH341SER_EXE.html   
- Download Visual Studio Code https://code.visualstudio.com/    
- Install PlatformIO on it https://docs.platformio.org/en/latest/integration/ide/vscode.html#installation   
- Download the project, extract the folder, and open it with Visual Studio Code. Open the complete folder.   
- Take a look in the platformio.ini file (you can found useful information/setting in it).   
- Select your device. The project is configured by default for the 2432S028R, you can select other tested hardware in the platformio.ini file, on the [platformio] part, just comment the previous one and uncomment your hardware. You can add too unsupported device with some file modifications, or give me information about it, I can try to add it.   
- ???
- Just launch a compilation (Build) and upload (Upload) the code on the device using the USB cable. Don't forget to press the button (Boot) on the device to autorise the action. You just need to use icons on the application bottom, you don't need to use menus.
- On domoticz, add the device IP to the "trusted network" (else it will be blocked). The project works fine on port 8080 but not sure on 443.   
- On first launch, configure the Wifi, the domoticz IP and port, and on setting select the devices you want o display on the Homepage. If you haven't used a configuration file or hardcoded the settings.   

## Settings   

The project is still WIP so some settings are still hard coded.   
Domes settings depend of hardware, tell me your hardware, I will search values to edit.   

There are 4 ways to configure the software settings (WiFi, device id...):   
- Can use the option FORCE_CONFIG and use hardcoded setting here https://github.com/Smanar/CYD-Domoticz-Remote/blob/main/src/main.cpp#L66
- You can start the device and configure setting using the GUI.
- You can use a personnal_settings.h file placed on the project with your settings.
- You can edit data/settings.json and download it using PlatformIO "Upload Filesystem Image"

By default, domoticz default devices displayed on Homepage will be 1,2,3,4,5,6,7,8,9 so you need to change them on the application setting panel.   

For the hardware part (according to your device) mains settings are in the file platformio.ini, by default the project is configured for the esp32-2432S028R

``` 
	#-DFORCE_CONFIG # Enable or disable the forced network configuration.
	-DFORCECALIBRATE=false # Reset the calibration at every restart, used to reset it after a config change.
	#-DOLD_DOMOTICZ # If you are using older Domoticz version < 2023.2
	-DPAGES=1 # Count of home pages
	-DFASTCLIC # Enable 1 click action for some widget
	#-DNO_INFO_PAGE # Disable the Info panel
	#-DNO_GROUP_PAGE # Disable the Group/scene panel
	#-DFONT_TO_USE=1 # 1=Standard 2=Custom 3=French, See fonts paragraph
	-DHIDE_PASSWORD # Hide password input (else show it)
	#-DAUTO_BRIGHTNESS
	-DDIM_OFF_ICONS # Change Off/Closed devices icons to grey
	-DLIGHTWS # Only possible for version > 16088, decrease WS requests.
	-DPUSHOTA # To enable PUSH OTA (Don't enable both OTA)
	#-DPULLOTA # To enable PULL OTA (Don't enable both OTA)
	#-DCORE_DEBUG_LEVEL=5 # To enable debug on serial for libraries and core
	#-DLV_USE_SNAPSHOT=1 # Enable to take screen snapshots (will fail on non PRAM devices)
	#-DDEBUG_LVGL # Used to internally debug LGVL
	#-DINTERACTION # To enable remote interaction with panel
	#-DNOT_CONNECTED_MAX_MINUTES=2 # Wait 2 minutes in case of connection lost before rebooting
```
You have by default only one widget page, but you can add more without problem.   
- Positive number will be widget ID
- Negative number will be widget page.
for example
``` 
  "pages": [
    {
      "name": "Page 1",
      "number": 1,
      "idx": [
        122,
        75,
        16,
        36,
        28,
        -2,
        63,
        90,
        145
      ]
    },
    {
      "name": "Page 2",
      "number": 2,
      "idx": [
        12,
        75,
        16,
        36,
        28,
        -1,
        63,
        0,
        0
      ]
    }
  ]
``` 

## Larger widgets
You can enlarge (usually text but not necessarily) widgets and/or set the long text display mode.

To do this, you have yo replace numerical IDX in previous page description by a JSON code like:
``` 
  "pages": [
    {
      "name": "Home",
      "isProtected": false,
      "number": 1,
      "idx": [
        352,
        353,
        354,
        355,
        356,
        357,
        358,
        -3,
        256,
        132,
        {"idx": 499, "width": 1, "height": 2, "longText": "circular"},
        0,
        {"idx": 500, "width": 2, "height": 1, "longText": "dot"},
        0,
        0,
        -2
      ]
    }
  ]
```
JSON format is:
```
   {"idx": 499, "width": 1, "height": 2, "longText": "circular"},
```

Where:
    - idx is Domoticz device IDX (or page number) to use
    - width and height are multipliers of standard widgets (default to 1)
    - longText indicates how to treat text larger than widget width (default to "wrap"):
        - "wrap": wrap text on multiple lines,
        - "dot": add "..." at end of visible text,
        - "scroll": scroll text back and forth,
        - "circular": scroll text continuously,
        - "clip": cut text to visible length.

Note that almost no checks are done, so you can overwrite widget by another one, or make a widget that won't be fully (or not at all) displayed on screen. You've been warned!

## Page protection
You can protect any page from unauthorized access. When a protection password is defined in settings, user will have to provide this password to be allowed accessing the page. Page validation or rejection is kept for 30 seconds.

## OTA
There are 2 options for OTA: PUSHOTA and PULLOTA.You can enable one of them or nothing (not both ofc).

- PUSHOTA Enable the OTA in PUSH mode, it mean there is a webserver that run permanently, you can access it using /update as URL.
- PULLOTA can be used using the GUI, on the device itself, using the first tab, it will download itself the new firmware, but for the moment the URL is hardcoded. https://github.com/Smanar/CYD-Domoticz-Remote/blob/main/src/core/ota.cpp#L15

## Webserver
If you have enabled PUSHOTA, you will be able to use the on board webserver for:   
- Update the device firmware.   
- Download or upload the configuration using a JSON file.
- Reset the device.
- Get some information.   

## Tested devices, working natively
- esp32-2432S028R
- esp32-2432S024C
- esp32-E32S3RGB43
- esp32-4848S040
- esp32-8048S043C
- esp32-8048S070C
- esp32-ZX7D00CE01S
- esp32-2432S024R
- esp32-8048S050C
- esp32-JC2432W328
- esp32-S3TOUCHLCD7 (WaveShare ESP32S3 Touch LCD 7)

## Fonts
It's possible to select 3 Fonts:
- 1=Standard : The default font.   
- 2=Custom : Here you can create you own, can share it too.
- 3=French : A custom French font, including all French accented characters.

## User extensions
One may want to connect some local devices to the panel (like temperature probe or RFID reader), and implement specific code to interact with it.

This is possible creating an "extension" folder to src folder, and creating:
- an "userExtension.h" file to make routines/functions definition,
- an "userExtension.cpp" file to define data and extend setup code with "userSetup()" call and loop code with "extensionLoop()" call.

You'll find examples in "examples/extensions" folder.

These will be automatically compiled with "main.cpp" code, if present.

## Interaction with panel:

Remote systems can display messages to panel, and optionally ask for user input.

<p align="center">
  <img src="https://github.com/Smanar/Ressources/blob/main/pictures/interaction_dashboard.jpg" alt="interaction dashboard">
</p>

To include interaction code into panel, you need to request it by defining "-DINTERACTION " in platformio.ini

Communication is done through JSON data exchanged using a couple of Domoticz text devices.

Commands are read into "Command IDX" Domoticz text device, while responses are written to "Response IDX" device.

They both are set to zero, meaning "not used".

JSON request contains the following fields:
- "type": "ask", mandatory
- "title": "xxx", default = "No title given", contains message windows title
- "message": "xxx", default "No message given", contains message to display, can include <cr> to display multiple lines
- "timeOut": nn, default = 10, seconds to wait for user input, 0 = infinite
- "responseType":, indicates response type, default to empty meaning no response, can be either:
  - "string" to get a string response
  - "number" to get an integer answer
  - {"list": ["list1 text", "list2 text", "list3 text" ...]}, to specify list of options to choose
- {"buttons": ["button1 text", "button2 text", "button3 text" ...]}, to specify buttons to display, default to "{"buttons" : ["Ok"]}"
- "id:" "xxx", to specify id to return, used to discriminate requests, default to empty

JSON answer will be sent on "responseIdx" Domoticz text device (if specified), with following fields:
- "type": "ask"
- "errorText": "xxx", will contain error message, empty else. As of now:
    - Failed to parse interaction: sent JSON can't be parsed (illegal JSON),
    - Illegal 'type': there's no 'type in message, or 'type' is not a string,
    - 'Type' should be 'ask': 'type' is given, but not 'ask",
    - timeout: no response, or response not validated within timeout period,
    - canceled: message box closed using the "x" button on right top.
- "button": "xxx", will contain clicked button text, empty else
- "value": "xxx", will contain given value, empty else
- "id": "xxx", will contain specified "id" in request, empty else

You'll find examples in "examples/interaction" folder.

## Header
You may add a header over widget pages. You just have to enable "Display header" in settings.

When activated, top of screen will display "Wifi" on left and "Domoticz" on right. Color is green when operational, red when broken.

You may also display a message from Domoticz between there 2 indicators. Specify Domoticz text device IDX in "Header IDX" on settings page.

## Actual issues   
- Memory ^^, lot of feature are still in Beta test. For example Domoticz JSON are too big to be handled by the device, it cause problem for chart for example.
- The features available will depend of user devices. The home page will always work, the websocket return too, for the rest IDK. Some JSON are really impressive, can take some Mega for only 5% of data used, and not possible to reduce them, there is no setting in domoticz. I m using a filtering for some of them, it's possible too using smaller requests to have smaller JSON as return, for example this one [https://www.domoticz.com/wiki/Domoticz_ ... 2Fswitche](https://www.domoticz.com/wiki/Domoticz_API/JSON_URL%27s#Get_details_of_all_lights.2Fswitches) but this one don't have data, so it's possible to make a device list, but without information. I will see what to keep or not on usage.   

## Troubleshooting    
- Be sure the device have its IP authorised in the Trusted Networks setting in Domoticz.   
- If you have problem with the Touchpad, you can force a calibration using the parameter -DFORCECALIBRATE=true. Else you will have it only at first launch.
- It's possible to send messages to a SYSLOG server (set its name or IP address into settings page, let it empty if not needed). This could avoid long time behind screen to capture this #!?@ message ;-)
