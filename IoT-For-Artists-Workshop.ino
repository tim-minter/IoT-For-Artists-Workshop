/*
 * IoT for Artists - NodeMCU 0.9 Workshop
 * Tim Minter 2026
 * 
 * This sketch allows NodeMCU to be controlled via MQTT from NodeRED
 * Features:
 * - WiFi connection
 * - MQTT client for receiving commands
 * - WS2812/NeoPixel LED strip control
 * - Servo motor control
 * 
 * Required Libraries:
 * - ESP8266WiFi
 * - ESP8266WiFiMulti (for reliable WiFi connections)
 * - PubSubClient
 * - Adafruit_NeoPixel
 * - Servo (ESP8266 version)
 */

#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <PubSubClient.h>
#include <Adafruit_NeoPixel.h>
#include <Servo.h>

// ========== WiFi Configuration ==========
const char* ssid = "Coachwerks_Building";        // Change to your WiFi network name
const char* password = "dollarcoachwerks"; // Change to your WiFi password

// ========== MQTT Configuration ==========
const char* mqtt_server = "broker.hivemq.com"; // e.g., "192.168.1.100" or "broker.hivemq.com"
const int mqtt_port = 1883;
const char* mqtt_client_id = "nodemcu_artist_workshop6";

// MQTT Topics
const char* topic_leds = "workshop6/leds/command";      // Subscribe: LED control commands
const char* topic_servo = "workshop6/servo/command";    // Subscribe: Servo control commands
const char* topic_status = "workshop6/status";          // Publish: Device status

// ========== Hardware Configuration ==========
#define LED_PIN D4          // GPIO pin for LED strip data (D4 = GPIO2)
#define LED_COUNT 10        // Number of LEDs in your strip (adjust as needed)
#define SERVO_PIN D1        // GPIO pin for servo signal (D1 = GPIO5)

// ========== Global Objects ==========
ESP8266WiFiMulti WiFiMulti;
WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
Servo servo;

// ========== Variables ==========
unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 5000; // Try to reconnect every 5 seconds
unsigned long lastWiFiReconnectAttempt = 0;
const unsigned long wifiReconnectInterval = 30000; // Try WiFi reconnect every 30 seconds
bool wifiConnected = false;

// ========== Setup Function ==========
void setup() {
  Serial.begin(115200);
  
  // Give ESP8266 time to stabilize after power-on/reset
  // This is critical for reliable WiFi initialization on NodeMCU 0.9
  delay(300);
  
  Serial.println("\n\n=== IoT for Artists - NodeMCU Setup ===");
  
  // Initialize LED strip
  strip.begin();
  strip.setBrightness(30); // Set brightness (0-255)
  strip.show(); // Initialize all pixels to 'off'
  
  // Initialize servo
  servo.attach(SERVO_PIN);
  servo.write(90); // Start at center position (0-180 degrees)
  
  // Connect to WiFi
  setup_wifi();
  wifiConnected = (WiFi.status() == WL_CONNECTED);
  
  // Setup MQTT (only if WiFi is connected)
  if (wifiConnected) {
    Serial.println("MQTT setup starting");
    client.setServer(mqtt_server, mqtt_port);
    Serial.println("MQTT server set");
    client.setCallback(mqtt_callback);
    Serial.println("MQTT callback set");
  } else {
    Serial.println("MQTT setup skipped - WiFi not connected");
  }
  
  // Show ready status with LEDs
  showReadyStatus();
  
  Serial.println("Setup complete!");
}

// ========== Main Loop ==========
void loop() {
  // Check and maintain WiFi connection using WiFiMulti
  // WiFiMulti.run() handles reconnection automatically
  if (WiFiMulti.run() != WL_CONNECTED) {
    if (wifiConnected) {
      Serial.println("WiFi connection lost!");
      wifiConnected = false;
    }
    
    // WiFiMulti.run() is called above and handles reconnection
    // Just wait a bit before checking again
    delay(1000);
  } else {
    if (!wifiConnected) {
      wifiConnected = true;
      Serial.println("WiFi connected!");
      Serial.print("IP address: ");
      Serial.println(WiFi.localIP());
    }
  }
  
  // Maintain MQTT connection (only if WiFi is connected)
  if (wifiConnected) {
    if (!client.connected()) {
      unsigned long now = millis();
      if (now - lastReconnectAttempt > reconnectInterval) {
        lastReconnectAttempt = now;
        if (reconnect_mqtt()) {
          lastReconnectAttempt = 0;
        }
      }
    } else {
      client.loop();
    }
  }
  
  delay(10); // Small delay to prevent watchdog issues
}

// ========== WiFi Setup ==========
// Using ESP8266WiFiMulti for reliable connection handling
// This approach is more reliable than WiFi.begin() on NodeMCU 0.9
void setup_wifi() {
  Serial.println();
  Serial.println("=== WiFi Connection Setup ===");
  Serial.print("SSID: ");
  Serial.println(ssid);
  Serial.println();
  
  // Set WiFi mode to Station (client) - must be done before adding APs
  WiFi.mode(WIFI_STA);
  
  // Add the WiFi network to the multi-AP list
  WiFiMulti.addAP(ssid, password);
  
  Serial.print("Waiting for WiFi connection");
  
  // Wait for connection using WiFiMulti.run()
  // This is more reliable than WiFi.begin() + WiFi.status() checks
  while (WiFiMulti.run() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  
  Serial.println();
  Serial.println("✓ WiFi connected successfully!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  Serial.print("RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
  Serial.println();
}

// ========== Print WiFi Status Code ==========
void printWiFiStatus(wl_status_t status) {
  switch (status) {
    case WL_NO_SHIELD:
      Serial.print("WL_NO_SHIELD (No WiFi shield)");
      break;
    case WL_IDLE_STATUS:
      Serial.print("WL_IDLE_STATUS (Idle)");
      break;
    case WL_NO_SSID_AVAIL:
      Serial.print("WL_NO_SSID_AVAIL (SSID not found)");
      break;
    case WL_SCAN_COMPLETED:
      Serial.print("WL_SCAN_COMPLETED (Scan completed)");
      break;
    case WL_CONNECTED:
      Serial.print("WL_CONNECTED (Connected)");
      break;
    case WL_CONNECT_FAILED:
      Serial.print("WL_CONNECT_FAILED (Connection failed)");
      break;
    case WL_CONNECTION_LOST:
      Serial.print("WL_CONNECTION_LOST (Connection lost)");
      break;
    case WL_DISCONNECTED:
      Serial.print("WL_DISCONNECTED (Disconnected)");
      break;
    default:
      Serial.print("Unknown status: ");
      Serial.print(status);
      break;
  }
}

// ========== WiFi Troubleshooting Info ==========
void printWiFiTroubleshooting() {
  Serial.println();
  Serial.println("=== Troubleshooting Tips ===");
  Serial.println("1. Check SSID spelling - case sensitive!");
  Serial.println("2. Verify password is correct");
  Serial.println("3. Ensure router is 2.4GHz (ESP8266 doesn't support 5GHz)");
  Serial.println("4. Check router is powered on and in range");
  Serial.println("5. Try moving device closer to router");
  Serial.println("6. Check if router has MAC address filtering enabled");
  Serial.println("7. Verify router allows new connections");
  Serial.println("8. Try power cycling the router");
  Serial.println("9. Check if too many devices are connected to router");
  Serial.println("10. Verify WiFi credentials in code match router settings");
}

// ========== Scan for WiFi Networks ==========
void scanWiFiNetworks() {
  Serial.println();
  Serial.println("=== Scanning for available networks ===");
  Serial.flush(); // Ensure previous output is sent
  
  // Perform scan with async mode for better reliability
  int n = WiFi.scanNetworks(false, true); // async=false, show_hidden=true
  
  if (n == 0) {
    Serial.println("No networks found. WiFi may be disabled or out of range.");
  } else {
    Serial.print(n);
    Serial.println(" networks found:");
    Serial.println();
    Serial.flush();
    
    for (int i = 0; i < n; ++i) {
      delay(10); // Small delay to prevent buffer issues
      Serial.print(i + 1);
      Serial.print(": ");
      Serial.print(WiFi.SSID(i));
      Serial.print(" (");
      Serial.print(WiFi.RSSI(i));
      Serial.print(" dBm)");
      
      // Check if this is the network we're trying to connect to
      if (String(WiFi.SSID(i)) == String(ssid)) {
        Serial.print(" <-- TARGET NETWORK");
      }
      
      // Show encryption type
      Serial.print(" [");
      switch (WiFi.encryptionType(i)) {
        case ENC_TYPE_NONE:
          Serial.print("Open");
          break;
        case ENC_TYPE_WEP:
          Serial.print("WEP");
          break;
        case ENC_TYPE_TKIP:
          Serial.print("WPA");
          break;
        case ENC_TYPE_CCMP:
          Serial.print("WPA2");
          break;
        case ENC_TYPE_AUTO:
          Serial.print("Auto");
          break;
        default:
          Serial.print("Unknown");
          break;
      }
      Serial.print("]");
      Serial.println();
      Serial.flush(); // Flush after each network to ensure output
    }
    
    Serial.println();
    Serial.flush();
    
    // Check if target SSID was found
    bool found = false;
    for (int i = 0; i < n; ++i) {
      if (String(WiFi.SSID(i)) == String(ssid)) {
        found = true;
        Serial.print("✓ Target network '");
        Serial.print(ssid);
        Serial.print("' found with RSSI: ");
        Serial.print(WiFi.RSSI(i));
        Serial.println(" dBm");
        if (WiFi.RSSI(i) < -80) {
          Serial.println("  WARNING: Signal is very weak! Move closer to router.");
        }
        break;
      }
    }
    if (!found) {
      Serial.print("✗ Target network '");
      Serial.print(ssid);
      Serial.println("' NOT FOUND in scan!");
      Serial.println("  Check SSID spelling or network availability.");
    }
  }
  Serial.println();
  Serial.flush();
}

// ========== MQTT Reconnect ==========
boolean reconnect_mqtt() {
  Serial.print("Attempting MQTT connection...");
  
  if (client.connect(mqtt_client_id)) {
    Serial.println("connected!");
    
    // Subscribe to command topics
    client.subscribe(topic_leds);
    client.subscribe(topic_servo);
    
    // Publish online status
    client.publish(topic_status, "online");
    
    return true;
  } else {
    Serial.print("failed, rc=");
    Serial.print(client.state());
    Serial.println(" try again in 5 seconds");
    return false;
  }
}

// ========== MQTT Callback ==========
void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  // Convert payload to string
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(message);
  
  // Handle LED commands
  if (String(topic) == topic_leds) {
    handleLEDCommand(message);
  }
  
  // Handle Servo commands
  if (String(topic) == topic_servo) {
    handleServoCommand(message);
  }
}

// ========== LED Command Handler ==========
void handleLEDCommand(String command) {
  command.trim();
  command.toLowerCase();
  
  // Parse JSON-like or simple commands
  // Examples: "color:255,0,0" or "rainbow" or "off" or "brightness:100"
  
  if (command == "off") {
    // Turn all LEDs off
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, strip.Color(0, 0, 0));
    }
    strip.show();
    Serial.println("LEDs: OFF");
  }
  else if (command.startsWith("color:")) {
    // Format: "color:r,g,b" or "color:r,g,b,index" for single LED
    String colorStr = command.substring(6);
    int r, g, b, index = -1;
    
    // Check if single LED index is specified
    int commaCount = 0;
    for (int i = 0; i < colorStr.length(); i++) {
      if (colorStr.charAt(i) == ',') commaCount++;
    }
    
    if (commaCount == 3) {
      // Single LED: "color:r,g,b,index"
      int firstComma = colorStr.indexOf(',');
      int secondComma = colorStr.indexOf(',', firstComma + 1);
      int thirdComma = colorStr.indexOf(',', secondComma + 1);
      
      r = colorStr.substring(0, firstComma).toInt();
      g = colorStr.substring(firstComma + 1, secondComma).toInt();
      b = colorStr.substring(secondComma + 1, thirdComma).toInt();
      index = colorStr.substring(thirdComma + 1).toInt();
      
      if (index >= 0 && index < LED_COUNT) {
        strip.setPixelColor(index, strip.Color(r, g, b));
        strip.show();
        Serial.printf("LED[%d]: RGB(%d,%d,%d)\n", index, r, g, b);
      }
    } else {
      // All LEDs: "color:r,g,b"
      int firstComma = colorStr.indexOf(',');
      int secondComma = colorStr.indexOf(',', firstComma + 1);
      
      r = colorStr.substring(0, firstComma).toInt();
      g = colorStr.substring(firstComma + 1, secondComma).toInt();
      b = colorStr.substring(secondComma + 1).toInt();
      
      for (int i = 0; i < LED_COUNT; i++) {
        strip.setPixelColor(i, strip.Color(r, g, b));
      }
      strip.show();
      Serial.printf("All LEDs: RGB(%d,%d,%d)\n", r, g, b);
    }
  }
  else if (command.startsWith("brightness:")) {
    // Format: "brightness:0-255"
    int brightness = command.substring(11).toInt();
    brightness = constrain(brightness, 0, 255);
    strip.setBrightness(brightness);
    strip.show();
    Serial.printf("Brightness: %d\n", brightness);
  }
  else if (command == "rainbow") {
    // Simple rainbow effect
    for (int i = 0; i < LED_COUNT; i++) {
      int hue = (i * 256 / LED_COUNT) % 256;
      strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue * 256, 255, 255)));
    }
    strip.show();
    Serial.println("LEDs: Rainbow");
  }
  else if (command == "chase") {
    // Simple chase effect
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, strip.Color(0, 0, 0));
    }
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, strip.Color(255, 255, 255));
      strip.show();
      delay(50);
      strip.setPixelColor(i, strip.Color(0, 0, 0));
    }
    Serial.println("LEDs: Chase");
  }
}

// ========== Servo Command Handler ==========
void handleServoCommand(String command) {
  command.trim();
  
  // Format: "angle:90" or just "90"
  int angle = 0;
  
  if (command.startsWith("angle:")) {
    angle = command.substring(6).toInt();
  } else {
    angle = command.toInt();
  }
  
  // Constrain angle to valid servo range
  angle = constrain(angle, 0, 180);
  
  servo.write(angle);
  Serial.printf("Servo: %d degrees\n", angle);
  
  // Publish confirmation
  String statusMsg = "servo:" + String(angle);
  client.publish(topic_status, statusMsg.c_str());
}

// ========== Ready Status Indicator ==========
void showReadyStatus() {
  // Quick green flash to indicate ready
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, strip.Color(0, 255, 0));
  }
  strip.show();
  delay(200);
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, strip.Color(0, 0, 0));
  }
  strip.show();
}
