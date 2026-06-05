
#ifndef STYLE_HELPER_H
#define STYLE_HELPER_H

#include <QString>
#include <QColor>

class StyleHelper {
public:
    // 温暖柔和主题配色
    static const QColor PRIMARY_COLOR;       // #FFB6C1 淡粉色
    static const QColor SECONDARY_COLOR;     // #FFC0CB 粉色
    static const QColor BACKGROUND_COLOR;    // #FFF5F5 浅粉色背景
    static const QColor CARD_COLOR;          // #FFFAFA 雪白色卡片
    static const QColor TEXT_COLOR;          // #5D4E6D 深紫色文字
    static const QColor TEXT_SECONDARY;      // #8B7B9A 中紫色文字
    static const QColor BORDER_COLOR;        // #E8D5E8 淡紫色边框
    static const QColor SUCCESS_COLOR;       // #B8D4B8 淡绿色成功
    static const QColor WARNING_COLOR;       // #FFE4B5 淡黄色警告
    static const QColor ERROR_COLOR;         // #F8B4B4 淡红色错误

    // 圆角大小
    static const int ROUNDED_RADIUS_SMALL;   // 8px
    static const int ROUNDED_RADIUS_MEDIUM;  // 12px
    static const int ROUNDED_RADIUS_LARGE;   // 16px

    // 阴影效果
    static QString shadowStyle();
    static QString softShadowStyle();
    
    // 按钮样式
    static QString primaryButtonStyle();
    static QString secondaryButtonStyle();
    static QString cancelButtonStyle();
    
    // 卡片样式
    static QString cardStyle();
    static QString elevatedCardStyle();
    
    // 输入框样式
    static QString lineEditStyle();
    
    // 标签页样式
    static QString tabWidgetStyle();
    
    // 进度条样式
    static QString progressBarStyle();
    
    // 表格样式
    static QString tableStyle();
    
    // 聊天界面样式
    static QString chatPageStyle();
    static QString contactListStyle();
    static QString messageAreaStyle();
    static QString chatInputStyle();
    
    // 获取颜色的CSS字符串
    static QString colorToCss(const QColor& color);
};

#endif // STYLE_HELPER_H
