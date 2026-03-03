
@ N=256 SA=441.kHz
5598.63     index=32
14900.98	index=86




puppet pots:
    power reversed (red ground, black 3.3V)
    Blue to pin 40, white to pin 39


Audio board:
    Red: 5V
    Black: psu ground + speaker ground
    Yellow: speaker +

Servos:
    pin 33 (tail PWM) to yellow wire
    pin 37 (mouth PWM) to green wire
    white (tail bottom) to brown (tail -)
    blue (mouth bottom) to black (mouth -)
    red (mouth+) and orange (tail+) to 5V


Next Steps:
Generate mouth positions using software
