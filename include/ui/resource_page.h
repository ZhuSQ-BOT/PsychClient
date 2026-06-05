#ifndef RESOURCE_PAGE_H
#define RESOURCE_PAGE_H

#include <QWidget>
#include <QListWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QStackedWidget>
#include <QVector>

struct Resource {
    int id = 0;
    QString title;
    QString description;
    QString resourceType;  // "article", "video", "audio", "document"
    QString url;
    QString coverImage;
    QString category;     // "relaxation", "knowledge", "self_help", "story", "general"
    int viewCount = 0;
    int likeCount = 0;
    int durationSeconds = -1;
    QString createdAt;
    bool isBookmarked = false;
};

class ResourcePage : public QWidget {
    Q_OBJECT

public:
    explicit ResourcePage(QWidget* parent = nullptr);
    ~ResourcePage() override = default;

    void loadData();
    void loadResourceDetail(int resourceId);

    QString typeToApi(const QString& uiText) const;
    QString typeToChinese(const QString& type) const;
    QString categoryToChinese(const QString& category) const;

    // Widget accessors for testing
    QListWidget* resourceList() const { return m_resourceList; }
    QComboBox* categoryFilter() const { return m_categoryFilter; }
    QLineEdit* searchEdit() const { return m_searchEdit; }
    QTextEdit* detailView() const { return m_detailView; }
    QPushButton* bookmarkButton() const { return m_bookmarkButton; }
    QPushButton* backButton() const { return m_backButton; }
    QStackedWidget* viewStack() const { return m_viewStack; }
    QLabel* detailTitleLabel() const { return m_detailTitleLabel; }
    QLabel* viewCountLabel() const { return m_viewCountLabel; }

    int resourceCount() const;
    Resource getResource(int index) const;
    int bookmarkedCount() const;
    bool isBookmarked(int index) const;

    void selectResource(int index);
    void toggleBookmark(int index);
    void filterByCategory(const QString& category);
    void searchResources(const QString& keyword);

    QStringList categories() const;

private slots:
    void onResourceSelected(int row);
    void onBookmarkClicked();
    void onBackToList();
    void onCategoryChanged(const QString& category);
    void onSearchChanged(const QString& keyword);

private:
    void setupUi();
    void setupListView();
    void setupDetailView();
    void populateResources();
    void populateDetail();
    void handleResourcesResponse(const QJsonObject& data);
    void handleResourceDetailResponse(const QJsonObject& data);
    void loadFavorites();

    QVector<Resource> m_resources;
    QVector<Resource*> m_filteredResources;

    int m_currentResourceIndex = -1;

    QStackedWidget* m_viewStack = nullptr;

    // List view
    QComboBox* m_categoryFilter = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QListWidget* m_resourceList = nullptr;

    // Detail view
    QLabel* m_detailTitleLabel = nullptr;
    QLabel* m_viewCountLabel = nullptr;
    QTextEdit* m_detailView = nullptr;
    QPushButton* m_bookmarkButton = nullptr;
    QPushButton* m_backButton = nullptr;
};

#endif // RESOURCE_PAGE_H
