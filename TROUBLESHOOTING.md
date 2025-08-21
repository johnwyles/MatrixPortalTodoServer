# MatrixPortal M4 Troubleshooting Guide

## Quick Fixes

### Upload Issues

**Problem:** Upload fails with "No device found on ttyACM0"

**Solutions:**
1. Use the upload helper script:
   ```bash
   ./upload.sh matrixportal_todo_server
   ```

2. Manual bootloader mode:
   - Double-click RESET button on MatrixPortal
   - LED should turn GREEN
   - Try upload within 10 seconds

3. Check USB connection:
   ```bash
   ls -la /dev/ttyACM*
   ./bin/arduino-cli board list
   ```

4. Verify user permissions:
   ```bash
   groups | grep dialout  # Should show 'dialout'
   sudo usermod -a -G dialout $USER  # Add if missing
   # Log out and back in after adding group
   ```

### WiFi Connection Issues

**Problem:** Matrix shows "WIFI FAIL" or "NO WIFI"

**Solutions:**
1. Check WiFi credentials in `config.h`:
   ```cpp
   const char* WIFI_SSID = "your-network";
   const char* WIFI_PASSWORD = "your-password";
   ```

2. Ensure 2.4GHz network (5GHz not supported)

3. Use serial monitor to debug:
   ```bash
   ./monitor_serial.sh
   # Type 'wifi' to see WiFi status
   ```

4. Power cycle the board (unplug and replug USB)

### Matrix Display Issues

**Problem:** LED matrix not showing anything

**Solutions:**
1. Check power supply:
   - USB alone may not provide enough power
   - Use external 5V 4A power supply for full brightness

2. Test with serial commands:
   ```bash
   ./monitor_serial.sh
   # Commands to test:
   test-anim    # Test animations
   test-scroll  # Test scrolling
   mode         # Cycle display modes
   ```

3. Verify matrix initialization in serial output

### Memory Issues

**Problem:** Server crashes or becomes unresponsive

**Solutions:**
1. Monitor memory usage:
   ```bash
   ./monitor_serial.sh
   # Type 'memory' to check RAM usage
   # Type 'status' for system overview
   ```

2. Clear TODOs if list is full:
   ```bash
   # Via serial:
   clear  # Removes all TODOs
   
   # Via API:
   curl -X DELETE http://[IP]/api/todos/[ID]
   ```

3. Reduce TODO text length (max 50 chars)

## Serial Debug Commands

Connect via serial monitor to access debug commands:

```bash
./monitor_serial.sh
```

Available commands:
- `help` or `?` - Show all commands
- `status` - System overview
- `wifi` - WiFi connection details
- `todos` - List all TODOs
- `memory` - RAM usage
- `test-add` - Add test TODO
- `test-anim` - Test animations
- `test-scroll` - Test scrolling text
- `mode` - Cycle display mode
- `clear` - Delete all TODOs
- `reboot` - Restart system

## API Testing

Test all API endpoints:

```bash
# Test with default IP (192.168.1.100)
./test_api.sh

# Test with custom IP
./test_api.sh 192.168.1.150
```

## Common Error Messages

### "Matrix init failed with status: X"
- Status 1: Memory allocation failed
- Status 2: Invalid pin configuration
- Status 3: Timer conflict
- Solution: Power cycle and check wiring

### "Failed to initialize flash chip!"
- Flash memory not detected
- TODOs will not persist across reboots
- Usually hardware issue

### "WiFi module not found!"
- ESP32 coprocessor not responding
- Try power cycling
- May need firmware update

## LED Status Indicators

### Matrix Display Colors
- **Cyan IP address** - System running normally
- **Yellow TODO count** - Tasks pending
- **Green TODO count** - All tasks complete
- **Red text** - Error condition

### Priority Color Codes
- **Red (!)** - Urgent priority
- **Orange (H)** - High priority  
- **Yellow (N)** - Normal priority
- **Green (↓)** - Low priority

## Performance Tips

1. **Limit active TODOs** to 15-20 for best performance
2. **Keep TODO text under 30 chars** for better display
3. **Use priority levels** to organize tasks
4. **Monitor memory** regularly via serial

## Factory Reset

To completely reset the system:

1. Via serial monitor:
   ```
   clear    # Clear all TODOs
   reboot   # Restart system
   ```

2. Re-flash firmware:
   ```bash
   ./upload.sh matrixportal_todo_server
   ```

## Getting Help

1. Check serial output for detailed error messages
2. Run API tests to verify functionality
3. Review the main README for setup instructions
4. Check hardware connections (USB, power, matrix)

## Hardware Checks

### Required Connections
- USB-C to computer for programming
- 5V power supply to matrix (for full brightness)
- Matrix ribbon cable properly seated

### Board Specifications
- Processor: ATSAMD51J19 (120MHz, 512KB Flash, 192KB RAM)
- WiFi: ESP32 coprocessor
- Matrix: 64x32 RGB LED support
- Flash: 2MB QSPI for storage

## Log Files

Monitor serial output for debugging:
```bash
# Start monitoring
./monitor_serial.sh | tee debug.log

# Review logs
grep ERROR debug.log
grep "Free memory" debug.log
```

## Recovery Mode

If the system becomes completely unresponsive:

1. Enter bootloader mode:
   - Hold BOOT button
   - Click RESET button
   - Release BOOT button
   - LED should pulse

2. Re-upload firmware:
   ```bash
   ./upload.sh matrixportal_todo_server
   ```

3. If bootloader fails:
   - Use Arduino IDE directly
   - Select Tools > Programmer > Atmel SAM-ICE
   - Use "Upload Using Programmer"