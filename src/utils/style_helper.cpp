
#include "utils/style_helper.h"

// 温暖柔和主题配色定义
const QColor StyleHelper::PRIMARY_COLOR = QColor(255, 182, 193);       // #FFB6C1
const QColor StyleHelper::SECONDARY_COLOR = QColor(255, 192, 203);     // #FFC0CB
const QColor StyleHelper::BACKGROUND_COLOR = QColor(255, 245, 245);    // #FFF5F5
const QColor StyleHelper::CARD_COLOR = QColor(255, 250, 250);          // #FFFAFA
const QColor StyleHelper::TEXT_COLOR = QColor(93, 78, 109);           // #5D4E6D
const QColor StyleHelper::TEXT_SECONDARY = QColor(139, 123, 154);     // #8B7B9A
const QColor StyleHelper::BORDER_COLOR = QColor(232, 213, 232);       // #E8D5E8
const QColor StyleHelper::SUCCESS_COLOR = QColor(184, 212, 184);       // #B8D4B8
const QColor StyleHelper::WARNING_COLOR = QColor(255, 228, 181);       // #FFE4B5
const QColor StyleHelper::ERROR_COLOR = QColor(248, 180, 180);         // #F8B4B4

// 圆角大小
const int StyleHelper::ROUNDED_RADIUS_SMALL = 8;
const int StyleHelper::ROUNDED_RADIUS_MEDIUM = 12;
const int StyleHelper::ROUNDED_RADIUS_LARGE = 16;

QString StyleHelper::shadowStyle() {
    return "box-shadow: 0 4px 12px rgba(255, 182, 193, 0.3);";
}

QString StyleHelper::softShadowStyle() {
    return "box-shadow: 0 2px 8px rgba(255, 182, 193, 0.2);";
}

QString StyleHelper::primaryButtonStyle() {
    return QString(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFB6C1, stop:1 #FFC0CB);"
        "    border: none;"
        "    border-radius: %1px;"
        "    color: #5D4E6D;"
        "    font-weight: 500;"
        "    padding: 10px 24px;"
        "    min-width: 100px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFC0CB, stop:1 #FFB6C1);"
        "    box-shadow: 0 4px 12px rgba(255, 182, 193, 0.4);"
        "}"
        "QPushButton:pressed {"
        "    transform: scale(0.98);"
        "}"
        "QPushButton:disabled {"
        "    background: #E8D5E8;"
        "    color: #8B7B9A;"
        "}"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::secondaryButtonStyle() {
    return QString(
        "QPushButton {"
        "    background: transparent;"
        "    border: 2px solid #FFB6C1;"
        "    border-radius: %1px;"
        "    color: #5D4E6D;"
        "    font-weight: 500;"
        "    padding: 10px 24px;"
        "    min-width: 100px;"
        "}"
        "QPushButton:hover {"
        "    background: rgba(255, 182, 193, 0.1);"
        "}"
        "QPushButton:pressed {"
        "    transform: scale(0.98);"
        "}"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::cancelButtonStyle() {
    return QString(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: %1px;"
        "    color: #8B7B9A;"
        "    padding: 8px 16px;"
        "}"
        "QPushButton:hover {"
        "    background: rgba(139, 123, 154, 0.1);"
        "    color: #5D4E6D;"
        "}"
    ).arg(ROUNDED_RADIUS_SMALL);
}

QString StyleHelper::cardStyle() {
    return QString(
        "background-color: #FFFAFA;"
        "border-radius: %1px;"
        "border: 1px solid #E8D5E8;"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::elevatedCardStyle() {
    return QString(
        "background-color: #FFFAFA;"
        "border-radius: %1px;"
        "border: 1px solid #E8D5E8;"
        "box-shadow: 0 4px 12px rgba(255, 182, 193, 0.2);"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::lineEditStyle() {
    return QString(
        "QLineEdit, QTextEdit, QComboBox, QDateTimeEdit {"
        "    background-color: #FFFAFA;"
        "    border: 2px solid #E8D5E8;"
        "    border-radius: %1px;"
        "    padding: 10px 14px;"
        "    color: #5D4E6D;"
        "    font-size: 14px;"
        "}"
        "QLineEdit:focus, QTextEdit:focus, QComboBox:focus, QDateTimeEdit:focus {"
        "    border-color: #FFB6C1;"
        "    outline: none;"
        "}"
        "QLineEdit::placeholder, QTextEdit::placeholder {"
        "    color: #8B7B9A;"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    width: 24px;"
        "}"
        "QComboBox::down-arrow {"
        "    image: none;"
        "    border-left: 5px solid transparent;"
        "    border-right: 5px solid transparent;"
        "    border-top: 5px solid #8B7B9A;"
        "}"
    ).arg(ROUNDED_RADIUS_SMALL);
}

QString StyleHelper::tabWidgetStyle() {
    return QString(
        "QTabWidget::pane {"
        "    background: #FFF5F5;"
        "    border: 1px solid #E8D5E8;"
        "    border-radius: 0 %1px %1px %1px;"
        "}"
        "QTabBar::tab {"
        "    background: transparent;"
        "    border-radius: %1px %1px 0 0;"
        "    padding: 10px 20px;"
        "    margin-right: 4px;"
        "    color: #8B7B9A;"
        "}"
        "QTabBar::tab:hover {"
        "    background: rgba(255, 182, 193, 0.1);"
        "}"
        "QTabBar::tab:selected {"
        "    background: #FFFAFA;"
        "    color: #5D4E6D;"
        "    border: 1px solid #E8D5E8;"
        "    border-bottom-color: #FFFAFA;"
        "}"
    ).arg(ROUNDED_RADIUS_SMALL);
}

QString StyleHelper::progressBarStyle() {
    return QString(
        "QProgressBar {"
        "    background-color: #E8D5E8;"
        "    border-radius: %1px;"
        "    height: 8px;"
        "    text-align: center;"
        "}"
        "QProgressBar::chunk {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FFB6C1, stop:1 #FFC0CB);"
        "    border-radius: %1px;"
        "}"
    ).arg(ROUNDED_RADIUS_SMALL);
}

QString StyleHelper::tableStyle() {
    return QString(
        "QTableWidget {"
        "    gridline-color: #E8D5E8;"
        "    border: 1px solid #E8D5E8;"
        "    border-radius: %1px;"
        "    selection-background-color: #F3E8F7;"
        "    selection-color: #5D4E6D;"
        "    background-color: #FFFAFA;"
        "    alternate-background-color: #FFF5F5;"
        "}"
        "QHeaderView::section {"
        "    background-color: #FFE8F0;"
        "    color: #5D4E6D;"
        "    padding: 12px 8px;"
        "    border: none;"
        "    border-bottom: 2px solid #E8D5E8;"
        "    font-weight: 600;"
        "    font-size: 13px;"
        "}"
        "QTableWidget::item {"
        "    padding: 8px;"
        "    color: #5D4E6D;"
        "}"
        "QTableWidget::item:selected {"
        "    background-color: #F3E8F7;"
        "}"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::chatPageStyle() {
    return QString(
        "QWidget {"
        "    background-color: #FFF5F5;"
        "}"
    );
}

QString StyleHelper::contactListStyle() {
    return QString(
        "QListWidget {"
        "    background-color: #FFFAFA;"
        "    border: 1px solid #E8D5E8;"
        "    border-radius: %1px;"
        "    outline: none;"
        "}"
        "QListWidget::item {"
        "    padding: 12px;"
        "    border-bottom: 1px solid #E8D5E8;"
        "    color: #5D4E6D;"
        "}"
        "QListWidget::item:selected {"
        "    background-color: rgba(255, 182, 193, 0.2);"
        "    color: #5D4E6D;"
        "}"
        "QListWidget::item:hover {"
        "    background-color: rgba(255, 182, 193, 0.1);"
        "}"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::messageAreaStyle() {
    return QString(
        "QTextEdit {"
        "    background-color: #FFFAFA;"
        "    border: 1px solid #E8D5E8;"
        "    border-radius: %1px;"
        "    padding: 10px;"
        "    color: #5D4E6D;"
        "    font-size: 14px;"
        "}"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::chatInputStyle() {
    return QString(
        "QLineEdit {"
        "    background-color: #FFFAFA;"
        "    border: 2px solid #E8D5E8;"
        "    border-radius: %1px;"
        "    padding: 12px 16px;"
        "    color: #5D4E6D;"
        "    font-size: 14px;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #FFB6C1;"
        "    outline: none;"
        "}"
        "QLineEdit::placeholder {"
        "    color: #8B7B9A;"
        "}"
    ).arg(ROUNDED_RADIUS_MEDIUM);
}

QString StyleHelper::colorToCss(const QColor& color) {
    return QString("rgb(%1, %2, %3)").arg(color.red()).arg(color.green()).arg(color.blue());
}
