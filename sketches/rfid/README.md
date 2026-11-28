
                   ## Wiring Diagram
                    
                    +-----------------------------+
                    |          ESP32              |
                    |                             |
                    | 3.3V  ---------------------> OLED VCC  
                    | GND   ---------------------> OLED GND  
                    | GPIO21 --------------------> OLED SDA  
                    | GPIO22 --------------------> OLED SCL  
                    |                             |
                    | 3.3V  ---------------------> RFID 3.3V  
                    | GND   ---------------------> RFID GND  
                    | GPIO5 ---------------------> RFID SDA (CS)  
                    | GPIO18 --------------------> RFID SCK  
                    | GPIO23 --------------------> RFID MOSI  
                    | GPIO19 --------------------> RFID MISO  
                    | GPIO4  --------------------> RFID RST  
                    |                             |
                    | GPIO25 --------------------> RGB LED Red  
                    | GPIO26 --------------------> RGB LED Green  
                    | GPIO27 --------------------> RGB LED Blue  
                    +-----------------------------+

RGB LED: only TrumpOrHitlerQuote uses it (common cathode, one resistor per colour).
RFID RST is on GPIO4 and the LED on GPIO25/26/27 because GPIO2, GPIO12 and GPIO15
are boot strapping pins. BasicNameGen and ImprovedFantasyNameGen also read A0
(unconnected) to seed the random generator.
