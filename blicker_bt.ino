#include <SoftwareSerial.h>

// Используем аналоговые пины A4 и A5 для Bluetooth
SoftwareSerial BTserial(A4, A5); // RX на A4, TX на A5

// ============================================================================
// КОНСТАНТЫ ДЛЯ ПИНОВ (ПОРТЫ ВВОДА/ВЫВОДА)
// ============================================================================

const int MAIN_LED_PIN = 6;      // Пин основного светодиода (моргающий)
const int STATUS_LED_ACTIVE = 3; // Пин светодиода статуса "активный режим"
const int STATUS_LED_IDLE = 5;   // Пин светодиода статуса "режим ожидания"
const int BUTTON_PIN = 2;        // Пин кнопки управления (используем INPUT_PULLUP)

// ============================================================================
// КОНСТАНТЫ ДЛЯ BLUETOOTH КОММАНД
// ============================================================================

const char* COMMAND_ON = "ON";    // Команда включения моргания
const char* COMMAND_OFF = "OFF";  // Команда выключения моргания
const char COMMAND_START_MARKER = '<'; // Маркер начала команды
const char COMMAND_END_MARKER = '>';   // Маркер конца команды

// ============================================================================
// ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ДЛЯ УПРАВЛЕНИЯ СОСТОЯНИЕМ
// ============================================================================

// Флаги состояния системы
bool isBlinkingActive = false;   // true = моргание активно, false = остановлено
bool isLedOn = false;            // Текущее состояние MAIN_LED_PIN: true = ВКЛ, false = ВЫКЛ
bool hasNewData = false;         // Флаг наличия новых данных от Bluetooth

// Таймер для неблокирующего управления миганием
unsigned long previousBlinkTime = 0;  // Время последнего переключения светодиода
const long BLINK_INTERVAL_MS = 1000;  // Интервал мигания в миллисекундах (1 сек)

// Буфер для приема данных по Bluetooth
const byte BUFFER_SIZE = 20;
char receivedChars[BUFFER_SIZE];

// ============================================================================
// ФУНКЦИЯ SETUP - ВЫПОЛНЯЕТСЯ ОДИН РАЗ ПРИ ЗАПУСКЕ
// ============================================================================

void setup() {
  // ============================================
  // НАСТРОЙКА РЕЖИМОВ ПИНОВ
  // ============================================
  
  pinMode(MAIN_LED_PIN, OUTPUT);
  pinMode(STATUS_LED_ACTIVE, OUTPUT);
  pinMode(STATUS_LED_IDLE, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  // Аналоговые пины тоже нужно настроить при использовании как цифровых
  pinMode(A4, INPUT);  // Для RX (вход)
  // A5 для TX настраивается внутри SoftwareSerial автоматически
  
  // ============================================
  // ИНИЦИАЛИЗАЦИЯ ПОСЛЕДОВАТЕЛЬНЫХ ПОРТОВ
  // ============================================
  
  Serial.begin(9600);
  BTserial.begin(9600);
  
  // ============================================
  // НАЧАЛЬНАЯ КОНФИГУРАЦИЯ СИСТЕМЫ
  // ============================================
  
  Serial.println("========================================");
  Serial.println("СИСТЕМА УПРАВЛЕНИЯ СВЕТОДИОДАМИ");
  Serial.println("========================================");
  Serial.println("Состояние: Инициализирована");
  Serial.println("Действие: Нажмите кнопку для управления");
  Serial.println("Доступные Bluetooth команды:");
  Serial.println("  <ON>  - включить моргание");
  Serial.println("  <OFF> - выключить моргание");
  
  digitalWrite(STATUS_LED_IDLE, HIGH);
  digitalWrite(MAIN_LED_PIN, LOW);
  digitalWrite(STATUS_LED_ACTIVE, LOW);
  
  Serial.println("SETUP: Инициализация завершена успешно");
  Serial.print("Bluetooth на пинах: RX=A4(");
  Serial.print(A4);
  Serial.print("), TX=A5(");
  Serial.print(A5);
  Serial.println(")");
}

// ... остальные функции остаются БЕЗ ИЗМЕНЕНИЙ (как в вашем исходном коде)
// ============================================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================================================

void updateStatusLEDs() {
    digitalWrite(STATUS_LED_ACTIVE, isBlinkingActive ? HIGH : LOW);
    digitalWrite(STATUS_LED_IDLE, isBlinkingActive ? LOW : HIGH);
}

void handleStateChange() {
    if (isBlinkingActive) {
        Serial.println(">> РЕЖИМ: Моргание ВКЛЮЧЕНО");
        Serial.println("   Основной светодиод начал мигать с интервалом 1 секунда");
        
        updateStatusLEDs();
        previousBlinkTime = millis();
        isLedOn = false;
        digitalWrite(MAIN_LED_PIN, LOW);
        
    } else {
        Serial.println(">> РЕЖИМ: Моргание ВЫКЛЮЧЕНО");
        Serial.println("   Система перешла в режим ожидания");
        
        updateStatusLEDs();
        digitalWrite(MAIN_LED_PIN, LOW);
    }
}

bool isButtonPressed() {
    int currentButtonState = digitalRead(BUTTON_PIN);
    static bool wasPreviouslyPressed = false;
    
    if (currentButtonState == LOW && !wasPreviouslyPressed) {
        wasPreviouslyPressed = true;
        delay(50);
        return true;
    }
    
    delay(50);
    
    if (currentButtonState == HIGH) {
        wasPreviouslyPressed = false;
    }
    
    return false;
}

void processReceivedData() {  
    hasNewData = false;
    
    Serial.print("Получена команда: ");
    Serial.println(receivedChars);
    
    trimString(receivedChars);

    if (strcmp(receivedChars, COMMAND_ON) == 0) { 
        isBlinkingActive = true;
        handleStateChange();
        Serial.println("Команда ON успешно обработана");
    }
    else if (strcmp(receivedChars, COMMAND_OFF) == 0) {
        isBlinkingActive = false;
        handleStateChange();
        Serial.println("Команда OFF успешно обработана");
    }       
    else {
        Serial.print("ОШИБКА: Неизвестная команда: '");
        Serial.print(receivedChars);
        Serial.println("'");
        Serial.println("Ожидаемые команды: ON, OFF");
    }
}

void trimString(char* str) {
    int i = 0;
    
    while (str[i] == ' ' || str[i] == '\t' || str[i] == '\n' || str[i] == '\r') {
        i++;
    }
    
    if (i > 0) {
        int j = 0;
        while (str[i] != '\0') {
            str[j] = str[i];
            i++;
            j++;
        }
        str[j] = '\0';
    }
    
    i = strlen(str) - 1;
    while (i >= 0 && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n' || str[i] == '\r')) {
        str[i] = '\0';
        i--;
    }
}

void receiveBluetoothData() {
    static boolean isReceiving = false;
    static byte bufferIndex = 0;
    char receivedChar;

    if (BTserial.available() > 0) {
        receivedChar = BTserial.read();
        
        if (isReceiving == true) {
            if (receivedChar != COMMAND_END_MARKER) {
                if (bufferIndex < BUFFER_SIZE - 1) {
                    receivedChars[bufferIndex] = receivedChar;
                    bufferIndex++;
                } else {
                    Serial.println("ОШИБКА: Переполнение буфера команды");
                    isReceiving = false;
                    bufferIndex = 0;
                }
            } else {
                receivedChars[bufferIndex] = '\0';
                isReceiving = false;
                bufferIndex = 0;
                hasNewData = true;
            }
        } 
        else if (receivedChar == COMMAND_START_MARKER) { 
            isReceiving = true;
            bufferIndex = 0;
            receivedChars[0] = '\0';
        
    }
}

void handleBlinking() {
    unsigned long currentTime = millis();
    
    if (isBlinkingActive) {
        if (currentTime - previousBlinkTime >= BLINK_INTERVAL_MS) {
            previousBlinkTime = currentTime;
            isLedOn = !isLedOn;
            digitalWrite(MAIN_LED_PIN, isLedOn ? HIGH : LOW);
        }
    }
}

void handleBluetoothCommunication() {
    if (BTserial.available() > 0) {  
        receiveBluetoothData(); 
    }
    
    if (hasNewData) { 
        processReceivedData(); 
    }
}

// ============================================================================
// ОСНОВНОЙ ЦИКЛ ПРОГРАММЫ - ВЫПОЛНЯЕТСЯ БЕСКОНЕЧНО
// ============================================================================

void loop() {
    if (isButtonPressed()) {
        isBlinkingActive = !isBlinkingActive;
        handleStateChange();
    }

    handleBluetoothCommunication();
    handleBlinking();
}