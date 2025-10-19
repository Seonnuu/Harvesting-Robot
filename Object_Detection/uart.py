import serial
import time
import math
state = 0 # 0: 초기 상태, 1: 딸기 검출 후 정지, 
            # 2: x 각도 전송, 3: y 각도 전송, 4: center 확인, 5: 거리 측정
uart = serial.Serial('COM5', baudrate=115200)

while(1):
    data = uart.read().decode('utf-8')
    print(data)
    uart.write("S".encode('utf-8'))