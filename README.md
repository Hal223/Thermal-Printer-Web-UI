# ESP8266 Thermal Printer Web UI
This project transforms a standard thermal receipt printer into a smart, network-enabled device powered by an ESP8266. It hosts its own Wi-Fi network and a web-based user interface, allowing any user on the network to print formatted to-do lists and high-quality images directly from their browser.

The web UI features advanced, client-side image processing, including controls for scaling, rotation, and gamma correction. To ensure the best possible print quality, all images are converted to a 1-bit monochrome bitmap using a Floyd-Steinberg dithering algorithm, with a live preview showing exactly what the final print will look like.

Setup & Installation
    Hardware Connection:
    - Connect the ESP8266's GND to the printer's GND.
    - Connect the ESP8266 pin D1 (GPIO5) to the printer's RX pin.
    - Connect the ESP8266 pin D2 (GPIO4) to the printer's TX pin.
    - Power the ESP8266 (usually via USB) and the thermal printer with its dedicated power supply.

    Configure Arduino IDE:
    - Make sure you have the ESP8266 board package installed.
    - Select your specific ESP8266 board from the Tools > Board menu. "LOLIN(WEMOS) D1 R2 & mini"
    - Select your specific port and set permissions if needed `sudo chmod 666 /dev/ttyUSB0`
    - Install the libraries <Adafruit_Thermal.h>, <Adafruit_GFX.h>

    Upload the Code:
    - Open the .ino sketch file in the Arduino IDE.
    - (Optional) You can change the ssid and password for the Wi-Fi network at the top of the file.
    - Upload the sketch to your ESP8266.

How to Use

    - Power On: Turn on the ESP8266 and the thermal printer. The printer will print "Printer Ready".
    - Connect to Wi-Fi: On your computer, phone, or tablet, search for Wi-Fi networks and connect to ESP-Printer-AP. The default password is password.
    - Open the Web Interface: navigate to  http://192.168.4.1

    Print Text:
    - Type your to-do list or notes in the text editor.
    - Click the Print Todo List button.

    Print an Image:
    - Click the Choose File button and select an image from your device.
    - The image will appear in the artboard preview area.
    - Drag the image to position it.
    - Use the Scale, Rotate, and Gamma sliders to adjust the image. The preview will update in real-time to show the final dithered output.
    - When you are happy with the preview, click the Print Image button.