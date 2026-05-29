#include "ui/forum_page.h"
#include "network/tcp_client.h"
#include "protocol.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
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
                m_allPosts.clear();
                QJsonArray posts = resp["posts"].toArray();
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
    listLayout->setSpacing(8);

    // Header
    auto* headerLayout = new QHBoxLayout();
    auto* titleLabel = new QLabel("社区论坛");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    headerLayout->addWidget(titleLabel);

    headerLayout->addStretch();

    // Category filter
    auto* filterLabel = new QLabel("分类:");
    filterLabel->setStyleSheet("color: #666;");
    headerLayout->addWidget(filterLabel);

    m_categoryFilter = new QComboBox();
    m_categoryFilter->setMinimumWidth(120);
    m_categoryFilter->setStyleSheet(
        "QComboBox { padding: 5px 10px; border: 1px solid #ddd; border-radius: 4px; }"
    );
    headerLayout->addWidget(m_categoryFilter);

    m_newPostButton = new QPushButton("发布帖子");
    m_newPostButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #283593; }"
    );
    headerLayout->addWidget(m_newPostButton);

    listLayout->addLayout(headerLayout);

    // Post list
    m_postList = new QListWidget();
    m_postList->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #f0f0f0; }"
        "QListWidget::item:selected { background-color: #e3f2fd; }"
        "QListWidget::item:hover { background-color: #f5f5f5; }"
    );
    listLayout->addWidget(m_postList);

    connect(m_postList, &QListWidget::currentRowChanged, this, &ForumPage::onPostSelected);
    connect(m_newPostButton, &QPushButton::clicked, this, &ForumPage::onNewPostClicked);
    connect(m_categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ForumPage::onCategoryChanged);

    m_viewStack->addWidget(listWidget);
}

void ForumPage::setupCreatePostView() {
    m_createPostWidget = new QWidget();
    auto* layout = new QVBoxLayout(m_createPostWidget);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(10);

    auto* titleLabel = new QLabel("发布新帖子");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    layout->addWidget(titleLabel);

    m_titleEdit = new QLineEdit();
    m_titleEdit->setPlaceholderText("帖子标题...");
    m_titleEdit->setMaxLength(100);
    m_titleEdit->setStyleSheet(
        "QLineEdit { padding: 8px 12px; border: 1px solid #ddd; border-radius: 4px; font-size: 14px; }"
        "QLineEdit:focus { border-color: #1a237e; }"
    );
    layout->addWidget(m_titleEdit);

    m_contentEdit = new QTextEdit();
    m_contentEdit->setPlaceholderText("帖子内容...");
    m_contentEdit->setStyleSheet(
        "QTextEdit { padding: 8px; border: 1px solid #ddd; border-radius: 4px; font-size: 13px; }"
        "QTextEdit:focus { border-color: #1a237e; }"
    );
    layout->addWidget(m_contentEdit, 1);

    auto* catLayout = new QHBoxLayout();
    catLayout->addWidget(new QLabel("分类:"));
    m_categoryEdit = new QComboBox();
    m_categoryEdit->addItems({"心情分享", "经验交流", "求助提问", "科普知识"});
    m_categoryEdit->setStyleSheet(
        "QComboBox { padding: 5px 10px; border: 1px solid #ddd; border-radius: 4px; }"
    );
    catLayout->addWidget(m_categoryEdit);
    catLayout->addStretch();
    layout->addLayout(catLayout);

    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_cancelPostButton = new QPushButton("取消");
    m_cancelPostButton->setStyleSheet(
        "QPushButton { padding: 8px 16px; border: 1px solid #ddd; border-radius: 4px; }"
        "QPushButton:hover { background-color: #f5f5f5; }"
    );
    btnLayout->addWidget(m_cancelPostButton);

    m_submitPostButton = new QPushButton("发布");
    m_submitPostButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; padding: 8px 16px; "
        "border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #283593; }"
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
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    // Back + like buttons
    auto* topBar = new QHBoxLayout();
    m_backButton = new QPushButton("< 返回列表");
    m_backButton->setStyleSheet(
        "QPushButton { padding: 6px 12px; border: 1px solid #ddd; border-radius: 4px; color: #1a237e; }"
        "QPushButton:hover { background-color: #e3f2fd; }"
    );
    topBar->addWidget(m_backButton);
    topBar->addStretch();

    m_likeButton = new QPushButton("点赞");
    m_likeButton->setStyleSheet(
        "QPushButton { padding: 6px 16px; background-color: #e3f2fd; color: #1a237e; "
        "border: 1px solid #1a237e; border-radius: 4px; }"
        "QPushButton:hover { background-color: #bbdefb; }"
    );
    topBar->addWidget(m_likeButton);

    m_likeCountLabel = new QLabel("0");
    m_likeCountLabel->setStyleSheet("color: #666; font-size: 13px;");
    topBar->addWidget(m_likeCountLabel);

    layout->addLayout(topBar);

    // Post content
    m_detailView = new QTextEdit();
    m_detailView->setReadOnly(true);
    m_detailView->setStyleSheet(
        "QTextEdit { border: 1px solid #ddd; border-radius: 4px; "
        "background-color: #fafafa; padding: 12px; font-size: 14px; }"
    );
    layout->addWidget(m_detailView, 2);

    // Replies section
    auto* replyTitle = new QLabel("回复");
    replyTitle->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    layout->addWidget(replyTitle);

    m_replyList = new QListWidget();
    m_replyList->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QListWidget::item { padding: 8px; border-bottom: 1px solid #f0f0f0; }"
    );
    layout->addWidget(m_replyList, 1);

    // Reply input
    auto* replyInputLayout = new QHBoxLayout();
    m_replyEdit = new QLineEdit();
    m_replyEdit->setPlaceholderText("写回复...");
    m_replyEdit->setMaxLength(500);
    m_replyEdit->setStyleSheet(
        "QLineEdit { padding: 8px 12px; border: 1px solid #ddd; border-radius: 4px; }"
        "QLineEdit:focus { border-color: #1a237e; }"
    );
    replyInputLayout->addWidget(m_replyEdit, 1);

    m_replyButton = new QPushButton("回复");
    m_replyButton->setFixedSize(70, 36);
    m_replyButton->setStyleSheet(
        "QPushButton { background-color: #1a237e; color: white; border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background-color: #283593; }"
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

    for (const auto& post : m_filteredPosts) {
        QString display = QString("[%1] %2\n"
                              "   %3 | %4 | 赞%5 回复%6")
            .arg(categoryToChinese(post.category),
                 post.title,
                 post.authorName,
                 post.timestamp,
                 QString::number(post.likeCount),
                 QString::number(post.replyCount));

        auto* item = new QListWidgetItem(display);
        m_postList->addItem(item);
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
                // Update post detail if needed
                // Load replies
                m_replies[postId].clear();
                QJsonArray replies = resp["replies"].toArray();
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

    QString html = QString(
        "<div style='margin-bottom: 16px;'>"
        "<h2 style='color: #1a237e; margin: 0;'>%1</h2>"
        "<div style='color: #999; font-size: 12px; margin: 8px 0;'>"
        "%2 | %3 | [%4]</div>"
        "<div style='font-size: 14px; line-height: 1.6; margin-top: 12px;'>%5</div>"
        "</div>"
    ).arg(post.title.toHtmlEscaped(),
          post.authorName.toHtmlEscaped(),
          post.timestamp.toHtmlEscaped(),
          categoryToChinese(post.category).toHtmlEscaped(),
          post.content.toHtmlEscaped().replace("\n", "<br>"));

    m_detailView->setHtml(html);

    // Update like count
    m_likeCountLabel->setText(QString::number(post.likeCount));

    // Populate replies
    m_replyList->clear();
    int postId = post.postId;
    const auto& replies = m_replies.value(postId);
    for (const auto& reply : replies) {
        QString display = QString("%1 (%2):\n%3")
            .arg(reply.authorName, reply.timestamp, reply.content);
        auto* item = new QListWidgetItem(display);
        m_replyList->addItem(item);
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
                // Update like count
                for (auto& p : m_allPosts) {
                    if (p.postId == postId) {
                        p.likeCount++;
                        p.isLiked = true;
                        break;
                    }
                }
                for (auto& p : m_filteredPosts) {
                    if (p.postId == postId) {
                        p.likeCount++;
                        p.isLiked = true;
                        m_likeCountLabel->setText(QString::number(p.likeCount));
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
