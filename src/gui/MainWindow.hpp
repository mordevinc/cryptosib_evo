// Главное окно приложения. Содержит сайдбар с навигацией по 5 страницам:
// 2FA, Шифрование, Хеширование, ЭЦП, Ключи. До прохождения аутентификации
// все пункты кроме 2FA заблокированы.

#pragma once
#include <QMainWindow>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include "../app/SerialManager.hpp"
#include "../app/CryptoManager.hpp"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);

private slots:
    // 2FA
    void connect_serial();      // Подключение к Arduino по UART
    void verify_2fa();          // Проверка введённого TOTP-кода
    void show_error(const QString& msg);  // Вывод ошибки в лог

    // Шифрование
    void select_encrypt_file(); // Выбор файла через диалог
    void do_encrypt();          // Шифрование файла алгоритмом Магма
    void do_decrypt();          // Расшифрование файла
    void gen_enc_key();         // Генерация случайного ключа (256 бит)
    void gen_enc_iv();          // Генерация случайного IV (64 бита)

    // Хеширование
    void select_hash_file();    // Выбор файла для хеширования
    void do_hash();             // Вычисление хеша Стрибог-256

    // ЭЦП
    void select_sign_file();    // Выбор файла для подписи
    void gen_gost_keys();       // Генерация пары ключей ГОСТ Р 34.10-2012
    void do_sign();             // Подписание файла
    void select_verify_file();  // Выбор файла для проверки подписи
    void select_verify_sig();   // Выбор файла подписи (.sig)
    void select_verify_pubkey();// Выбор публичного ключа
    void do_verify();           // Проверка электронной подписи

    // Ключи
    void km_gen_magma_key();    // Генерация ключа Магмы
    void km_save_magma_key();   // Сохранение ключа в файл .key
    void km_load_magma_key();   // Загрузка ключа из файла
    void km_gen_magma_iv();     // Генерация IV
    void km_save_magma_iv();    // Сохранение IV в файл .iv
    void km_load_magma_iv();    // Загрузка IV из файла
    void km_gen_gost_pair();    // Генерация пары ключей ЭЦП
    void km_save_priv();        // Сохранение приватного ключа в PEM
    void km_load_priv();        // Загрузка приватного ключа
    void km_save_pub();         // Сохранение публичного ключа
    void km_load_pub();         // Загрузка публичного ключа

private:
    void setupSidebar();        // Инициализация сайдбара с иконками
    void setup_2fa_page();      // Создание страницы 2FA
    void setup_crypto_pages();  // Создание страниц шифрования и хеширования
    void setup_signature_page();// Создание страницы ЭЦП
    void setup_keys_page();     // Создание страницы управления ключами

    SerialManager* serial_;     // Менеджер последовательного порта
    QListWidget*   sidebar_;    // Виджет сайдбара
    QStackedWidget* stack_;     // Стек страниц (переключение по клику)

    // 2FA
    QComboBox* port_combo_;     // Выбор порта (/dev/ttyACM0, /dev/ttyUSB0)
    QPushButton* connect_btn_;  // Кнопка подключения
    QLineEdit* code_input_;     // Поле ввода 6-значного кода
    QPushButton* verify_btn_;   // Кнопка проверки кода
    QLabel* code_label_;        // Подсказка для пользователя

    // Шифрование
    QLineEdit* enc_file_path_;  // Путь к файлу для шифрования
    QLineEdit* enc_key_edit_;   // Ключ Магмы (64 hex-символа)
    QLineEdit* enc_iv_edit_;    // Вектор инициализации (16 hex-символов)
    QPushButton* gen_key_btn_;  // Кнопка генерации ключа
    QPushButton* gen_iv_btn_;   // Кнопка генерации IV

    // Хеширование
    QLineEdit* hash_file_path_; // Путь к файлу для хеширования
    QTextEdit* hash_output_;    // Поле вывода хеш-дайджеста

    // ЭЦП
    QLineEdit* sign_file_path_; // Файл для подписи
    QLineEdit* sign_priv_path_; // Путь к приватному ключу
    QLineEdit* sign_pub_path_;  // Путь к публичному ключу
    QLineEdit* sign_output_;    // Поле вывода подписи (hex)
    QLineEdit* verify_file_path_; // Файл для проверки
    QLineEdit* verify_sig_path_;  // Файл подписи
    QLineEdit* verify_pub_path_;  // Публичный ключ для проверки
    QLabel*    verify_result_;    // Результат проверки ("Подпись верна/неверна")

    // Ключи
    QLineEdit* km_magma_key_edit_;  // Ключ Магмы (вкладка ключей)
    QLineEdit* km_magma_iv_edit_;   // IV (вкладка ключей)
    QTextEdit* km_priv_pem_edit_;   // Приватный ключ PEM
    QTextEdit* km_pub_pem_edit_;    // Публичный ключ PEM

    QTextEdit* log_;            // Журнал операций (внизу окна)
    
    // Секретный ключ TOTP загружается из файла secret.key
    // при первом подключении токена (pairing)
};