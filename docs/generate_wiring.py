#!/usr/bin/env python3
"""Generate the project's labeled wiring PNG (requires Pillow)."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

W, H = 3300, 2490
im = Image.new('RGB', (W, H), '#f4f7fb')
d = ImageDraw.Draw(im)
RED, GND, SIGNAL, GREEN = '#d83242', '#26364b', '#2266b0', '#157d66'
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'

def text(x, y, s, size=29, color=GND, bold=False, anchor=None):
    d.text((x, y), s, font=ImageFont.truetype(BOLD if bold else FONT, size), fill=color, anchor=anchor)

def wire(points, color=SIGNAL, width=5):
    d.line(points, fill=color, width=width, joint='curve')

def dot(x, y, color=SIGNAL):
    d.ellipse((x-7, y-7, x+7, y+7), fill=color)

def card(box, title):
    d.rounded_rectangle(box, radius=24, fill='white', outline='#ccd7e4', width=3)
    text(box[0]+28, box[1]+23, title, 34, bold=True)

def power(x, y):
    wire([(x, y+28), (x, y)], RED)
    d.polygon([(x, y), (x-13, y+20), (x+13, y+20)], fill=RED)
    text(x, y-12, '+5 V', 25, RED, True, 'ms')

def ground(x, y):
    wire([(x, y), (x, y+14)], GND)
    for off, half in ((14, 22), (23, 14), (32, 6)):
        wire([(x-half, y+off), (x+half, y+off)], GND, 4)

def resistor(x1, y1, x2, y2, label, label_side=0):
    wire([(x1, y1), (x2, y2)])
    if y1 == y2:
        mid=(x1+x2)//2
        d.rectangle((mid-45, y1-14, mid+45, y1+14), fill='white', outline=SIGNAL, width=4)
        text(mid, y1-22, label, 25, anchor='ms')
    else:
        mid=(y1+y2)//2
        d.rectangle((x1-14, mid-38, x1+14, mid+38), fill='white', outline=SIGNAL, width=4)
        text(x1+24, mid, label, 25, anchor='lm')

text(110, 55, 'PIC16F887  |  TIMER WIRING', 63, bold=True)
text(110, 145, '40-pin DIP package • internal 8 MHz oscillator • matches the PicTimer firmware', 33)
text(110, 220, 'External regulated 5 V DC: positive → red rail; negative → common ground rail.', 31)
wire([(110, 300), (3190, 300)], RED, 8)
text(3170, 285, '+5 V', 29, RED, True, 'rs')
wire([(110, 2010), (3190, 2010)], GND, 8)
text(3170, 1990, 'COMMON GROUND / 0 V', 28, GND, True, 'rs')

# PIC symbol: pins are grouped by function, not placed in package order.
d.rounded_rectangle((1250, 420, 1950, 1940), radius=26, fill='#eaf1fa', outline=SIGNAL, width=5)
d.arc((1550, 395, 1650, 445), 0, 180, fill=SIGNAL, width=5)
text(1600, 500, 'PIC16F887', 49, SIGNAL, True, 'mm')
text(1600, 555, '40-PIN DIP', 27, anchor='mm')
for x, pin in ((1430, 11), (1780, 32)):
    wire([(x, 300), (x, 420)], RED)
    dot(x, 300, RED)
    text(x, 397, f'VDD {pin}', 25, RED, True, 'ms')
for x, pin in ((1430, 12), (1780, 31)):
    text(x, 1878, f'VSS {pin}', 25, GND, True, 'mm')
    wire([(x, 1940), (x, 2010)], GND)
    dot(x, 2010, GND)

# Keypad eight-wire matrix; no extra buttons or power connector.
card((110, 390, 900, 1130), '4 × 4 MATRIX KEYPAD')
text(140, 465, 'Identify row/column wires with continuity.', 27)
rows = [
    ('R1', '1  2  3  A', 'RD0', 19), ('R2', '4  5  6  B', 'RD1', 20),
    ('R3', '7  8  9  C', 'RD2', 21), ('R4', '*  0  #  D', 'RD3', 22),
    ('C1', '1  4  7  *', 'RB0', 33), ('C2', '2  5  8  0', 'RB1', 34),
    ('C3', '3  6  9  #', 'RB2', 35), ('C4', 'A  B  C  D', 'RB3', 36)]
for i, (name, keys, port, pin) in enumerate(rows):
    y=600+i*65
    text(145, y, f'{name}    [{keys}]', 29, anchor='lm')
    text(1278, y, f'{port} · pin {pin}', 29, anchor='lm')
    wire([(780, y), (1250, y)])
    dot(1250, y)
text(140, 1093, 'Column pull-ups are enabled in firmware.', 25)

# LCD card and its four connections.
card((2300, 390, 3190, 1080), '16 × 2 LCD + I²C BACKPACK')
d.rounded_rectangle((2490, 475, 3110, 565), radius=8, fill='#c9e4a8', outline=GREEN, width=3)
text(2520, 492, 'SET HH:MM:SS     00:00:00', 27, GREEN, bold=True)
for y, port, pin, label in ((630, 'RC3', 18, 'SCL'), (700, 'RC4', 23, 'SDA')):
    text(1920, y, f'{port} · pin {pin}', 29, anchor='rm')
    wire([(1950, y), (2300, y)])
    dot(1950, y)
    text(2330, y, label, 31, anchor='lm', bold=True)
power(2180, 740)
wire([(2180, 768), (2180, 770), (2300, 770)], RED)
text(2330, 770, 'VCC', 31, anchor='lm', bold=True)
wire([(2180, 840), (2300, 840)], GND)
ground(2180, 840)
text(2330, 840, 'GND', 31, anchor='lm', bold=True)
text(2330, 910, 'Default: PCF8574, address 0x27.', 27)
text(2330, 955, 'SCL and SDA each need a 4.7 kΩ pull-up', 27)
text(2330, 995, 'to +5 V if the backpack has none.', 27)

# Standalone operation: external power, no connected programmer.
card((110, 1190, 900, 1820), 'POWER + RESET · NORMAL USE')
text(145, 1270, 'PICkit is disconnected after programming.', 27)
d.rounded_rectangle((170, 1340, 720, 1570), radius=12, fill='#edf1f7', outline=GND, width=3)
text(445, 1380, 'REGULATED 5 V DC SUPPLY', 27, bold=True, anchor='mm')
text(205, 1450, 'Positive (+)', 29, RED)
text(205, 1520, 'Negative (−)', 29)
wire([(720, 1450), (1050, 1450)], RED)
text(1060, 1450, '+5 V', 26, RED, True, 'lm')
wire([(720, 1530), (1050, 1530)], GND)
ground(1050, 1530)
text(1278, 1290, 'MCLR · pin 1', 27, anchor='lm')
power(1100, 1135)
resistor(1100, 1163, 1100, 1260, '10 kΩ')
wire([(1100, 1260), (1100, 1290), (1250, 1290)])
dot(1250, 1290)
text(145, 1650, 'Keep the 10 kΩ MCLR pull-up connected.', 27)
text(145, 1700, 'Pins 39 / 40: unused during normal use.', 27)
text(145, 1750, 'Connect ALL ground symbols together.', 27)

# LED: series resistor and explicit polarity.
card((2300, 1150, 3190, 1410), 'LED OUTPUT')
text(1920, 1280, 'RD4 · pin 27', 29, anchor='rm')
wire([(1950, 1280), (2350, 1280)])
resistor(2350, 1280, 2580, 1280, '330 Ω')
wire([(2580, 1280), (2700, 1280)])
d.ellipse((2700, 1245, 2770, 1315), fill='#ffd9dc', outline=RED, width=4)
text(2735, 1280, 'LED', 21, RED, True, 'mm')
text(2680, 1345, 'anode (+)', 23, anchor='mm')
text(2860, 1345, 'cathode (−)', 23, anchor='mm')
wire([(2770, 1280), (3000, 1280)], GND)
ground(3000, 1280)

# Buzzer: NPN low-side driver, base resistor and pull-down.
card((2300, 1480, 3190, 1955), 'BUZZER + NPN DRIVER')
text(1920, 1740, 'RC2 · pin 17', 29, anchor='rm')
wire([(1950, 1740), (2340, 1740)])
resistor(2340, 1740, 2560, 1740, '1 kΩ')
wire([(2560, 1740), (2725, 1740)])
d.ellipse((2690, 1680, 2810, 1800), outline=GND, width=4)
wire([(2725, 1705), (2725, 1775)], GND)
wire([(2725, 1715), (2780, 1670), (2780, 1650), (3000, 1650), (3000, 1635)], GND)
wire([(2725, 1765), (2780, 1810), (2780, 1830)], GND)
d.polygon([(2778, 1808), (2756, 1801), (2770, 1788)], fill=GND)
ground(2780, 1830)
text(2680, 1740, 'B', 24, anchor='rm')
text(2800, 1675, 'C', 24)
text(2800, 1790, 'E', 24)
d.ellipse((2965, 1565, 3035, 1635), fill='#edf1f7', outline=GND, width=4)
text(3050, 1580, 'BUZZER', 22)
text(2980, 1572, '+', 24, RED)
text(2980, 1604, '−', 24)
power(3000, 1537)
wire([(3000, 1565), (3000, 1565)], RED)
resistor(2610, 1740, 2610, 1830, '10 kΩ')
dot(2610, 1740)
ground(2610, 1830)
text(2330, 1880, 'Magnetic buzzer: diode across +/−; stripe to +5 V.', 24)
text(2330, 1914, 'Identify transistor B/C/E from its own datasheet.', 24)

text(1600, 1688, 'INTERNAL OSCILLATOR', 27, SIGNAL, True, 'mm')
text(1600, 1735, '8 MHz', 40, SIGNAL, True, 'mm')
text(1600, 1792, 'Pins 13 / 14: leave open', 25, anchor='mm')
text(140, 1905, 'Red symbols = same +5 V rail. Ground symbols = same common ground.', 27)

# Bypass capacitors and package orientation note.
card((110, 2080, 3190, 2420), 'POWER DECOUPLING · PLACE CLOSE TO THE PIC')
for x, label in ((580, 'PIC pin 11 (+5 V) / pin 12 (GND)'), (1590, 'PIC pin 32 (+5 V) / pin 31 (GND)')):
    power(x, 2180)
    wire([(x, 2208), (x, 2240)], RED)
    wire([(x-28, 2240), (x+28, 2240)], GND, 5)
    wire([(x-28, 2255), (x+28, 2255)], GND, 5)
    wire([(x, 2255), (x, 2280)], GND)
    ground(x, 2280)
    text(x+50, 2235, '100 nF ceramic', 27)
    text(x, 2350, label, 26, anchor='mm')
text(2260, 2170, 'DIP viewed from above:', 27, bold=True)
text(2260, 2220, 'notch up → pin 1 is top-left;', 27)
text(2260, 2264, 'pin 40 is top-right.', 27)
text(2260, 2325, 'Signal-grouped symbol, not pin placement.', 24)
text(110, 2455, 'Discovery Academy • PicTimer • physical pin numbers apply ONLY to PIC16F887 in 40-pin DIP package', 24)

out = Path(__file__).resolve().parents[1] / 'wiring.png'
im.save(out, dpi=(220, 220))
print(out)
