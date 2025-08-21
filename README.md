# MatrixPortal M4 Arduino TODO Server

A fully functional web server with REST API for TODO management running on the Adafruit MatrixPortal M4 using **Arduino**. Features a responsive web interface and LED matrix display.

## Why Arduino?

- **Better Memory Management**: 192KB SRAM available vs ~70KB in CircuitPython
- **No Memory Crashes**: Compiled code with predictable memory usage
- **Faster Performance**: No interpreter overhead
- **More Stable**: No filesystem issues or auto-reload problems
- **Better Libraries**: WiFiNINA and Protomatter are battle-tested

## Features

- ✅ **Web Server** on port 80 with HTML interface
- ✅ **REST API** with JSON responses
- ✅ **Full CRUD** operations (Create, Read, Update, Delete)
- ✅ **LED Matrix Display** showing IP address and TODO count
- ✅ **Responsive Web UI** with JavaScript
- ✅ **Memory Efficient** - stores 20 TODOs with plenty of headroom

## Hardware

- **Adafruit MatrixPortal M4**
  - ATSAMD51J19 Cortex M4 processor (120MHz, 512KB Flash, 192KB SRAM)
  - ESP32 WiFi coprocessor (handles all networking)
  - 64x32 RGB LED Matrix connector
  - USB-C for power and programming

## Quick Start

### 1. Install Arduino IDE

Download and install Arduino IDE 1.8.13 or later from [arduino.cc](https://www.arduino.cc/en/software)

### 2. Add Board Support

1. Open **File > Preferences**
2. Add to "Additional Boards Manager URLs":
   ```
   https://adafruit.github.io/arduino-board-index/package_adafruit_index.json
   ```
3. Open **Tools > Board > Boards Manager**
4. Search and install **"Adafruit SAMD Boards"**
5. Select **Tools > Board > Adafruit SAMD > Adafruit Matrix Portal M4**

### 3. Install Libraries

Open **Tools > Manage Libraries** and install:
- **WiFiNINA** by Arduino
- **Adafruit Protomatter** by Adafruit  
- **ArduinoJson** by Benoit Blanchon (v6.x)
- **Adafruit GFX Library** by Adafruit

### 4. Configure WiFi

Edit `matrixportal_todo_server.ino` and update:
```cpp
const char* ssid = "your-wifi-name";
const char* password = "your-wifi-password";
```

### 5. Upload

1. Connect MatrixPortal M4 via USB-C
2. Double-click RESET button (LED turns green)
3. Select port: **Tools > Port > COMx (Adafruit Matrix Portal M4)**
4. Click **Upload**

## Usage

### Web Interface

The LED matrix displays the IP address. Open your browser:
```
http://[IP-ADDRESS]/
```

### REST API

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/todos` | Get all TODOs |
| POST | `/api/todos` | Create new TODO |
| PUT | `/api/todos/{id}/toggle` | Toggle done status |
| DELETE | `/api/todos/{id}` | Delete TODO |

### Example API Calls

```bash
# Get all TODOs
curl http://192.168.1.100/api/todos

# Add TODO
curl -X POST http://192.168.1.100/api/todos \
  -H "Content-Type: application/json" \
  -d '{"text":"New task"}'

# Toggle TODO
curl -X PUT http://192.168.1.100/api/todos/1/toggle

# Delete TODO  
curl -X DELETE http://192.168.1.100/api/todos/1
```

## LED Matrix Display

The 64x32 RGB matrix shows:
- **Line 1**: IP address (cyan)
- **Line 2**: TODO count - active/total
  - 🟢 Green = All done
  - 🟡 Yellow = Work to do
  - ⚪ White = Empty list

## Project Structure

```
matrixm4portal/
├── matrixportal_todo_server/
│   ├── matrixportal_todo_server.ino  # Main Arduino sketch
│   └── README.md                      # Detailed documentation
├── monitor_serial.sh                  # Serial monitor script
└── README.md                          # This file
```

## Troubleshooting

### WiFi Issues
- Ensure 2.4GHz network (5GHz not supported)
- Check credentials in sketch
- Try power cycling

### Upload Failed
- Double-click RESET for bootloader mode
- Check correct port selected
- Try different USB cable

### No Display
- Check matrix power (needs 5V 4A supply for full brightness)
- Verify pin connections
- Check `matrix.begin()` return value

## Serial Monitor

Use the included script:
```bash
./monitor_serial.sh
```

Or manually:
```bash
sudo screen /dev/ttyACM0 115200
```

## Memory Usage

- **SAMD51**: 192KB SRAM total
- Matrix buffer: ~16KB
- TODO storage: ~1.2KB (20 items)
- Web server: ~10KB
- **Free RAM**: >150KB

## Testing

### Quick Test
After uploading, test the server is working:
```bash
# Test API endpoint
curl http://10.0.0.65/api/todos

# Run full test suite
cd tests
./run_all_tests.sh 10.0.0.65
```

### Test Suite
Comprehensive tests in `tests/` directory:
- `test_basic_connectivity.sh` - Verify server is reachable
- `test_http_methods.sh` - Test all HTTP methods work
- `test_api_endpoints.sh` - Test all API endpoints
- `debug_http.py` - Raw HTTP debugging tool
- `run_all_tests.sh` - Run entire test suite

### Upload & Compile
```bash
# Compile sketch
./bin/arduino-cli compile --fqbn adafruit:samd:adafruit_matrixportal_m4 matrixportal_todo_server

# Upload to device (double-click RESET first for bootloader mode)
./bin/arduino-cli upload -p /dev/ttyACM0 --fqbn adafruit:samd:adafruit_matrixportal_m4 matrixportal_todo_server

# Or use the helper script
./upload.sh matrixportal_todo_server
```

## Troubleshooting

See [TROUBLESHOOTING.md](TROUBLESHOOTING.md) for detailed solutions to common issues.

Quick fixes:
- Upload issues: Use `./upload.sh`
- WiFi problems: Check 2.4GHz network, verify credentials
- Memory issues: Monitor with serial `memory` command
- Display problems: Test with `test-anim` command

## Project Structure

```
matrixm4portal/
├── matrixportal_todo_server/         # Main Arduino sketch
│   ├── matrixportal_todo_server.ino  # Main server code
│   ├── config.h                      # WiFi and system config
│   ├── todo_manager.h                # TODO data management
│   ├── matrix_display.h              # LED matrix control
│   ├── wifi_manager.h                # WiFi connection manager
│   └── storage_manager.h             # Flash storage operations
├── tests/                            # Test suite
│   ├── run_all_tests.sh             # Master test runner
│   ├── test_basic_connectivity.sh    # Connectivity tests
│   ├── test_http_methods.sh         # HTTP method tests
│   ├── test_api_endpoints.sh        # API endpoint tests
│   └── debug_http.py                # Raw HTTP debugger
├── bin/                              # Arduino CLI binary
├── upload.sh                         # Upload helper script
└── TROUBLESHOOTING.md               # Detailed troubleshooting guide
```

## License

MIT - Use freely!

---

**No CircuitPython Required!** Pure Arduino implementation for stability and performance.