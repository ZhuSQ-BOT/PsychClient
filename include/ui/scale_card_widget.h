#ifndef SCALE_CARD_WIDGET_H
#define SCALE_CARD_WIDGET_H

#include <QWidget>
#include <QJsonObject>

class ScaleCardWidget : public QWidget {
    Q_OBJECT

public:
    explicit ScaleCardWidget(const QJsonObject& scaleData, QWidget* parent = nullptr);

signals:
    void scaleSelected(int scaleId);

private:
    void setupUi(const QJsonObject& scaleData);
    QString getCategoryIcon(const QString& category);
    QString getCategoryColor(const QString& category);
};

#endif // SCALE_CARD_WIDGET_H
