// Прошивка аппаратного TOTP-токена на базе ATMega328P.
// Реализует генерацию одноразовых кодов по RFC 6238 (HMAC-SHA1)
// и синхронизацию времени с ПК через последовательный порт.
// Секретный ключ генерируется при первом подключении и хранится в EEPROM.

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>
#include <TOTP.h>
#include <sha1.h>
#include <EEPROM.h>

//  Пины DS1302 
// Порядок аргументов в конструкторе ThreeWire: IO(DAT), SCLK(CLK), CE(RST)
const int RTC_CLK = 2;
const int RTC_DAT = 3;
const int RTC_RST = 4;

ThreeWire myWire(RTC_DAT, RTC_CLK, RTC_RST);
RtcDS1302<ThreeWire> Rtc(myWire);

// LCD1602 с I2C-адаптером (адрес 0x27, 16 символов, 2 строки)
LiquidCrystal_I2C lcd(0x27, 16, 2);

//  Хранение секретного ключа в EEPROM 
// Адрес в EEPROM, где хранится ключ (20 байт)
const int SECRET_ADDR = 0;
// Флаг "ключ уже получен от ПК" (1 байт)
const int INIT_FLAG_ADDR = 20;
// Магическое число, означающее, что ключ уже инициализирован
const uint8_t INIT_MAGIC = 0xA5;

// Циклический буфер для чтения Serial.
char cmdBuffer[32];
uint8_t cmdIndex = 0;

uint8_t hmacKey[20];      // Секретный ключ TOTP (загружается из EEPROM)
TOTP* totp = nullptr;     // Указатель на объект TOTP (создаётся после загрузки ключа)
bool secret_ready = false; // Флаг готовности ключа к использованию

// Загрузка ключа из EEPROM в память
void loadSecret() {
    for (int i = 0; i < 20; i++) {
        hmacKey[i] = EEPROM.read(SECRET_ADDR + i);
    }
    secret_ready = true;
    totp = new TOTP(hmacKey, 20);
}

// Сохранение ключа в EEPROM (при получении от ПК)
void saveSecret(const uint8_t* key) {
    for (int i = 0; i < 20; i++) {
        EEPROM.write(SECRET_ADDR + i, key[i]);
        hmacKey[i] = key[i];
    }
    EEPROM.write(INIT_FLAG_ADDR, INIT_MAGIC);
    secret_ready = true;
    totp = new TOTP(hmacKey, 20);
}

// Преобразование Unix-времени (секунды с 01.01.1970) в структуру RtcDateTime.
// Учитывает високосные годы для корректного расчёта календарной даты.
static RtcDateTime unixToRtcDateTime(int64_t unix_sec) {
    int64_t days = unix_sec / 86400;
    int64_t rem  = unix_sec % 86400;
    int hr = rem / 3600;
    int mn = (rem % 3600) / 60;
    int sc = rem % 60;

    uint16_t year = 1970;
    while (true) {
        bool leap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
        int yd = leap ? 366 : 365;
        if (days < yd) break;
        days -= yd;
        year++;
    }
    static const uint8_t mdays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
    uint8_t mon = 1;
    while (true) {
        uint8_t md = mdays[mon-1] + ((mon == 2 && leap) ? 1 : 0);
        if (days < md) break;
        days -= md;
        mon++;
    }
    uint8_t date = days + 1;
    return RtcDateTime(year, mon, date, hr, mn, sc);
}

void setup() {
    Serial.begin(9600);
    
    lcd.init();
    lcd.backlight();
    
    // Инициализация RTC: снимаем защиту от записи и запускаем генератор тактов
    Rtc.Begin();
    Rtc.SetIsWriteProtected(false);
    Rtc.SetIsRunning(true);

    // Проверяем, был ли уже получен ключ от ПК
    if (EEPROM.read(INIT_FLAG_ADDR) == INIT_MAGIC) {
        loadSecret();
        lcd.print("TOTP token");
        delay(1000);
        lcd.clear();
    } else {
        // Первое подключение — ждём команду SET_SECRET от ПК
        lcd.print("Need pairing");
        Serial.println("NEED_SECRET");
    }
}

void loop() {
    // Если ключ ещё не получен — ждём команду SET_SECRET
    if (!secret_ready) {
        if (Serial.available()) {
            String cmd = Serial.readStringUntil('\n');
            cmd.trim();
            if (cmd.startsWith("SET_SECRET:")) {
                String hex = cmd.substring(11);
                if (hex.length() == 40) {  // 20 байт = 40 hex-символов
                    uint8_t key[20];
                    for (int i = 0; i < 20; i++) {
                        unsigned int b;
                        sscanf(hex.c_str() + i*2, "%02x", &b);
                        key[i] = (uint8_t)b;
                    }
                    saveSecret(key);
                    Serial.println("SECRET_SAVED");
                    lcd.clear();
                    lcd.print("Ready");
                    delay(1000);
                }
            }
        }
        return;
    }

    // Чтение текущего времени из RTC и преобразование в Unix-время
    RtcDateTime now = Rtc.GetDateTime();
    int64_t unix_time = now.Unix32Time();
    
    // Генерация 6-значного TOTP-кода для текущего временного окна
    char* code = totp->getCode((long)unix_time);

    // Обновление дисплея (2 раза в секунду)
    lcd.setCursor(0, 0);
    lcd.print("TOTP: ");
    lcd.print(code);
    lcd.setCursor(0, 1);
    lcd.print("U:");
    lcd.print((long)unix_time);
    lcd.print("    "); // Затирание остатков старых символов пробелами

    // Неблокирующая обработка входящих команд по Serial
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n') {
            cmdBuffer[cmdIndex] = '\0'; // Завершение строки нуль-терминатором
            cmdIndex = 0;
            processCommand(cmdBuffer, code, unix_time);
        } else if (cmdIndex < sizeof(cmdBuffer) - 1) {
            cmdBuffer[cmdIndex++] = c; // Накопление символа в буфер
        }
    }
    delay(500); 
}

// Обработчик текстовых команд, поступающих от ПК
void processCommand(char* cmd, char* code, int64_t unix_time) {
    if (strcmp(cmd, "GET_CODE") == 0) {
        // Отправка текущего TOTP-кода
        Serial.print("CODE:");
        Serial.println(code);
    } 
    else if (strcmp(cmd, "GET_TIME") == 0) {
        // Отправка текущего Unix-времени для отладки рассинхрона
        Serial.print("TIME:");
        Serial.println((long)unix_time);
    } 
    else if (strncmp(cmd, "SET_TIME:", 9) == 0) {
        // Синхронизация времени: безопасный парсинг Unix-времени из строки
        long ts = atol(cmd + 9); 
        RtcDateTime dt = unixToRtcDateTime((int64_t)ts);
        
        // Отладочный вывод преобразованной календарной даты
        Serial.print("DEBUG_DT:");
        Serial.print(dt.Year()); Serial.print("-");
        Serial.print(dt.Month()); Serial.print("-");
        Serial.print(dt.Day()); Serial.print(" ");
        Serial.print(dt.Hour()); Serial.print(":");
        Serial.print(dt.Minute()); Serial.print(":");
        Serial.println(dt.Second());
        
        // Запись нового времени в регистры DS1302
        Rtc.SetIsWriteProtected(false);
        Rtc.SetDateTime(dt);
        Rtc.SetIsWriteProtected(true);
        
        lcd.clear(); // Визуальное подтверждение успешной записи на экране
        Serial.println("ACK");
    } 
    else if (strcmp(cmd, "GET_RTC") == 0) {
        // Прямое чтение сырых значений из регистров RTC для диагностики
        RtcDateTime now = Rtc.GetDateTime();
        Serial.print("RTC_READ:");
        Serial.print(now.Year()); Serial.print("-");
        Serial.print(now.Month()); Serial.print("-");
        Serial.print(now.Day()); Serial.print(" ");
        Serial.print(now.Hour()); Serial.print(":");
        Serial.print(now.Minute()); Serial.print(":");
        Serial.println(now.Second());
    }
}
