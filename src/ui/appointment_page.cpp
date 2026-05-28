#include "ui/appointment_page.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QFont>
#include <QHeaderView>

AppointmentPage::AppointmentPage(QWidget* parent) : QWidget(parent) {
    setupUi();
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
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    m_myAppointmentsButton = new QPushButton("我的预约");
    m_myAppointmentsButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #283593; }"
    );
    headerLayout->addWidget(m_myAppointmentsButton);
    layout->addLayout(headerLayout);

    auto* descLabel = new QLabel("选择一位咨询师进行预约");
    descLabel->setStyleSheet("color: #666; font-size: 13px;");
    layout->addWidget(descLabel);

    m_counselorList = new QListWidget();
    m_counselorList->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #f0f0f0; }"
        "QListWidget::item:selected { background-color: #e3f2fd; }"
        "QListWidget::item:hover { background-color: #f5f5f5; }"
    );
    layout->addWidget(m_counselorList);

    connect(m_counselorList, &QListWidget::currentRowChanged, this, &AppointmentPage::onCounselorSelected);
    connect(m_myAppointmentsButton, &QPushButton::clicked, this, [this]() {
        populateAppointments();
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
        "QPushButton { padding: 6px 12px; border: 1px solid #ddd; border-radius: 4px; color: #1a237e; }"
        "QPushButton:hover { background-color: #e3f2fd; }"
    );
    topBar->addWidget(m_backButton);
    topBar->addStretch();
    layout->addLayout(topBar);

    m_counselorInfoLabel = new QLabel();
    m_counselorInfoLabel->setStyleSheet(
        "font-size: 16px; font-weight: bold; color: #1a237e; padding: 8px; "
        "background-color: #e3f2fd; border-radius: 4px;"
    );
    m_counselorInfoLabel->setWordWrap(true);
    layout->addWidget(m_counselorInfoLabel);

    auto* slotLabel = new QLabel("可用时段");
    slotLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    layout->addWidget(slotLabel);

    m_slotTable = new QTableWidget();
    m_slotTable->setColumnCount(4);
    m_slotTable->setHorizontalHeaderLabels({"日期", "开始时间", "结束时间", "状态"});
    m_slotTable->horizontalHeader()->setStretchLastSection(true);
    m_slotTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_slotTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_slotTable->setStyleSheet(
        "QTableWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QTableWidget::item:selected { background-color: #e3f2fd; }"
    );
    layout->addWidget(m_slotTable, 1);

    connect(m_slotTable, &QTableWidget::cellClicked, this, &AppointmentPage::onSlotSelected);

    auto* notesLabel = new QLabel("预约备注（可选）");
    notesLabel->setStyleSheet("font-size: 13px; color: #666;");
    layout->addWidget(notesLabel);

    m_notesEdit = new QTextEdit();
    m_notesEdit->setPlaceholderText("描述您的需求...");
    m_notesEdit->setMaximumHeight(80);
    m_notesEdit->document()->setMaximumBlockCount(10);
    m_notesEdit->setStyleSheet(
        "QTextEdit { padding: 8px; border: 1px solid #ddd; border-radius: 4px; font-size: 13px; }"
        "QTextEdit:focus { border-color: #1a237e; }"
    );
    layout->addWidget(m_notesEdit);

    m_bookButton = new QPushButton("确认预约");
    m_bookButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 10px 20px; "
        "border-radius: 4px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #283593; }"
        "QPushButton:disabled { background-color: #ccc; }"
    );
    m_bookButton->setEnabled(false);
    layout->addWidget(m_bookButton);

    connect(m_backButton, &QPushButton::clicked, this, &AppointmentPage::onBackToList);
    connect(m_bookButton, &QPushButton::clicked, this, &AppointmentPage::onBookClicked);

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
        "QPushButton { padding: 6px 12px; border: 1px solid #ddd; border-radius: 4px; color: #1a237e; }"
        "QPushButton:hover { background-color: #e3f2fd; }"
    );
    topBar->addWidget(m_backFromAppointmentsButton);
    topBar->addStretch();

    auto* titleLabel = new QLabel("我的预约");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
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
        "QTableWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QTableWidget::item:selected { background-color: #e3f2fd; }"
    );
    layout->addWidget(m_appointmentTable, 1);

    m_cancelButton = new QPushButton("取消预约");
    m_cancelButton->setStyleSheet(
        "QPushButton { background-color: #d32f2f; color: white; padding: 10px 20px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #b71c1c; }"
        "QPushButton:disabled { background-color: #ccc; }"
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

void AppointmentPage::loadMockData() {
    m_counselors.clear();
    m_allSlots.clear();
    m_appointments.clear();
    m_currentCounselorIndex = -1;
    m_selectedSlotIndex = -1;
    m_nextAppointmentId = 100;

    m_counselors = {
        {1, "王咨询师", "焦虑/抑郁", 4.8, "10年咨询经验，擅长认知行为疗法"},
        {2, "李咨询师", "婚姻家庭", 4.5, "8年咨询经验，专注家庭关系"},
        {3, "陈咨询师", "青少年心理", 4.9, "12年咨询经验，青少年心理专家"}
    };

    m_allSlots = {
        {1, 1, "2026-06-01", "09:00", "10:00", true},
        {2, 1, "2026-06-01", "14:00", "15:00", true},
        {3, 1, "2026-06-02", "10:00", "11:00", true},
        {4, 1, "2026-06-03", "15:00", "16:00", false},
        {5, 2, "2026-06-01", "10:00", "11:00", true},
        {6, 2, "2026-06-02", "09:00", "10:00", true},
        {7, 2, "2026-06-02", "14:00", "15:00", true},
        {8, 3, "2026-06-01", "11:00", "12:00", true},
        {9, 3, "2026-06-03", "09:00", "10:00", true},
        {10, 3, "2026-06-04", "14:00", "15:00", true}
    };

    m_appointments = {
        {1, 2, "李咨询师", 5, "2026-05-28", "10:00-11:00", "confirmed", "家庭关系咨询"}
    };

    populateCounselors();
}

void AppointmentPage::populateCounselors() {
    m_counselorList->clear();

    for (const auto& c : m_counselors) {
        QString display = QString("%1\n专长: %2 | 评分: %3\n%4")
            .arg(c.name, c.specialty, QString::number(c.rating, 'f', 1), c.bio);
        auto* item = new QListWidgetItem(display);
        m_counselorList->addItem(item);
    }
}

void AppointmentPage::populateSlots() {
    m_slotTable->setRowCount(0);
    m_filteredSlots.clear();

    if (m_currentCounselorIndex < 0 || m_currentCounselorIndex >= m_counselors.size()) return;

    int counselorId = m_counselors[m_currentCounselorIndex].counselorId;

    for (const auto& slot : m_allSlots) {
        if (slot.counselorId == counselorId) {
            m_filteredSlots.append(slot);
        }
    }

    m_slotTable->setRowCount(m_filteredSlots.size());

    for (int i = 0; i < m_filteredSlots.size(); ++i) {
        const auto& slot = m_filteredSlots[i];
        m_slotTable->setItem(i, 0, new QTableWidgetItem(slot.date));
        m_slotTable->setItem(i, 1, new QTableWidgetItem(slot.startTime));
        m_slotTable->setItem(i, 2, new QTableWidgetItem(slot.endTime));

        QString status = slot.isAvailable ? "可预约" : "已预约";
        auto* statusItem = new QTableWidgetItem(status);
        if (!slot.isAvailable) {
            statusItem->setForeground(Qt::gray);
        }
        m_slotTable->setItem(i, 3, statusItem);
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

int AppointmentPage::availableSlotCount() const {
    int count = 0;
    for (const auto& slot : m_filteredSlots) {
        if (slot.isAvailable) count++;
    }
    return count;
}

TimeSlot AppointmentPage::getSlot(int index) const {
    if (index < 0 || index >= m_filteredSlots.size()) return {};
    return m_filteredSlots[index];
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
    m_selectedSlotIndex = -1;
    m_bookButton->setEnabled(false);

    const auto& c = m_counselors[index];
    m_counselorInfoLabel->setText(
        QString("%1 | 专长: %2 | 评分: %3\n%4")
            .arg(c.name, c.specialty, QString::number(c.rating, 'f', 1), c.bio)
    );

    populateSlots();
    m_viewStack->setCurrentIndex(1);
}

void AppointmentPage::selectSlot(int index) {
    if (index < 0 || index >= m_filteredSlots.size()) return;
    if (!m_filteredSlots[index].isAvailable) return;

    m_selectedSlotIndex = index;
    m_slotTable->selectRow(index);
    m_bookButton->setEnabled(true);
}

void AppointmentPage::bookAppointment(const QString& notes) {
    if (m_selectedSlotIndex < 0 || m_selectedSlotIndex >= m_filteredSlots.size()) return;
    if (m_currentCounselorIndex < 0 || m_currentCounselorIndex >= m_counselors.size()) return;

    const auto& slot = m_filteredSlots[m_selectedSlotIndex];
    if (!slot.isAvailable) return;

    const auto& counselor = m_counselors[m_currentCounselorIndex];

    Appointment newApt;
    newApt.appointmentId = m_nextAppointmentId++;
    newApt.counselorId = counselor.counselorId;
    newApt.counselorName = counselor.name;
    newApt.slotId = slot.slotId;
    newApt.date = slot.date;
    newApt.time = slot.startTime + "-" + slot.endTime;
    newApt.status = "pending";
    newApt.notes = notes.trimmed().left(500);

    m_appointments.append(newApt);

    // Mark slot as unavailable
    for (auto& s : m_allSlots) {
        if (s.slotId == slot.slotId) {
            s.isAvailable = false;
            break;
        }
    }
    for (auto& s : m_filteredSlots) {
        if (s.slotId == slot.slotId) {
            s.isAvailable = false;
            break;
        }
    }

    // Refresh slot table and clear input
    m_selectedSlotIndex = -1;
    m_bookButton->setEnabled(false);
    m_notesEdit->clear();
    populateSlots();
}

void AppointmentPage::cancelAppointment(int index) {
    if (index < 0 || index >= m_appointments.size()) return;

    auto& apt = m_appointments[index];
    if (apt.status == "cancelled") return;

    apt.status = "cancelled";

    // Restore slot availability in both collections
    for (auto& s : m_allSlots) {
        if (s.slotId == apt.slotId) {
            s.isAvailable = true;
            break;
        }
    }
    for (auto& s : m_filteredSlots) {
        if (s.slotId == apt.slotId) {
            s.isAvailable = true;
            break;
        }
    }

    populateAppointments();

    // Refresh slot table if currently viewing this counselor
    if (m_currentCounselorIndex >= 0) {
        populateSlots();
    }
}

void AppointmentPage::onCounselorSelected(int row) {
    selectCounselor(row);
}

void AppointmentPage::onSlotSelected(int row, int /*column*/) {
    selectSlot(row);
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
    m_selectedSlotIndex = -1;
    m_viewStack->setCurrentIndex(0);
    m_counselorList->clearSelection();
}
