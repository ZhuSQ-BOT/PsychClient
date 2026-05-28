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
    int resourceId = 0;
    QString title;
    QString summary;
    QString category;    // 科普文章, 放松音频, 教学视频, 自我调节
    QString content;     // Full content (articles) or URL (videos/audio)
    QString author;
    QString publishDate;
    int viewCount = 0;
    bool isBookmarked = false;
};

class ResourcePage : public QWidget {
    Q_OBJECT

public:
    explicit ResourcePage(QWidget* parent = nullptr);
    ~ResourcePage() override = default;

    void loadMockData();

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

    QVector<Resource> m_resources;
    QVector<Resource*> m_filteredResources;

    int m_currentResourceIndex = -1;

    QStackedWidget* m_viewStack;

    // List view
    QComboBox* m_categoryFilter;
    QLineEdit* m_searchEdit;
    QListWidget* m_resourceList;

    // Detail view
    QLabel* m_detailTitleLabel;
    QLabel* m_viewCountLabel;
    QTextEdit* m_detailView;
    QPushButton* m_bookmarkButton;
    QPushButton* m_backButton;
};

#endif // RESOURCE_PAGE_H
