# temp-fan
allows you to use a esp32 c3 , 10k NTC thermistor temp sensor, AOD4184 ,5V boost and a 5v fan
PINOUT for esp32 
10 k resistor goes between 3.3 and pin 1
temp. sensor goes to pin 1 and gnd
A0D4184 (pwm & gnd to esp 32) - PWM to pin 4, gnd to gnd / (+,load,- to esp32) - to gnd, + to 5v / (load & + to fan) + to +, load to gnd
