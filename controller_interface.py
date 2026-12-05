import serial

lpc_port = serial.Serial('COM4')
print(lpc_port.name)
print(lpc_port.baudrate)
lpc_port.baudrate = 115200

# lpc_port.open()
while True:
    print(lpc_port.readline())
    print("done")
lpc_port.close()