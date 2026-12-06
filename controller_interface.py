import serial
import vgamepad as vg

gamepad = vg.VDS4Gamepad()

lpc_port = serial.Serial('COM4')
lpc_port.baudrate = 115200

while True:
    reading = str(lpc_port.readline())
    print(reading)
    x, y, z = reading.strip("b'\\n").split()
    gamepad.accelerometer(x_value=int(32768 * int(x) / 512), y_value=int(32768 * int(y) / 512), z_value=int(32768 * int(z) / 512))  # values between -32768 and 32767
    gamepad.left_joystick_float(x_value_float=-int(x) / 512, y_value_float=int(y) / 512)  # values between -1.0 and 1.0

    gamepad.update()

lpc_port.close()