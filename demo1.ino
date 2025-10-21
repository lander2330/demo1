// Sketch: demo1.ino
// Version: 2025.10.21
// Author: Larry Anderson

// This project demonstrates how to use a cell phone, tablet, laptop, or desktop
// as a wireless display and remote control for an ESP32 microcontroller.

// This program starts a new wifi network named mywifi. Then, it starts the mywebserver web server.
// Once both are started, a user on a cell phone, tablet, laptop, or desktop can join
// this mywifi network and then use their web browser to navigate to this mywebserver website using 
// their device as a display device and remote control to the ESP32 microcontroller running this program.
//
// In this demonstration, the web page displayed shows how long the ESP32 microcontroller 
// has been running since it was powered on as well as web page controls and buttons so the user
// can remotely change the ESP32 onboard RGB LED color and turn it on or off.
//
// The code provided can be easily adapted for other projects to display different
// sensor information and remotely control relays, dimmers, motors etc.  

#include <Arduino.h>

#include <WiFi.h>                 // wifi library      
#include <ESPAsyncWebServer.h>    // web server library
#include <ESPmDNS.h>              // multicast domain name system library 

AsyncWebServer server(80);

int ledColor = 1;
bool ledOn = false;
char runTime[] = "00d:00h:00m:00s"; 

#include <Adafruit_NeoPixel.h>
constexpr uint8_t LED_PIN = 8;
constexpr uint8_t NUM_LEDS = 1;
Adafruit_NeoPixel rgbLed(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

struct RGB
    {
    uint8_t r, g, b;
    };
constexpr RGB BLACK = {0, 0, 0};
constexpr RGB RED = {255, 0, 0};
constexpr RGB GREEN = {0, 255, 0};
constexpr RGB BLUE = {0, 0, 255};
constexpr RGB WHITE = {255, 255, 255}; 

const char WEBPAGE[] PROGMEM = R"=====(
  <!DOCTYPE html>
  <html lang="en">  
  <head> 
  <title>demo1</title> 
  <meta http-equiv="Cache-control" content="no-cache, no-store, must-revalidate">
  <meta http-equiv="Pragma" content="no-cache"> 
  <style type="text/css">
  h1 {font-size:40pt;text-align:center;}
  table, th, td {border: 1px solid;}
  table {font-size:32pt;width:80%;background-color:white;color:black;}
  button{font-size:40pt;text-align:center;background-color:silver;width:40%;height:120pt;}
  td {font-size:32pt;text-align:center;width:50%;height:120pt;}   
  .ledColor {font-size:32pt;text-align:center;width:100%;height:120pt;}
  </style>
  </head>
  <body bgcolor=gray onload="updateWebpage()">
  <center>
  <h1>demo1</h1>
  <br>  
  <center>
  <table>
  <tr>
  <td>Run Time</td>
  <td id="runTimeId"></td>
  </tr>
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
  <button onclick="buttonClickOff()">Off</button>
  <button onclick="buttonClickOn()">On</button>  
  </center>
  <script>
  function updateWebpage()
    {
    xmlRequest("/update");
    }
  function changeColor(value)
    {  
    xmlRequest("/changeColor?value="+value);
    }    
  function buttonClickOff()
    {    
    xmlRequest("/buttonClickOff");
    }
  function buttonClickOn()
    {  
    xmlRequest("/buttonClickOn");
    }
  function xmlRequest(url)
    {  
    var xhttp = new XMLHttpRequest();     
    xhttp.open("GET", url, true);
    xhttp.onreadystatechange=xmlResponse;       
    xhttp.send();
    }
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
  rgbLed.begin();
  setLedColor(BLACK);  

  // start a new wifi network named mywifi that can be accessed by cell phones, tablets, laptops, and desktops
  IPAddress ip(192, 168, 4, 22);
  IPAddress gateway(192, 168, 4, 9);
  IPAddress subnet(255, 255, 255, 0);  
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(ip, gateway, subnet);
  delay(100);
  WiFi.softAP("mywifi");
  delay(100);

  // web server event when user navigates their web browser to http://mywebserver.local or http://192.168.4.22
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    request->send_P(200, "text/html", WEBPAGE);
    });           

  // web server event immediately after WEBPAGE is loaded into the users web browser 
  server.on("/update", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    changeLedColor();
    sendResponse(request);           
    });    

  // web server event when the user selects a color from the webpage listbox containing led color choices
  server.on("/changeColor", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    char value[2];  
    sprintf(value,"%s",request->arg("value"));
    ledColor = atoi(value);
    changeLedColor();
    sendResponse(request);           
    });

  // web server event when the user selects the webpage off button
  server.on("/buttonClickOff", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    ledOn = false;  
    changeLedColor();  
    sendResponse(request);           
    }); 

  // web server event when the user selects the webpage on button
  server.on("/buttonClickOn", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    ledOn = true;
    changeLedColor();  
    sendResponse(request);           
    });        

  // start this web server that can be accessed by a web browser
  server.begin();

  // use multicast domain name system protocol so web browser user can enter http://mywebserver.local in place of http://192.168.4.22 
  MDNS.begin("mywebserver");
  MDNS.addService("http","tcp",80);
  }

// about every second, retrieve information that will be displayed later in web browser update requests
void loop()
  {
  getRuntime(runTime);  
  delay(1000); 
  }

// retrieve how many milliseconds the ESP32 has been running since it was powered on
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

// the web server sends an xml response back to the user's web browser xml request 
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

// set the ESP32 onboard rgb led color
void setLedColor(const RGB& color)
  {
  rgbLed.setPixelColor(0, rgbLed.Color(color.r, color.g, color.b));
  rgbLed.show();
  }

// Development Environment: Arduino IDE 2.3.6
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
  