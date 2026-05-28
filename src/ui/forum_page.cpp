#include "ui/forum_page.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QFont>
#include <QDateTime>

ForumPage::ForumPage(QWidget* parent) : QWidget(parent) {
    setupUi();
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

void ForumPage::loadMockData() {
    m_allPosts.clear();
    m_replies.clear();
    m_currentPostIndex = -1;

    m_allPosts = {
        {1, 2, "王咨询师", "如何缓解考试焦虑？", "最近很多来访者提到考试焦虑，分享几个实用方法：\n1. 深呼吸放松法\n2. 正念冥想\n3. 合理规划复习时间", "经验交流", "2026-05-25 10:30", 15, 3, false},
        {2, 3, "李明", "推荐一本好书《被讨厌的勇气》", "这本书真的改变了我的思维方式，推荐给所有人。阿德勒心理学的入门读物，讲课题分离非常好。", "心情分享", "2026-05-24 14:20", 8, 2, false},
        {3, 4, "张芳", "失眠的自我调节方法", "长期失眠真的很痛苦，试过很多方法，最近发现睡前冥想和减少屏幕时间确实有效。大家有什么好的方法吗？", "求助提问", "2026-05-23 09:15", 12, 5, true},
        {4, 5, "陈医生", "了解抑郁症的早期信号", "抑郁症的早期信号包括：持续的情绪低落、兴趣丧失、睡眠障碍、食欲变化等。及时识别这些信号很重要。", "科普知识", "2026-05-22 16:45", 25, 8, false},
        {5, 1, "我", "今天心情不错", "天气很好，出去散了步，感觉整个人都轻松了。", "心情分享", "2026-05-21 11:00", 3, 1, false}
    };

    // Mock replies
    m_replies[1] = {
        {1, 1, 3, "李明", "深呼吸确实有用，我之前考试前也用过", "2026-05-25 11:00", 2, false},
        {2, 1, 4, "张芳", "正念冥想APP推荐哪个？", "2026-05-25 12:30", 1, false},
        {3, 1, 1, "我", "谢谢分享，收藏了", "2026-05-25 14:00", 0, false}
    };

    m_replies[2] = {
        {4, 2, 1, "我", "这本书我也看过，确实很好", "2026-05-24 15:00", 3, true},
        {5, 2, 4, "张芳", "加入书单了，谢谢推荐", "2026-05-24 16:30", 1, false}
    };

    m_replies[3] = {
        {6, 3, 2, "王咨询师", "睡前避免蓝光很重要，可以尝试纸质书", "2026-05-23 10:00", 5, false},
        {7, 3, 5, "陈医生", "规律的作息也很关键", "2026-05-23 11:20", 3, false},
        {8, 3, 1, "我", "试试薰衣草精油，对我有帮助", "2026-05-23 13:00", 2, true},
        {9, 3, 3, "赵阳", "运动也是好方法，跑步后睡眠质量明显提升", "2026-05-23 14:30", 1, false},
        {10, 3, 4, "张芳", "谢谢大家的建议，都会试试", "2026-05-23 16:00", 0, false}
    };

    m_replies[5] = {
        {11, 5, 3, "李明", "天气好心情也好", "2026-05-21 12:00", 1, false}
    };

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

QStringList ForumPage::categories() const {
    QStringList cats;
    for (const auto& post : m_allPosts) {
        if (!cats.contains(post.category)) {
            cats.append(post.category);
        }
    }
    return cats;
}

void ForumPage::populatePosts() {
    m_postList->clear();

    for (const auto& post : m_filteredPosts) {
        QString display = QString("[%1] %2\n"
                                  "   %3 | %4 | %5 赞 %6 回复")
            .arg(post.category,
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
}

void ForumPage::displayPostDetail(int postIndex) {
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
          post.category.toHtmlEscaped(),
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

    createPost(title, content, category);
}

void ForumPage::createPost(const QString& title, const QString& content, const QString& category) {
    QString trimmedTitle = title.trimmed();
    QString trimmedCategory = category.trimmed();
    if (trimmedTitle.isEmpty() || content.trimmed().isEmpty() || trimmedCategory.isEmpty()) return;

    static int s_nextPostId = 1000;

    ForumPost newPost;
    newPost.postId = s_nextPostId++;
    newPost.authorId = 1;
    newPost.authorName = "我";
    newPost.title = trimmedTitle;
    newPost.content = content.trimmed();
    newPost.category = trimmedCategory;
    newPost.timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");
    newPost.likeCount = 0;
    newPost.replyCount = 0;
    newPost.isLiked = false;

    m_allPosts.prepend(newPost);

    // Save current filter selection before rebuilding
    QString previousCat = m_categoryFilter->currentText();
    int previousIndex = m_categoryFilter->currentIndex();

    // Update category filter if new category
    QStringList cats = categories();
    m_categoryFilter->blockSignals(true);
    m_categoryFilter->clear();
    m_categoryFilter->addItem("全部");
    m_categoryFilter->addItems(cats);

    // Restore previous filter selection
    if (previousIndex > 0) {
        int restoreIdx = m_categoryFilter->findText(previousCat);
        if (restoreIdx >= 0) {
            m_categoryFilter->setCurrentIndex(restoreIdx);
        }
    }
    m_categoryFilter->blockSignals(false);

    // Re-apply filter
    int catIndex = m_categoryFilter->currentIndex();
    if (catIndex == 0) {
        m_filteredPosts = m_allPosts;
    } else {
        QString selectedCat = m_categoryFilter->currentText();
        m_filteredPosts.clear();
        for (const auto& p : m_allPosts) {
            if (p.category == selectedCat) m_filteredPosts.append(p);
        }
    }

    populatePosts();
    m_viewStack->setCurrentIndex(0);
}

void ForumPage::onReplyClicked() {
    QString text = m_replyEdit->text().trimmed();
    if (text.isEmpty() || m_currentPostIndex < 0) return;

    addReply(text);
}

void ForumPage::addReply(const QString& content) {
    if (content.trimmed().isEmpty() || m_currentPostIndex < 0) return;

    int postId = m_filteredPosts[m_currentPostIndex].postId;

    static int s_nextReplyId = 1000;

    ForumReply newReply;
    newReply.replyId = s_nextReplyId++;
    newReply.postId = postId;
    newReply.authorId = 1;
    newReply.authorName = "我";
    newReply.content = content.trimmed();
    newReply.timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");
    newReply.likeCount = 0;
    newReply.isLiked = false;

    m_replies[postId].append(newReply);

    // Update reply count in post
    for (auto& p : m_allPosts) {
        if (p.postId == postId) {
            p.replyCount = m_replies[postId].size();
            break;
        }
    }
    for (auto& p : m_filteredPosts) {
        if (p.postId == postId) {
            p.replyCount = m_replies[postId].size();
            break;
        }
    }

    // Add to reply list UI
    QString display = QString("%1 (%2):\n%3")
        .arg(newReply.authorName, newReply.timestamp, newReply.content);
    auto* item = new QListWidgetItem(display);
    m_replyList->addItem(item);

    m_replyEdit->clear();
}

void ForumPage::onLikeClicked() {
    likeCurrentPost();
}

void ForumPage::likeCurrentPost() {
    if (m_currentPostIndex < 0 || m_currentPostIndex >= m_filteredPosts.size()) return;

    int postId = m_filteredPosts[m_currentPostIndex].postId;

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
            break;
        }
    }

    m_likeCountLabel->setText(QString::number(m_filteredPosts[m_currentPostIndex].likeCount));

    // Block signals to prevent currentRowChanged(-1) from clearing state
    m_postList->blockSignals(true);
    populatePosts();
    m_postList->setCurrentRow(m_currentPostIndex);
    m_postList->blockSignals(false);
}

void ForumPage::onCategoryChanged(int index) {
    if (index == 0) {
        m_filteredPosts = m_allPosts;
    } else {
        QString selectedCat = m_categoryFilter->currentText();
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
