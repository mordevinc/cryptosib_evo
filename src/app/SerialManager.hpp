// Менеджер последовательного порта для обмена данными с Arduino-токеном.
// Наследуется от QObject для использования асинхронных сигналов и слотов Qt.
#pragma once
#include <QObject>
#include <QSerialPort>
#include <QString>

class SerialManager : public QObject {
    Q_OBJECT
public:
    explicit SerialManager(QObject* parent = nullptr);
    
    // Подключение к порту. Возвращает true при успешном открытии.
    bool connect_to(const QString& port_name, qint32 baud = 9600);
    
    // Отправка команды на Arduino (автоматически добавляет '\n' в конец строки).
    void send_command(const QString& cmd);
    
    // Получение последнего принятого 6-значного TOTP-кода.
    QString last_code() const;

signals:
    void code_received(const QString& code);           // Срабатывает при получении строки "CODE:XXXXXX"
    void error(const QString& msg);                    // Срабатывает при ошибке открытия или чтения порта
    void connected();                                  // Срабатывает при успешном подключении
    void disconnected();                               // Сигнал отключения (зарезервирован)
    void message_received(const QString& msg);         // Срабатывает для любой принятой строки (используется для логирования ACK, DEBUG_DT и т.д.)

private slots:
    void on_ready_read();                              // Слот обработки входящих данных из порта
    void on_error(QSerialPort::SerialPortError err);   // Слот обработки системных ошибок порта

private:
    QSerialPort serial_;  // Объект управления последовательным портом Qt
    QString last_code_;   // Кэш последнего полученного кода для быстрого доступа
};