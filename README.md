# IoT for Artists Workshop with Tim Minter

A hands-on workshop that teaches artists how to create interactive installations using IoT technology. This project uses NodeMCU 0.9 (ESP8266) to control LED strips and servo motors via MQTT, with NodeRED providing an intuitive visual interface for control.

## 🎨 Workshop Overview

This workshop demonstrates how to:
- Connect physical devices (LEDs and servos) to the internet
- Control hardware remotely using MQTT messaging
- Create visual interfaces with NodeRED
- Build interactive art installations

## 📦 Hardware Requirements

- **NodeMCU 0.9** (ESP8266-based development board)
- **WS2812/NeoPixel LED Strip** (8-10 LEDs recommended in workshop when no external power supply used)
- **Servo Motor** (standard 180-degree servo, e.g., SG90)
- **USB Cable** (for programming and power)
- **Jumper Wires** (for connections)
- **5V Power Supply** (for LED strip if using more than a few LEDs)
- **Resistor** (470Ω recommended for LED data line protection)

## 🔌 Wiring Diagram

### NodeMCU Pin Connections

```
NodeMCU Pin    →    Component
─────────────────────────────────
D4 (GPIO2)     →    LED Strip Data In
D1 (GPIO5)     →    Servo Signal (Yellow/Orange wire)
5V             →    Servo Power (Red wire)
GND            →    Servo Ground (Brown/Black wire)
GND            →    LED Strip Ground
```

### Power Considerations

- **LED Strip**: If using more than 5-10 LEDs, connect an external 5V power supply to the LED strip. Connect the ground of the power supply to NodeMCU GND.
- **Servo**: Can be powered from NodeMCU's 5V pin for small servos, but external power is recommended for reliable operation.

### LED Strip Wiring

```
External 5V Power Supply (if needed)
    |
    +---> LED Strip VCC
    |
    +---> LED Strip GND ──┐
                          │
NodeMCU GND ──────────────┘
NodeMCU D4 ───────────────> LED Strip Data In
```

## 💻 Software Setup

### 1. Arduino IDE Setup

1. **Install Arduino IDE** (if not already installed)
   - Download from: https://www.arduino.cc/en/software

2. **Add ESP8266 Board Support**
   - Open Arduino IDE
   - Go to `File` → `Preferences`
   - Add to "Additional Board Manager URLs":
     ```
     http://arduino.esp8266.com/stable/package_esp8266com_index.json
     ```
   - Go to `Tools` → `Board` → `Boards Manager`
   - Search for "ESP8266" and install "esp8266 by ESP8266 Community"

3. **Install Required Libraries**
   - Go to `Sketch` → `Include Library` → `Manage Libraries`
   - Install the following:
     - **PubSubClient** by Nick O'Leary
     - **Adafruit NeoPixel** by Adafruit

4. **Configure Board Settings**
   - Go to `Tools` → `Board` → `NodeMCU 1.0 (ESP-12E Module)`
   - Set Upload Speed: `115200`
   - Set CPU Frequency: `80 MHz` (this is likely already set, and not critical)
   - Set Flash Size: `4MB (FS:1MB OTA:~1019KB)`  (this is likely already set, and not critical)

### 2. Configure the Sketch

Before uploading, edit `workshopV1.ino` and update these values:

```cpp
// WiFi Configuration
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// MQTT Configuration
const char* mqtt_server = "YOUR_MQTT_BROKER_IP"; // e.g., "192.168.1.100"
```

### 3. Upload the Sketch

1. Connect NodeMCU to your computer via USB
2. Select the correct COM port in `Tools` → `Port`
3. Click the Upload button (→) in Arduino IDE
4. Wait for "Done uploading" message
5. Open Serial Monitor (`Tools` → `Serial Monitor`) at 115200 baud to see status messages

## 🌐 MQTT Broker Setup

You have several options for the MQTT broker:

### Option 1: Local MQTT Broker (Recommended for Workshop)

**Using Mosquitto (Windows/Mac/Linux):**

1. **Install Mosquitto**
   - Windows: Download from https://mosquitto.org/download/
   - Mac: `brew install mosquitto`
   - Linux: `sudo apt-get install mosquitto mosquitto-clients`

2. **Start Mosquitto**
   - Windows: Run `mosquitto.exe` from installation directory
   - Mac/Linux: `mosquitto -v` (verbose mode for debugging)

3. **Find Your Broker IP**
   - Windows: Open Command Prompt, type `ipconfig`, look for IPv4 Address
   - Mac/Linux: Open Terminal, type `ifconfig` or `ip addr`, look for inet address

### Option 2: Cloud MQTT Broker (For Testing)

- **HiveMQ Public Broker**: Use `broker.hivemq.com` (port 1883)
- **Eclipse Mosquitto Public**: Use `test.mosquitto.org` (port 1883)

⚠️ **Note**: Public brokers are for testing only. Use a local broker for workshops.

## 🎛️ NodeRED Setup

### 1. Install NodeRED

**Windows:**

You'll need to install node.js, that also includes the npm installer used below. More detailed install instructions of the whole process are located here https://nodered.org/docs/getting-started/windows. 

1. Follow the instruction located here https://nodejs.org/en/ and then proceed to the npn install command below.

2. Open and command prompt and type:

```powershell
npm install -g --unsafe-perm node-red
```

**Mac/Linux:**
```bash
npm install -g --unsafe-perm node-red
```

### 2. Start NodeRED

```bash
node-red
```

Open your browser to: `http://localhost:1880`

### 3. Install NodeRED MQTT Node

1. Click the menu (☰) → `Manage palette`
2. Go to `Install` tab
3. Search for "node-red-contrib-aedes" or use built-in MQTT nodes (usually pre-installed)

### 4. Import Example Flow

Create a new flow in NodeRED with the following nodes:

#### **LED Control Flow:**

```
[inject] → [function] → [mqtt out]
```

**Inject Node:**
- Topic: `workshop/leds/command`
- Payload: `color:255,0,0` (red)

**Function Node (optional):**
```javascript
// Create JSON payload
msg.payload = "color:" + msg.payload.r + "," + msg.payload.g + "," + msg.payload.b;
return msg;
```

**MQTT Out Node:**
- Server: Your MQTT broker IP
- Topic: `workshop/leds/command`
- QoS: 0

#### **Servo Control Flow:**

```
[slider] → [function] → [mqtt out]
```

**Slider Node:**
- Min: 0
- Max: 180
- Topic: `workshop/servo/command`

**Function Node:**
```javascript
msg.payload = "angle:" + msg.payload;
return msg;
```

**MQTT Out Node:**
- Server: Your MQTT broker IP
- Topic: `workshop/servo/command`
- QoS: 0

### 5. Complete Example Flow (JSON)

Copy this into NodeRED's import dialog:

```json
[
    {
        "id": "led_control",
        "type": "tab",
        "label": "LED Control",
        "disabled": false,
        "info": ""
    },
    {
        "id": "servo_control",
        "type": "tab",
        "label": "Servo Control",
        "disabled": false,
        "info": ""
    },
    {
        "id": "mqtt_broker",
        "type": "mqtt-broker",
        "name": "Local Broker",
        "broker": "localhost",
        "port": "1883",
        "clientid": "",
        "autoConnect": true
    },
    {
        "id": "led_inject",
        "type": "inject",
        "z": "led_control",
        "name": "Red",
        "props": [{"p": "payload"}],
        "repeat": "",
        "crontab": "",
        "once": false,
        "payload": "color:255,0,0",
        "payloadType": "str",
        "x": 100,
        "y": 100,
        "wires": [["led_mqtt"]]
    },
    {
        "id": "led_mqtt",
        "type": "mqtt out",
        "z": "led_control",
        "name": "",
        "topic": "workshop/leds/command",
        "qos": "0",
        "retain": "false",
        "broker": "mqtt_broker",
        "x": 300,
        "y": 100,
        "wires": []
    },
    {
        "id": "servo_slider",
        "type": "ui_slider",
        "z": "servo_control",
        "name": "Servo Angle",
        "label": "Angle",
        "group": "servo_group",
        "order": 1,
        "width": 0,
        "height": 0,
        "passthru": false,
        "outs": "all",
        "topic": "angle",
        "min": 0,
        "max": 180,
        "step": 1,
        "x": 100,
        "y": 100,
        "wires": [["servo_function"]]
    },
    {
        "id": "servo_function",
        "type": "function",
        "z": "servo_control",
        "name": "Format Command",
        "func": "msg.payload = \"angle:\" + msg.payload;\nmsg.topic = \"workshop/servo/command\";\nreturn msg;",
        "outputs": 1,
        "x": 300,
        "y": 100,
        "wires": [["servo_mqtt"]]
    },
    {
        "id": "servo_mqtt",
        "type": "mqtt out",
        "z": "servo_control",
        "name": "",
        "topic": "workshop/servo/command",
        "qos": "0",
        "retain": "false",
        "broker": "mqtt_broker",
        "x": 500,
        "y": 100,
        "wires": []
    }
]
```

## 📡 MQTT Topics

The NodeMCU subscribes to these topics:

| Topic | Description | Message Format |
|-------|-------------|----------------|
| `workshop/leds/command` | LED control commands | See LED Commands below |
| `workshop/servo/command` | Servo angle control | `angle:90` or just `90` |

The NodeMCU publishes to:

| Topic | Description | Message Format |
|-------|-------------|----------------|
| `workshop/status` | Device status | `online`, `servo:90`, etc. |

## 🎨 LED Commands

Send these messages to `workshop/leds/command`:

| Command | Description | Example |
|---------|-------------|---------|
| `off` | Turn all LEDs off | `off` |
| `color:r,g,b` | Set all LEDs to RGB color | `color:255,0,0` (red) |
| `color:r,g,b,index` | Set single LED at index | `color:0,255,0,5` (green LED #5) |
| `brightness:0-255` | Set overall brightness | `brightness:100` |
| `rainbow` | Display rainbow pattern | `rainbow` |
| `chase` | Simple chase effect | `chase` |

## 🔧 Troubleshooting

### NodeMCU Won't Connect to WiFi
- Check SSID and password are correct
- Ensure WiFi is 2.4GHz (ESP8266 doesn't support 5GHz)
- Check Serial Monitor for connection status

### MQTT Connection Fails
- Verify MQTT broker IP address is correct
- Ensure broker is running
- Check firewall settings
- Try pinging the broker IP from your computer

### LEDs Not Working
- Check wiring connections
- Verify LED count matches `LED_COUNT` in code
- Ensure power supply can handle current (30 LEDs ≈ 1.8A at full brightness)
- Try reducing brightness

### Servo Not Moving
- Check servo wiring (signal, power, ground)
- Verify servo is getting 5V power
- Check Serial Monitor for received commands
- Try moving servo manually to test if it's working

### NodeRED Can't Connect to MQTT
- Verify broker IP in NodeRED MQTT node configuration
- Check broker is running
- Try using `localhost` if broker is on same machine

## 🎓 Workshop Activities

### Activity 1: Basic Control
1. Connect hardware and upload sketch
2. Test LED strip with simple color commands
3. Test servo with angle commands

### Activity 2: NodeRED Interface
1. Create NodeRED dashboard with sliders and buttons
2. Connect controls to MQTT topics
3. Test real-time control

### Activity 3: Interactive Art
1. Create sequences of LED patterns
2. Synchronize servo movement with LED changes
3. Add sensors (optional) for reactive installations

### Activity 4: Advanced Patterns
1. Create custom LED animations
2. Program servo sequences
3. Combine multiple effects

## 📚 Additional Resources

- [ESP8266 Arduino Core Documentation](https://arduino-esp8266.readthedocs.io/)
- [NodeRED Documentation](https://nodered.org/docs/)
- [MQTT Protocol Guide](https://mqtt.org/)
- [Adafruit NeoPixel Guide](https://learn.adafruit.com/adafruit-neopixel-uberguide)
- [Arduino Servo Library](https://www.arduino.cc/reference/en/libraries/servo/)

## 🔒 Safety Notes

- Always use appropriate power supplies for LED strips
- Don't exceed current ratings of your power supply
- Be careful with servo torque - secure your installation
- Use proper wire gauge for power connections
- Disconnect power when making wiring changes

## 📝 License

This project is provided as-is by Tim Minter for educational purposes in the "IoT for Artists" workshop.

## 🤝 Contributing

Feel free to modify and adapt this code for your own projects

---

**Happy Creating! 🎨✨**


