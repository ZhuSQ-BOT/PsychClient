#include "ui/forum_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QFrame>
#include <QFont>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QMessageBox>
#include <QMapIterator>

ForumPage::ForumPage(QWidget* parent) : QWidget(parent) {
    setupUi();
    // Don't load data in constructor - will be called by MainWindow
}

void ForumPage::loadData() {
    // Load posts from server
    QJsonObject payload;
    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_POSTS_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                // 服务端返回的结构: {code, data: {posts, page}}
                QJsonObject dataObj = resp.contains("data") ? resp["data"].toObject() : resp;
                m_allPosts.clear();
                QJsonArray posts = dataObj["posts"].toArray();
                for (const auto& p : posts) {
                    QJsonObject pObj = p.toObject();
                    ForumPost post;
                    post.postId = pObj["id"].toInt();
                    post.authorId = pObj["authorId"].toInt();
                    post.authorName = pObj["authorName"].toString();
                    post.title = pObj["title"].toString();
                    post.content = pObj["content"].toString();
                    post.category = pObj["category"].toString();
                    post.timestamp = pObj["createdAt"].toString();
                    post.likeCount = pObj["likeCount"].toInt();
                    post.replyCount = pObj["replyCount"].toInt();
                    post.isLiked = pObj["isLiked"].toBool();
                    m_allPosts.append(post);
                }

                // Populate categories
                m_categoryFilter->blockSignals(true);
                m_categoryFilter->clear();
                m_categoryFilter->addItem("全部");
                QStringList cats = categories();
                m_categoryFilter->addItems(cats);
                m_categoryFilter->blockSignals(false);

                m_filteredPosts = m_allPosts;
                populatePosts();
            }
        }
    );
}

QStringList ForumPage::categories() const {
    QStringList cats;
    for (const auto& post : m_allPosts) {
        // Convert English category to Chinese for display
        QString displayCat;
        if (post.category == "sharing") displayCat = "心情分享";
        else if (post.category == "experience") displayCat = "经验交流";
        else if (post.category == "question") displayCat = "求助提问";
        else if (post.category == "general") displayCat = "科普知识";
        else displayCat = post.category;

        if (!cats.contains(displayCat)) {
            cats.append(displayCat);
        }
    }
    return cats;
}

QString ForumPage::categoryToEnglish(const QString& chinese) const {
    static QMap<QString, QString> map;
    map["心情分享"] = "sharing";
    map["经验交流"] = "experience";
    map["求助提问"] = "question";
    map["科普知识"] = "general";
    return map.value(chinese, "general");
}

QString ForumPage::categoryToChinese(const QString& english) const {
    static QMap<QString, QString> map;
    map["sharing"] = "心情分享";
    map["experience"] = "经验交流";
    map["question"] = "求助提问";
    map["general"] = "科普知识";
    return map.value(english, english);
}

void ForumPage::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_viewStack = new QStackedWidget();

    // === View 0: Post List ===
    setupListView();

    // === View 1: Create Post ===
    setupCreatePostView();

    // === View 2: Post Detail ===
    setupDetailView();

    mainLayout->addWidget(m_viewStack, 1);
}

void ForumPage::setupListView() {
    auto* listWidget = new QWidget();
    auto* listLayout = new QVBoxLayout(listWidget);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(12);

    // Header
    auto* headerLayout = new QHBoxLayout();
    auto* titleLabel = new QLabel("社区论坛");
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #7C6B9E;");
    headerLayout->addWidget(titleLabel);

    headerLayout->addStretch();

    // Category filter
    auto* filterLabel = new QLabel("分类:");
    filterLabel->setStyleSheet("color: #666; font-size: 14px;");
    headerLayout->addWidget(filterLabel);

    m_categoryFilter = new QComboBox();
    m_categoryFilter->setMinimumWidth(120);
    m_categoryFilter->setStyleSheet(
        "QComboBox {"
        "    padding: 6px 12px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 8px;"
        "    background: white;"
        "    color: #7C6B9E;"
        "    font-size: 13px;"
        "}"
        "QComboBox:hover { border-color: #7C6B9E; }"
        "QComboBox::drop-down { border: none; }"
    );
    headerLayout->addWidget(m_categoryFilter);

    m_newPostButton = new QPushButton("✏️ 发布帖子");
    m_newPostButton->setStyleSheet(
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
    headerLayout->addWidget(m_newPostButton);

    listLayout->addLayout(headerLayout);

    // Post list
    m_postList = new QListWidget();
    m_postList->setSpacing(12);  // Spacing between items
    m_postList->setStyleSheet(
        "QListWidget {"
        "    border: none;"
        "    background: transparent;"
        "    outline: none;"
        "}"
        "QListWidget::item {"
        "    padding: 0px;"
        "    margin: 0px;"
        "    border: none;"
        "    background: transparent;"
        "}"
        "QListWidget::item:selected {"
        "    background: transparent;"
        "    border: none;"
        "}"
        "QListWidget::item:hover {"
        "    background: transparent;"
        "    border: none;"
        "}"
    );
    listLayout->addWidget(m_postList, 1);

    connect(m_postList, &QListWidget::currentRowChanged, this, &ForumPage::onPostSelected);
    connect(m_newPostButton, &QPushButton::clicked, this, &ForumPage::onNewPostClicked);
    connect(m_categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ForumPage::onCategoryChanged);

    m_viewStack->addWidget(listWidget);
}

void ForumPage::setupCreatePostView() {
    m_createPostWidget = new QWidget();
    auto* layout = new QVBoxLayout(m_createPostWidget);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(16);

    auto* titleLabel = new QLabel("✏️ 发布新帖子");
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #7C6B9E;");
    layout->addWidget(titleLabel);

    m_titleEdit = new QLineEdit();
    m_titleEdit->setPlaceholderText("帖子标题...");
    m_titleEdit->setMaxLength(100);
    m_titleEdit->setFixedHeight(44);
    m_titleEdit->setStyleSheet(
        "QLineEdit {"
        "    padding: 8px 16px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 10px;"
        "    font-size: 15px;"
        "    background: white;"
        "}"
        "QLineEdit:focus { border-color: #7C6B9E; }"
    );
    layout->addWidget(m_titleEdit);

    m_contentEdit = new QTextEdit();
    m_contentEdit->setPlaceholderText("帖子内容...");
    m_contentEdit->setStyleSheet(
        "QTextEdit {"
        "    padding: 12px 16px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 10px;"
        "    font-size: 14px;"
        "    background: white;"
        "    line-height: 1.6;"
        "}"
        "QTextEdit:focus { border-color: #7C6B9E; }"
    );
    layout->addWidget(m_contentEdit, 1);

    auto* catLayout = new QHBoxLayout();
    catLayout->addWidget(new QLabel("📂 分类:"));
    catLayout->addSpacing(8);
    m_categoryEdit = new QComboBox();
    m_categoryEdit->addItems({"心情分享", "经验交流", "求助提问", "科普知识"});
    m_categoryEdit->setFixedHeight(36);
    m_categoryEdit->setStyleSheet(
        "QComboBox {"
        "    padding: 6px 12px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 8px;"
        "    background: white;"
        "    color: #7C6B9E;"
        "    font-size: 13px;"
        "    min-width: 120px;"
        "}"
        "QComboBox:hover { border-color: #7C6B9E; }"
        "QComboBox::drop-down { border: none; }"
    );
    catLayout->addWidget(m_categoryEdit);
    catLayout->addStretch();
    layout->addLayout(catLayout);

    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_cancelPostButton = new QPushButton("取消");
    m_cancelPostButton->setFixedSize(100, 40);
    m_cancelPostButton->setStyleSheet(
        "QPushButton {"
        "    padding: 8px 16px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 20px;"
        "    background: white;"
        "    color: #666;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover { background-color: #f5f5f5; border-color: #ccc; }"
    );
    btnLayout->addWidget(m_cancelPostButton);

    m_submitPostButton = new QPushButton("🚀 发布");
    m_submitPostButton->setFixedSize(120, 40);
    m_submitPostButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "                      stop:0 #7C6B9E, stop:1 #9B8BBE);"
        "    color: white;"
        "    padding: 8px 16px;"
        "    border-radius: 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "                      stop:0 #9B8BBE, stop:1 #7C6B9E);"
        "}"
    );
    btnLayout->addWidget(m_submitPostButton);

    layout->addLayout(btnLayout);

    connect(m_submitPostButton, &QPushButton::clicked, this, &ForumPage::onSubmitPost);
    connect(m_cancelPostButton, &QPushButton::clicked, this, [this]() {
        m_viewStack->setCurrentIndex(0);
    });

    m_viewStack->addWidget(m_createPostWidget);
}

void ForumPage::setupDetailView() {
    auto* detailWidget = new QWidget();
    auto* layout = new QVBoxLayout(detailWidget);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(16);

    // Back + like buttons
    auto* topBar = new QHBoxLayout();
    m_backButton = new QPushButton("← 返回列表");
    m_backButton->setStyleSheet(
        "QPushButton {"
        "    padding: 8px 16px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 20px;"
        "    color: #7C6B9E;"
        "    background: white;"
        "    font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #F8F6FC; border-color: #7C6B9E; }"
    );
    topBar->addWidget(m_backButton);
    topBar->addStretch();

    m_likeButton = new QPushButton("点赞");
    m_likeButton->setStyleSheet(
        "QPushButton {"
        "    padding: 8px 20px;"
        "    background-color: #F0ECF8;"
        "    color: #7C6B9E;"
        "    border: 2px solid #7C6B9E;"
        "    border-radius: 20px;"
        "    font-weight: bold;"
        "    font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #E8E2F4; }"
    );
    topBar->addWidget(m_likeButton);

    m_likeCountLabel = new QLabel("0");
    m_likeCountLabel->setStyleSheet("color: #7C6B9E; font-size: 14px; font-weight: bold;");
    topBar->addWidget(m_likeCountLabel);
    topBar->addSpacing(8);

    layout->addLayout(topBar);

    // Post content
    m_detailView = new QTextEdit();
    m_detailView->setReadOnly(true);
    m_detailView->setStyleSheet(
        "QTextEdit {"
        "    border: 2px solid #F0ECF8;"
        "    border-radius: 12px;"
        "    background-color: #FAF9FE;"
        "    padding: 16px;"
        "    font-size: 15px;"
        "    line-height: 1.8;"
        "}"
    );
    m_detailView->setMinimumHeight(200);
    layout->addWidget(m_detailView, 2);

    // Replies section
    auto* replyTitle = new QLabel("💬 回复");
    replyTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #7C6B9E; margin-top: 8px;");
    layout->addWidget(replyTitle);

    m_replyList = new QListWidget();
    m_replyList->setStyleSheet(
        "QListWidget {"
        "    border: 2px solid #F0ECF8;"
        "    border-radius: 12px;"
        "    background: white;"
        "}"
        "QListWidget::item {"
        "    padding: 12px 16px;"
        "    border-bottom: 1px solid #F8F6FC;"
        "}"
        "QListWidget::item:hover { background-color: #FAF9FE; }"
    );
    layout->addWidget(m_replyList, 1);

    // Reply input
    auto* replyInputLayout = new QHBoxLayout();
    m_replyEdit = new QLineEdit();
    m_replyEdit->setPlaceholderText("✍️ 写回复...");
    m_replyEdit->setMaxLength(500);
    m_replyEdit->setFixedHeight(40);
    m_replyEdit->setStyleSheet(
        "QLineEdit {"
        "    padding: 8px 16px;"
        "    border: 2px solid #E8E2F4;"
        "    border-radius: 20px;"
        "    font-size: 14px;"
        "    background: white;"
        "}"
        "QLineEdit:focus { border-color: #7C6B9E; }"
    );
    replyInputLayout->addWidget(m_replyEdit, 1);

    m_replyButton = new QPushButton("发送");
    m_replyButton->setFixedSize(80, 40);
    m_replyButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "                      stop:0 #7C6B9E, stop:1 #9B8BBE);"
        "    color: white;"
        "    border-radius: 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "                      stop:0 #9B8BBE, stop:1 #7C6B9E);"
        "}"
    );
    replyInputLayout->addWidget(m_replyButton);

    layout->addLayout(replyInputLayout);

    connect(m_backButton, &QPushButton::clicked, this, &ForumPage::onBackToList);
    connect(m_likeButton, &QPushButton::clicked, this, &ForumPage::onLikeClicked);
    connect(m_replyButton, &QPushButton::clicked, this, &ForumPage::onReplyClicked);
    connect(m_replyEdit, &QLineEdit::returnPressed, this, &ForumPage::onReplyClicked);

    m_viewStack->addWidget(detailWidget);
}

void ForumPage::populatePosts() {
    m_postList->clear();

    if (m_filteredPosts.isEmpty()) {
        auto* emptyItem = new QListWidgetItem("📝 暂无帖子，快来发布第一篇吧！");
        emptyItem->setFlags(Qt::NoItemFlags);
        emptyItem->setForeground(QColor("#999"));
        m_postList->addItem(emptyItem);
        return;
    }

    for (const auto& post : m_filteredPosts) {
        // 格式化时间戳
        QString timeStr = post.timestamp;
        QDateTime dt = QDateTime::fromString(post.timestamp, Qt::ISODate);
        if (dt.isValid()) {
            if (dt.date() == QDate::currentDate()) {
                timeStr = dt.toString("hh:mm");
            } else if (dt.date().year() == QDate::currentDate().year()) {
                timeStr = dt.toString("MM-dd hh:mm");
            } else {
                timeStr = dt.toString("yyyy-MM-dd hh:mm");
            }
        }

        // Create custom widget for post item (WeChat Moments style)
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

        // Header: Avatar + Name + Time
        auto* headerLayout = new QHBoxLayout();
        headerLayout->setSpacing(10);
        headerLayout->setContentsMargins(0, 0, 0, 0);

        // Avatar (colored circle with initial)
        QString avatarText = post.authorName.isEmpty() ? "?" : QString(post.authorName[0].toUpper());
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

        // Name + Time column
        auto* nameTimeLayout = new QVBoxLayout();
        nameTimeLayout->setSpacing(2);
        nameTimeLayout->setContentsMargins(0, 0, 0, 0);

        auto* nameLabel = new QLabel(post.authorName.toHtmlEscaped());
        nameLabel->setStyleSheet(
            "font-size: 14px;"
            "font-weight: 600;"
            "color: #3D3452;"
            "border: none;"
        );
        nameTimeLayout->addWidget(nameLabel);

        auto* timeLabel = new QLabel(timeStr);
        timeLabel->setStyleSheet(
            "font-size: 11px;"
            "color: #999;"
            "border: none;"
        );
        nameTimeLayout->addWidget(timeLabel);
        
        headerLayout->addLayout(nameTimeLayout, 1);
        mainLayout->addLayout(headerLayout);

        // Title (bold)
        auto* titleLabel = new QLabel(post.title.toHtmlEscaped());
        titleLabel->setStyleSheet(
            "font-size: 15px;"
            "font-weight: 600;"
            "color: #3D3452;"
            "border: none;"
        );
        titleLabel->setWordWrap(true);
        mainLayout->addWidget(titleLabel);

        // Content (limited to 2 lines preview)
        auto* contentLabel = new QLabel(post.content.toHtmlEscaped());
        contentLabel->setStyleSheet(
            "font-size: 13px;"
            "color: #666;"
            "border: none;"
            "line-height: 1.5;"
        );
        contentLabel->setWordWrap(true);
        contentLabel->setMaximumHeight(40); // ~2 lines
        mainLayout->addWidget(contentLabel);

        // Footer: Category + Like/Reply
        auto* footerLayout = new QHBoxLayout();
        footerLayout->setSpacing(8);
        footerLayout->setContentsMargins(0, 0, 0, 0);

        // Category tag
        QString categoryDisplay = categoryToChinese(post.category);
        // Add emoji based on category
        if (post.category == "sharing") categoryDisplay = "💭 " + categoryDisplay;
        else if (post.category == "experience") categoryDisplay = "💡 " + categoryDisplay;
        else if (post.category == "question") categoryDisplay = "❓ " + categoryDisplay;
        else if (post.category == "general") categoryDisplay = "📚 " + categoryDisplay;

        auto* categoryLabel = new QLabel(categoryDisplay);
        categoryLabel->setStyleSheet(
            "font-size: 12px;"
            "color: #7C6B9E;"
            "border: none;"
        );
        footerLayout->addWidget(categoryLabel);
        footerLayout->addStretch();

        // Like button (small)
        auto* likeLabel = new QLabel(QString("👍 %1").arg(post.likeCount));
        likeLabel->setStyleSheet(
            "font-size: 12px;"
            "color: #7C6B9E;"
            "border: none;"
        );
        footerLayout->addWidget(likeLabel);

        // Reply count
        auto* replyLabel = new QLabel(QString("💬 %1").arg(post.replyCount));
        replyLabel->setStyleSheet(
            "font-size: 12px;"
            "color: #7C6B9E;"
            "border: none;"
        );
        footerLayout->addWidget(replyLabel);

        mainLayout->addLayout(footerLayout);

        // Separator line at bottom (only between posts)
        auto* separator = new QFrame();
        separator->setFrameShape(QFrame::HLine);
        separator->setStyleSheet("border-top: 1px solid #F0ECF8;");
        separator->setFixedHeight(1);
        mainLayout->addWidget(separator);

        // Add to list
        auto* item = new QListWidgetItem();
        m_postList->addItem(item);
        m_postList->setItemWidget(item, itemWidget);
        // Force layout calculation before getting size hint
        itemWidget->adjustSize();
        int itemHeight = qMax(itemWidget->sizeHint().height(), itemWidget->minimumSizeHint().height());
        item->setSizeHint(QSize(m_postList->viewport()->width() - 4, itemHeight));
    }
}

int ForumPage::postCount() const {
    return m_filteredPosts.size();
}

ForumPost ForumPage::getPost(int index) const {
    if (index < 0 || index >= m_filteredPosts.size()) return {};
    return m_filteredPosts[index];
}

int ForumPage::replyCount() const {
    if (m_currentPostIndex < 0 || m_currentPostIndex >= m_filteredPosts.size()) return 0;
    int postId = m_filteredPosts[m_currentPostIndex].postId;
    return m_replies.value(postId).size();
}

ForumReply ForumPage::getReply(int index) const {
    if (m_currentPostIndex < 0 || m_currentPostIndex >= m_filteredPosts.size()) return {};
    int postId = m_filteredPosts[m_currentPostIndex].postId;
    const auto& replies = m_replies.value(postId);
    if (index < 0 || index >= replies.size()) return {};
    return replies[index];
}

void ForumPage::onPostSelected(int row) {
    if (row < 0 || row >= m_filteredPosts.size()) return;
    m_currentPostIndex = row;
    displayPostDetail(row);
    m_viewStack->setCurrentIndex(2);

    // Load post detail and replies from server
    loadPostDetail(m_filteredPosts[row].postId);
}

void ForumPage::loadPostDetail(int postId) {
    QJsonObject payload;
    payload["postId"] = postId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::GET_POST_DETAIL_REQUEST, 0, payload),
        [this, postId](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                // 服务端返回的结构: {code, data: {post, replies}}
                QJsonObject dataObj = resp.contains("data") ? resp["data"].toObject() : resp;

                // Update post detail if needed - update title/content/category from server
                if (dataObj.contains("post")) {
                    QJsonObject postObj = dataObj["post"].toObject();
                    for (auto& p : m_allPosts) {
                        if (p.postId == postId) {
                            p.title = postObj["title"].toString();
                            p.content = postObj["content"].toString();
                            p.category = postObj["category"].toString();
                            p.likeCount = postObj["likeCount"].toInt();
                            p.replyCount = postObj["replyCount"].toInt();
                            break;
                        }
                    }
                    for (auto& p : m_filteredPosts) {
                        if (p.postId == postId) {
                            p.likeCount = postObj["likeCount"].toInt();
                            p.replyCount = postObj["replyCount"].toInt();
                            break;
                        }
                    }
                }

                // Load replies
                m_replies[postId].clear();
                QJsonArray replies = dataObj["replies"].toArray();
                for (const auto& r : replies) {
                    QJsonObject rObj = r.toObject();
                    ForumReply reply;
                    reply.replyId = rObj["id"].toInt();
                    reply.postId = postId;
                    reply.authorId = rObj["authorId"].toInt();
                    reply.authorName = rObj["authorName"].toString();
                    reply.content = rObj["content"].toString();
                    reply.timestamp = rObj["createdAt"].toString();
                    reply.likeCount = rObj["likeCount"].toInt();
                    reply.isLiked = rObj["isLiked"].toBool();
                    m_replies[postId].append(reply);
                }

                // Refresh reply list display
                displayPostDetail(m_currentPostIndex);
            }
        }
    );
}

void ForumPage::displayPostDetail(int postIndex) {
    if (postIndex < 0 || postIndex >= m_filteredPosts.size()) return;

    const auto& post = m_filteredPosts[postIndex];

    // 格式化时间戳
    QString postTimeStr = post.timestamp;
    QDateTime postDt = QDateTime::fromString(post.timestamp, Qt::ISODate);
    if (postDt.isValid()) {
        postTimeStr = postDt.toString("yyyy-MM-dd hh:mm");
    }

    QString html = QString(
        "<div style='margin-bottom: 16px;'>"
        "<h2 style='color: #1a237e; margin: 0;'>%1</h2>"
        "<div style='color: #999; font-size: 12px; margin: 8px 0;'>"
        "%2 | %3 | [%4]</div>"
        "<div style='font-size: 14px; line-height: 1.6; margin-top: 12px;'>%5</div>"
        "</div>"
    ).arg(post.title.toHtmlEscaped(),
          post.authorName.toHtmlEscaped(),
          postTimeStr,
          categoryToChinese(post.category).toHtmlEscaped(),
          post.content.toHtmlEscaped().replace("\n", "<br>"));

    m_detailView->setHtml(html);

    // Update like count and button state
    m_likeCountLabel->setText(QString::number(post.likeCount));
    
    // Update like button based on isLiked state
    if (post.isLiked) {
        m_likeButton->setText("已点赞");
        m_likeButton->setStyleSheet(
            "QPushButton { padding: 6px 16px; background-color: #7C6B9E; color: white; "
            "border: 1px solid #7C6B9E; border-radius: 4px; }"
            "QPushButton:hover { background-color: #9B8BBE; }"
        );
    } else {
        m_likeButton->setText("点赞");
        m_likeButton->setStyleSheet(
            "QPushButton { padding: 6px 16px; background-color: #F0ECF8; color: #7C6B9E; "
            "border: 1px solid #7C6B9E; border-radius: 4px; }"
            "QPushButton:hover { background-color: #E8E2F4; }"
        );
    }

    // Populate replies
    m_replyList->clear();
    int postId = post.postId;
    const auto& replies = m_replies.value(postId);
    if (replies.isEmpty()) {
        auto* emptyItem = new QListWidgetItem("暂无回复，来说点什么吧！");
        emptyItem->setFlags(Qt::NoItemFlags);
        m_replyList->addItem(emptyItem);
    } else {
        for (const auto& reply : replies) {
            // 格式化回复时间戳
            QString replyTimeStr = reply.timestamp;
            QDateTime replyDt = QDateTime::fromString(reply.timestamp, Qt::ISODate);
            if (replyDt.isValid()) {
                replyTimeStr = replyDt.toString("MM-dd hh:mm");
            }
            QString display = QString("%1 (%2):\n%3")
                .arg(reply.authorName, replyTimeStr, reply.content);
            auto* item = new QListWidgetItem(display);
            m_replyList->addItem(item);
        }
    }
}

void ForumPage::onNewPostClicked() {
    m_titleEdit->clear();
    m_contentEdit->clear();
    m_viewStack->setCurrentIndex(1);
}

void ForumPage::onSubmitPost() {
    QString title = m_titleEdit->text().trimmed();
    QString content = m_contentEdit->toPlainText().trimmed();
    QString category = m_categoryEdit->currentText();

    if (title.isEmpty() || content.isEmpty()) {
        QMessageBox::warning(this, "警告", "标题和内容不能为空！");
        return;
    }

    createPost(title, content, category);
}

void ForumPage::createPost(const QString& title, const QString& content, const QString& category) {
    QJsonObject payload;
    payload["title"] = title;
    payload["content"] = content;
    payload["category"] = categoryToEnglish(category);

    TcpClient::instance().send(
        Message(Protocol::MessageType::CREATE_POST_REQUEST, 0, payload),
        [this](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                QMessageBox::information(this, "成功", "帖子发布成功！");
                m_titleEdit->clear();
                m_contentEdit->clear();
                // Refresh post list
                loadData();
                m_viewStack->setCurrentIndex(0);
            } else {
                QMessageBox::warning(this, "失败", resp["message"].toString());
            }
        }
    );
}

void ForumPage::onReplyClicked() {
    QString text = m_replyEdit->text().trimmed();
    if (text.isEmpty() || m_currentPostIndex < 0) return;

    addReply(text);
}

void ForumPage::addReply(const QString& content) {
    if (content.trimmed().isEmpty() || m_currentPostIndex < 0) return;

    int postId = m_filteredPosts[m_currentPostIndex].postId;

    QJsonObject payload;
    payload["postId"] = postId;
    payload["content"] = content.trimmed();

    TcpClient::instance().send(
        Message(Protocol::MessageType::CREATE_REPLY_REQUEST, 0, payload),
        [this, postId](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                m_replyEdit->clear();
                // Reload post detail to get updated replies
                loadPostDetail(postId);
            } else {
                QMessageBox::warning(this, "失败", resp["message"].toString());
            }
        }
    );
}

void ForumPage::onLikeClicked() {
    likeCurrentPost();
}

void ForumPage::likeCurrentPost() {
    if (m_currentPostIndex < 0 || m_currentPostIndex >= m_filteredPosts.size()) return;

    int postId = m_filteredPosts[m_currentPostIndex].postId;

    QJsonObject payload;
    payload["postId"] = postId;

    TcpClient::instance().send(
        Message(Protocol::MessageType::LIKE_POST_REQUEST, 0, payload),
        [this, postId](const Message& response) {
            QJsonObject resp = response.payload();
            if (resp["code"].toInt() == 0) {
                // 服务端返回的结构: {code, data: {likeCount, isLiked}}
                QJsonObject dataObj = resp.contains("data") ? resp["data"].toObject() : resp;
                int newLikeCount = dataObj.value("likeCount").toInt(0);
                bool isLiked = dataObj.value("isLiked").toBool(false);

                // Update like count and isLiked status
                for (auto& p : m_allPosts) {
                    if (p.postId == postId) {
                        p.likeCount = newLikeCount;
                        p.isLiked = isLiked;
                        break;
                    }
                }
                for (auto& p : m_filteredPosts) {
                    if (p.postId == postId) {
                        p.likeCount = newLikeCount;
                        p.isLiked = isLiked;
                        // Update UI
                        m_likeCountLabel->setText(QString::number(p.likeCount));
                        
                        // Update like button based on isLiked state
                        if (p.isLiked) {
                            m_likeButton->setText("已点赞");
                            m_likeButton->setStyleSheet(
                                "QPushButton { padding: 6px 16px; background-color: #7C6B9E; color: white; "
                                "border: 1px solid #7C6B9E; border-radius: 4px; }"
                                "QPushButton:hover { background-color: #9B8BBE; }"
                            );
                        } else {
                            m_likeButton->setText("点赞");
                            m_likeButton->setStyleSheet(
                                "QPushButton { padding: 6px 16px; background-color: #F0ECF8; color: #7C6B9E; "
                                "border: 1px solid #7C6B9E; border-radius: 4px; }"
                                "QPushButton:hover { background-color: #E8E2F4; }"
                            );
                        }
                        break;
                    }
                }
            }
        }
    );
}

void ForumPage::onCategoryChanged(int index) {
    if (index == 0) {
        m_filteredPosts = m_allPosts;
    } else {
        QString selectedCat = categoryToEnglish(m_categoryFilter->currentText());
        m_filteredPosts.clear();
        for (const auto& p : m_allPosts) {
            if (p.category == selectedCat) m_filteredPosts.append(p);
        }
    }
    populatePosts();
}

void ForumPage::onBackToList() {
    m_currentPostIndex = -1;
    m_detailView->clear();
    m_replyList->clear();
    m_viewStack->setCurrentIndex(0);
    m_postList->clearSelection();
}
