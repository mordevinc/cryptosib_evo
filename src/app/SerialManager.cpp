#include "SerialManager.hpp"
#include <QDebug>

// Конструктор: привязка сигналов состояния порта к внутренним слотам обработки
SerialManager::SerialManager(QObject* parent) : QObject(parent) {
    connect(&serial_, &QSerialPort::readyRead,
            this, &SerialManager::on_ready_read);
    connect(&serial_, &QSerialPort::errorOccurred,
            this, &SerialManager::on_error);
}

// Настройка параметров и открытие последовательного порта
bool SerialManager::connect_to(const QString& port_name, qint32 baud) {
    if (serial_.isOpen()) {
        serial_.close(); // Принудительно закрываем, если порт уже был открыт
    }
    serial_.setPortName(port_name);
    serial_.setBaudRate(baud);
    serial_.setDataBits(QSerialPort::Data8);           // 8 бит данных
    serial_.setParity(QSerialPort::NoParity);          // Без бита четности
    serial_.setStopBits(QSerialPort::OneStop);         // 1 стоп-бит
    serial_.setFlowControl(QSerialPort::NoFlowControl); // Без аппаратного управления потоком

    if (!serial_.open(QSerialPort::ReadWrite)) {
        emit error(serial_.errorString());
        return false;
    }
    emit connected();
    return true;
}

// Отправка текстовой команды. Добавляем '\n', так как Arduino ждет окончания строки (readStringUntil)
void SerialManager::send_command(const QString& cmd) {
    if (!serial_.isOpen()) {
        emit error("Serial port is not open");
        return;
    }
    serial_.write((cmd + "\n").toUtf8());
}

// Асинхронная обработка входящих данных из буфера порта
void SerialManager::on_ready_read() {
    // Читаем построчно, пока в буфере есть полные строки
    while (serial_.canReadLine()) {
        QString line = QString::fromUtf8(serial_.readLine()).trimmed();
        if (line.startsWith("CODE:")) {
            // Извлекаем 6 цифр, пропуская префикс "CODE:" (длина 5 символов)
            last_code_ = line.mid(5);
            emit code_received(last_code_);
            emit message_received(line);
        } else if (!line.isEmpty()) {
            // Любые другие ответы (ACK, DEBUG_DT, TIME) отправляем только в лог
            emit message_received(line);
        }
    }
}

// Обработка системных ошибок последовательного порта
void SerialManager::on_error(QSerialPort::SerialPortError err) {
    if (err == QSerialPort::NoError) return; // Игнорируем отсутствие ошибок
    emit error(serial_.errorString());
}

// Геттер для последнего полученного кода
QString SerialManager::last_code() const { 
    return last_code_; 
}