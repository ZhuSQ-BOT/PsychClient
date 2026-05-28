#include "ui/resource_page.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>

ResourcePage::ResourcePage(QWidget* parent) : QWidget(parent) {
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
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1a237e;");
    layout->addWidget(titleLabel);

    auto* descLabel = new QLabel("浏览心理健康资源，包括科普文章、放松音频和教学视频");
    descLabel->setStyleSheet("color: #666; font-size: 13px;");
    layout->addWidget(descLabel);

    auto* filterLayout = new QHBoxLayout();
    m_categoryFilter = new QComboBox();
    m_categoryFilter->setStyleSheet(
        "QComboBox { padding: 6px 10px; border: 1px solid #ddd; border-radius: 4px; }"
    );
    filterLayout->addWidget(m_categoryFilter);

    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText("搜索资源...");
    m_searchEdit->setStyleSheet(
        "QLineEdit { padding: 6px 10px; border: 1px solid #ddd; border-radius: 4px; }"
        "QLineEdit:focus { border-color: #1a237e; }"
    );
    filterLayout->addWidget(m_searchEdit);
    layout->addLayout(filterLayout);

    m_resourceList = new QListWidget();
    m_resourceList->setStyleSheet(
        "QListWidget { border: 1px solid #ddd; border-radius: 4px; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #f0f0f0; }"
        "QListWidget::item:selected { background-color: #e3f2fd; }"
        "QListWidget::item:hover { background-color: #f5f5f5; }"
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
        "QPushButton { padding: 6px 12px; border: 1px solid #ddd; border-radius: 4px; color: #1a237e; }"
        "QPushButton:hover { background-color: #e3f2fd; }"
    );
    topBar->addWidget(m_backButton);
    topBar->addStretch();

    m_bookmarkButton = new QPushButton("收藏");
    m_bookmarkButton->setStyleSheet(
        "QPushButton { padding: 6px 12px; border: 1px solid #1a237e; border-radius: 4px; "
        "color: #1a237e; font-weight: bold; }"
        "QPushButton:hover { background-color: #e3f2fd; }"
    );
    topBar->addWidget(m_bookmarkButton);
    layout->addLayout(topBar);

    m_detailTitleLabel = new QLabel();
    m_detailTitleLabel->setStyleSheet(
        "font-size: 16px; font-weight: bold; color: #1a237e; padding: 8px; "
        "background-color: #e3f2fd; border-radius: 4px;"
    );
    m_detailTitleLabel->setWordWrap(true);
    layout->addWidget(m_detailTitleLabel);

    m_viewCountLabel = new QLabel();
    m_viewCountLabel->setStyleSheet("color: #888; font-size: 12px;");
    layout->addWidget(m_viewCountLabel);

    m_detailView = new QTextEdit();
    m_detailView->setReadOnly(true);
    m_detailView->setStyleSheet(
        "QTextEdit { padding: 10px; border: 1px solid #ddd; border-radius: 4px; font-size: 14px; }"
    );
    layout->addWidget(m_detailView, 1);

    connect(m_backButton, &QPushButton::clicked, this, &ResourcePage::onBackToList);
    connect(m_bookmarkButton, &QPushButton::clicked, this, &ResourcePage::onBookmarkClicked);

    m_viewStack->addWidget(detailWidget);
}

void ResourcePage::loadMockData() {
    m_resources.clear();
    m_filteredResources.clear();
    m_currentResourceIndex = -1;

    m_resources = {
        {1, "了解焦虑症：症状与应对", "焦虑症是最常见的心理障碍之一，本文介绍其症状和科学应对方法",
         "科普文章",
         "焦虑症是一种常见的心理健康问题，表现为过度担忧、紧张不安。\n\n常见症状包括：\n- 持续性担忧\n- 睡眠障碍\n- 肌肉紧张\n- 注意力难以集中\n\n应对方法：\n1. 认知行为疗法\n2. 放松训练\n3. 规律运动\n4. 必要时寻求专业帮助",
         "张医生", "2026-05-15", 120, false},
        {2, "抑郁症的自我识别", "如何识别抑郁症的早期信号，及时寻求帮助",
         "科普文章",
         "抑郁症不仅是心情不好，而是一种需要治疗的心理疾病。\n\n早期信号：\n- 持续两周以上的情绪低落\n- 对曾经喜欢的活动失去兴趣\n- 食欲或体重明显变化\n- 疲劳感\n- 自我否定\n\n如果您或身边的人出现这些症状，请及时寻求专业帮助。",
         "王医生", "2026-05-10", 85, false},
        {3, "深呼吸放松训练", "5分钟腹式呼吸引导音频，帮助缓解紧张情绪",
         "放松音频",
         "这是一段5分钟的腹式呼吸引导音频。\n\n练习步骤：\n1. 找一个安静的地方坐下或躺下\n2. 将一只手放在胸部，另一只手放在腹部\n3. 用鼻子慢慢吸气，感受腹部隆起\n4. 用嘴巴慢慢呼气，感受腹部回落\n5. 重复以上步骤，每次练习5-10分钟",
         "李老师", "2026-05-08", 200, false},
        {4, "渐进式肌肉放松法", "系统性的肌肉放松训练，适合睡前练习",
         "放松音频",
         "渐进式肌肉放松法（PMR）是一种有效的减压技术。\n\n练习方法：\n- 从脚部开始，逐步向上\n- 每组肌肉群紧张5秒，然后放松10秒\n- 注意感受紧张和放松的区别\n- 配合深呼吸效果更佳",
         "李老师", "2026-05-05", 156, false},
        {5, "认知行为疗法入门", "CBT的基本原理和自助练习方法",
         "教学视频",
         "认知行为疗法（CBT）是目前最有效的心理治疗方法之一。\n\n核心理念：\n- 我们的想法影响情绪和行为\n- 通过改变负面思维模式，可以改善情绪\n- 识别自动化负面想法\n- 挑战不合理的信念\n- 建立更积极的思维方式",
         "陈教授", "2026-04-28", 340, false},
        {6, "正念冥想基础练习", "10分钟正念冥想引导，培养觉察力",
         "自我调节",
         "正念冥想帮助我们活在当下，减少对过去和未来的焦虑。\n\n基础练习：\n1. 找一个舒适的姿势\n2. 闭上眼睛，关注呼吸\n3. 当注意力游离时，温柔地带回呼吸\n4. 不加评判地观察自己的想法\n5. 每天练习10分钟",
         "赵老师", "2026-04-20", 178, false}
    };

    // Populate category filter
    m_categoryFilter->blockSignals(true);
    m_categoryFilter->clear();
    m_categoryFilter->addItem("全部");
    QStringList cats = categories();
    for (const auto& cat : cats) {
        m_categoryFilter->addItem(cat);
    }
    m_categoryFilter->blockSignals(false);

    populateResources();
}

QStringList ResourcePage::categories() const {
    QStringList cats;
    for (const auto& r : m_resources) {
        if (!cats.contains(r.category)) {
            cats.append(r.category);
        }
    }
    cats.sort();
    return cats;
}

void ResourcePage::populateResources() {
    m_resourceList->blockSignals(true);
    m_resourceList->clear();
    m_filteredResources.clear();

    QString currentCategory = m_categoryFilter->currentText();
    QString keyword = m_searchEdit->text().trimmed();

    for (auto& r : m_resources) {
        bool categoryMatch = (currentCategory == "全部" || r.category == currentCategory);
        bool searchMatch = keyword.isEmpty()
            || r.title.contains(keyword, Qt::CaseInsensitive)
            || r.summary.contains(keyword, Qt::CaseInsensitive);

        if (categoryMatch && searchMatch) {
            m_filteredResources.append(&r);
            QString bookmarkIcon = r.isBookmarked ? "★ " : "";
            QString display = QString("%1[%2] %3\n%4\n作者: %5 | 浏览: %6")
                .arg(bookmarkIcon, r.category, r.title, r.summary, r.author,
                     QString::number(r.viewCount));
            m_resourceList->addItem(display);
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
    m_viewCountLabel->setText(QString("浏览: %1 次 | 发布于: %2").arg(
        QString::number(r->viewCount), r->publishDate));
    m_detailView->setPlainText(r->content);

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

    // Increment view count
    m_filteredResources[index]->viewCount++;

    populateDetail();
    m_viewStack->setCurrentIndex(1);
}

void ResourcePage::toggleBookmark(int index) {
    if (index < 0 || index >= m_resources.size()) return;

    m_resources[index].isBookmarked = !m_resources[index].isBookmarked;

    // If currently viewing detail and this is the viewed resource, update button
    if (m_currentResourceIndex >= 0 && m_currentResourceIndex < m_filteredResources.size()) {
        if (m_filteredResources[m_currentResourceIndex] == &m_resources[index]) {
            m_bookmarkButton->setText(m_resources[index].isBookmarked ? "取消收藏" : "收藏");
        }
    }

    populateResources();
}

void ResourcePage::filterByCategory(const QString& category) {
    int idx = m_categoryFilter->findText(category);
    if (idx >= 0) {
        m_categoryFilter->setCurrentIndex(idx);
    } else if (category.isEmpty()) {
        m_categoryFilter->setCurrentIndex(0);
    }
    populateResources();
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
        // Find the original index in m_resources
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
    populateResources();
}

void ResourcePage::onSearchChanged(const QString& /*keyword*/) {
    populateResources();
}
