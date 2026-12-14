#include "MainWindow.hpp"
#include "theme.hpp"
#include "../app/KeyManager.hpp"
#include "../app/FileManager.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QWidget>
#include <QGroupBox>
#include <QTimer>
#include <QFileDialog>
#include <QFile>
#include <QDebug>
#include <QMessageBox>
#include <QSplitter>
#include <ctime>
#include <QComboBox>

#include <random>  
#include <cstdio>   

// Конструктор главного окна. Создаёт всю структуру интерфейса:
// сайдбар слева, стек страниц справа, лог внизу.
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Сайдбар с иконками
    sidebar_ = new QListWidget(this);
    sidebar_->setObjectName("sidebar");
    sidebar_->setFixedWidth(200);
    sidebar_->setIconSize(QSize(20, 20));

    // Стек страниц (переключается по клику на сайдбар)
    stack_ = new QStackedWidget(this);

    // Левая панель: заголовок + сайдбар
    auto* leftPanel = new QWidget();
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(0);

    auto* title = new QLabel("КриптоСиб");
    title->setObjectName("appTitle");
    leftLayout->addWidget(title);
    leftLayout->addWidget(sidebar_);

    // Основная область: сайдбар + стек страниц
    auto* content = new QWidget();
    auto* contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    contentLayout->addWidget(leftPanel);
    contentLayout->addWidget(stack_, 1);

    // Журнал операций внизу
    log_ = new QTextEdit(this);
    log_->setObjectName("log");
    log_->setReadOnly(true);
    log_->setMaximumHeight(140);

    // Центральный виджет: контент + лог
    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(content, 1);
    mainLayout->addWidget(log_);
    setCentralWidget(central);

    // Создаём все страницы
    setup_2fa_page();
    setup_crypto_pages();       // Добавляет 2 страницы: шифрование, хеширование
    setup_signature_page();
    setup_keys_page();

    // Заполняем сайдбар пунктами меню
    setupSidebar();

    // Блокируем все пункты кроме 2FA до прохождения аутентификации
    for (int i = 1; i < sidebar_->count(); ++i) {
        auto* it = sidebar_->item(i);
        it->setFlags(it->flags() & ~Qt::ItemIsEnabled);
    }

    setWindowTitle("Программно-аппаратный комплекс шифрования с TOTP-токеном");
    resize(1000, 750);

    // Менеджер последовательного порта для связи с Arduino
    serial_ = new SerialManager(this);
    connect(serial_, &SerialManager::error, this, &MainWindow::show_error);
    connect(serial_, &SerialManager::connected, this, [this]{
        log_->append("Serial connected");
    });
    connect(serial_, &SerialManager::message_received, this, [this](const QString& msg){
        log_->append("← " + msg);
    });
}

// Заполнение сайдбара пунктами меню с иконками
void MainWindow::setupSidebar() {
    struct Entry { Theme::Icon icon; QString label; };
    QList<Entry> entries = {
        { Theme::Icon::Shield, "2FA"          },
        { Theme::Icon::Lock,   "Шифрование"   },
        { Theme::Icon::Hash,   "Хеширование"  },
        { Theme::Icon::Pen,    "ЭЦП"          },
        { Theme::Icon::Key,    "Ключи"        }
    };

    for (const auto& e : entries) {
        auto* item = new QListWidgetItem(Theme::makeIcon(e.icon), e.label);
        item->setSizeHint(QSize(0, 44));
        sidebar_->addItem(item);
    }

    // При клике на пункт сайдбара переключаем страницу в стеке
    connect(sidebar_, &QListWidget::currentRowChanged,
            stack_, &QStackedWidget::setCurrentIndex);
    sidebar_->setCurrentRow(0);
}

// Страница 2FA: подключение Arduino и проверка TOTP-кода
void MainWindow::setup_2fa_page() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* header = new QLabel("Аутентификация (2FA)");
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #ffffff;");
    layout->addWidget(header);

    // Выбор порта для подключения Arduino
    auto* top = new QHBoxLayout();
    port_combo_ = new QComboBox();
    port_combo_->setEditable(true);  // Разрешён ручной ввод пути
    port_combo_->addItem("/dev/ttyACM0");
    port_combo_->addItem("/dev/ttyUSB0");
    port_combo_->setCurrentText("/dev/ttyACM0");
    port_combo_->setMinimumWidth(220);
    port_combo_->lineEdit()->setPlaceholderText("или введите путь вручную");
    connect_btn_ = new QPushButton("Подключить");
    top->addWidget(new QLabel("Порт:"));
    top->addWidget(port_combo_);
    top->addWidget(connect_btn_);
    layout->addLayout(top);

    code_label_ = new QLabel("Введите код с LCD-экрана Arduino");
    code_label_->setStyleSheet("font-size: 14px; color: #cccccc;");
    layout->addWidget(code_label_);

    // Поле ввода кода и кнопка проверки
    auto* verify_row = new QHBoxLayout();
    code_input_ = new QLineEdit();
    code_input_->setPlaceholderText("6-значный код");
    code_input_->setMaxLength(6);
    verify_btn_ = new QPushButton("Проверить 2FA");
    verify_row->addWidget(code_input_);
    verify_row->addWidget(verify_btn_);
    layout->addLayout(verify_row);

    layout->addStretch();
    stack_->addWidget(page);

    connect(connect_btn_, &QPushButton::clicked, this, &MainWindow::connect_serial);
    connect(verify_btn_,  &QPushButton::clicked, this, &MainWindow::verify_2fa);
}

// Страницы шифрования и хеширования
void MainWindow::setup_crypto_pages() {
    // ─── Страница шифрования ───
    auto* enc_page = new QWidget();
    auto* enc_layout = new QVBoxLayout(enc_page);
    enc_layout->setContentsMargins(24, 24, 24, 24);
    enc_layout->setSpacing(14);

    auto* h = new QLabel("Шифрование (Магма)");
    h->setStyleSheet("font-size: 20px; font-weight: bold; color: #ffffff;");
    enc_layout->addWidget(h);

    auto* form = new QFormLayout();
    form->setSpacing(10);

    // Выбор файла для шифрования
    enc_file_path_ = new QLineEdit();
    enc_file_path_->setReadOnly(true);
    auto* browse_enc_btn = new QPushButton("Обзор...");
    auto* file_row = new QHBoxLayout();
    file_row->addWidget(enc_file_path_);
    file_row->addWidget(browse_enc_btn);
    form->addRow("Файл:", file_row);

    // Поле ключа (256 бит = 64 hex-символа)
    enc_key_edit_ = new QLineEdit();
    enc_key_edit_->setPlaceholderText("64 hex-символа");
    gen_key_btn_ = new QPushButton("Сгенерировать");
    auto* key_row = new QHBoxLayout();
    key_row->addWidget(enc_key_edit_);
    key_row->addWidget(gen_key_btn_);
    form->addRow("Ключ (256 бит):", key_row);

    // Поле вектора инициализации (64 бита = 16 hex-символов)
    enc_iv_edit_ = new QLineEdit();
    enc_iv_edit_->setPlaceholderText("16 hex-символов");
    gen_iv_btn_ = new QPushButton("Сгенерировать");
    auto* iv_row = new QHBoxLayout();
    iv_row->addWidget(enc_iv_edit_);
    iv_row->addWidget(gen_iv_btn_);
    form->addRow("IV (64 бита):", iv_row);

    // Кнопки шифрования и расшифрования
    auto* btn_row = new QHBoxLayout();
    auto* enc_run_btn_ = new QPushButton("Зашифровать в .enc");
    auto* dec_run_btn_ = new QPushButton("Расшифровать .enc");
    dec_run_btn_->setObjectName("secondary");
    btn_row->addWidget(enc_run_btn_);
    btn_row->addWidget(dec_run_btn_);
    form->addRow("Действие:", btn_row);

    enc_layout->addLayout(form);
    enc_layout->addStretch();
    stack_->addWidget(enc_page);

    // ─── Страница хеширования ───
    auto* hash_page = new QWidget();
    auto* hash_layout = new QVBoxLayout(hash_page);
    hash_layout->setContentsMargins(24, 24, 24, 24);
    hash_layout->setSpacing(14);

    auto* hh = new QLabel("Хеширование (Стрибог-256)");
    hh->setStyleSheet("font-size: 20px; font-weight: bold; color: #ffffff;");
    hash_layout->addWidget(hh);

    hash_file_path_ = new QLineEdit();
    hash_file_path_->setReadOnly(true);
    auto* browse_hash_btn = new QPushButton("Выбрать файл...");
    auto* h_file_row = new QHBoxLayout();
    h_file_row->addWidget(new QLabel("Файл:"));
    h_file_row->addWidget(hash_file_path_);
    h_file_row->addWidget(browse_hash_btn);
    hash_layout->addLayout(h_file_row);

    auto* hash_btn = new QPushButton("Вычислить хеш");
    hash_layout->addWidget(hash_btn);

    hash_output_ = new QTextEdit();
    hash_output_->setReadOnly(true);
    hash_output_->setPlaceholderText("Здесь появится хеш...");
    hash_layout->addWidget(hash_output_, 1);

    stack_->addWidget(hash_page);

    // Подключаем сигналы к слотам
    connect(browse_enc_btn, &QPushButton::clicked, this, &MainWindow::select_encrypt_file);
    connect(enc_run_btn_, &QPushButton::clicked, this, &MainWindow::do_encrypt);
    connect(dec_run_btn_, &QPushButton::clicked, this, &MainWindow::do_decrypt);
    connect(gen_key_btn_, &QPushButton::clicked, this, &MainWindow::gen_enc_key);
    connect(gen_iv_btn_, &QPushButton::clicked, this, &MainWindow::gen_enc_iv);
    connect(browse_hash_btn, &QPushButton::clicked, this, &MainWindow::select_hash_file);
    connect(hash_btn, &QPushButton::clicked, this, &MainWindow::do_hash);
}

// Страница электронной подписи
void MainWindow::setup_signature_page() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* h = new QLabel("ЭЦП (ГОСТ Р 34.10-2012)");
    h->setStyleSheet("font-size: 20px; font-weight: bold; color: #ffffff;");
    layout->addWidget(h);

    // Группа "Подписать файл"
    auto* sign_group = new QGroupBox("Подписать файл");
    auto* sign_form = new QFormLayout(sign_group);

    sign_file_path_ = new QLineEdit();
    sign_file_path_->setReadOnly(true);
    auto* browse_sign_btn = new QPushButton("Выбрать...");
    auto* sign_file_row = new QHBoxLayout();
    sign_file_row->addWidget(sign_file_path_);
    sign_file_row->addWidget(browse_sign_btn);
    sign_form->addRow("Файл:", sign_file_row);

    sign_priv_path_ = new QLineEdit();
    sign_priv_path_->setReadOnly(true);
    sign_pub_path_  = new QLineEdit();
    sign_pub_path_->setReadOnly(true);
    auto* gen_keys_btn = new QPushButton("Сгенерировать ключи (PEM)");
    sign_form->addRow("Приватный ключ:", sign_priv_path_);
    sign_form->addRow("Публичный ключ:", sign_pub_path_);
    sign_form->addRow("", gen_keys_btn);

    auto* sign_btn = new QPushButton("Подписать (создать .sig)");
    sign_form->addRow("", sign_btn);

    sign_output_ = new QLineEdit();
    sign_output_->setReadOnly(true);
    sign_form->addRow("Подпись (hex):", sign_output_);
    layout->addWidget(sign_group);

    // Группа "Проверить подпись"
    auto* verify_group = new QGroupBox("Проверить подпись");
    auto* verify_form = new QFormLayout(verify_group);

    verify_file_path_ = new QLineEdit();
    verify_file_path_->setReadOnly(true);
    auto* browse_verify_file_btn = new QPushButton("Выбрать...");
    auto* verify_file_row = new QHBoxLayout();
    verify_file_row->addWidget(verify_file_path_);
    verify_file_row->addWidget(browse_verify_file_btn);
    verify_form->addRow("Файл:", verify_file_row);

    verify_sig_path_ = new QLineEdit();
    verify_sig_path_->setReadOnly(true);
    auto* browse_sig_btn = new QPushButton("Выбрать...");
    auto* sig_row = new QHBoxLayout();
    sig_row->addWidget(verify_sig_path_);
    sig_row->addWidget(browse_sig_btn);
    verify_form->addRow("Файл подписи (.sig):", sig_row);

    verify_pub_path_ = new QLineEdit();
    verify_pub_path_->setReadOnly(true);
    auto* browse_pub_btn = new QPushButton("Выбрать...");
    auto* pub_row = new QHBoxLayout();
    pub_row->addWidget(verify_pub_path_);
    pub_row->addWidget(browse_pub_btn);
    verify_form->addRow("Публичный ключ (PEM):", pub_row);

    auto* verify_btn = new QPushButton("Проверить подпись");
    verify_form->addRow("", verify_btn);

    verify_result_ = new QLabel("—");
    verify_result_->setStyleSheet("font-weight: bold;");
    verify_form->addRow("Результат:", verify_result_);
    layout->addWidget(verify_group);
    layout->addStretch();

    stack_->addWidget(page);

    connect(browse_sign_btn, &QPushButton::clicked, this, &MainWindow::select_sign_file);
    connect(gen_keys_btn, &QPushButton::clicked, this, &MainWindow::gen_gost_keys);
    connect(sign_btn, &QPushButton::clicked, this, &MainWindow::do_sign);
    connect(browse_verify_file_btn, &QPushButton::clicked, this, &MainWindow::select_verify_file);
    connect(browse_sig_btn, &QPushButton::clicked, this, &MainWindow::select_verify_sig);
    connect(browse_pub_btn, &QPushButton::clicked, this, &MainWindow::select_verify_pubkey);
    connect(verify_btn, &QPushButton::clicked, this, &MainWindow::do_verify);
}

// Страница управления ключами
void MainWindow::setup_keys_page() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* h = new QLabel("Ключи");
    h->setStyleSheet("font-size: 20px; font-weight: bold; color: #ffffff;");
    layout->addWidget(h);

    // Группа "Ключ Магмы"
    auto* magma_group = new QGroupBox("Ключ Магмы (256 бит)");
    auto* magma_form = new QFormLayout(magma_group);

    km_magma_key_edit_ = new QLineEdit();
    km_magma_key_edit_->setPlaceholderText("64 hex-символа");
    auto* mk_gen = new QPushButton("Сгенерировать");
    auto* mk_save = new QPushButton("Сохранить");
    auto* mk_load = new QPushButton("Загрузить");
    mk_save->setObjectName("secondary");
    mk_load->setObjectName("secondary");
    auto* mk_row = new QHBoxLayout();
    mk_row->addWidget(km_magma_key_edit_);
    mk_row->addWidget(mk_gen);
    mk_row->addWidget(mk_save);
    mk_row->addWidget(mk_load);
    magma_form->addRow("Ключ:", mk_row);

    km_magma_iv_edit_ = new QLineEdit();
    km_magma_iv_edit_->setPlaceholderText("16 hex-символов");
    auto* iv_gen = new QPushButton("Сгенерировать");
    auto* iv_save = new QPushButton("Сохранить");
    auto* iv_load = new QPushButton("Загрузить");
    iv_save->setObjectName("secondary");
    iv_load->setObjectName("secondary");
    auto* iv_row = new QHBoxLayout();
    iv_row->addWidget(km_magma_iv_edit_);
    iv_row->addWidget(iv_gen);
    iv_row->addWidget(iv_save);
    iv_row->addWidget(iv_load);
    magma_form->addRow("IV:", iv_row);
    layout->addWidget(magma_group);

    // Группа "Ключи ЭЦП ГОСТ"
    auto* gost_group = new QGroupBox("Ключи ЭЦП ГОСТ Р 34.10-2012 (PEM)");
    auto* gost_layout = new QVBoxLayout(gost_group);

    auto* gost_gen = new QPushButton("Сгенерировать пару");
    gost_layout->addWidget(gost_gen);

    gost_layout->addWidget(new QLabel("Приватный ключ:"));
    km_priv_pem_edit_ = new QTextEdit();
    km_priv_pem_edit_->setPlaceholderText("-----BEGIN PRIVATE KEY-----");
    km_priv_pem_edit_->setMaximumHeight(110);
    gost_layout->addWidget(km_priv_pem_edit_);
    auto* priv_row = new QHBoxLayout();
    auto* priv_save = new QPushButton("Сохранить");
    auto* priv_load = new QPushButton("Загрузить");
    priv_save->setObjectName("secondary");
    priv_load->setObjectName("secondary");
    priv_row->addWidget(priv_save);
    priv_row->addWidget(priv_load);
    gost_layout->addLayout(priv_row);

    gost_layout->addWidget(new QLabel("Публичный ключ:"));
    km_pub_pem_edit_ = new QTextEdit();
    km_pub_pem_edit_->setPlaceholderText("-----BEGIN PUBLIC KEY-----");
    km_pub_pem_edit_->setMaximumHeight(110);
    gost_layout->addWidget(km_pub_pem_edit_);
    auto* pub_row = new QHBoxLayout();
    auto* pub_save = new QPushButton("Сохранить");
    auto* pub_load = new QPushButton("Загрузить");
    pub_save->setObjectName("secondary");
    pub_load->setObjectName("secondary");
    pub_row->addWidget(pub_save);
    pub_row->addWidget(pub_load);
    gost_layout->addLayout(pub_row);

    layout->addWidget(gost_group);
    layout->addStretch();
    stack_->addWidget(page);

    connect(mk_gen,   &QPushButton::clicked, this, &MainWindow::km_gen_magma_key);
    connect(mk_save,  &QPushButton::clicked, this, &MainWindow::km_save_magma_key);
    connect(mk_load,  &QPushButton::clicked, this, &MainWindow::km_load_magma_key);
    connect(iv_gen,   &QPushButton::clicked, this, &MainWindow::km_gen_magma_iv);
    connect(iv_save,  &QPushButton::clicked, this, &MainWindow::km_save_magma_iv);
    connect(iv_load,  &QPushButton::clicked, this, &MainWindow::km_load_magma_iv);
    connect(gost_gen, &QPushButton::clicked, this, &MainWindow::km_gen_gost_pair);
    connect(priv_save,&QPushButton::clicked, this, &MainWindow::km_save_priv);
    connect(priv_load,&QPushButton::clicked, this, &MainWindow::km_load_priv);
    connect(pub_save, &QPushButton::clicked, this, &MainWindow::km_save_pub);
    connect(pub_load, &QPushButton::clicked, this, &MainWindow::km_load_pub);
}

// Подключение к Arduino по последовательному порту
void MainWindow::connect_serial() {
    QString port = port_combo_->currentText().trimmed();
    if (port.isEmpty()) {
        log_->append("Введите порт (например, /dev/ttyACM0)");
        return;
    }
    if (serial_->connect_to(port)) {
        QTimer::singleShot(3000, this, [this]{
            // Проверяем, есть ли локальный файл с секретом
            QFile f("secret.key");
            if (!f.exists()) {
                // Первое подключение — процедура pairing:
                // генерируем случайный секрет и передаём на Arduino
                log_->append("Первое подключение — инициализация токена...");
                
                // Генерируем криптографически случайный 20-байтный секрет
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<> dis(0, 255);
                QString secret_hex;
                for (int i = 0; i < 20; i++) {
                    char buf[3];
                    std::snprintf(buf, sizeof(buf), "%02x", dis(gen));
                    secret_hex += buf;
                }
                
                // Сохраняем секрет локально в файл secret.key
                QFile sf("secret.key");
                if (sf.open(QIODevice::WriteOnly)) {
                    sf.write(secret_hex.toUtf8());
                    sf.close();
                    log_->append("✓ Секрет сгенерирован и сохранён локально");
                }
                
                // Отправляем секрет на Arduino по Serial
                serial_->send_command("SET_SECRET:" + secret_hex);
                log_->append("→ Передача секрета на токен (pairing)");
            } else {
                // Последующие подключения — только синхронизация времени
                uint64_t now = (uint64_t)std::time(nullptr);
                serial_->send_command("SET_TIME:" + QString::number(now));
                log_->append("→ Синхронизация времени (SET_TIME)");
            }
        });
    }
}

// Проверка введённого TOTP-кода
void MainWindow::verify_2fa() {
    QString input = code_input_->text().trimmed();
    if (input.length() != 6) {
        log_->append("Введите 6-значный код с экрана");
        return;
    }

    // Читаем секретный ключ из локального файла secret.key
    QFile f("secret.key");
    if (!f.open(QIODevice::ReadOnly)) {
        log_->append("Ошибка: файл secret.key не найден. Переподключите токен.");
        return;
    }
    QString secret_hex = QString::fromUtf8(f.readAll()).trimmed();
    f.close();

    // Вычисляем ожидаемый код для текущего времени и соседних окон (±30 сек)
    // Это компенсирует возможный рассинхрон часов RTC на Arduino
    uint64_t now = (uint64_t)std::time(nullptr);
    QString expected = QString::fromStdString(CryptoManager::totp_code(secret_hex.toStdString(), now));
    QString prev = QString::fromStdString(CryptoManager::totp_code(secret_hex.toStdString(), now - 30));
    QString next = QString::fromStdString(CryptoManager::totp_code(secret_hex.toStdString(), now + 30));

    log_->append(QString("ПК вычисляет: %1 (допуск: %2 / %3)").arg(expected, prev, next));

    // Если код совпадает с любым из трёх окон — аутентификация успешна
    if (input == expected || input == prev || input == next) {
        log_->append("2FA успешно. Доступ разрешен.");
        code_label_->setText("Доступ: РАЗРЕШЕН");
        code_label_->setStyleSheet("color: #4ec9b0; font-weight: bold;");
        code_input_->setReadOnly(true);
        verify_btn_->setEnabled(false);

        // Разблокируем остальные пункты сайдбара
        for (int i = 1; i < sidebar_->count(); ++i) {
            auto* it = sidebar_->item(i);
            it->setFlags(it->flags() | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        }
        sidebar_->setCurrentRow(1);
    } else {
        log_->append("2FA ошибка. Неверный код.");
    }
}

// Вывод ошибки в журнал
void MainWindow::show_error(const QString& msg) {
    log_->append("Ошибка: " + msg);
}

// Выбор файла для шифрования через диалог
void MainWindow::select_encrypt_file() {
    QString path = QFileDialog::getOpenFileName(this, "Выберите файл");
    if (!path.isEmpty()) enc_file_path_->setText(path);
}

// Шифрование файла алгоритмом Магма в режиме CBC
void MainWindow::do_encrypt() {
    QString path = enc_file_path_->text();
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        log_->append("Не удалось открыть файл");
        return;
    }
    QByteArray data = file.readAll();
    file.close();

    std::vector<uint8_t> input(data.begin(), data.end());
    try {
        // Создаём объект Магма с указанным ключом и IV
        Magma m(enc_key_edit_->text().toStdString(),
                "CBC",  // Режим CBC (жёстко задан, без выбора в интерфейсе)
                enc_iv_edit_->text().toStdString());

        std::vector<uint8_t> output = m.encrypt(input);

        // Сохраняем зашифрованный файл с расширением .enc
        QString outPath = path + ".enc";
        QFile outFile(outPath);
        if (outFile.open(QIODevice::WriteOnly)) {
            outFile.write(reinterpret_cast<const char*>(output.data()), output.size());
            outFile.close();
            log_->append("Файл зашифрован (CBC): " + outPath);
        }
    } catch (const std::exception& e) {
        log_->append("Ошибка шифрования: " + QString(e.what()));
    }
}

// Расшифрование файла
void MainWindow::do_decrypt() {
    QString path = enc_file_path_->text();
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        log_->append("Не удалось открыть файл");
        return;
    }
    QByteArray data = file.readAll();
    file.close();

    std::vector<uint8_t> input(data.begin(), data.end());
    try {
        Magma m(enc_key_edit_->text().toStdString(),
                "CBC",
                enc_iv_edit_->text().toStdString());

        std::vector<uint8_t> output = m.decrypt(input);

        // Убираем .enc и добавляем .dec
        QString outPath = path;
        if (outPath.endsWith(".enc")) outPath.chop(4);
        outPath += ".dec";

        QFile outFile(outPath);
        if (outFile.open(QIODevice::WriteOnly)) {
            outFile.write(reinterpret_cast<const char*>(output.data()), output.size());
            outFile.close();
            log_->append("Файл расшифрован (CBC): " + outPath);
        }
    } catch (const std::exception& e) {
        log_->append("Ошибка расшифрования: " + QString(e.what()));
    }
}

// Генерация случайного ключа Магмы (256 бит)
void MainWindow::gen_enc_key() {
    enc_key_edit_->setText(QString::fromStdString(CryptoManager::generate_magma_key()));
    log_->append("Сгенерирован ключ (256 бит).");
}

// Генерация случайного вектора инициализации (64 бита)
void MainWindow::gen_enc_iv() {
    enc_iv_edit_->setText(QString::fromStdString(CryptoManager::generate_magma_iv()));
    log_->append("Сгенерирован IV (64 бита).");
}

// Выбор файла для хеширования
void MainWindow::select_hash_file() {
    QString path = QFileDialog::getOpenFileName(this, "Выберите файл");
    if (!path.isEmpty()) hash_file_path_->setText(path);
}

// Вычисление хеша файла алгоритмом Стрибог-256
void MainWindow::do_hash() {
    QString path = hash_file_path_->text();
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        log_->append("Не удалось открыть файл");
        return;
    }
    QByteArray data = file.readAll();
    file.close();

    std::vector<uint8_t> input(data.begin(), data.end());
    QString hash = QString::fromStdString(CryptoManager::hash_file(input));
    hash_output_->setText(hash);
    log_->append("Вычислен хеш файла: " + path);
}

// Выбор файла для подписи
void MainWindow::select_sign_file() {
    QString path = QFileDialog::getOpenFileName(this, "Файл для подписи");
    if (!path.isEmpty()) sign_file_path_->setText(path);
}

// Генерация пары ключей ГОСТ Р 34.10-2012 и сохранение в PEM-файлы
void MainWindow::gen_gost_keys() {
    QString priv = QFileDialog::getSaveFileName(this, "Приватный ключ", "private.pem", "PEM (*.pem)");
    if (priv.isEmpty()) return;
    QString pub = QFileDialog::getSaveFileName(this, "Публичный ключ", "public.pem", "PEM (*.pem)");
    if (pub.isEmpty()) return;
    if (CryptoManager::generate_gost_keypair(priv.toStdString(), pub.toStdString())) {
        sign_priv_path_->setText(priv);
        sign_pub_path_->setText(pub);
        log_->append("Ключи ЭЦП: " + priv + ", " + pub);
    } else {
        log_->append("Ошибка генерации ключей");
    }
}

// Подписание файла электронной подписью ГОСТ
void MainWindow::do_sign() {
    QString path = sign_file_path_->text();
    if (path.isEmpty()) { log_->append("Выберите файл"); return; }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) { log_->append("Не удалось открыть файл"); return; }
    QByteArray data = f.readAll(); f.close();
    std::vector<uint8_t> input(data.begin(), data.end());
    
    // Подписываем приватным ключом
    std::string sig = CryptoManager::sign_gost(input, sign_priv_path_->text().toStdString());
    if (sig.empty()) { log_->append("Ошибка подписи"); return; }
    
    // Сохраняем подпись в файл .sig
    QString sig_path = path + ".sig";
    QFile sf(sig_path);
    if (sf.open(QIODevice::WriteOnly)) {
        sf.write(sig.c_str()); sf.close();
        sign_output_->setText(QString::fromStdString(sig));
        log_->append("Подпись: " + sig_path);
    }
}

// Выбор файла для проверки подписи
void MainWindow::select_verify_file() {
    QString path = QFileDialog::getOpenFileName(this, "Файл для проверки");
    if (!path.isEmpty()) verify_file_path_->setText(path);
}

// Выбор файла подписи
void MainWindow::select_verify_sig() {
    QString path = QFileDialog::getOpenFileName(this, "Файл подписи", "", "Signature (*.sig);;All (*)");
    if (!path.isEmpty()) verify_sig_path_->setText(path);
}

// Выбор публичного ключа
void MainWindow::select_verify_pubkey() {
    QString path = QFileDialog::getOpenFileName(this, "Публичный ключ", "", "PEM (*.pem);;All (*)");
    if (!path.isEmpty()) verify_pub_path_->setText(path);
}

// Проверка электронной подписи
void MainWindow::do_verify() {
    QString fp = verify_file_path_->text();
    QString sp = verify_sig_path_->text();
    QString pp = verify_pub_path_->text();
    if (fp.isEmpty() || sp.isEmpty() || pp.isEmpty()) {
        log_->append("Выберите файл, подпись и ключ");
        return;
    }
    QFile f(fp);
    if (!f.open(QIODevice::ReadOnly)) return;
    QByteArray data = f.readAll(); f.close();
    QFile sf(sp);
    if (!sf.open(QIODevice::ReadOnly)) return;
    QString sig = QString::fromUtf8(sf.readAll()).trimmed();
    sf.close();

    std::vector<uint8_t> input(data.begin(), data.end());
    bool ok = CryptoManager::verify_gost(input, sig.toStdString(), pp.toStdString());

    if (ok) {
        verify_result_->setText("Подпись верна");
        verify_result_->setStyleSheet("color: #4ec9b0; font-weight: bold;");
    } else {
        verify_result_->setText("Подпись неверна");
        verify_result_->setStyleSheet("color: #f48771; font-weight: bold;");
    }
}

// Генерация ключа Магмы (вкладка "Ключи")
void MainWindow::km_gen_magma_key() {
    km_magma_key_edit_->setText(QString::fromStdString(KeyManager::generate_magma_key_hex()));
    log_->append("Сгенерирован ключ Магмы.");
}

// Сохранение ключа Магмы в файл
void MainWindow::km_save_magma_key() {
    QString p = QFileDialog::getSaveFileName(this, "Сохранить ключ", "magma.key", "Key (*.key)");
    if (p.isEmpty()) return;
    if (FileManager::write_text(p.toStdString(), km_magma_key_edit_->text().toStdString()))
        log_->append("Ключ сохранён: " + p);
}

// Загрузка ключа Магмы из файла
void MainWindow::km_load_magma_key() {
    QString p = QFileDialog::getOpenFileName(this, "Загрузить ключ", "", "Key (*.key);;All (*)");
    if (p.isEmpty()) return;
    km_magma_key_edit_->setText(QString::fromStdString(FileManager::read_text(p.toStdString())).trimmed());
    log_->append("Ключ загружен: " + p);
}

// Генерация IV (вкладка "Ключи")
void MainWindow::km_gen_magma_iv() {
    km_magma_iv_edit_->setText(QString::fromStdString(KeyManager::generate_magma_iv_hex()));
    log_->append("Сгенерирован IV.");
}

// Сохранение IV в файл
void MainWindow::km_save_magma_iv() {
    QString p = QFileDialog::getSaveFileName(this, "Сохранить IV", "magma.iv", "IV (*.iv)");
    if (p.isEmpty()) return;
    if (FileManager::write_text(p.toStdString(), km_magma_iv_edit_->text().toStdString()))
        log_->append("IV сохранён: " + p);
}

// Загрузка IV из файла
void MainWindow::km_load_magma_iv() {
    QString p = QFileDialog::getOpenFileName(this, "Загрузить IV", "", "IV (*.iv);;All (*)");
    if (p.isEmpty()) return;
    km_magma_iv_edit_->setText(QString::fromStdString(FileManager::read_text(p.toStdString())).trimmed());
    log_->append("IV загружен: " + p);
}

// Генерация пары ключей ЭЦП (вкладка "Ключи")
void MainWindow::km_gen_gost_pair() {
    auto kp = KeyManager::generate_gost_keypair();
    km_priv_pem_edit_->setText(QString::fromStdString(kp.private_pem));
    km_pub_pem_edit_->setText(QString::fromStdString(kp.public_pem));
    log_->append("Ключи ЭЦП сгенерированы.");
}

// Сохранение приватного ключа в PEM-файл
void MainWindow::km_save_priv() {
    QString p = QFileDialog::getSaveFileName(this, "Приватный ключ", "private.pem", "PEM (*.pem)");
    if (p.isEmpty()) return;
    if (FileManager::write_text(p.toStdString(), km_priv_pem_edit_->toPlainText().toStdString()))
        log_->append("Приватный ключ: " + p);
}

// Загрузка приватного ключа из PEM-файла
void MainWindow::km_load_priv() {
    QString p = QFileDialog::getOpenFileName(this, "Приватный ключ", "", "PEM (*.pem);;All (*)");
    if (p.isEmpty()) return;
    km_priv_pem_edit_->setText(QString::fromStdString(FileManager::read_text(p.toStdString())));
    log_->append("Приватный ключ загружен.");
}

// Сохранение публичного ключа в PEM-файл
void MainWindow::km_save_pub() {
    QString p = QFileDialog::getSaveFileName(this, "Публичный ключ", "public.pem", "PEM (*.pem)");
    if (p.isEmpty()) return;
    if (FileManager::write_text(p.toStdString(), km_pub_pem_edit_->toPlainText().toStdString()))
        log_->append("Публичный ключ: " + p);
}

// Загрузка публичного ключа из PEM-файла
void MainWindow::km_load_pub() {
    QString p = QFileDialog::getOpenFileName(this, "Публичный ключ", "", "PEM (*.pem);;All (*)");
    if (p.isEmpty()) return;
    km_pub_pem_edit_->setText(QString::fromStdString(FileManager::read_text(p.toStdString())));
    log_->append("Публичный ключ загружен.");
}