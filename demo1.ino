// Sketch: demo1.ino
// Version: 2025.11.08
// Author: Larry Anderson

// This ESP32 microcontroller program uses a cell phone, tablet, laptop, or desktop
// device as a wireless display and remote control for an ESP32 microcontroller.
// No wires between them, makes it possible to conveniently monitor and control the ESP32
// hardware from a distance of several feet away from the ESP32 microcontroller.

// This program starts a new wifi network. Then, it starts a web server.
// Once both are started, a user on a cell phone, tablet, laptop, or desktop with wifi can join
// the wifi network and then use their web browser to navigate to the web server website using 
// their device as a display device and remote control for the ESP32 microcontroller.
//
// In this program, the web page displayed shows how long the ESP32 microcontroller 
// has been running since it was powered on as well as web page controls and buttons so the user
// can remotely change the ESP32's onboard LED color and turn it on or off.
//
// The code provided can be easily adapted for other projects to display different ESP32 attached
// sensor information and remotely control ESP32 attached relays, dimmers, motors etc. 
//
// Three significant features in this program's implementation include:
//
// 1. This sketch using wifi access mode establishes a new independent wifi network 
// that does not require any connectivity to any other wired or wifi connections 
// such as modems and routers etc. The ESP32 can be running standalone
// high above on a pole, in a boat in the middle of the ocean, or in the desert
// far away from civilization. As long as the ESP32 is within wifi range,
// your cell phone, laptop, tablet, or desktop can connect to the ESP32 wifi 
// network to display ESP32 information and perform as a remote control for it.
//
// 2. Using the multicast domain name system library, makes it possible for
// the web browser user to easily access the web server by entering 
// a simpler name opposed to ip address numbers.
//
// 3. Using the XML request and response protocol between the web browser
// and web server minimizes the volume of data exchanged by the two by 
// eliminating having to send and process an entire web page whenever
// the web browser sends requests to the web server to deliver
// fresh ESP32 information or execute an ESP32 remote control command. 

// include the libraries accessed by this program
#include <Arduino.h>
#include <WiFi.h>                   // wifi library      
#include <ESPAsyncWebServer.h>      // web server library
#include <ESPmDNS.h>                // multicast domain name system library
#include <Adafruit_NeoPixel.h>      // rgb led library 

// define global variables shared by several functions in this program 
AsyncWebServer server(80);
int ledColor = 1;                   // 1=red 2=green 3=blue 4=white
bool ledOn = false;                 // false=off true=on
char runTime[] = "00d:00h:00m:00s"; // days:hours:minutes:seconds

// define variables used to change the esp32 onboard led color
constexpr uint8_t LED_PIN = 8;
constexpr uint8_t NUM_LEDS = 1;
Adafruit_NeoPixel rgbLed(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
struct RGB
    {
    uint8_t r, g, b;
    };
constexpr RGB BLACK = {0, 0, 0};    // use black for off    
constexpr RGB RED = {255, 0, 0};
constexpr RGB GREEN = {0, 255, 0};
constexpr RGB BLUE = {0, 0, 255};
constexpr RGB WHITE = {255, 255, 255}; 

// these dozens of statements below define the initial web server web page sent to the web browser.
// the web page consists of a combination of different web page languages including
// 1. html
// 2. css
// 3. javascript
const char WEBPAGE[] PROGMEM = R"=====(
  <!DOCTYPE html>
  <html lang="en">  
  <head> 
  <title>demo1</title> 
  <meta http-equiv="Cache-control" content="no-cache, no-store, must-revalidate">
  <meta http-equiv="Pragma" content="no-cache"> 
  <meta http-equiv="Expires" content="0">
  <style type="text/css">
  h1 {font-size:40pt;text-align:center;}
  table, th, td {border: 1px solid;}
  table {font-size:32pt;width:80%;background-color:white;color:black;}
  button{font-size:40pt;text-align:center;background-color:silver;width:40%;height:120pt;}
  td {font-size:32pt;text-align:center;width:50%;height:120pt;}   
  .ledColor {font-size:32pt;text-align:center;width:100%;height:120pt;}
  </style>
  </head>
  <body bgcolor=gray onload="update()">
  <center>
  <h1>demo1</h1>
  <br>  
  <center>
  <table>
  <!-- display ESP32 run time showing how long it has been running since it was powered on -->
  <tr>
  <td>Run Time</td>
  <td id="runTimeId"></td>
  </tr>
  <!-- display a listbox that the user can use to select desired onboard ESP32 LED color to be displayed -->
  <tr>
  <td>LED Color</td>
  <td>
  <select id="ledColorId" class="ledColor" onchange="changeColor(this.value)">   
    <option value="1" selected>Red</option>
    <option value="2">Green</option>
    <option value="3">Blue</option>
    <option value="4">White</option>
  </select>
  </td>
  </tr>
  </table>
  <br>
  <br>
  <!-- display buttons the user clicks to turn the onboard ESP32 LED on and off --> 
  <button onclick="buttonClickOff()">Off</button>
  <button onclick="buttonClickOn()">On</button>  
  </center>
  <script>

  <!-- execute when the user initially navigates the web browser to the web server and the web page has finished loading into the web browser --> 
  function update()
    {
    xmlRequest("/update");
    }

  <!-- execute when the user picks a color from the listbox -->  
  function changeColor(value)
    {  
    xmlRequest("/changeColor?value="+value);
    } 

  <!-- execute when the user clicks the off button -->     
  function buttonClickOff()
    {    
    xmlRequest("/buttonClickOff");
    }

  <!-- execute when the user clicks the on button -->  
  function buttonClickOn()
    {  
    xmlRequest("/buttonClickOn");
    }

  <!-- send an xml request to the web server -->  
  function xmlRequest(url)
    {  
    var xhttp = new XMLHttpRequest();     
    xhttp.open("GET", url, true);
    xhttp.onreadystatechange=xmlResponse;       
    xhttp.send();
    }

  <!-- process the xml response sent by the web server to the web browser xml request -->  
  function xmlResponse()
    {
    if (this.readyState == 4 && this.status == 200)
      {  
      <!-- update the web page run time -->  
      var xmlData = this.responseXML;      
      var xmlElement = xmlData.getElementsByTagName("runTimeId");
      var xmlValue = xmlElement[0].firstChild.nodeValue;
      document.getElementById("runTimeId").innerHTML=xmlValue;

      <!-- update the web page listbox background color --> 
      var ledColor = document.getElementById('ledColorId');
      xmlElement = xmlData.getElementsByTagName("ledColorId");
      xmlValue = xmlElement[0].firstChild.nodeValue;
      if (xmlValue == 1)
        ledColor.style.backgroundColor='red';
      else if (xmlValue == 2)
        ledColor.style.backgroundColor='lightgreen';
      else if (xmlValue == 3)
        ledColor.style.backgroundColor='lightblue'; 
      else if (xmlValue == 4)
        ledColor.style.backgroundColor='white';                     
      }      
    }
  </script>
  </body>
  </html>
)=====";

void setup()
  {
  // initialize the ESP32 LED on the Espressif Systems ESP32-C6-DEVKITC-1-N8 Microcontroller rgbLED to black (off)  
  rgbLed.begin();
  setLedColor(BLACK);  

  // start a new wifi network that can be accessed by cell phones, tablets, laptops, or desktops
  IPAddress ip(192, 168, 4, 22);
  IPAddress gateway(192, 168, 4, 9);
  IPAddress subnet(255, 255, 255, 0);  
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(ip, gateway, subnet);
  delay(100);
  WiFi.softAP("mywifi");
  delay(100);

  // execute when the user initially avigates their web browser to the web server
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    request->send_P(200, "text/html", WEBPAGE);
    });           

  // execute immediately after the initial web page is loaded into the users web browser 
  server.on("/update", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    changeLedColor();
    sendResponse(request);           
    });    

  // execute when the user selects a color from the web page listbox
  server.on("/changeColor", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    char value[2];  
    sprintf(value,"%s",request->arg("value"));
    ledColor = atoi(value);
    changeLedColor();
    sendResponse(request);           
    });

  // execute when the user selects the web page off button
  server.on("/buttonClickOff", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    ledOn = false;  
    changeLedColor();  
    sendResponse(request);           
    }); 

  // execute when the user selects the web page on button
  server.on("/buttonClickOn", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    ledOn = true;
    changeLedColor();  
    sendResponse(request);           
    });        

  // start the web server so it is ready to be accessed by a web browser
  server.begin();

  // use the multicast domain name system protocol so a web browser user can access the web server by its name opposed to its ip address 
  MDNS.begin("mywebserver");          // web browser user enters mywebserver.local opposed to 192.168.4.22
  MDNS.addService("http","tcp",80);
  }

// execute about every second to retrieve information delivered and displayed later as responses to future web browser xml requests
void loop()
  {
  getRuntime(runTime);  
  delay(1000); 
  }

// retrieve how long the ESP32 has been running since it was powered on
void getRuntime(char* runTime)
  {
  unsigned long runMillis;
  unsigned long runSeconds;
  unsigned long runMinutes;
  unsigned long runHours;
  unsigned long runDays;  
  runMillis = millis();
  runDays = runMillis / (1000L*60L*60L*24L);
  runMillis = runMillis % (1000L*60L*60L*24L);  
  runHours = runMillis / (1000L*60L*60L);
  runMillis = runMillis % (1000L*60L*60L);
  runMinutes = runMillis / (1000L*60L);
  runMillis = runMillis % (1000L*60L);    
  runSeconds = runMillis / 1000L;
  runMillis = runMillis % 1000L;
  sprintf(runTime,"%02lu%s%02lu%s%02lu%s%02lu%s",runDays,"d:",runHours,"h:",runMinutes,"m:",runSeconds,"s");  
  }  

// have the web server send an xml response back to the user's web browser xml request 
void sendResponse(AsyncWebServerRequest *request)
    {
    char xml[1024];
    char buffer[256];
    strcpy(xml, "<?xml version='1.0'?>\n");
    strcat(xml, "<Data>\n");
    sprintf(buffer, "<runTimeId>%s</runTimeId>\n", runTime);
    strcat(xml, buffer);
    sprintf(buffer, "<ledColorId>%d</ledColorId>\n", ledColor);
    strcat(xml, buffer);    
    strcat(xml, "</Data>\n");
    request->send_P(200, "text/xml", xml);
    }

// change led color based on web browser user input 
void changeLedColor()
  {
  if (ledOn == false)
    setLedColor(BLACK);  
  else if (ledColor == 1)
    setLedColor(RED);
  else if (ledColor == 2)
    setLedColor(GREEN);
  else if (ledColor == 3)
    setLedColor(BLUE);
  else if (ledColor == 4)
    setLedColor(WHITE); 
  }    

// set the ESP32's onboard led color
void setLedColor(const RGB& color)
  {
  rgbLed.setPixelColor(0, rgbLed.Color(color.r, color.g, color.b));
  rgbLed.show();
  }

// show my software development environment
// Microsoft Windows 10 
// Arduino IDE 2.3.6
// Board: ESP32C6 Dev Module (specifically Espressif Systems ESP32-C6-DEVKITC-1-N8 Microcontroller)
// Flash Size: 8MB(64Mb)
// Partition Scheme: 8M with spiffs (3MB APP/1.5MB SPIFFS)
// Using library WiFi at version 3.3.0 in folder: C:\Users\larry\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.3.0-alpha1\libraries\WiFi 
// Using library Networking at version 3.3.0 in folder: C:\Users\larry\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.3.0-alpha1\libraries\Network 
// Using library ESP Async WebServer at version 3.7.7 in folder: C:\Users\larry\OneDrive\Documents\Arduino\libraries\ESP_Async_WebServer 
// Using library FS at version 3.3.0 in folder: C:\Users\larry\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.3.0-alpha1\libraries\FS 
// Using library Async TCP at version 3.4.0 in folder: C:\Users\larry\OneDrive\Documents\Arduino\libraries\Async_TCP 
// Using library ESPmDNS at version 3.3.0 in folder: C:\Users\larry\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.3.0-alpha1\libraries\ESPmDNS 
// Using library Adafruit NeoPixel at version 1.12.5 in folder: C:\Users\larry\OneDrive\Documents\Arduino\libraries\Adafruit_NeoPixel   
  