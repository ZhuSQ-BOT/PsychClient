#ifndef FORUM_PAGE_H
#define FORUM_PAGE_H

#include <QWidget>
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QStackedWidget>
#include <QVector>

struct ForumPost {
    int postId = 0;
    int authorId = 0;
    QString authorName;
    QString title;
    QString content;
    QString category;
    QString timestamp;
    int likeCount = 0;
    int replyCount = 0;
    bool isLiked = false;
};

struct ForumReply {
    int replyId = 0;
    int postId = 0;
    int authorId = 0;
    QString authorName;
    QString content;
    QString timestamp;
    int likeCount = 0;
    bool isLiked = false;
};

class ForumPage : public QWidget {
    Q_OBJECT

public:
    explicit ForumPage(QWidget* parent = nullptr);
    ~ForumPage() override = default;

    void loadData();
    void loadStats();

    // Widget accessors for testing
    QListWidget* postList() const { return m_postList; }
    QComboBox* categoryFilter() const { return m_categoryFilter; }
    QPushButton* newPostButton() const { return m_newPostButton; }
    QPushButton* backButton() const { return m_backButton; }
    QPushButton* likeButton() const { return m_likeButton; }
    QPushButton* replyButton() const { return m_replyButton; }
    QLineEdit* titleEdit() const { return m_titleEdit; }
    QTextEdit* contentEdit() const { return m_contentEdit; }
    QLineEdit* replyEdit() const { return m_replyEdit; }
    QTextEdit* detailView() const { return m_detailView; }
    QListWidget* replyList() const { return m_replyList; }
    QStackedWidget* viewStack() const { return m_viewStack; }

    int postCount() const;
    ForumPost getPost(int index) const;
    int replyCount() const;
    ForumReply getReply(int index) const;
    int currentPostIndex() const { return m_currentPostIndex; }

    void createPost(const QString& title, const QString& content, const QString& category);
    void addReply(const QString& content);
    void likeCurrentPost();

    QStringList categories() const;

private slots:
    void onPostSelected(int row);
    void onNewPostClicked();
    void onSubmitPost();
    void onReplyClicked();
    void onLikeClicked();
    void onCategoryChanged(int index);
    void onBackToList();

private:
    void setupUi();
    void setupListView();
    void setupCreatePostView();
    void setupDetailView();
    void populatePosts();
    void displayPostDetail(int postIndex);
    void loadPostDetail(int postId);
    QString categoryToEnglish(const QString& chinese) const;
    QString categoryToChinese(const QString& english) const;

    QVector<ForumPost> m_allPosts;
    QVector<ForumPost> m_filteredPosts;
    QMap<int, QVector<ForumReply>> m_replies;
    int m_currentPostIndex = -1;

    // List view widgets
    QStackedWidget* m_viewStack = nullptr;
    QListWidget* m_postList = nullptr;
    QComboBox* m_categoryFilter = nullptr;
    QPushButton* m_newPostButton = nullptr;

    // Create post widgets
    QLineEdit* m_titleEdit = nullptr;
    QTextEdit* m_contentEdit = nullptr;
    QComboBox* m_categoryEdit = nullptr;
    QPushButton* m_submitPostButton = nullptr;
    QPushButton* m_cancelPostButton = nullptr;
    QWidget* m_createPostWidget = nullptr;

    // Detail view widgets
    QTextEdit* m_detailView = nullptr;
    QListWidget* m_replyList = nullptr;
    QLineEdit* m_replyEdit = nullptr;
    QPushButton* m_replyButton = nullptr;
    QPushButton* m_likeButton = nullptr;
    QPushButton* m_backButton = nullptr;
    QLabel* m_likeCountLabel = nullptr;
};

#endif // FORUM_PAGE_H
