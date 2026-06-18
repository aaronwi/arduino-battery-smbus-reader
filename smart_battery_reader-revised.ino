// Arduino code to read SMBus SCL and SDA of a smart battery

// Arduino Uno
#define SDA_PORT PORTC
#define SDA_PIN 4
#define SCL_PORT PORTC
#define SCL_PIN 5
#define I2C_SLOWMODE 2

/*
// ATtiny85
#define SDA_PORT PORTB
#define SDA_PIN 0
#define SCL_PORT PORTB
#define SCL_PIN 2
#define I2C_SLOWMODE 2
*/

#include <SoftI2CMaster.h>
#include <SPI.h>

// Standard SMBus address for Smart Battery packs (0x0B = 11 decimal)
const byte deviceAddress = 0x0B;

// Standard and common non-standard Smart Battery commands
#define BATTERY_MODE             0x03
#define TEMPERATURE              0x08
#define VOLTAGE                  0x09
#define CURRENT                  0x0A
#define RELATIVE_SOC             0x0D
#define ABSOLUTE_SOC             0x0E
#define REMAINING_CAPACITY       0x0F
#define FULL_CHARGE_CAPACITY     0x10
#define TIME_TO_FULL             0x13
#define CHARGING_CURRENT         0x14
#define CHARGING_VOLTAGE         0x15
#define BATTERY_STATUS           0x16
#define CYCLE_COUNT              0x17
#define DESIGN_CAPACITY          0x18
#define DESIGN_VOLTAGE           0x19
#define SPEC_INFO                0x1A
#define MFG_DATE                 0x1B
#define SERIAL_NUM               0x1C
#define MFG_NAME                 0x20   // String
#define DEV_NAME                 0x21   // String
#define CELL_CHEM                0x22   // String
#define MFG_DATA                 0x23   // String
#define MFG_DATA3B               0x4F   // String
// NOTE: 0x3C is also used by CELL4_VOLTAGE below — do not call MFG_DATA3C
// and CELL4_VOLTAGE in the same sketch without awareness of this conflict.
#define MFG_DATA3C               0x3C   // String — shares address with CELL4_VOLTAGE
#define MFG_DATA3D               0x3D   // String
#define MFG_DATA3E               0x3E   // String
#define MFG_DATA30               0x48   // String
#define MFG_DATA31               0x49   // String
#define MFG_DATA32               0x4A   // String
#define MFG_DATA33               0x4B   // String
#define CELL8_VOLTAGE            0x43
#define CELL7_VOLTAGE            0x42
#define CELL6_VOLTAGE            0x41
#define CELL5_VOLTAGE            0x40
// NOTE: Cell voltages below do not work on Lenovo and Dell packs.
// NOTE: CELL4_VOLTAGE (0x3C) shares its address with MFG_DATA3C above.
#define CELL4_VOLTAGE            0x3C
#define CELL3_VOLTAGE            0x3D
#define CELL2_VOLTAGE            0x3E
#define CELL1_VOLTAGE            0x3F
#define STATE_OF_HEALTH          0x54

#define bufferLen 32
uint8_t i2cBuffer[bufferLen];

void setup()
{
  Serial.begin(9600);

  while (!Serial) {
    ; // wait for Serial port to connect (needed for USB CDC boards like Leonardo)
  }

  Serial.println("Serial Initialized");

  if (!i2c_init()) {
    Serial.println("ERROR: I2C init failed — check wiring and pull-up resistors");
  } else {
    Serial.println("I2C Initialized");
  }

  // scan();  // Uncomment to scan for battery I2C address; standard address is 0x0B
}

// fetchWord: reads an unsigned 16-bit word register.
// Returns uint16_t. For signed registers (e.g. CURRENT), cast to int16_t at the call site.
uint16_t fetchWord(byte func)
{
  if (!i2c_start(deviceAddress << 1 | I2C_WRITE)) {
    Serial.println("ERROR: I2C start failed (write)");
    i2c_stop();
    return 0xFFFF;
  }
  i2c_write(func);
  if (!i2c_rep_start(deviceAddress << 1 | I2C_READ)) {
    Serial.println("ERROR: I2C repeated start failed (read)");
    i2c_stop();
    return 0xFFFF;
  }
  byte b1 = i2c_read(false);
  byte b2 = i2c_read(true);
  i2c_stop();
  return (uint16_t)b1 | ((uint16_t)b2 << 8);
}

uint8_t i2c_smbus_read_block(uint8_t command, uint8_t* blockBuffer, uint8_t blockBufferLen)
{
  uint8_t x, num_bytes;
  if (!i2c_start((deviceAddress << 1) + I2C_WRITE)) {
    Serial.println("ERROR: I2C start failed (block write)");
    i2c_stop();
    blockBuffer[0] = 0;
    return 0;
  }
  i2c_write(command);
  if (!i2c_rep_start((deviceAddress << 1) + I2C_READ)) {
    Serial.println("ERROR: I2C repeated start failed (block read)");
    i2c_stop();
    blockBuffer[0] = 0;
    return 0;
  }
  num_bytes = i2c_read(false); // first byte is the length
  num_bytes = constrain(num_bytes, 0, blockBufferLen - 2); // leave room for null terminator
  for (x = 0; x < num_bytes - 1; x++) {
    blockBuffer[x] = i2c_read(false);
  }
  blockBuffer[x++] = i2c_read(true); // NAck the last byte
  blockBuffer[x] = 0;                // null-terminate
  i2c_stop();
  return num_bytes;
}

void scan()
{
  Serial.println("Scanning I2C bus...");
  for (byte i = 0; i < 127; i++) {
    bool ack = i2c_start(i << 1 | I2C_WRITE);
    if (ack) {
      Serial.print("Address: 0x");
      Serial.print(i, HEX);
      Serial.println(": OK");
      Serial.flush();
    }
    i2c_stop();
  }
  Serial.println("Scan complete.");
}

void loop()
{
  uint8_t length_read = 0;
  Serial.println("Battery info: ");

  Serial.print("Manufacturer Name: ");
  length_read = i2c_smbus_read_block(MFG_NAME, i2cBuffer, bufferLen);
  Serial.write(i2cBuffer, length_read);
  Serial.println(" ");

  Serial.print("Device Name: ");
  length_read = i2c_smbus_read_block(DEV_NAME, i2cBuffer, bufferLen);
  Serial.write(i2cBuffer, length_read);
  Serial.println("");

  Serial.print("Chemistry: ");
  length_read = i2c_smbus_read_block(CELL_CHEM, i2cBuffer, bufferLen);
  Serial.write(i2cBuffer, length_read);
  Serial.println("");

  Serial.print("Manufacturer Data: ");
  length_read = i2c_smbus_read_block(MFG_DATA, i2cBuffer, bufferLen);
  Serial.write(i2cBuffer, length_read);
  Serial.println(" ");

  String formatted_date = "Manufacture Date (Y-M-D): ";
  uint16_t mdate = fetchWord(MFG_DATE);
  int mday   = B00011111 & mdate;
  int mmonth = (mdate >> 5) & B00001111;
  int myear  = 1980 + ((mdate >> 9) & B01111111);
  formatted_date += myear;
  formatted_date += "-";
  formatted_date += mmonth;
  formatted_date += "-";
  formatted_date += mday;
  Serial.println(formatted_date);

  Serial.print("Mfg year: ");
  Serial.println(myear);

  Serial.print("Serial Number: ");
  Serial.println(fetchWord(SERIAL_NUM));

  Serial.print("Specification Info: ");
  Serial.println(fetchWord(SPEC_INFO));

  Serial.print("Battery Mode (BIN): 0b");
  Serial.println(fetchWord(BATTERY_MODE), BIN);

  Serial.print("Battery Status (BIN): 0b");
  Serial.println(fetchWord(BATTERY_STATUS), BIN);

  Serial.println(" ");
  Serial.println(" ");
  Serial.println(" ");

  Serial.print("Design Voltage: ");
  Serial.println((float(fetchWord(DESIGN_VOLTAGE)) / 1000), 2);

  Serial.print("Max Charging Current (mA): ");
  Serial.println(fetchWord(CHARGING_CURRENT));

  Serial.print("Max Charging Voltage: ");
  Serial.println(fetchWord(CHARGING_VOLTAGE));

  Serial.println(" ");
  Serial.println("*********Current data*********");

  Serial.print("State of Health: ");
  Serial.println(fetchWord(STATE_OF_HEALTH));

  Serial.print("Voltage: ");
  Serial.println((float(fetchWord(VOLTAGE)) / 1000), 2);

  Serial.print("Temp C: ");
  uint16_t tempk = fetchWord(TEMPERATURE);
  Serial.println((float)tempk / 10.0 - 273.15);

  // CURRENT is a signed value: positive = charging, negative = discharging
  Serial.print("Current (mA): ");
  Serial.println((int16_t)fetchWord(CURRENT));

  Serial.print("Cycle Count: ");
  Serial.println(fetchWord(CYCLE_COUNT));

  Serial.print("Design Capacity: ");
  Serial.println(fetchWord(DESIGN_CAPACITY));

  Serial.print("Full Charge Capacity: ");
  Serial.println(fetchWord(FULL_CHARGE_CAPACITY));

  Serial.print("Remaining Capacity: ");
  Serial.println(fetchWord(REMAINING_CAPACITY));

  Serial.print("Relative Charge (%): ");
  Serial.println(fetchWord(RELATIVE_SOC));

  Serial.print("Absolute Charge (%): ");
  Serial.println(fetchWord(ABSOLUTE_SOC));

  Serial.print("Minutes remaining for full charge: ");
  Serial.println(fetchWord(TIME_TO_FULL));

  Serial.print("Cell 1 Voltage: ");
  Serial.println((float)fetchWord(CELL1_VOLTAGE) / 1000);
  Serial.print("Cell 2 Voltage: ");
  Serial.println((float)fetchWord(CELL2_VOLTAGE) / 1000);
  Serial.print("Cell 3 Voltage: ");
  Serial.println((float)fetchWord(CELL3_VOLTAGE) / 1000);
  Serial.print("Cell 4 Voltage: ");
  Serial.println((float)fetchWord(CELL4_VOLTAGE) / 1000);
  Serial.println();

  Serial.println("**********************");

  delay(10000);
}
