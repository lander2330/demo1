# demo1
ESP32 demo1

This project demonstrates how to use a cell phone, tablet, laptop, or desktop
as a wireless display and remote control for an ESP32 microcontroller.

This program starts a new wifi network named mywifi. Then, it starts the mywebserver web server.
Once both are started, a user on a cell phone, tablet, laptop, or desktop can join
the mywifi network and then use their web browser to navigate to http://mywebserver.local using 
their device as a display device and remote control to the ESP32 microcontroller running this program.

In this demonstration, the web page displayed shows how long the ESP32 microcontroller 
has been running since it was powered on as well as web page controls and buttons so the user
can remotely change the ESP32 onboard RGB LED color and turn it on or off.

The code provided can be easily adapted for other projects to display different
sensor information and remotely control relays, dimmers, motors etc.
