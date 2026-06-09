#include "ui/appointment_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QFont>
#include <QHeaderView>
#include <QDateTimeEdit>
#include <QJsonArray>
#include <QJsonObject>
#include <QMessageBox>

AppointmentPage::AppointmentPage(QWidget* parent) : QWidget(parent) {
    setupUi();
    // Don't load data in constructor - will be called by MainWindow
}

void AppointmentPage::loadData() {
    // Load counselors from server
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_COUNSELORS_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                m_counselors.clear();
                QJsonObject dataObj = resp.contains("data") ? resp["data"].toObject() : resp;
                QJsonArray counselors = dataObj["counselors"].toArray();
                for (const auto& c : counselors) {
                    QJsonObject cObj = c.toObject();
                    Counselor counselor;
                    counselor.counselorId = cObj["userId"].toInt();
                    counselor.name = cObj["nickname"].toString();
                    counselor.specialty = cObj["specialty"].toString();
                    counselor.rating = cObj["rating"].toDouble();
                    counselor.bio = cObj["bio"].toString();
                    m_counselors.append(counselor);
                }
                populateCounselors();
            }
        }
    );

    // Load my appointments
    loadAppointments();
}

void AppointmentPage::loadAppointments() {
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_APPOINTMENTS_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                m_appointments.clear();
                QJsonArray appointments = resp["appointments"].toArray();
                for (const auto& a : appointments) {
                    QJsonObject aObj = a.toObject();
                    Appointment appointment;
                    appointment.appointmentId = aObj["id"].toInt();
                    appointment.counselorId = aObj["counselorId"].toInt();
                    appointment.counselorName = aObj["counselorName"].toString();
                    appointment.date = aObj["appointmentDate"].toString();
                    appointment.time = aObj["appointmentTime"].toString();
                    appointment.status = aObj["status"].toString();
                    appointment.notes = aObj["notes"].toString();
                    m_appointments.append(appointment);
                }
                populateAppointments();
            }
        }
    );
}

void AppointmentPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_viewStack = new QStackedWidget();

    setupCounselorListView();
    setupBookingView();
    setupMyAppointmentsView();

    mainLayout->addWidget(m_viewStack, 1);
}

void AppointmentPage::setupCounselorListView() {
    auto* listWidget = new QWidget();
    auto* layout = new QVBoxLayout(listWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* headerLayout = new QHBoxLayout();
    auto* titleLabel = new QLabel("预约咨询");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #7C6B9E;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    m_myAppointmentsButton = new QPushButton("我的预约");
    m_myAppointmentsButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "                  stop:0 #7C6B9E, stop:1 #9B8BBE);"
        "    color: white;"
        "    padding: 8px 20px;"
        "    border-radius: 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "                  stop:0 #9B8BBE, stop:1 #7C6B9E);"
        "}"
    );
    headerLayout->addWidget(m_myAppointmentsButton);
    layout->addLayout(headerLayout);

    auto* descLabel = new QLabel("选择一位咨询师进行预约");
    descLabel->setStyleSheet("color: #666; font-size: 13px;");
    layout->addWidget(descLabel);

    m_counselorList = new QListWidget();
    m_counselorList->setStyleSheet(
        "QListWidget { border: 1px solid #E8E2F4; border-radius: 4px; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #F0ECF8; }"
        "QListWidget::item:selected { background-color: #F0ECF8; }"
        "QListWidget::item:hover { background-color: #FAF9FE; }"
    );
    layout->addWidget(m_counselorList);

    connect(m_counselorList, &QListWidget::currentRowChanged, this, &AppointmentPage::onCounselorSelected);
    connect(m_myAppointmentsButton, &QPushButton::clicked, this, [this]() {
        loadAppointments();
        m_viewStack->setCurrentIndex(2);
    });

    m_viewStack->addWidget(listWidget);
}

void AppointmentPage::setupBookingView() {
    auto* bookingWidget = new QWidget();
    auto* layout = new QVBoxLayout(bookingWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto* topBar = new QHBoxLayout();
    m_backButton = new QPushButton("< 返回列表");
    m_backButton->setStyleSheet(
        "QPushButton { padding: 6px 12px; border: 1px solid #E8E2F4; border-radius: 4px; color: #7C6B9E; }"
        "QPushButton:hover { background-color: #F0ECF8; }"
    );
    topBar->addWidget(m_backButton);
    topBar->addStretch();
    layout->addLayout(topBar);

    m_counselorInfoLabel = new QLabel();
    m_counselorInfoLabel->setStyleSheet(
        "font-size: 16px; font-weight: bold; color: #7C6B9E; padding: 8px; "
        "background-color: #F0ECF8; border-radius: 4px;"
    );
    m_counselorInfoLabel->setWordWrap(true);
    layout->addWidget(m_counselorInfoLabel);

    // Date and time selection
    auto* timeLabel = new QLabel("选择预约时间");
    timeLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    layout->addWidget(timeLabel);

    m_dateTimeEdit = new QDateTimeEdit();
    m_dateTimeEdit->setCalendarPopup(true);
    m_dateTimeEdit->setMinimumDateTime(QDateTime::currentDateTime());
    m_dateTimeEdit->setDisplayFormat("yyyy-MM-dd HH:mm");
    m_dateTimeEdit->setStyleSheet(
        "QDateTimeEdit { padding: 8px; border: 1px solid #E8E2F4; border-radius: 4px; font-size: 13px; }"
    );
    layout->addWidget(m_dateTimeEdit);

    auto* notesLabel = new QLabel("预约备注（可选）");
    notesLabel->setStyleSheet("font-size: 13px; color: #666;");
    layout->addWidget(notesLabel);

    m_notesEdit = new QTextEdit();
    m_notesEdit->setPlaceholderText("描述您的需求...");
    m_notesEdit->setMaximumHeight(80);
    m_notesEdit->setStyleSheet(
        "QTextEdit { padding: 8px; border: 1px solid #E8E2F4; border-radius: 4px; font-size: 13px; }"
        "QTextEdit:focus { border-color: #7C6B9E; }"
    );
    layout->addWidget(m_notesEdit);

    m_bookButton = new QPushButton("确认预约");
    m_bookButton->setStyleSheet(
        "QPushButton { background-color: #7C6B9E; color: white; padding: 10px 20px; "
        "border-radius: 4px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #9B8BBE; }"
        "QPushButton:disabled { background-color: #E8E2F4; }"
    );
    m_bookButton->setEnabled(true);
    layout->addWidget(m_bookButton);

    connect(m_backButton, &QPushButton::clicked, this, &AppointmentPage::onBackToList);
    connect(m_bookButton, &QPushButton::clicked, this, &AppointmentPage::onBookClicked);

    layout->addStretch();
    m_viewStack->addWidget(bookingWidget);
}

void AppointmentPage::setupMyAppointmentsView() {
    auto* appointmentsWidget = new QWidget();
    auto* layout = new QVBoxLayout(appointmentsWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto* topBar = new QHBoxLayout();
    m_backFromAppointmentsButton = new QPushButton("< 返回");
    m_backFromAppointmentsButton->setStyleSheet(
        "QPushButton { padding: 6px 12px; border: 1px solid #E8E2F4; border-radius: 4px; color: #7C6B9E; }"
        "QPushButton:hover { background-color: #F0ECF8; }"
    );
    topBar->addWidget(m_backFromAppointmentsButton);
    topBar->addStretch();

    auto* titleLabel = new QLabel("我的预约");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #7C6B9E;");
    topBar->addWidget(titleLabel);
    topBar->addStretch();
    layout->addLayout(topBar);

    m_appointmentTable = new QTableWidget();
    m_appointmentTable->setColumnCount(5);
    m_appointmentTable->setHorizontalHeaderLabels({"咨询师", "日期", "时间", "状态", "备注"});
    m_appointmentTable->horizontalHeader()->setStretchLastSection(true);
    m_appointmentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_appointmentTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_appointmentTable->setStyleSheet(
        "QTableWidget { border: 1px solid #E8E2F4; border-radius: 4px; }"
        "QTableWidget::item:selected { background-color: #F0ECF8; }"
    );
    layout->addWidget(m_appointmentTable, 1);

    m_cancelButton = new QPushButton("取消预约");
    m_cancelButton->setStyleSheet(
        "QPushButton { background-color: #e53935; color: white; padding: 10px 20px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #c62828; }"
        "QPushButton:disabled { background-color: #E8E2F4; }"
    );
    m_cancelButton->setEnabled(false);
    layout->addWidget(m_cancelButton);

    connect(m_backFromAppointmentsButton, &QPushButton::clicked, this, [this]() {
        m_viewStack->setCurrentIndex(0);
    });
    connect(m_cancelButton, &QPushButton::clicked, this, &AppointmentPage::onCancelClicked);
    connect(m_appointmentTable, &QTableWidget::currentCellChanged,
            this, [this](int row, int, int, int) {
                m_cancelButton->setEnabled(row >= 0);
            });

    m_viewStack->addWidget(appointmentsWidget);
}

void AppointmentPage::populateCounselors() {
    m_counselorList->clear();

    if (m_counselors.isEmpty()) {
        auto* emptyItem = new QListWidgetItem("👤 暂无咨询师数据");
        emptyItem->setFlags(Qt::NoItemFlags);
        emptyItem->setForeground(QColor("#999"));
        m_counselorList->addItem(emptyItem);
        return;
    }

    for (const auto& c : m_counselors) {
        // Create custom widget for counselor item (WeChat Moments style)
        auto* itemWidget = new QWidget();
        itemWidget->setStyleSheet(
            "QWidget {"
            "    background: white;"
            "    border: none;"
            "}"
        );

        auto* mainLayout = new QVBoxLayout(itemWidget);
        mainLayout->setContentsMargins(16, 12, 16, 12);
        mainLayout->setSpacing(10);

        // Header: Avatar + Name + Rating
        auto* headerLayout = new QHBoxLayout();
        headerLayout->setSpacing(10);
        headerLayout->setContentsMargins(0, 0, 0, 0);

        // Avatar (colored circle with initial)
        QString avatarText = c.name.isEmpty() ? "?" : QString(c.name[0].toUpper());
        auto* avatarLabel = new QLabel(avatarText);
        avatarLabel->setFixedSize(40, 40);
        avatarLabel->setAlignment(Qt::AlignCenter);
        avatarLabel->setStyleSheet(
            "QLabel {"
            "    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
            "                  stop:0 #7C6B9E, stop:1 #9B8BBE);"
            "    color: white;"
            "    font-size: 16px;"
            "    font-weight: bold;"
            "    border-radius: 20px;"
            "    border: none;"
            "}"
        );
        headerLayout->addWidget(avatarLabel);

        // Name + Rating column
        auto* nameRatingLayout = new QVBoxLayout();
        nameRatingLayout->setSpacing(2);
        nameRatingLayout->setContentsMargins(0, 0, 0, 0);

        auto* nameLabel = new QLabel(c.name.toHtmlEscaped());
        nameLabel->setStyleSheet(
            "font-size: 15px;"
            "font-weight: 600;"
            "color: #3D3452;"
            "border: none;"
        );
        nameLabel->setWordWrap(true);
        nameRatingLayout->addWidget(nameLabel);

        auto* ratingLabel = new QLabel(QString("⭐ 评分: %1").arg(c.rating, 0, 'f', 1));
        ratingLabel->setStyleSheet(
            "font-size: 12px;"
            "color: #7C6B9E;"
            "border: none;"
        );
        nameRatingLayout->addWidget(ratingLabel);
        
        headerLayout->addLayout(nameRatingLayout, 1);
        mainLayout->addLayout(headerLayout);

        // Specialty
        if (!c.specialty.isEmpty()) {
            auto* specialtyLabel = new QLabel(QString("💊 专长: %1").arg(c.specialty.toHtmlEscaped()));
            specialtyLabel->setStyleSheet(
                "font-size: 13px;"
                "color: #666;"
                "border: none;"
            );
            specialtyLabel->setWordWrap(true);
            mainLayout->addWidget(specialtyLabel);
        }

        // Bio (limited to 2 lines)
        if (!c.bio.isEmpty()) {
            auto* bioLabel = new QLabel(c.bio.toHtmlEscaped());
            bioLabel->setStyleSheet(
                "font-size: 12px;"
                "color: #999;"
                "border: none;"
                "line-height: 1.5;"
            );
            bioLabel->setWordWrap(true);
            bioLabel->setMaximumHeight(32); // ~2 lines
            mainLayout->addWidget(bioLabel);
        }

        // Separator line at bottom
        auto* separator = new QFrame();
        separator->setFrameShape(QFrame::HLine);
        separator->setStyleSheet("border-top: 1px solid #F0ECF8;");
        separator->setFixedHeight(1);
        mainLayout->addWidget(separator);

        // Add to list
        auto* item = new QListWidgetItem();
        m_counselorList->addItem(item);
        m_counselorList->setItemWidget(item, itemWidget);
        // Force layout calculation before getting size hint
        itemWidget->adjustSize();
        int itemHeight = qMax(itemWidget->sizeHint().height(), itemWidget->minimumSizeHint().height());
        item->setSizeHint(QSize(m_counselorList->viewport()->width() - 4, itemHeight));
    }
}

void AppointmentPage::populateAppointments() {
    m_appointmentTable->setRowCount(0);
    m_appointmentTable->setRowCount(m_appointments.size());

    for (int i = 0; i < m_appointments.size(); ++i) {
        const auto& apt = m_appointments[i];
        m_appointmentTable->setItem(i, 0, new QTableWidgetItem(apt.counselorName));
        m_appointmentTable->setItem(i, 1, new QTableWidgetItem(apt.date));
        m_appointmentTable->setItem(i, 2, new QTableWidgetItem(apt.time));

        auto* statusItem = new QTableWidgetItem(apt.status);
        if (apt.status == "cancelled") statusItem->setForeground(Qt::gray);
        else if (apt.status == "confirmed") statusItem->setForeground(Qt::green);
        else if (apt.status == "pending") statusItem->setForeground(Qt::blue);
        m_appointmentTable->setItem(i, 3, statusItem);

        m_appointmentTable->setItem(i, 4, new QTableWidgetItem(apt.notes));
    }
}

int AppointmentPage::counselorCount() const {
    return m_counselors.size();
}

Counselor AppointmentPage::getCounselor(int index) const {
    if (index < 0 || index >= m_counselors.size()) return {};
    return m_counselors[index];
}

int AppointmentPage::appointmentCount() const {
    return m_appointments.size();
}

Appointment AppointmentPage::getAppointment(int index) const {
    if (index < 0 || index >= m_appointments.size()) return {};
    return m_appointments[index];
}

void AppointmentPage::selectCounselor(int index) {
    if (index < 0 || index >= m_counselors.size()) return;

    m_currentCounselorIndex = index;
    const auto& c = m_counselors[index];
    m_counselorInfoLabel->setText(
        QString("%1 | 专长: %2 | 评分: %3\n%4")
            .arg(c.name, c.specialty, QString::number(c.rating, 'f', 1), c.bio)
    );

    m_viewStack->setCurrentIndex(1);
}

void AppointmentPage::bookAppointment(const QString& notes) {
    if (m_currentCounselorIndex < 0 || m_currentCounselorIndex >= m_counselors.size()) return;

    const auto& counselor = m_counselors[m_currentCounselorIndex];
    QDateTime selectedDateTime = m_dateTimeEdit->dateTime();

    QJsonObject payload;
    payload["counselorId"] = counselor.counselorId;
    payload["appointmentDate"] = selectedDateTime.toString("yyyy-MM-dd");
    payload["appointmentTime"] = selectedDateTime.toString("HH:mm");
    payload["notes"] = notes.trimmed().left(500);

    TcpClient::instance().send(
        Message(Protocol::MessageType::CREATE_APPOINTMENT_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QMessageBox::information(this, "成功", "预约已创建！");
                m_notesEdit->clear();
                // Refresh appointments list
                loadAppointments();
                // Go back to counselor list
                m_viewStack->setCurrentIndex(0);
            } else {
                QMessageBox::warning(this, "失败", resp["message"].toString());
            }
        }
    );
}

void AppointmentPage::cancelAppointment(int index) {
    if (index < 0 || index >= m_appointments.size()) return;

    auto& apt = m_appointments[index];
    if (apt.status == "cancelled") return;

    QJsonObject payload;
    payload["appointmentId"] = apt.appointmentId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::CANCEL_APPOINTMENT_REQUEST, 0, payload),
        [this, index](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                m_appointments[index].status = "cancelled";
                populateAppointments();
                QMessageBox::information(this, "成功", "预约已取消！");
            } else {
                QMessageBox::warning(this, "失败", resp["message"].toString());
            }
        }
    );
}

void AppointmentPage::onCounselorSelected(int row) {
    selectCounselor(row);
}

void AppointmentPage::onBookClicked() {
    QString notes = m_notesEdit->toPlainText().trimmed();
    bookAppointment(notes);
}

void AppointmentPage::onCancelClicked() {
    int row = m_appointmentTable->currentRow();
    if (row >= 0) {
        cancelAppointment(row);
    }
}

void AppointmentPage::onBackToList() {
    m_currentCounselorIndex = -1;
    m_viewStack->setCurrentIndex(0);
    m_counselorList->clearSelection();
}
