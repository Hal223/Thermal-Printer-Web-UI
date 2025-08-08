// Required libraries
#include "SoftwareSerial.h"
#include "Adafruit_Thermal.h"

// This line includes your custom image data.
// Ensure the .h file is in the same folder as this sketch.
#include "image_data.h"

// --- Hardware Pin Configuration ---
// Define the pins you connected the printer to.
// Adjust these values for your specific microcontroller board.

// For an ESP8266 Board (NodeMCU, Wemos D1 Mini, etc.)
#define PRINTER_TX_PIN 5 // ESP8266 GPIO5 (D1) -> Connect to Printer's RX pin
#define PRINTER_RX_PIN 4 // ESP8266 GPIO4 (D2) -> Connect to Printer's TX pin

/*
// For an Arduino Uno / Nano
#define PRINTER_TX_PIN 6 // Arduino Pin 6 -> Connect to Printer's RX pin
#define PRINTER_RX_PIN 5 // Arduino Pin 5 -> Connect to Printer's TX pin
*/

// --- Object Initialization ---
// Set up a new serial port for the printer.
SoftwareSerial printerSerial(PRINTER_RX_PIN, PRINTER_TX_PIN);
// Pass that serial port to the printer library.
Adafruit_Thermal printer(&printerSerial);


void setup() {
  // NOTE: Some printers require a 1-2 second delay to initialize
  // after power-on. If you get garbled output, uncomment the next line.
  // delay(1500);

  // Start the serial connection to the printer at 9600 baud.
  // This is the most common speed for these printers.
  printerSerial.begin(9600);

  // Initialize the printer library.
  printer.begin();

  // Wake the printer from a sleeping state.
  printer.wake();

  // --- Print the Custom Image ---
  // This function uses the IMAGE_WIDTH, IMAGE_HEIGHT, and image_data variables
  // that were loaded from your "image_data.h" file.
  printer.printBitmap(IMAGE_WIDTH, IMAGE_HEIGHT, image_data);

  // Feed a few blank lines to push the paper out and show the full image.
  printer.feed(3);

  // Put the printer into a low-power state.
  printer.sleep();
}


void loop() {
  // Nothing to do here. The printing action happens only once in setup().
  // The microcontroller will idle after printing is complete.
}