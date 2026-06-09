#include "ui/resource_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include "message.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

ResourcePage::ResourcePage(QWidget* parent) : QWidget(parent), m_currentResourceIndex(-1) {
    setupUi();
}

void ResourcePage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_viewStack = new QStackedWidget();

    setupListView();
    setupDetailView();

    mainLayout->addWidget(m_viewStack, 1);
}

void ResourcePage::setupListView() {
    auto* listWidget = new QWidget();
    auto* layout = new QVBoxLayout(listWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* titleLabel = new QLabel("资源中心");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #7C6B9E;");
    layout->addWidget(titleLabel);

    auto* descLabel = new QLabel("浏览心理健康资源，包括科普文章、放松音频和教学视频");
    descLabel->setStyleSheet("color: #666; font-size: 13px;");
    layout->addWidget(descLabel);

    auto* filterLayout = new QHBoxLayout();
    m_categoryFilter = new QComboBox();
    m_categoryFilter->addItem("全部");
    m_categoryFilter->addItem("文章");
    m_categoryFilter->addItem("音频");
    m_categoryFilter->addItem("视频");
    m_categoryFilter->addItem("文档");
    m_categoryFilter->setStyleSheet(
        "QComboBox { padding: 6px 10px; border: 1px solid #E8E2F4; border-radius: 4px; }"
    );
    filterLayout->addWidget(m_categoryFilter);

    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText("搜索资源...");
    m_searchEdit->setStyleSheet(
        "QLineEdit { padding: 6px 10px; border: 1px solid #E8E2F4; border-radius: 4px; }"
        "QLineEdit:focus { border-color: #7C6B9E; }"
    );
    filterLayout->addWidget(m_searchEdit);
    layout->addLayout(filterLayout);

    m_resourceList = new QListWidget();
    m_resourceList->setStyleSheet(
        "QListWidget { border: 1px solid #E8E2F4; border-radius: 4px; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #F0ECF8; }"
        "QListWidget::item:selected { background-color: #F0ECF8; }"
        "QListWidget::item:hover { background-color: #FAF9FE; }"
    );
    layout->addWidget(m_resourceList);

    connect(m_resourceList, &QListWidget::currentRowChanged,
            this, &ResourcePage::onResourceSelected);
    connect(m_categoryFilter, &QComboBox::currentTextChanged,
            this, &ResourcePage::onCategoryChanged);
    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &ResourcePage::onSearchChanged);

    m_viewStack->addWidget(listWidget);
}

void ResourcePage::setupDetailView() {
    auto* detailWidget = new QWidget();
    auto* layout = new QVBoxLayout(detailWidget);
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

    m_bookmarkButton = new QPushButton("收藏");
    m_bookmarkButton->setStyleSheet(
        "QPushButton { padding: 6px 12px; border: 1px solid #7C6B9E; border-radius: 4px; "
        "color: #7C6B9E; font-weight: bold; }"
        "QPushButton:hover { background-color: #F0ECF8; }"
    );
    topBar->addWidget(m_bookmarkButton);
    layout->addLayout(topBar);

    m_detailTitleLabel = new QLabel();
    m_detailTitleLabel->setStyleSheet(
        "font-size: 16px; font-weight: bold; color: #7C6B9E; padding: 8px; "
        "background-color: #F0ECF8; border-radius: 4px;"
    );
    m_detailTitleLabel->setWordWrap(true);
    layout->addWidget(m_detailTitleLabel);

    m_viewCountLabel = new QLabel();
    m_viewCountLabel->setStyleSheet("color: #888; font-size: 12px;");
    layout->addWidget(m_viewCountLabel);

    m_detailView = new QTextEdit();
    m_detailView->setReadOnly(true);
    m_detailView->setStyleSheet(
        "QTextEdit { padding: 10px; border: 1px solid #E8E2F4; border-radius: 4px; font-size: 14px; }"
    );
    layout->addWidget(m_detailView, 1);

    connect(m_backButton, &QPushButton::clicked, this, &ResourcePage::onBackToList);
    connect(m_bookmarkButton, &QPushButton::clicked, this, &ResourcePage::onBookmarkClicked);

    m_viewStack->addWidget(detailWidget);
}

QString ResourcePage::typeToApi(const QString& uiText) const {
    if (uiText == "文章") return "article";
    if (uiText == "音频") return "audio";
    if (uiText == "视频") return "video";
    if (uiText == "文档") return "document";
    return "";
}

QString ResourcePage::typeToChinese(const QString& type) const {
    if (type == "article") return "文章";
    if (type == "audio") return "音频";
    if (type == "video") return "视频";
    if (type == "document") return "文档";
    return type;
}

QString ResourcePage::categoryToChinese(const QString& category) const {
    if (category == "relaxation") return "放松";
    if (category == "knowledge") return "科普";
    if (category == "self_help") return "自我调节";
    if (category == "story") return "故事";
    if (category == "general") return "综合";
    return category;
}

void ResourcePage::loadData() {
    m_resources.clear();
    m_filteredResources.clear();
    m_currentResourceIndex = -1;

    QJsonObject payload;
    QString apiType = typeToApi(m_categoryFilter->currentText());
    if (!apiType.isEmpty()) payload["type"] = apiType;
    payload["page"] = 1;
    payload["pageSize"] = 50;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_RESOURCES_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                handleResourcesResponse(resp);
            } else {
                QMessageBox::warning(this, "错误",
                    "加载资源失败: " + resp["message"].toString());
            }
        }
    );
}

void ResourcePage::handleResourcesResponse(const QJsonObject& resp) {
    m_resources.clear();
    QJsonObject dataObj = resp.contains("data") ? resp["data"].toObject() : resp;
    QJsonArray resources = dataObj["resources"].toArray();
    for (const auto& v : resources) {
        QJsonObject r = v.toObject();
        Resource res;
        res.id = r["id"].toInt();
        res.title = r["title"].toString();
        res.description = r["description"].toString();
        res.resourceType = r["resourceType"].toString();
        res.url = r["url"].toString();
        res.coverImage = r["coverImage"].toString();
        res.category = r["category"].toString();
        res.viewCount = r["viewCount"].toInt();
        res.likeCount = r["likeCount"].toInt();
        res.durationSeconds = r["durationSeconds"].toInt(-1);
        res.createdAt = r["createdAt"].toString();
        res.isBookmarked = false;
        m_resources.append(res);
    }
    populateResources();
    loadFavorites();
}

void ResourcePage::loadResourceDetail(int resourceId) {
    QJsonObject payload;
    payload["resourceId"] = resourceId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_RESOURCE_DETAIL_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                handleResourceDetailResponse(resp);
            }
        }
    );
}

void ResourcePage::handleResourceDetailResponse(const QJsonObject& /*data*/) {
    // Currently the detail response may include additional content
    // For now, just refresh the detail view with existing data
    if (m_currentResourceIndex >= 0 && m_currentResourceIndex < m_filteredResources.size()) {
        populateDetail();
    }
}

void ResourcePage::populateResources() {
    m_resourceList->blockSignals(true);
    m_resourceList->clear();
    m_filteredResources.clear();

    if (m_resources.isEmpty()) {
        auto* emptyItem = new QListWidgetItem("📂 暂无资源数据");
        emptyItem->setFlags(Qt::NoItemFlags);
        emptyItem->setForeground(QColor("#999"));
        m_resourceList->addItem(emptyItem);
        m_resourceList->blockSignals(false);
        return;
    }

    QString currentCategory = m_categoryFilter->currentText();
    QString keyword = m_searchEdit->text().trimmed();
    QString filterType = typeToApi(currentCategory);

    for (auto& r : m_resources) {
        bool categoryMatch = (currentCategory == "全部") || (r.resourceType == filterType);
        bool searchMatch = keyword.isEmpty() ||
                          r.title.contains(keyword, Qt::CaseInsensitive) ||
                          r.description.contains(keyword, Qt::CaseInsensitive);

        if (categoryMatch && searchMatch) {
            m_filteredResources.append(&r);

            // Create custom widget for resource item (WeChat Moments style)
            auto* itemWidget = new QWidget();
            itemWidget->setStyleSheet(
                "QWidget {"
                "    background: white;"
                "    border: none;"
                "}"
            );

            auto* mainLayout = new QVBoxLayout(itemWidget);
            mainLayout->setContentsMargins(16, 12, 16, 12);
            mainLayout->setSpacing(8);

            // Title (bold)
            auto* titleLabel = new QLabel(r.title.toHtmlEscaped());
            titleLabel->setStyleSheet(
                "font-size: 15px;"
                "font-weight: 600;"
                "color: #3D3452;"
                "border: none;"
            );
            titleLabel->setWordWrap(true);
            mainLayout->addWidget(titleLabel);

            // Type + View count
            auto* metaLayout = new QHBoxLayout();
            metaLayout->setContentsMargins(0, 0, 0, 0);
            metaLayout->setSpacing(8);

            QString typeDisplay = typeToChinese(r.resourceType);
            // Add emoji based on type
            if (r.resourceType == "article") typeDisplay = "📄 " + typeDisplay;
            else if (r.resourceType == "audio") typeDisplay = "🎵 " + typeDisplay;
            else if (r.resourceType == "video") typeDisplay = "🎥 " + typeDisplay;
            else if (r.resourceType == "document") typeDisplay = "📁 " + typeDisplay;

            auto* typeLabel = new QLabel(typeDisplay);
            typeLabel->setStyleSheet(
                "font-size: 12px;"
                "color: #7C6B9E;"
                "border: none;"
            );
            metaLayout->addWidget(typeLabel);
            metaLayout->addStretch();

            auto* viewCountLabel = new QLabel(QString("👁 %1").arg(r.viewCount));
            viewCountLabel->setStyleSheet(
                "font-size: 12px;"
                "color: #7C6B9E;"
                "border: none;"
            );
            metaLayout->addWidget(viewCountLabel);

            mainLayout->addLayout(metaLayout);

            // Description (limited to 2 lines)
            if (!r.description.isEmpty()) {
                auto* descLabel = new QLabel(r.description.toHtmlEscaped());
                descLabel->setStyleSheet(
                    "font-size: 13px;"
                    "color: #666;"
                    "border: none;"
                    "line-height: 1.5;"
                );
                descLabel->setWordWrap(true);
                descLabel->setMaximumHeight(40); // ~2 lines
                mainLayout->addWidget(descLabel);
            }

            // Separator line at bottom
            auto* separator = new QFrame();
            separator->setFrameShape(QFrame::HLine);
            separator->setStyleSheet("border-top: 1px solid #F0ECF8;");
            separator->setFixedHeight(1);
            mainLayout->addWidget(separator);

            // Add to list
            auto* item = new QListWidgetItem();
            m_resourceList->addItem(item);
            m_resourceList->setItemWidget(item, itemWidget);
            // Force layout calculation before getting size hint
            itemWidget->adjustSize();
            int itemHeight = qMax(itemWidget->sizeHint().height(), itemWidget->minimumSizeHint().height());
            item->setSizeHint(QSize(m_resourceList->viewport()->width() - 4, itemHeight));
        }
    }

    m_resourceList->blockSignals(false);
}

void ResourcePage::populateDetail() {
    if (m_currentResourceIndex < 0 || m_currentResourceIndex >= m_filteredResources.size()) {
        return;
    }

    const auto* r = m_filteredResources[m_currentResourceIndex];
    m_detailTitleLabel->setText(r->title);

    QString info = QString("类型: %1 | 浏览: %2 次 | 点赞: %3")
                    .arg(typeToChinese(r->resourceType),
                         QString::number(r->viewCount),
                         QString::number(r->likeCount));
    if (!r->createdAt.isEmpty()) {
        info += " | " + r->createdAt;
    }
    m_viewCountLabel->setText(info);

    QString content;
    if (r->resourceType == "article") {
        content = r->description;
        if (!r->url.isEmpty()) content += "\n\n阅读链接: " + r->url;
    } else {
        content = QString("资源链接: %1\n\n%2").arg(r->url, r->description);
        if (r->durationSeconds > 0) {
            int minutes = r->durationSeconds / 60;
            int secs = r->durationSeconds % 60;
            content += QString("\n\n时长: %1分%2秒").arg(minutes).arg(secs);
        }
    }
    m_detailView->setPlainText(content);

    m_bookmarkButton->setText(r->isBookmarked ? "取消收藏" : "收藏");
}

int ResourcePage::resourceCount() const {
    return m_resources.size();
}

Resource ResourcePage::getResource(int index) const {
    if (index < 0 || index >= m_resources.size()) return {};
    return m_resources[index];
}

int ResourcePage::bookmarkedCount() const {
    int count = 0;
    for (const auto& r : m_resources) {
        if (r.isBookmarked) count++;
    }
    return count;
}

bool ResourcePage::isBookmarked(int index) const {
    if (index < 0 || index >= m_resources.size()) return false;
    return m_resources[index].isBookmarked;
}

void ResourcePage::selectResource(int index) {
    if (index < 0 || index >= m_filteredResources.size()) return;

    m_currentResourceIndex = index;
    const auto* r = m_filteredResources[index];

    // Try to load detail (may include more content)
    loadResourceDetail(r->id);

    // Immediately show what we have
    populateDetail();
    m_viewStack->setCurrentIndex(1);
}

void ResourcePage::toggleBookmark(int index) {
    if (index < 0 || index >= m_resources.size()) return;

    bool newState = !m_resources[index].isBookmarked;
    int resourceId = m_resources[index].id;

    // Sync with server
    if (newState) {
        QJsonObject payload;
        payload["resourceId"] = resourceId;
        TcpClient::instance().send(
            Message(Protocol::MessageType::ADD_FAVORITE_REQUEST, 0, payload),
            [](const Message&) {});
    } else {
        QJsonObject payload;
        payload["resourceId"] = resourceId;
        TcpClient::instance().send(
            Message(Protocol::MessageType::REMOVE_FAVORITE_REQUEST, 0, payload),
            [](const Message&) {});
    }

    m_resources[index].isBookmarked = newState;

    if (m_currentResourceIndex >= 0 && m_currentResourceIndex < m_filteredResources.size()) {
        if (m_filteredResources[m_currentResourceIndex] == &m_resources[index]) {
            m_bookmarkButton->setText(newState ? "取消收藏" : "收藏");
        }
    }
}

void ResourcePage::loadFavorites() {
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_FAVORITES_REQUEST, 0, QJsonObject{}),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() != 0) return;

            QJsonArray favIds = resp["data"].toObject()["favoriteIds"].toArray();
            QSet<qint64> favSet;
            for (const auto& v : favIds) {
                favSet.insert(v.toInteger());
            }

            for (auto& r : m_resources) {
                r.isBookmarked = favSet.contains(r.id);
            }

            // Update detail bookmark button if viewing
            if (m_currentResourceIndex >= 0 && m_currentResourceIndex < m_filteredResources.size()) {
                m_bookmarkButton->setText(
                    m_filteredResources[m_currentResourceIndex]->isBookmarked
                        ? "取消收藏" : "收藏");
            }

            populateResources();
        }
    );
}

void ResourcePage::filterByCategory(const QString& category) {
    int idx = m_categoryFilter->findText(category);
    if (idx >= 0) {
        m_categoryFilter->setCurrentIndex(idx);
    } else if (category.isEmpty()) {
        m_categoryFilter->setCurrentIndex(0);
    }
    loadData();
}

void ResourcePage::searchResources(const QString& keyword) {
    m_searchEdit->setText(keyword);
    populateResources();
}

void ResourcePage::onResourceSelected(int row) {
    if (row >= 0) {
        selectResource(row);
    }
}

void ResourcePage::onBookmarkClicked() {
    if (m_currentResourceIndex >= 0 && m_currentResourceIndex < m_filteredResources.size()) {
        const auto* ptr = m_filteredResources[m_currentResourceIndex];
        int origIndex = static_cast<int>(ptr - m_resources.data());
        toggleBookmark(origIndex);
    }
}

void ResourcePage::onBackToList() {
    m_currentResourceIndex = -1;
    m_viewStack->setCurrentIndex(0);
    m_resourceList->clearSelection();
}

void ResourcePage::onCategoryChanged(const QString& /*category*/) {
    loadData();
}

void ResourcePage::onSearchChanged(const QString& /*keyword*/) {
    populateResources();
}
