#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QListWidgetItem>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QProcess>
#include <QMessageBox>
#include <QProgressBar>
#include <QTimer>
#include <QFont>
#include <QRegularExpression>
#include <QHeaderView>
#include <QScrollArea>
#include <QStyle>

struct Package {
    QString name;
    QString summary;
    QString version;
    QString availableVersion;
    QString architecture;
    QString repository;
    QString status;
};

class PackageRow final : public QFrame {
public:
    explicit PackageRow(const Package &package, const QString &section, QWidget *parent = nullptr)
        : QFrame(parent) {
        setObjectName("packageRow");
        auto *outer = new QHBoxLayout(this);
        outer->setContentsMargins(16, 12, 16, 12);
        outer->setSpacing(14);

        auto *icon = new QLabel(package.name.left(1).toUpper());
        icon->setObjectName("packageIcon");
        icon->setAlignment(Qt::AlignCenter);
        icon->setFixedSize(42, 42);
        outer->addWidget(icon, 0, Qt::AlignVCenter);

        auto *details = new QVBoxLayout;
        details->setSpacing(4);
        auto *name = new QLabel(package.name);
        name->setObjectName("packageName");
        auto *summary = new QLabel(package.summary.isEmpty()
                                       ? QStringLiteral("No description provided by the repository.")
                                       : package.summary);
        summary->setObjectName("packageSummary");
        summary->setWordWrap(false);
        summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
        details->addWidget(name);
        details->addWidget(summary);

        QString metadata = package.version;
        if (!package.architecture.isEmpty())
            metadata += QStringLiteral("  ·  ") + package.architecture;
        if (!package.repository.isEmpty())
            metadata += QStringLiteral("  ·  ") + package.repository;
        auto *meta = new QLabel(metadata);
        meta->setObjectName("packageMeta");
        details->addWidget(meta);
        outer->addLayout(details, 1);

        if (section == "Updates" && !package.availableVersion.isEmpty()) {
            auto *version = new QLabel(QStringLiteral("→  ") + package.availableVersion);
            version->setObjectName("updateVersion");
            outer->addWidget(version, 0, Qt::AlignVCenter);
        } else if (section == "Installed") {
            auto *badge = new QLabel("INSTALLED");
            badge->setObjectName("installedBadge");
            outer->addWidget(badge, 0, Qt::AlignVCenter);
        } else {
            auto *badge = new QLabel(package.status.isEmpty() ? "PACKAGE" : package.status.toUpper());
            badge->setObjectName("packageBadge");
            outer->addWidget(badge, 0, Qt::AlignVCenter);
        }
    }
};

class FyrWindow final : public QMainWindow {
public:
    FyrWindow() {
        setWindowTitle("FYR");
        setMinimumSize(900, 620);
        resize(1180, 760);

        auto *root = new QWidget;
        root->setObjectName("root");
        auto *layout = new QHBoxLayout(root);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        auto *sidebar = new QFrame;
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(224);
        auto *side = new QVBoxLayout(sidebar);
        side->setContentsMargins(20, 26, 20, 22);
        side->setSpacing(10);

        auto *brand = new QLabel("FYR");
        brand->setObjectName("brand");
        auto *tagline = new QLabel("SOFTWARE, UNDER CONTROL.");
        tagline->setObjectName("brandCaption");
        side->addWidget(brand);
        side->addWidget(tagline);
        side->addSpacing(34);

        auto *navLabel = new QLabel("LIBRARY");
        navLabel->setObjectName("eyebrow");
        side->addWidget(navLabel);
        discoverButton_ = makeNavButton("Discover", true);
        installedButton_ = makeNavButton("Installed");
        updatesButton_ = makeNavButton("Updates");
        side->addWidget(discoverButton_);
        side->addWidget(installedButton_);
        side->addWidget(updatesButton_);
        side->addStretch();

        auto *systemCard = new QFrame;
        systemCard->setObjectName("systemCard");
        auto *systemLayout = new QVBoxLayout(systemCard);
        systemLayout->setContentsMargins(13, 13, 13, 13);
        auto *systemTitle = new QLabel("SYSTEM");
        systemTitle->setObjectName("eyebrow");
        auto *systemName = new QLabel("openSUSE Tumbleweed");
        systemName->setObjectName("systemName");
        auto *systemNote = new QLabel("Read-only mode");
        systemNote->setObjectName("systemNote");
        systemLayout->addWidget(systemTitle);
        systemLayout->addWidget(systemName);
        systemLayout->addWidget(systemNote);
        side->addWidget(systemCard);

        auto *main = new QWidget;
        auto *content = new QVBoxLayout(main);
        content->setContentsMargins(34, 28, 34, 26);
        content->setSpacing(18);

        auto *top = new QHBoxLayout;
        auto *headingBox = new QVBoxLayout;
        pageTitle_ = new QLabel("Discover");
        pageTitle_->setObjectName("pageTitle");
        pageSubtitle_ = new QLabel("Explore software available from your repositories.");
        pageSubtitle_->setObjectName("pageSubtitle");
        headingBox->addWidget(pageTitle_);
        headingBox->addWidget(pageSubtitle_);
        top->addLayout(headingBox);
        top->addStretch();
        status_ = new QLabel("●  READY");
        status_->setObjectName("status");
        top->addWidget(status_, 0, Qt::AlignVCenter);
        content->addLayout(top);

        auto *searchBar = new QHBoxLayout;
        search_ = new QLineEdit;
        search_->setObjectName("search");
        search_->setPlaceholderText("Search packages by name or description…");
        searchButton_ = new QPushButton("Search");
        searchButton_->setObjectName("primary");
        searchBar->addWidget(search_, 1);
        searchBar->addWidget(searchButton_);
        content->addLayout(searchBar);

        stack_ = new QStackedWidget;
        discoverList_ = makePackageList();
        installedList_ = makePackageList();
        updatesList_ = makePackageList();
        stack_->addWidget(makeListPage(discoverList_));
        stack_->addWidget(makeListPage(installedList_));
        stack_->addWidget(makeListPage(updatesList_));
        content->addWidget(stack_, 1);

        auto *footer = new QHBoxLayout;
        footerLabel_ = new QLabel("Package information is read from your enabled repositories.");
        footerLabel_->setObjectName("footer");
        footer->addWidget(footerLabel_);
        footer->addStretch();
        auto *refresh = new QPushButton("Refresh view");
        refresh->setObjectName("quietButton");
        footer->addWidget(refresh);
        content->addLayout(footer);

        layout->addWidget(sidebar);
        layout->addWidget(main, 1);
        setCentralWidget(root);
        applyStyle();

        connect(discoverButton_, &QPushButton::clicked, this, [this] { showSection(0); });
        connect(installedButton_, &QPushButton::clicked, this, [this] { showSection(1); });
        connect(updatesButton_, &QPushButton::clicked, this, [this] { showSection(2); });
        connect(searchButton_, &QPushButton::clicked, this, [this] { loadDiscover(); });
        connect(search_, &QLineEdit::returnPressed, this, [this] { loadDiscover(); });
        connect(refresh, &QPushButton::clicked, this, [this] { refreshCurrent(); });
        showSection(0);
    }

private:
    QPushButton *makeNavButton(const QString &text, bool active = false) {
        auto *button = new QPushButton(text);
        button->setObjectName(active ? "navActive" : "navButton");
        button->setCursor(Qt::PointingHandCursor);
        button->setCheckable(true);
        return button;
    }

    QListWidget *makePackageList() {
        auto *list = new QListWidget;
        list->setObjectName("packageList");
        list->setFrameShape(QFrame::NoFrame);
        list->setSpacing(8);
        list->setUniformItemSizes(false);
        list->setSelectionMode(QAbstractItemView::NoSelection);
        return list;
    }

    QWidget *makeListPage(QListWidget *list) {
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(list);
        return page;
    }

    void showSection(int index) {
        currentSection_ = index;
        stack_->setCurrentIndex(index);
        discoverButton_->setObjectName(index == 0 ? "navActive" : "navButton");
        installedButton_->setObjectName(index == 1 ? "navActive" : "navButton");
        updatesButton_->setObjectName(index == 2 ? "navActive" : "navButton");
        for (auto *button : {discoverButton_, installedButton_, updatesButton_}) {
            button->style()->unpolish(button);
            button->style()->polish(button);
        }
        const QStringList titles{"Discover", "Installed", "Updates"};
        const QStringList subtitles{
            "Explore software available from your repositories.",
            "A clear view of the software installed on this system.",
            "Review available package updates."
        };
        pageTitle_->setText(titles.at(index));
        pageSubtitle_->setText(subtitles.at(index));
        search_->setVisible(index == 0);
        searchButton_->setVisible(index == 0);
        if (index == 0 && discoverList_->count() == 0)
            loadDiscover();
        else if (index == 1 && !installedLoaded_)
            loadInstalled();
        else if (index == 2 && !updatesLoaded_)
            loadUpdates();
    }

    void refreshCurrent() {
        if (currentSection_ == 0) loadDiscover();
        if (currentSection_ == 1) loadInstalled();
        if (currentSection_ == 2) loadUpdates();
    }

    void loadDiscover() {
        QString term = search_->text().trimmed();
        if (term.isEmpty()) {
            showEmpty(discoverList_, "Search for a package to get started.",
                      "Try a package name such as firefox, vlc, or kate.");
            return;
        }
        runZypper({"--non-interactive", "--no-refresh", "search", "--details", term}, 0);
    }

    void loadInstalled() {
        runZypper({"--non-interactive", "--no-refresh", "search", "--installed-only", "--details"}, 1);
    }

    void loadUpdates() {
        runZypper({"--non-interactive", "--no-refresh", "list-updates"}, 2);
    }

    void runZypper(const QStringList &arguments, int section) {
        if (process_) {
            disconnect(process_, nullptr, this, nullptr);
            if (process_->state() != QProcess::NotRunning) {
                process_->kill();
                process_->waitForFinished(800);
            }
            process_->deleteLater();
            process_ = nullptr;
        }

        currentRequest_ = section;
        QListWidget *target = listFor(section);
        target->clear();
        addMessage(target, "Loading packages…", "Contacting zypper in the background.");
        status_->setText("●  WORKING");
        searchButton_->setEnabled(false);

        auto *proc = new QProcess(this);
        process_ = proc;
        proc->setProgram("zypper");
        proc->setArguments(arguments);
        proc->setProcessChannelMode(QProcess::SeparateChannels);
        connect(proc, &QProcess::finished, this,
                [this, proc, section](int exitCode, QProcess::ExitStatus exitStatus) {
            if (process_ != proc)
                return;
            const QString stdoutText = QString::fromLocal8Bit(proc->readAllStandardOutput());
            const QString stderrText = QString::fromLocal8Bit(proc->readAllStandardError());
            process_ = nullptr;
            proc->deleteLater();
            searchButton_->setEnabled(true);
            status_->setText("●  READY");

            if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                showError(listFor(section), friendlyError(stderrText, exitCode));
                return;
            }
            const QList<Package> packages = parsePackages(stdoutText, section);
            populate(listFor(section), packages, section);
            if (section == 1) installedLoaded_ = true;
            if (section == 2) updatesLoaded_ = true;
            footerLabel_->setText(QString("%1 package%2 found").arg(packages.size()).arg(packages.size() == 1 ? "" : "s"));
        });
        connect(proc, &QProcess::errorOccurred, this, [this, proc, section](QProcess::ProcessError error) {
            if (process_ != proc || error != QProcess::FailedToStart)
                return;
            process_ = nullptr;
            proc->deleteLater();
            searchButton_->setEnabled(true);
            status_->setText("●  ERROR");
            showError(listFor(section), "FYR couldn't start zypper. Check that zypper is installed and available in PATH.");
        });
        proc->start();
    }

    QListWidget *listFor(int section) const {
        if (section == 1) return installedList_;
        if (section == 2) return updatesList_;
        return discoverList_;
    }

    static QList<Package> parsePackages(const QString &output, int section) {
        QList<Package> result;
        const QStringList lines = output.split('\n');
        QStringList headers;
        int nameCol = -1, summaryCol = -1, versionCol = -1, archCol = -1, repoCol = -1, availableCol = -1;
        for (const QString &line : lines) {
            const QString trimmed = line.trimmed();
            if (!trimmed.contains('|') || trimmed.startsWith("--"))
                continue;
            QStringList cells = trimmed.split('|');
            for (QString &cell : cells) cell = cell.trimmed();
            if (headers.isEmpty()) {
                const QString joined = cells.join(' ').toLower();
                if (!joined.contains("name"))
                    continue;
                headers = cells;
                for (int i = 0; i < headers.size(); ++i) {
                    const QString h = headers.at(i).toLower();
                    if (h == "name") nameCol = i;
                    else if (h.contains("summary")) summaryCol = i;
                    else if (h == "version" || h == "current version") versionCol = i;
                    else if (h == "arch") archCol = i;
                    else if (h == "repository") repoCol = i;
                    else if (h == "available version") availableCol = i;
                }
                continue;
            }
            if (nameCol < 0 || cells.size() <= nameCol)
                continue;
            Package p;
            p.name = cells.value(nameCol);
            if (p.name.isEmpty() || p.name.startsWith("--")) continue;
            p.summary = summaryCol >= 0 ? cells.value(summaryCol) : QString();
            p.version = versionCol >= 0 ? cells.value(versionCol) : QString();
            p.architecture = archCol >= 0 ? cells.value(archCol) : QString();
            p.repository = repoCol >= 0 ? cells.value(repoCol) : QString();
            p.availableVersion = availableCol >= 0 ? cells.value(availableCol) : QString();
            p.status = cells.value(0);
            result.append(p);
        }
        Q_UNUSED(section);
        return result;
    }

    void populate(QListWidget *list, const QList<Package> &packages, int section) {
        list->clear();
        if (packages.isEmpty()) {
            const QString title = section == 0 ? "No matching packages" :
                                  section == 1 ? "No installed packages found" : "You're up to date";
            const QString detail = section == 0 ? "Try another search term." :
                                   section == 1 ? "Installed package results will appear here." :
                                                  "There are no updates listed by zypper.";
            showEmpty(list, title, detail);
            return;
        }
        for (const Package &package : packages) {
            auto *item = new QListWidgetItem(list);
            auto *row = new PackageRow(package, section == 1 ? "Installed" : section == 2 ? "Updates" : "Discover");
            item->setSizeHint(QSize(0, 82));
            list->setItemWidget(item, row);
        }
    }

    void addMessage(QListWidget *list, const QString &title, const QString &detail) {
        list->clear();
        auto *item = new QListWidgetItem(list);
        auto *card = new QFrame;
        card->setObjectName("messageCard");
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(20, 18, 20, 18);
        auto *titleLabel = new QLabel(title);
        titleLabel->setObjectName("messageTitle");
        auto *detailLabel = new QLabel(detail);
        detailLabel->setObjectName("messageDetail");
        layout->addWidget(titleLabel);
        layout->addWidget(detailLabel);
        item->setSizeHint(QSize(0, 90));
        list->setItemWidget(item, card);
    }

    void showEmpty(QListWidget *list, const QString &title, const QString &detail) {
        addMessage(list, title, detail);
    }

    void showError(QListWidget *list, const QString &message) {
        addMessage(list, "Couldn't load packages", message);
        status_->setText("●  ERROR");
    }

    static QString friendlyError(const QString &stderrText, int exitCode) {
        const QString error = stderrText.trimmed();
        if (error.contains("No repositories defined", Qt::CaseInsensitive))
            return "No software repositories are configured. Add a repository in openSUSE before searching.";
        if (error.contains("Permission denied", Qt::CaseInsensitive))
            return "The package query was denied by the system. No changes were made.";
        if (!error.isEmpty())
            return "zypper couldn't complete the query. Check your network and repository configuration, then try again.";
        return QString("The package query ended with status %1. No changes were made.").arg(exitCode);
    }

    void applyStyle() {
        setStyleSheet(R"(
            QWidget#root { background: #f5f6f8; color: #20242b; }
            QFrame#sidebar { background: #ffffff; border-right: 1px solid #e7e9ed; }
            QLabel#brand { color: #20242b; font-size: 31px; font-weight: 900; letter-spacing: 2px; }
            QLabel#brandCaption { color: #969da8; font-size: 9px; font-weight: 700; letter-spacing: 1px; }
            QLabel#eyebrow { color: #a0a6af; font-size: 10px; font-weight: 800; letter-spacing: 1.2px; }
            QPushButton#navButton, QPushButton#navActive { text-align: left; padding: 12px 13px; border: 0; border-radius: 8px; font-size: 13px; font-weight: 600; }
            QPushButton#navButton { background: transparent; color: #727a86; }
            QPushButton#navButton:hover { background: #f4f5f7; color: #272c34; }
            QPushButton#navActive { background: #fff1e5; color: #c76b22; }
            QFrame#systemCard { background: #f7f8fa; border: 1px solid #eceef1; border-radius: 10px; }
            QLabel#systemName { color: #343a43; font-size: 11px; font-weight: 700; }
            QLabel#systemNote { color: #8e96a1; font-size: 10px; }
            QLabel#pageTitle { color: #20242b; font-size: 27px; font-weight: 750; }
            QLabel#pageSubtitle { color: #8b929d; font-size: 12px; }
            QLabel#status { color: #668f66; font-size: 10px; font-weight: 800; letter-spacing: 1px; }
            QLineEdit#search { background: #ffffff; border: 1px solid #e3e6eb; border-radius: 9px; padding: 13px 15px; color: #252a32; font-size: 12px; }
            QLineEdit#search:focus { border: 1px solid #e5a16b; }
            QPushButton#primary { background: #d87932; color: white; border: 0; border-radius: 8px; padding: 0 22px; font-size: 12px; font-weight: 700; }
            QPushButton#primary:hover { background: #c96a26; }
            QPushButton#primary:disabled { background: #d8c3b3; }
            QPushButton#quietButton { background: #ffffff; border: 1px solid #e4e7eb; color: #6d7580; border-radius: 7px; padding: 8px 12px; font-size: 11px; }
            QListWidget#packageList { background: transparent; border: 0; outline: 0; }
            QFrame#packageRow { background: #ffffff; border: 1px solid #eaecf0; border-radius: 10px; }
            QLabel#packageIcon { background: #fff2e7; color: #cb702c; border-radius: 10px; font-size: 18px; font-weight: 800; }
            QLabel#packageName { color: #292e36; font-size: 13px; font-weight: 700; }
            QLabel#packageSummary { color: #7f8792; font-size: 11px; }
            QLabel#packageMeta { color: #a0a6af; font-size: 10px; }
            QLabel#packageBadge, QLabel#installedBadge { background: #f3f5f7; color: #818995; border-radius: 5px; padding: 5px 7px; font-size: 8px; font-weight: 800; }
            QLabel#installedBadge { background: #edf6ee; color: #648b68; }
            QLabel#updateVersion { color: #54865b; font-size: 11px; font-weight: 700; }
            QFrame#messageCard { background: #ffffff; border: 1px solid #eaecf0; border-radius: 10px; }
            QLabel#messageTitle { color: #303640; font-size: 14px; font-weight: 700; }
            QLabel#messageDetail { color: #8a929d; font-size: 11px; }
            QLabel#footer { color: #9aa1ab; font-size: 10px; }
        )");
    }

    QStackedWidget *stack_{};
    QListWidget *discoverList_{};
    QListWidget *installedList_{};
    QListWidget *updatesList_{};
    QLineEdit *search_{};
    QPushButton *searchButton_{};
    QPushButton *discoverButton_{};
    QPushButton *installedButton_{};
    QPushButton *updatesButton_{};
    QLabel *pageTitle_{};
    QLabel *pageSubtitle_{};
    QLabel *status_{};
    QLabel *footerLabel_{};
    QProcess *process_{};
    int currentSection_ = 0;
    int currentRequest_ = 0;
    bool installedLoaded_ = false;
    bool updatesLoaded_ = false;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("FYR");
    app.setOrganizationName("FYR");
    FyrWindow window;
    window.show();
    return app.exec();
}
