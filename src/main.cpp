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
#include <QDialog>
#include <QFormLayout>
#include <QMessageBox>
#include <QFont>
#include <QRegularExpression>
#include <QHeaderView>
#include <QScrollArea>
#include <QStyle>
#include <QIcon>
#include <QAbstractItemView>
#include <QSizePolicy>

struct Package {
    QString name;
    QString summary;
    QString version;
    QString availableVersion;
    QString architecture;
    QString repository;
    QString status;
};

static QString valueOr(const QString &value, const QString &fallback) {
    return value.trimmed().isEmpty() ? fallback : value.trimmed();
}

class PackageRow final : public QFrame {
public:
    explicit PackageRow(const Package &package, int section, QWidget *parent = nullptr)
        : QFrame(parent) {
        setObjectName("packageRow");
        auto *outer = new QHBoxLayout(this);
        outer->setContentsMargins(15, 13, 15, 13);
        outer->setSpacing(15);

        auto *glyph = new QLabel;
        glyph->setObjectName("packageGlyph");
        glyph->setAlignment(Qt::AlignCenter);
        glyph->setFixedSize(38, 38);
        QIcon icon = QIcon::fromTheme("package-x-generic");
        if (icon.isNull())
            icon = QApplication::style()->standardIcon(QStyle::SP_FileIcon);
        glyph->setPixmap(icon.pixmap(21, 21));
        outer->addWidget(glyph, 0, Qt::AlignVCenter);

        auto *details = new QVBoxLayout;
        details->setSpacing(4);
        auto *name = new QLabel(package.name);
        name->setObjectName("packageName");
        auto *summary = new QLabel(valueOr(package.summary, "No repository description available."));
        summary->setObjectName("packageSummary");
        summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
        summary->setWordWrap(false);
        details->addWidget(name);
        details->addWidget(summary);

        QString meta = valueOr(package.version, "version unavailable");
        if (!package.architecture.isEmpty())
            meta += "   /   " + package.architecture;
        if (!package.repository.isEmpty())
            meta += "   /   " + package.repository;
        auto *metadata = new QLabel(meta);
        metadata->setObjectName("packageMeta");
        details->addWidget(metadata);
        outer->addLayout(details, 1);

        auto *trailing = new QVBoxLayout;
        trailing->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (section == 2 && !package.availableVersion.isEmpty()) {
            auto *version = new QLabel("UPDATE TO  " + package.availableVersion);
            version->setObjectName("updateTag");
            trailing->addWidget(version);
        } else {
            auto *tag = new QLabel(section == 1 ? "ON SYSTEM" : valueOr(package.status, "PACKAGE").toUpper());
            tag->setObjectName(section == 1 ? "installedTag" : "packageTag");
            trailing->addWidget(tag);
        }
        auto *inspect = new QLabel("VIEW  ↗");
        inspect->setObjectName("inspectHint");
        trailing->addWidget(inspect, 0, Qt::AlignRight);
        outer->addLayout(trailing);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }
};

class PackageDetails final : public QDialog {
public:
    explicit PackageDetails(const Package &p, QWidget *parent = nullptr) : QDialog(parent) {
        setWindowTitle("Package record — " + p.name);
        setMinimumWidth(510);
        setStyleSheet(R"(
            QDialog { background: #202326; color: #eeeae2; }
            QLabel#detailEyebrow { color: #d8794d; font-size: 9px; font-weight: 900; letter-spacing: 2px; }
            QLabel#detailName { color: #f0ede5; font-size: 27px; font-weight: 800; }
            QLabel#detailSummary { color: #aaa9a2; font-size: 12px; }
            QLabel#fieldName { color: #858984; font-size: 10px; font-weight: 800; letter-spacing: 1px; }
            QLabel#fieldValue { color: #e3e0d8; font-size: 12px; }
            QFrame#rule { background: #414548; max-height: 1px; }
            QPushButton { background: #d8794d; color: #201f1d; border: 0; border-radius: 4px; padding: 10px 17px; font-weight: 800; }
            QPushButton:hover { background: #e58a60; }
        )");
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(28, 27, 28, 24);
        layout->setSpacing(13);
        auto *eyebrow = new QLabel("FYR   /   PACKAGE RECORD");
        eyebrow->setObjectName("detailEyebrow");
        auto *name = new QLabel(p.name);
        name->setObjectName("detailName");
        auto *summary = new QLabel(valueOr(p.summary, "No description was supplied by the repository."));
        summary->setObjectName("detailSummary");
        summary->setWordWrap(true);
        layout->addWidget(eyebrow);
        layout->addWidget(name);
        layout->addWidget(summary);
        auto *rule = new QFrame;
        rule->setObjectName("rule");
        rule->setFrameShape(QFrame::HLine);
        layout->addWidget(rule);

        auto *fields = new QFormLayout;
        fields->setHorizontalSpacing(30);
        fields->setVerticalSpacing(14);
        addField(fields, "VERSION", valueOr(p.version, "Not reported"));
        addField(fields, "AVAILABLE VERSION", valueOr(p.availableVersion, "Not reported"));
        addField(fields, "ARCHITECTURE", valueOr(p.architecture, "Not reported"));
        addField(fields, "REPOSITORY", valueOr(p.repository, "Not reported"));
        addField(fields, "STATUS", valueOr(p.status, "Not reported"));
        layout->addLayout(fields);
        layout->addSpacing(8);
        auto *note = new QLabel("This record is informational. FYR has not changed your system.");
        note->setStyleSheet("color:#858984; font-size:10px;");
        note->setWordWrap(true);
        layout->addWidget(note);
        auto *buttons = new QHBoxLayout;
        buttons->addStretch();
        auto *close = new QPushButton("CLOSE RECORD");
        buttons->addWidget(close);
        layout->addLayout(buttons);
        connect(close, &QPushButton::clicked, this, &QDialog::accept);
    }

private:
    static void addField(QFormLayout *form, const QString &key, const QString &value) {
        auto *label = new QLabel(key);
        label->setObjectName("fieldName");
        auto *content = new QLabel(value);
        content->setObjectName("fieldValue");
        content->setTextInteractionFlags(Qt::TextSelectableByMouse);
        content->setWordWrap(true);
        form->addRow(label, content);
    }
};

class FyrWindow final : public QMainWindow {
public:
    FyrWindow() {
        setWindowTitle("FYR — Package Observatory");
        setMinimumSize(940, 650);
        resize(1160, 780);

        auto *root = new QWidget;
        root->setObjectName("root");
        auto *layout = new QHBoxLayout(root);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        auto *sidebar = new QFrame;
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(205);
        auto *side = new QVBoxLayout(sidebar);
        side->setContentsMargins(20, 24, 17, 20);
        side->setSpacing(8);

        auto *brandRow = new QHBoxLayout;
        auto *mark = new QLabel("F");
        mark->setObjectName("brandMark");
        mark->setFixedSize(29, 29);
        mark->setAlignment(Qt::AlignCenter);
        auto *brand = new QLabel("FYR");
        brand->setObjectName("brand");
        brandRow->addWidget(mark);
        brandRow->addWidget(brand);
        brandRow->addStretch();
        side->addLayout(brandRow);
        auto *brandCaption = new QLabel("PACKAGE OBSERVATORY");
        brandCaption->setObjectName("brandCaption");
        side->addWidget(brandCaption);
        side->addSpacing(38);

        auto *navLabel = new QLabel("WORKSPACE");
        navLabel->setObjectName("eyebrow");
        side->addWidget(navLabel);
        discoverButton_ = makeNavButton("01   Discover", true);
        installedButton_ = makeNavButton("02   Installed");
        updatesButton_ = makeNavButton("03   Updates");
        side->addWidget(discoverButton_);
        side->addWidget(installedButton_);
        side->addWidget(updatesButton_);
        side->addStretch();

        auto *systemRule = new QFrame;
        systemRule->setObjectName("sideRule");
        systemRule->setFrameShape(QFrame::HLine);
        side->addWidget(systemRule);
        auto *systemLabel = new QLabel("HOST");
        systemLabel->setObjectName("eyebrow");
        auto *systemName = new QLabel("openSUSE\nTumbleweed");
        systemName->setObjectName("systemName");
        auto *systemMode = new QLabel("●  READ-ONLY SESSION");
        systemMode->setObjectName("systemMode");
        side->addWidget(systemLabel);
        side->addWidget(systemName);
        side->addSpacing(5);
        side->addWidget(systemMode);

        auto *main = new QWidget;
        main->setObjectName("mainSurface");
        auto *content = new QVBoxLayout(main);
        content->setContentsMargins(37, 27, 37, 22);
        content->setSpacing(17);

        auto *masthead = new QHBoxLayout;
        auto *crumb = new QLabel("SOFTWARE INDEX     /     LOCAL REPOSITORIES");
        crumb->setObjectName("masthead");
        masthead->addWidget(crumb);
        masthead->addStretch();
        status_ = new QLabel("●  STANDING BY");
        status_->setObjectName("status");
        masthead->addWidget(status_);
        content->addLayout(masthead);

        auto *heading = new QHBoxLayout;
        auto *headingStack = new QVBoxLayout;
        pageKicker_ = new QLabel("01  —  CATALOGUE");
        pageKicker_->setObjectName("pageKicker");
        pageTitle_ = new QLabel("Discover");
        pageTitle_->setObjectName("pageTitle");
        pageSubtitle_ = new QLabel("A closer look at the software available to this machine.");
        pageSubtitle_->setObjectName("pageSubtitle");
        headingStack->addWidget(pageKicker_);
        headingStack->addWidget(pageTitle_);
        headingStack->addWidget(pageSubtitle_);
        heading->addLayout(headingStack);
        heading->addStretch();
        content->addLayout(heading);

        auto *searchBar = new QHBoxLayout;
        search_ = new QLineEdit;
        search_->setObjectName("search");
        search_->setPlaceholderText("Search package name or description");
        search_->setClearButtonEnabled(true);
        searchButton_ = new QPushButton("SEARCH  ↗");
        searchButton_->setObjectName("primary");
        searchBar->addWidget(search_, 1);
        searchBar->addWidget(searchButton_);
        content->addLayout(searchBar);

        auto *listHeader = new QHBoxLayout;
        listCaption_ = new QLabel("RESULTS");
        listCaption_->setObjectName("listCaption");
        resultCount_ = new QLabel("AWAITING QUERY");
        resultCount_->setObjectName("resultCount");
        listHeader->addWidget(listCaption_);
        listHeader->addStretch();
        listHeader->addWidget(resultCount_);
        content->addLayout(listHeader);

        stack_ = new QStackedWidget;
        discoverList_ = makePackageList();
        installedList_ = makePackageList();
        updatesList_ = makePackageList();
        stack_->addWidget(makeListPage(discoverList_));
        stack_->addWidget(makeListPage(installedList_));
        stack_->addWidget(makeListPage(updatesList_));
        content->addWidget(stack_, 1);

        auto *footer = new QHBoxLayout;
        auto *footerLabel = new QLabel("NO TRANSACTIONS  /  NO REPOSITORY REFRESH  /  YOUR SYSTEM STAYS YOURS");
        footerLabel->setObjectName("footer");
        footer->addWidget(footerLabel);
        footer->addStretch();
        auto *refresh = new QPushButton("RELOAD  ↻");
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
        connect(discoverList_, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) { showPackage(item); });
        connect(installedList_, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) { showPackage(item); });
        connect(updatesList_, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) { showPackage(item); });
        showSection(0);
    }

private:
    QPushButton *makeNavButton(const QString &text, bool active = false) {
        auto *button = new QPushButton(text);
        button->setObjectName(active ? "navActive" : "navButton");
        button->setCursor(Qt::PointingHandCursor);
        button->setCheckable(true);
        button->setMinimumHeight(39);
        return button;
    }

    QListWidget *makePackageList() {
        auto *list = new QListWidget;
        list->setObjectName("packageList");
        list->setFrameShape(QFrame::NoFrame);
        list->setSpacing(0);
        list->setUniformItemSizes(false);
        list->setSelectionMode(QAbstractItemView::SingleSelection);
        list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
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
        const QStringList titles{"Discover", "Installed", "Updates"};
        const QStringList subtitles{
            "A closer look at the software available to this machine.",
            "The packages currently present on this system.",
            "Updates reported by your configured repositories."
        };
        const QStringList kickers{"01  —  CATALOGUE", "02  —  LOCAL INVENTORY", "03  —  CHANGE REVIEW"};
        const QStringList captions{"AVAILABLE PACKAGES", "INSTALLED PACKAGES", "AVAILABLE UPDATES"};
        pageTitle_->setText(titles.at(index));
        pageSubtitle_->setText(subtitles.at(index));
        pageKicker_->setText(kickers.at(index));
        listCaption_->setText(captions.at(index));
        search_->setVisible(index == 0);
        searchButton_->setVisible(index == 0);
        for (auto *button : {discoverButton_, installedButton_, updatesButton_}) {
            const bool active = (button == discoverButton_ && index == 0) ||
                                (button == installedButton_ && index == 1) ||
                                (button == updatesButton_ && index == 2);
            button->setObjectName(active ? "navActive" : "navButton");
            button->style()->unpolish(button);
            button->style()->polish(button);
        }
        if (index == 0 && discoverList_->count() == 0)
            showEmpty(discoverList_, "Search the catalogue", "Enter a package name above. FYR will query zypper without refreshing repositories.");
        else if (index == 1 && !installedLoaded_)
            loadInstalled();
        else if (index == 2 && !updatesLoaded_)
            loadUpdates();
    }

    void showPackage(QListWidgetItem *item) {
        if (!item || !item->data(Qt::UserRole).canConvert<QStringList>())
            return;
        const QStringList d = item->data(Qt::UserRole).toStringList();
        Package p{d.value(0), d.value(1), d.value(2), d.value(3), d.value(4), d.value(5), d.value(6)};
        PackageDetails dialog(p, this);
        dialog.exec();
    }

    void refreshCurrent() {
        if (currentSection_ == 0) loadDiscover();
        if (currentSection_ == 1) loadInstalled();
        if (currentSection_ == 2) loadUpdates();
    }

    void loadDiscover() {
        const QString term = search_->text().trimmed();
        if (term.isEmpty()) {
            showEmpty(discoverList_, "Search the catalogue", "Enter a package name above. FYR will query zypper without refreshing repositories.");
            resultCount_->setText("AWAITING QUERY");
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

        QListWidget *target = listFor(section);
        target->clear();
        addMessage(target, "Reading package records…", "zypper is running in the background. No system changes are being made.");
        resultCount_->setText("QUERY IN PROGRESS");
        status_->setText("●  QUERYING");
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
            status_->setText("●  STANDING BY");

            if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                showError(listFor(section), friendlyError(stderrText, exitCode));
                return;
            }
            const QList<Package> packages = parsePackages(stdoutText);
            populate(listFor(section), packages, section);
            if (section == 1) installedLoaded_ = true;
            if (section == 2) updatesLoaded_ = true;
            resultCount_->setText(QString("%1 RECORD%2").arg(packages.size()).arg(packages.size() == 1 ? "" : "S"));
        });
        connect(proc, &QProcess::errorOccurred, this, [this, proc, section](QProcess::ProcessError error) {
            if (process_ != proc || error != QProcess::FailedToStart)
                return;
            process_ = nullptr;
            proc->deleteLater();
            searchButton_->setEnabled(true);
            status_->setText("●  ERROR");
            showError(listFor(section), "FYR couldn't start zypper. Check that it is installed and available in PATH.");
        });
        proc->start();
    }

    QListWidget *listFor(int section) const {
        if (section == 1) return installedList_;
        if (section == 2) return updatesList_;
        return discoverList_;
    }

    static QList<Package> parsePackages(const QString &output) {
        QList<Package> result;
        const QStringList lines = output.split('\n');
        QStringList headers;
        int nameCol = -1, summaryCol = -1, versionCol = -1, archCol = -1, repoCol = -1, availableCol = -1, statusCol = 0;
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
                    else if (h == "s" || h == "status") statusCol = i;
                }
                continue;
            }
            if (nameCol < 0 || cells.size() <= nameCol)
                continue;
            Package p;
            p.name = cells.value(nameCol);
            if (p.name.isEmpty() || p.name.startsWith("--"))
                continue;
            p.summary = summaryCol >= 0 ? cells.value(summaryCol) : QString();
            p.version = versionCol >= 0 ? cells.value(versionCol) : QString();
            p.architecture = archCol >= 0 ? cells.value(archCol) : QString();
            p.repository = repoCol >= 0 ? cells.value(repoCol) : QString();
            p.availableVersion = availableCol >= 0 ? cells.value(availableCol) : QString();
            p.status = cells.value(statusCol);
            result.append(p);
        }
        return result;
    }

    void populate(QListWidget *list, const QList<Package> &packages, int section) {
        list->clear();
        if (packages.isEmpty()) {
            showEmpty(list, section == 0 ? "No matching packages" : section == 1 ? "No installed packages found" : "No updates listed",
                      section == 0 ? "Try a different search term." : section == 1 ? "The installed package query returned no records." : "zypper did not report any available updates.");
            return;
        }
        for (const Package &p : packages) {
            auto *item = new QListWidgetItem(list);
            item->setData(Qt::UserRole, QStringList{p.name, p.summary, p.version, p.availableVersion, p.architecture, p.repository, p.status});
            auto *row = new PackageRow(p, section);
            item->setSizeHint(QSize(0, 78));
            list->setItemWidget(item, row);
        }
    }

    void addMessage(QListWidget *list, const QString &title, const QString &detail) {
        list->clear();
        auto *item = new QListWidgetItem(list);
        auto *panel = new QFrame;
        panel->setObjectName("messagePanel");
        auto *layout = new QVBoxLayout(panel);
        layout->setContentsMargins(20, 19, 20, 19);
        layout->setSpacing(7);
        auto *titleLabel = new QLabel(title);
        titleLabel->setObjectName("messageTitle");
        auto *detailLabel = new QLabel(detail);
        detailLabel->setObjectName("messageDetail");
        detailLabel->setWordWrap(true);
        layout->addWidget(titleLabel);
        layout->addWidget(detailLabel);
        item->setFlags(Qt::NoItemFlags);
        item->setSizeHint(QSize(0, 94));
        list->setItemWidget(item, panel);
    }

    void showEmpty(QListWidget *list, const QString &title, const QString &detail) {
        addMessage(list, title, detail);
    }

    void showError(QListWidget *list, const QString &message) {
        addMessage(list, "Couldn't read package records", message);
        status_->setText("●  ERROR");
        resultCount_->setText("QUERY FAILED");
    }

    static QString friendlyError(const QString &stderrText, int exitCode) {
        const QString error = stderrText.trimmed();
        if (error.contains("No repositories defined", Qt::CaseInsensitive))
            return "No software repositories are configured. Add a repository in openSUSE before searching.";
        if (error.contains("Permission denied", Qt::CaseInsensitive))
            return "The package query was denied. FYR made no changes to your system.";
        if (!error.isEmpty())
            return "zypper couldn't complete the query. Check repository configuration and try again.";
        return QString("The package query ended with status %1. No changes were made.").arg(exitCode);
    }

    void applyStyle() {
        setStyleSheet(R"(
            QWidget#root { background:#242729; color:#e9e6de; }
            QFrame#sidebar { background:#1b1e20; border-right:1px solid #383d3f; }
            QLabel#brandMark { background:#d8794d; color:#211f1d; border-radius:5px; font-size:17px; font-weight:950; }
            QLabel#brand { color:#f0ede5; font-size:20px; font-weight:900; letter-spacing:2px; }
            QLabel#brandCaption { color:#777e7b; font-size:8px; font-weight:900; letter-spacing:1.6px; }
            QLabel#eyebrow { color:#737c78; font-size:9px; font-weight:900; letter-spacing:1.7px; }
            QPushButton#navButton, QPushButton#navActive { text-align:left; padding:10px 11px; border:0; border-radius:4px; font-size:11px; font-weight:750; }
            QPushButton#navButton { background:transparent; color:#929995; }
            QPushButton#navButton:hover { background:#292e30; color:#e9e6de; }
            QPushButton#navActive { background:#34302c; color:#e68b63; border-left:2px solid #d8794d; }
            QFrame#sideRule { background:#373c3d; max-height:1px; }
            QLabel#systemName { color:#e5e2da; font-size:13px; font-weight:800; }
            QLabel#systemMode { color:#d8794d; font-size:8px; font-weight:900; letter-spacing:1px; }
            QWidget#mainSurface { background:#242729; }
            QLabel#masthead { color:#7f8883; font-size:9px; font-weight:900; letter-spacing:1.4px; }
            QLabel#status { color:#a2b38d; font-size:9px; font-weight:900; letter-spacing:1px; }
            QLabel#pageKicker { color:#d8794d; font-size:9px; font-weight:900; letter-spacing:1.7px; }
            QLabel#pageTitle { color:#f0ede5; font-size:39px; font-weight:850; }
            QLabel#pageSubtitle { color:#9ba19b; font-size:11px; }
            QLineEdit#search { background:#1c2022; border:1px solid #454b4c; border-radius:4px; padding:12px 14px; color:#eeeae2; font-size:11px; selection-background-color:#a95838; }
            QLineEdit#search:focus { border:1px solid #d8794d; }
            QPushButton#primary { background:#d8794d; color:#211f1d; border:0; border-radius:4px; padding:0 18px; font-size:9px; font-weight:950; letter-spacing:1px; }
            QPushButton#primary:hover { background:#e58a60; }
            QPushButton#primary:disabled { background:#625047; color:#b7a69d; }
            QLabel#listCaption { color:#d6d4cc; font-size:9px; font-weight:900; letter-spacing:1.5px; }
            QLabel#resultCount { color:#7e8782; font-size:8px; font-weight:900; letter-spacing:1px; }
            QListWidget#packageList { background:transparent; border:0; outline:0; }
            QListWidget#packageList::item { border-bottom:1px solid #3b4142; }
            QListWidget#packageList::item:hover { background:#2c3132; }
            QListWidget#packageList::item:selected { background:#34302c; }
            QFrame#packageRow { background:transparent; border:0; }
            QLabel#packageGlyph { background:#303638; border:1px solid #454b4b; border-radius:5px; }
            QLabel#packageName { color:#efede5; font-size:12px; font-weight:850; }
            QLabel#packageSummary { color:#a2a8a2; font-size:10px; }
            QLabel#packageMeta { color:#747e79; font-size:8px; }
            QLabel#packageTag, QLabel#installedTag, QLabel#updateTag { color:#8e9992; font-size:8px; font-weight:900; letter-spacing:1px; }
            QLabel#installedTag { color:#a7bd8c; }
            QLabel#updateTag { color:#e58a60; }
            QLabel#inspectHint { color:#727b76; font-size:8px; font-weight:900; letter-spacing:1px; }
            QFrame#messagePanel { background:#292e30; border:1px solid #414748; border-radius:4px; }
            QLabel#messageTitle { color:#e8e5dc; font-size:13px; font-weight:850; }
            QLabel#messageDetail { color:#969f99; font-size:10px; }
            QLabel#footer { color:#727c77; font-size:8px; font-weight:900; letter-spacing:1px; }
            QPushButton#quietButton { background:transparent; border:1px solid #4a5151; color:#aeb4ad; border-radius:4px; padding:8px 11px; font-size:8px; font-weight:900; letter-spacing:1px; }
            QPushButton#quietButton:hover { border-color:#d8794d; color:#e58a60; }
            QScrollBar:vertical { background:transparent; width:9px; margin:0; }
            QScrollBar::handle:vertical { background:#4b5352; min-height:25px; border-radius:4px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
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
    QLabel *pageKicker_{};
    QLabel *pageTitle_{};
    QLabel *pageSubtitle_{};
    QLabel *status_{};
    QLabel *listCaption_{};
    QLabel *resultCount_{};
    QProcess *process_{};
    int currentSection_ = 0;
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
