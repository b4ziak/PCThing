# Zapisuje port szeregowy do pliku. Uzycie: zapis_portu.py <plik> <maks. sekund> [slowo konczace]
import serial, sys, time
stop = sys.argv[3] if len(sys.argv) > 3 else None
s = serial.Serial(); s.port = "/dev/ttyUSB0"; s.baudrate = 115200; s.timeout = 1; s.dtr = False; s.rts = False; s.open()
s.rts = True; time.sleep(.1); s.rts = False      # restart plytki
kon = time.time() + float(sys.argv[2])
with open(sys.argv[1], "w", encoding="utf-8") as f:
    while time.time() < kon:
        l = s.readline().decode("utf-8", "replace")
        if l: f.write(l.replace("\r", "")); f.flush(); print(l.rstrip(), flush=True)
        if stop and l.strip() == stop: break
