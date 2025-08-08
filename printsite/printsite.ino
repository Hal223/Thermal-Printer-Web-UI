#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>
#include <Adafruit_Thermal.h>
#include <Adafruit_GFX.h>

// WiFi credentials
const char* ssid = "ESP-Printer-AP";
const char* password = "PrintMe";

// Printer pins
#define PRINTER_TX_PIN 5 // ESP8266 GPIO5 (D1) -> Printer's RX
#define PRINTER_RX_PIN 4 // ESP8266 GPIO4 (D2) -> Printer's TX

// Web server
ESP8266WebServer server(80);

// Software serial for the printer
SoftwareSerial printer_serial(PRINTER_RX_PIN, PRINTER_TX_PIN);
Adafruit_Thermal printer(&printer_serial);

// --- HTML, CSS, and JavaScript for the Web Interface ---
const char PROGMEM INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>ESP Printer</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif; background-color: #f0f2f5; margin: 0; padding: 20px; display: flex; justify-content: center; }
        .container { max-width: 800px; width: 100%; background: white; padding: 25px; box-shadow: 0 4px 12px rgba(0,0,0,0.1); border-radius: 8px; }
        h1 { color: #1c1e21; border-bottom: 1px solid #ddd; padding-bottom: 10px; }
        .section { margin-top: 25px; }
        .print-btn { background-color: #1877f2; color: white; padding: 10px 20px; border: none; cursor: pointer; font-size: 16px; border-radius: 6px; transition: background-color 0.2s; }
        .print-btn:hover { background-color: #166fe5; }
        .print-btn:disabled { background-color: #a0a0a0; cursor: not-allowed; }
        /* Text Editor */
        #editor { border: 1px solid #ccc; border-radius: 6px; padding: 10px; min-height: 120px; outline: none; }
        .ribbon { margin-bottom: 10px; }
        .ribbon button { margin-right: 5px; padding: 5px 10px; border: 1px solid #ccc; background: #f0f0f0; cursor: pointer; border-radius: 4px; }
        /* Image Printer */
        #artboard { position: relative; width: 384px; height: 400px; margin: 15px auto; border: 2px dashed #007bff; background-color: #fdfdfd; overflow: hidden; }
        #canvas { position: absolute; top: 0; left: 0; cursor: grab; }
        #canvas:active { cursor: grabbing; }
        .controls label { display: block; margin-top: 10px; font-weight: bold; }
        input[type="range"] { width: 100%; }
        #image-loader { margin-bottom: 10px; }
    </style>
</head>
<body>
    <div class="container">
        <h1>Todo List Printer</h1>
        <div class="section">
            <div class="ribbon">
                <button onclick="format('bold')"><b>B</b></button>
                <button onclick="format('italic')"><i>I</i></button>
                <button onclick="format('underline')"><u>U</u></button>
            </div>
            <div id="editor" contenteditable="true" placeholder="Type your todo list here..."></div>
            <br>
            <button class="print-btn" onclick="printText()">Print Todo List</button>
        </div>

        <div class="section">
            <h1>Image Printer</h1>
            <input type="file" id="image-loader" accept="image/*">
            <div id="image-controls" style="display:none;">
                <div id="artboard">
                    <canvas id="canvas"></canvas>
                </div>
                <div class="controls">
                    <label>Scale: <span id="scale-val">1.00</span></label>
                    <input type="range" id="scale" min="0.1" max="3" value="1" step="0.05">
                    <label>Rotate: <span id="rotate-val">0</span>&deg;</label>
                    <input type="range" id="rotate" min="0" max="360" value="0" step="1">
                    <label>Gamma: <span id="gamma-val">1.00</span></label>
                    <input type="range" id="gamma" min="0.1" max="3" value="1.0" step="0.05">
                </div>
                <br>
                <button id="print-img-btn" class="print-btn">Print Image</button>
            </div>
        </div>
    </div>

    <script>
        // --- Text Editor ---
        function format(command) { document.execCommand(command, false, null); }
        function printText() {
            var content = document.getElementById('editor').innerHTML;
            fetch('/print-text', { method: 'POST', headers: { 'Content-Type': 'text/html' }, body: content });
        }

        // --- Image Printer ---
        const imageLoader = document.getElementById('image-loader');
        const imageControls = document.getElementById('image-controls');
        const printImgBtn = document.getElementById('print-img-btn');
        const artboard = document.getElementById('artboard');
        const canvas = document.getElementById('canvas');
        const ctx = canvas.getContext('2d', { willReadFrequently: true });

        const scaleSlider = document.getElementById('scale');
        const rotateSlider = document.getElementById('rotate');
        const gammaSlider = document.getElementById('gamma');
        const scaleVal = document.getElementById('scale-val');
        const rotateVal = document.getElementById('rotate-val');
        const gammaVal = document.getElementById('gamma-val');

        let img = new Image();
        let imgState = { x: 0, y: 0, scale: 1, rotation: 0, gamma: 1.0 };
        let isDragging = false;
        let dragStart = { x: 0, y: 0 };

        imageLoader.addEventListener('change', e => {
            const reader = new FileReader();
            reader.onload = event => {
                img.onload = () => {
                    imageControls.style.display = 'block';
                    imgState.x = (artboard.clientWidth - img.width) / 2;
                    imgState.y = (artboard.clientHeight - img.height) / 2;
                    imgState.scale = 1;
                    imgState.rotation = 0;
                    imgState.gamma = 1.0;
                    scaleSlider.value = 1;
                    rotateSlider.value = 0;
                    gammaSlider.value = 1.0;
                    updateLabels();
                    drawAndDither();
                }
                img.src = event.target.result;
            }
            reader.readAsDataURL(e.target.files[0]);
        });
        
        function updateLabels() {
            scaleVal.innerText = parseFloat(imgState.scale).toFixed(2);
            rotateVal.innerText = imgState.rotation;
            gammaVal.innerText = parseFloat(imgState.gamma).toFixed(2);
        }

        scaleSlider.addEventListener('input', e => { imgState.scale = e.target.value; updateLabels(); drawAndDither(); });
        rotateSlider.addEventListener('input', e => { imgState.rotation = e.target.value; updateLabels(); drawAndDither(); });
        gammaSlider.addEventListener('input', e => { imgState.gamma = e.target.value; updateLabels(); drawAndDither(); });

        canvas.addEventListener('mousedown', e => {
            isDragging = true;
            dragStart.x = e.clientX - imgState.x;
            dragStart.y = e.clientY - imgState.y;
            canvas.style.cursor = 'grabbing';
        });
        window.addEventListener('mouseup', () => { isDragging = false; canvas.style.cursor = 'grab'; });
        window.addEventListener('mousemove', e => {
            if (isDragging) {
                imgState.x = e.clientX - dragStart.x;
                imgState.y = e.clientY - dragStart.y;
                drawAndDither();
            }
        });

        function drawAndDither() {
            canvas.width = artboard.clientWidth;
            canvas.height = artboard.clientHeight;
            
            ctx.fillStyle = 'white';
            ctx.fillRect(0, 0, canvas.width, canvas.height);

            ctx.save();
            ctx.translate(imgState.x + (img.width * imgState.scale / 2), imgState.y + (img.height * imgState.scale / 2));
            ctx.rotate(imgState.rotation * Math.PI / 180);
            ctx.scale(imgState.scale, imgState.scale);
            ctx.drawImage(img, -img.width / 2, -img.height / 2);
            ctx.restore();

            floydSteinberg(ctx, canvas.width, canvas.height, imgState.gamma);
        }

        function floydSteinberg(ctx, w, h, gamma) {
            const imageData = ctx.getImageData(0, 0, w, h);
            const data = imageData.data;
            const gs = new Float32Array(data.length / 4);

            // Apply Gamma and Convert to Grayscale
            for (let i = 0; i < data.length; i += 4) {
                const r = 255 * Math.pow(data[i] / 255, gamma);
                const g = 255 * Math.pow(data[i + 1] / 255, gamma);
                const b = 255 * Math.pow(data[i + 2] / 255, gamma);
                gs[i / 4] = (r * 0.299 + g * 0.587 + b * 0.114);
            }

            for (let y = 0; y < h; y++) {
                for (let x = 0; x < w; x++) {
                    const i = y * w + x;
                    const oldPixel = gs[i];
                    const newPixel = oldPixel < 128 ? 0 : 255;
                    const quantError = oldPixel - newPixel;

                    data[i * 4] = data[i * 4 + 1] = data[i * 4 + 2] = newPixel;

                    if (x + 1 < w)              gs[i + 1]         += quantError * 7 / 16;
                    if (x - 1 > 0 && y + 1 < h) gs[i - 1 + w]   += quantError * 3 / 16;
                    if (y + 1 < h)              gs[i + w]         += quantError * 5 / 16;
                    if (x + 1 < w && y + 1 < h) gs[i + 1 + w]   += quantError * 1 / 16;
                }
            }
            ctx.putImageData(imageData, 0, 0);
        }

        printImgBtn.addEventListener('click', () => {
            printImgBtn.disabled = true;
            printImgBtn.innerText = 'Printing...';

            const printerWidth = 384;
            const artboardHeight = artboard.clientHeight;
            const imageData = ctx.getImageData(0, 0, printerWidth, artboardHeight);
            const data = imageData.data;
            
            const bytes = new Uint8Array(printerWidth * artboardHeight / 8);
            let byteIndex = 0;
            for (let y = 0; y < artboardHeight; y++) {
                for (let x = 0; x < printerWidth; x++) {
                    const i = (y * printerWidth + x) * 4;
                    const isBlack = data[i] === 0;
                    if (x % 8 === 0) {
                        bytes[byteIndex] = 0;
                    }
                    if (isBlack) {
                        bytes[byteIndex] |= (1 << (7 - (x % 8)));
                    }
                    if (x % 8 === 7) {
                        byteIndex++;
                    }
                }
            }

            fetch(`/print-bitmap?width=${printerWidth}&height=${artboardHeight}`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/octet-stream' },
                body: bytes
            }).finally(() => {
                printImgBtn.disabled = false;
                printImgBtn.innerText = 'Print Image';
            });
        });
    </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handlePrintText() {
  if (!server.hasArg("plain")) return server.send(400, "text/plain", "Body not received");
  String body = server.arg("plain");
  
  body.replace("<b>", ""); body.replace("</b>", "");
  body.replace("<i>", ""); body.replace("</i>", "");
  body.replace("<u>", ""); body.replace("</u>", "");
  body.replace("<br>", "\n");
  body.replace("<div>", "\n"); body.replace("</div>", "");
  
  printer.println(body);
  printer.feed(2);
  server.send(200, "text/plain", "Printed");
}

void handlePrintBitmap() {
  if (!server.hasArg("plain")) return server.send(400, "text/plain", "Body not received");
  if (!server.hasArg("width") || !server.hasArg("height")) return server.send(400, "text/plain", "Missing dimensions");

  int width = server.arg("width").toInt();
  int height = server.arg("height").toInt();
  
  if (width % 8 != 0) {
    server.send(400, "text/plain", "Width must be a multiple of 8");
    return;
  }

  int len = server.arg("plain").length();
  uint8_t* bitmap = (uint8_t*)malloc(len);
  if (!bitmap) {
    server.send(500, "text/plain", "Memory allocation failed");
    return;
  }

  memcpy(bitmap, server.arg("plain").c_str(), len);

  printer.printBitmap(width, height, bitmap);
  printer.feed(2);
  
  free(bitmap);
  server.send(200, "text/plain", "Bitmap Printed");
}

void setup() {
  Serial.begin(115200);
  printer_serial.begin(9600);
  printer.begin();
  printer.justify('C');
  printer.println(F("Printer Ready http://192.168.4.1"));
  printer.println(F("ESP-Printer-AP | PrintMe"));
  printer.justify('L');
  printer.feed(2);

  WiFi.softAP(ssid, password);
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);
  Serial.print("Connect to WiFi: ");
  Serial.println(ssid);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/print-text", HTTP_POST, handlePrintText);
  server.on("/print-bitmap", HTTP_POST, handlePrintBitmap);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}