
#define SHIFT_DATA 2
#define SHIFT_CLK 4
#define SHIFT_LATCH 3
#define WRITE_ENA 13
#define EEPROM_D0 5
#define EEPROM_D7 12

// 4-bit hex decoder for common cathode 7-segment display
// byte data[] = { 0x7e, 0x30, 0x6d, 0x79, 0x33, 0x5b, 0x5f, 0x70, 0x7f, 0x7b,
// 0x77, 0x1f, 0x4e, 0x3d, 0x4f, 0x47 };

void setAddress(int address, bool outputEnable) {
    shiftOut(SHIFT_DATA, SHIFT_CLK, MSBFIRST,
             (address >> 8) | (outputEnable ? 0x00 : 0x80));
    shiftOut(SHIFT_DATA, SHIFT_CLK, MSBFIRST, address);

    digitalWrite(SHIFT_LATCH, LOW);
    digitalWrite(SHIFT_LATCH, HIGH);
    digitalWrite(SHIFT_LATCH, LOW);
}

byte readEEPROM(int address) {
    for (int pin = EEPROM_D0; pin <= EEPROM_D7; pin++) {
        pinMode(pin, INPUT);
    }
    setAddress(address, true);

    byte data = 0;
    for (int i = EEPROM_D7; i >= EEPROM_D0; i -= 1) {
        data = (data << 1) + digitalRead(i);
    }
    return data;
}

void writeEEPROM(int address, byte data) {
    setAddress(address, false);
    for (int pin = EEPROM_D0; pin <= EEPROM_D7; pin++) {
        pinMode(pin, OUTPUT);
    }
    for (int pin = EEPROM_D0; pin <= EEPROM_D7; pin++) {
        digitalWrite(pin, data & 1);
        data = data >> 1;
    }
    digitalWrite(WRITE_ENA, LOW);
    delayMicroseconds(1);
    digitalWrite(WRITE_ENA, HIGH);
    delay(2);
}

void printContents(int offset) {
    Serial.println("");
    for (int base = offset; base <= (offset + 255); base += 16) {
        byte data[16];
        for (int col = 0; col < 16; col++) {
            data[col] = readEEPROM(base + col);
        }

        char buf[80];
        sprintf(buf,
                "%04x: %02x %02x %02x %02x %02x %02x %02x %02x   %02x %02x "
                "%02x %02x %02x %02x %02x %02x",
                base, data[0], data[1], data[2], data[3], data[4], data[5],
                data[6], data[7], data[8], data[9], data[10], data[11],
                data[12], data[13], data[14], data[15]);
        Serial.println(buf);
    }
}

void setup() {
    pinMode(SHIFT_DATA, OUTPUT);
    pinMode(SHIFT_CLK, OUTPUT);
    pinMode(SHIFT_LATCH, OUTPUT);

    digitalWrite(WRITE_ENA, HIGH);
    pinMode(WRITE_ENA, OUTPUT);

    Serial.begin(115200);

    Serial.println("Writing EEPROM...");

    byte digits[] = {0x7e, 0x30, 0x6d, 0x79, 0x33,
                     0x5b, 0x5f, 0x70, 0x7f, 0x7b};

    Serial.print("Writing positive digits");

    for (int value = 0; value < 256; value++) {
        if (value % 4 == 0) Serial.print(".");
        writeEEPROM(value, digits[value % 10]);
        writeEEPROM(value + 256, digits[(value / 10) % 10]);
        writeEEPROM(value + 512, digits[(value / 100) % 10]);
        writeEEPROM(value + 768, 0);
    }
    Serial.println();
    Serial.print("Writing negative digits");

    for (int value = -128; value < 128; value++) {
        if (value % 4 == 0) Serial.print(".");
        writeEEPROM((byte)value + 1024, digits[abs(value) % 10]);
        writeEEPROM((byte)value + 1280, digits[abs(value / 10) % 10]);
        writeEEPROM((byte)value + 1536, digits[abs(value / 100) % 10]);
        writeEEPROM((byte)value + 1792, value < 0 ? 0x01 : 0x00);
    }

    Serial.println();
    Serial.println();
    Serial.println("Contents of 256 words at offset 0:");
    printContents(0);
    Serial.println("Contents of 256 words at offset 1024:");
    printContents(1024);

    Serial.println("Done.");
}

void loop() {}
