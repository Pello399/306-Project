import serial
import vgamepad as vg

all_buttons = {vg.DS4_BUTTONS.DS4_BUTTON_CROSS, vg.DS4_BUTTONS.DS4_BUTTON_CIRCLE,
               vg.DS4_BUTTONS.DS4_BUTTON_SQUARE, vg.DS4_BUTTONS.DS4_BUTTON_TRIANGLE,
               vg.DS4_BUTTONS.DS4_BUTTON_THUMB_LEFT}

def parse_buttons(data:str):
    if data[1] == '1':
        dpad_direction = vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_NORTH
    elif data[2] == '1':
        dpad_direction = vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_WEST
    elif data[3] == '1':
        dpad_direction = vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_EAST
    elif data[4] == '1':
        dpad_direction = vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_SOUTH
    else:
        dpad_direction = vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_NONE

    digi_buttons_set = set()
    if data[0] == '1':
        digi_buttons_set.add(vg.DS4_BUTTONS.DS4_BUTTON_THUMB_LEFT)
    if data[5] == '1':
        digi_buttons_set.add(vg.DS4_BUTTONS.DS4_BUTTON_CROSS)
    if data[6] == '1':
        digi_buttons_set.add(vg.DS4_BUTTONS.DS4_BUTTON_CIRCLE)
    if data[7] == '1':
        digi_buttons_set.add(vg.DS4_BUTTONS.DS4_BUTTON_TRIANGLE)
    if data[8] == '1':
        digi_buttons_set.add(vg.DS4_BUTTONS.DS4_BUTTON_SQUARE)

    return digi_buttons_set, dpad_direction

def parse_accelerometer(data:str):
    x, y, z = data.split()
    return int(32768 * int(x) / 32768), int(32768 * int(y) / 32768), int(32768 * int(z) / 32768)

def parse_gyroscope(data:str):
    x, y, z = data.split()
    return int(32768 * int(x) / 32768), int(32768 * int(y) / 32768), int(32768 * int(z) / 32768)

def parse_adc(data:str):
    x, y = data.split()
    return (int(x) - 2048) / 2048, (int(y) - 2048) / 2048

if __name__ == '__main__':
    # Create gamepad
    gamepad = vg.VDS4Gamepad()

    # Create and open serial port
    try:
        lpc_port = serial.Serial('COM5')
    except Exception as e:
        print("Not COM5. Attempting COM4")
        lpc_port = serial.Serial('COM4')

    # Set baud rate
    lpc_port.baudrate = 115200

    # Main event loop
    while True:
        # Read a line
        reading = str(lpc_port.readline()).strip("b'\\n")
        # print(reading)

        # Parse each part of reading
        for part in reading.split(','):
            try:
                if part[0] == "B":
                    # Determine buttons to press
                    digi_buttons, dpad_direction = parse_buttons(part[1:])
                    gamepad.directional_pad(direction=dpad_direction)

                    for digi_button in digi_buttons:
                        gamepad.press_button(button=digi_button)

                    # Determine buttons to release
                    for digi_button in all_buttons - digi_buttons:
                        gamepad.release_button(button=digi_button)

                elif part[0] == "G":
                    x, y, z = parse_gyroscope(part[1:])
                    gamepad.gyroscope(x_value=x, y_value=y, z_value=z)

                elif part[0] == "A":
                    x, y, z = parse_accelerometer(part[1:])
                    gamepad.accelerometer(x_value=x, y_value=y, z_value=z)

                elif part[0] == "D":
                    x_float, y_float = parse_adc(part[1:])
                    gamepad.left_joystick_float(x_value_float=x_float, y_value_float=y_float)

                else:
                    print("Unknown command")
            except Exception as e:
                print(reading)
                print(e)

        # Update gamepad
        gamepad.update()

    # Close lpc port
    lpc_port.close()