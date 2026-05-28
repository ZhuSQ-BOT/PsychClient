#ifndef APPOINTMENT_PAGE_H
#define APPOINTMENT_PAGE_H

#include <QWidget>
#include <QListWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QTextEdit>
#include <QStackedWidget>
#include <QVector>

struct Counselor {
    int counselorId = 0;
    QString name;
    QString specialty;
    double rating = 0.0;
    QString bio;
};

struct TimeSlot {
    int slotId = 0;
    int counselorId = 0;
    QString date;
    QString startTime;
    QString endTime;
    bool isAvailable = true;
};

struct Appointment {
    int appointmentId = 0;
    int counselorId = 0;
    QString counselorName;
    int slotId = 0;
    QString date;
    QString time;
    QString status;  // "pending", "confirmed", "completed", "cancelled"
    QString notes;
};

class AppointmentPage : public QWidget {
    Q_OBJECT

public:
    explicit AppointmentPage(QWidget* parent = nullptr);
    ~AppointmentPage() override = default;

    void loadMockData();

    // Widget accessors for testing
    QListWidget* counselorList() const { return m_counselorList; }
    QTableWidget* slotTable() const { return m_slotTable; }
    QTableWidget* appointmentTable() const { return m_appointmentTable; }
    QPushButton* bookButton() const { return m_bookButton; }
    QPushButton* cancelButton() const { return m_cancelButton; }
    QPushButton* backButton() const { return m_backButton; }
    QTextEdit* notesEdit() const { return m_notesEdit; }
    QStackedWidget* viewStack() const { return m_viewStack; }
    QLabel* counselorInfoLabel() const { return m_counselorInfoLabel; }

    int counselorCount() const;
    Counselor getCounselor(int index) const;
    int availableSlotCount() const;
    TimeSlot getSlot(int index) const;
    int appointmentCount() const;
    Appointment getAppointment(int index) const;

    void selectCounselor(int index);
    void selectSlot(int index);
    void bookAppointment(const QString& notes = "");
    void cancelAppointment(int index);

    int currentCounselorIndex() const { return m_currentCounselorIndex; }
    int selectedSlotIndex() const { return m_selectedSlotIndex; }

private slots:
    void onCounselorSelected(int row);
    void onSlotSelected(int row, int column);
    void onBookClicked();
    void onCancelClicked();
    void onBackToList();

private:
    void setupUi();
    void setupCounselorListView();
    void setupBookingView();
    void setupMyAppointmentsView();
    void populateCounselors();
    void populateSlots();
    void populateAppointments();

    QVector<Counselor> m_counselors;
    QVector<TimeSlot> m_allSlots;
    QVector<TimeSlot> m_filteredSlots;
    QVector<Appointment> m_appointments;

    int m_currentCounselorIndex = -1;
    int m_selectedSlotIndex = -1;
    int m_nextAppointmentId = 100;

    QStackedWidget* m_viewStack;

    // Counselor list view
    QListWidget* m_counselorList;
    QPushButton* m_myAppointmentsButton;

    // Booking view
    QLabel* m_counselorInfoLabel;
    QTableWidget* m_slotTable;
    QTextEdit* m_notesEdit;
    QPushButton* m_bookButton;
    QPushButton* m_backButton;

    // My appointments view
    QTableWidget* m_appointmentTable;
    QPushButton* m_cancelButton;
    QPushButton* m_backFromAppointmentsButton;
};

#endif // APPOINTMENT_PAGE_H
