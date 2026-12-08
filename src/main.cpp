#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QListWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QSplitter>
#include <QProcess>
#include <QFormLayout>
#include <QMessageBox>
#include <QRegularExpression>
#include <QShortcut>
#include <QKeySequence>
#include <QScrollBar>
#include <QStyle>
#include <QIcon>
#include <QAbstractItemView>
#include <QStatusBar>

struct Package {
    QString name, summary, version, availableVersion, architecture, repository, status;
};

static QString fallback(const QString &s, const QString &f = "—") {
    return s.trimmed().isEmpty() ? f : s.trimmed();
}

class PackageLine final : public QFrame {
public:
    explicit PackageLine(const Package &p, int number, QWidget *parent = nullptr) : QFrame(parent) {
        setObjectName("packageLine");
        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(12, 10, 12, 10);
        row->setSpacing(14);

        auto *index = new QLabel(QString("%1").arg(number, 2, 10, QChar('0')));
        index->setObjectName("lineIndex");
        index->setFixedWidth(24);
        row->addWidget(index, 0, Qt::AlignTop);

        auto *body = new QVBoxLayout;
        body->setSpacing(3);
        auto *name = new QLabel(p.name);
        name->setObjectName("lineName");
        auto *summary = new QLabel(fallback(p.summary, "No description supplied"));
        summary->setObjectName("lineSummary");
        summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
        summary->setWordWrap(false);
        body->addWidget(name);
        body->addWidget(summary);
        row->addLayout(body, 1);

        auto *version = new QLabel(fallback(p.version));
        version->setObjectName("lineVersion");
        version->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(version, 0, Qt::AlignTop);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }
};

class FyrWindow final : public QMainWindow {
public:
    FyrWindow() {
        setWindowTitle("FYR");
        resize(1120, 760);
        setMinimumSize(820, 560);

        auto *root = new QWidget;
        root->setObjectName("paper");
        auto *outer = new QVBoxLayout(root);
        outer->setContentsMargins(34, 24, 34, 18);
        outer->setSpacing(0);

        // A compact masthead, deliberately unlike a conventional app sidebar.
        auto *mast = new QHBoxLayout;
        auto *wordmark = new QLabel("FYR");
        wordmark->setObjectName("wordmark");
        auto *edition = new QLabel("SOFTWARE INDEX     /     TUMBLEWEED EDITION");
        edition->setObjectName("edition");
        mast->addWidget(wordmark);
        mast->addSpacing(18);
        mast->addWidget(edition);
        mast->addStretch();
        auto *readOnly = new QLabel("READ-ONLY");
        readOnly->setObjectName("readOnly");
        mast->addWidget(readOnly);
        outer->addLayout(mast);

        auto *rule = new QFrame;
        rule->setObjectName("rule");
        rule->setFrameShape(QFrame::HLine);
        outer->addWidget(rule);
        outer->addSpacing(20);

        auto *nav = new QHBoxLayout;
        nav->setSpacing(22);
        catalogue_ = makeMode("CATALOGUE", true);
        installed_ = makeMode("ON THIS MACHINE", false);
        updates_ = makeMode("CHANGES", false);
        nav->addWidget(catalogue_);
        nav->addWidget(installed_);
        nav->addWidget(updates_);
        nav->addStretch();
        auto *hint = new QLabel("CTRL K  /  SEARCH");
        hint->setObjectName("shortcutHint");
        nav->addWidget(hint);
        outer->addLayout(nav);
        outer->addSpacing(22);

        auto *intro = new QHBoxLayout;
        auto *introText = new QVBoxLayout;
        sectionLabel_ = new QLabel("01     /     EXPLORE");
        sectionLabel_->setObjectName("sectionLabel");
        headline_ = new QLabel("Find your next tool.");
        headline_->setObjectName("headline");
        introText->addWidget(sectionLabel_);
        introText->addWidget(headline_);
        intro->addLayout(introText);
        intro->addStretch();
        outer->addLayout(intro);
        outer->addSpacing(16);

        auto *searchRow = new QHBoxLayout;
        search_ = new QLineEdit;
        search_->setObjectName("search");
        search_->setPlaceholderText("Search by name or description  —  press Enter");
        search_->setClearButtonEnabled(true);
        searchButton_ = new QPushButton("GO");
        searchButton_->setObjectName("goButton");
        searchRow->addWidget(search_, 1);
        searchRow->addWidget(searchButton_);
        outer->addLayout(searchRow);
        outer->addSpacing(16);

        auto *split = new QSplitter(Qt::Horizontal);
        split->setObjectName("split");
        split->setChildrenCollapsible(false);

        auto *indexPane = new QWidget;
        indexPane->setObjectName("indexPane");
        auto *indexLayout = new QVBoxLayout(indexPane);
        indexLayout->setContentsMargins(0, 0, 18, 0);
        indexLayout->setSpacing(0);
        auto *indexHead = new QHBoxLayout;
        auto *indexTitle = new QLabel("THE INDEX");
        indexTitle->setObjectName("columnLabel");
        count_ = new QLabel("WAITING");
        count_->setObjectName("count");
        indexHead->addWidget(indexTitle);
        indexHead->addStretch();
        indexHead->addWidget(count_);
        indexLayout->addLayout(indexHead);
        auto *indexRule = new QFrame;
        indexRule->setObjectName("rule");
        indexRule->setFrameShape(QFrame::HLine);
        indexLayout->addWidget(indexRule);
        list_ = new QListWidget;
        list_->setObjectName("indexList");
        list_->setFrameShape(QFrame::NoFrame);
        list_->setSpacing(0);
        list_->setSelectionMode(QAbstractItemView::SingleSelection);
        list_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        indexLayout->addWidget(list_, 1);

        auto *detailPane = new QWidget;
        detailPane->setObjectName("detailPane");
        auto *detail = new QVBoxLayout(detailPane);
        detail->setContentsMargins(22, 0, 0, 0);
        detail->setSpacing(12);
        auto *detailHead = new QLabel("FIELD NOTES");
        detailHead->setObjectName("columnLabel");
        detail->addWidget(detailHead);
        auto *detailRule = new QFrame;
        detailRule->setObjectName("rule");
        detailRule->setFrameShape(QFrame::HLine);
        detail->addWidget(detailRule);
        detailNumber_ = new QLabel("—");
        detailNumber_->setObjectName("detailNumber");
        detail->addWidget(detailNumber_);
        detailName_ = new QLabel("Nothing selected");
        detailName_->setObjectName("detailName");
        detailName_->setWordWrap(true);
        detail->addWidget(detailName_);
        detailSummary_ = new QLabel("Search the index to inspect a package. Its details will appear here.");
        detailSummary_->setObjectName("detailSummary");
        detailSummary_->setWordWrap(true);
        detail->addWidget(detailSummary_);
        auto *detailRule2 = new QFrame;
        detailRule2->setObjectName("rule");
        detailRule2->setFrameShape(QFrame::HLine);
        detail->addWidget(detailRule2);

        addMeta(detail, "INSTALLED / CURRENT", current_);
        addMeta(detail, "AVAILABLE", available_);
        addMeta(detail, "ARCHITECTURE", architecture_);
        addMeta(detail, "SOURCE REPOSITORY", repository_);
        addMeta(detail, "STATE", state_);
        detail->addStretch();
        auto *note = new QLabel("FYR reads repository metadata only. No packages are installed, removed, or updated.");
        note->setObjectName("note");
        note->setWordWrap(true);
        detail->addWidget(note);

        split->addWidget(indexPane);
        split->addWidget(detailPane);
        split->setStretchFactor(0, 3);
        split->setStretchFactor(1, 2);
        split->setSizes({620, 390});
        outer->addWidget(split, 1);

        auto *bottomRule = new QFrame;
        bottomRule->setObjectName("rule");
        bottomRule->setFrameShape(QFrame::HLine);
        outer->addSpacing(12);
        outer->addWidget(bottomRule);
        auto *foot = new QHBoxLayout;
        auto *footLeft = new QLabel("FYR     /     INDEPENDENT SOFTWARE INDEX");
        footLeft->setObjectName("foot");
        footerStatus_ = new QLabel("READY");
        footerStatus_->setObjectName("footStatus");
        foot->addWidget(footLeft);
        foot->addStretch();
        foot->addWidget(footerStatus_);
        outer->addSpacing(9);
        outer->addLayout(foot);

        setCentralWidget(root);
        applyStyle();

        connect(catalogue_, &QPushButton::clicked, this, [this] { setSection(0); });
        connect(installed_, &QPushButton::clicked, this, [this] { setSection(1); });
        connect(updates_, &QPushButton::clicked, this, [this] { setSection(2); });
        connect(searchButton_, &QPushButton::clicked, this, [this] { loadCatalogue(); });
        connect(search_, &QLineEdit::returnPressed, this, [this] { loadCatalogue(); });
        connect(list_, &QListWidget::currentItemChanged, this,
                [this](QListWidgetItem *current, QListWidgetItem *) { showPackage(current); });

        auto *focusSearch = new QShortcut(QKeySequence("Ctrl+K"), this);
        connect(focusSearch, &QShortcut::activated, this, [this] { search_->setFocus(); search_->selectAll(); });
        auto *catalogueKey = new QShortcut(QKeySequence("Ctrl+1"), this);
        connect(catalogueKey, &QShortcut::activated, this, [this] { setSection(0); });
        auto *installedKey = new QShortcut(QKeySequence("Ctrl+2"), this);
        connect(installedKey, &QShortcut::activated, this, [this] { setSection(1); });
        auto *updatesKey = new QShortcut(QKeySequence("Ctrl+3"), this);
        connect(updatesKey, &QShortcut::activated, this, [this] { setSection(2); });

        setSection(0);
    }

private:
    QPushButton *makeMode(const QString &text, bool active) {
        auto *b = new QPushButton(text);
        b->setObjectName(active ? "modeActive" : "mode");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    }

    static void addMeta(QVBoxLayout *layout, const QString &label, QLabel *&value) {
        auto *block = new QVBoxLayout;
        block->setSpacing(3);
        auto *k = new QLabel(label);
        k->setObjectName("metaKey");
        value = new QLabel("—");
        value->setObjectName("metaValue");
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        block->addWidget(k);
        block->addWidget(value);
        layout->addLayout(block);
    }

    void setSection(int section) {
        section_ = section;
        const QStringList labels{"01     /     EXPLORE", "02     /     INSTALLED INVENTORY", "03     /     AVAILABLE CHANGES"};
        const QStringList titles{"Find your next tool.", "What is on this machine.", "What has changed."};
        sectionLabel_->setText(labels.at(section));
        headline_->setText(titles.at(section));
        search_->setVisible(section == 0);
        searchButton_->setVisible(section == 0);
        catalogue_->setObjectName(section == 0 ? "modeActive" : "mode");
        installed_->setObjectName(section == 1 ? "modeActive" : "mode");
        updates_->setObjectName(section == 2 ? "modeActive" : "mode");
        for (auto *b : {catalogue_, installed_, updates_}) {
            b->style()->unpolish(b);
            b->style()->polish(b);
        }
        if (section == 0) {
            if (list_->count() == 0) message("The index is empty.", "Enter a search term to query your configured repositories.");
        } else if (section == 1) {
            runZypper({"--non-interactive", "--no-refresh", "search", "--installed-only", "--details"}, 1);
        } else {
            runZypper({"--non-interactive", "--no-refresh", "list-updates"}, 2);
        }
    }

    void loadCatalogue() {
        const QString term = search_->text().trimmed();
        if (term.isEmpty()) {
            message("The index is empty.", "Enter a search term to query your configured repositories.");
            count_->setText("WAITING");
            return;
        }
        runZypper({"--non-interactive", "--no-refresh", "search", "--details", term}, 0);
    }

    void runZypper(const QStringList &args, int section) {
        if (process_) {
            disconnect(process_, nullptr, this, nullptr);
            if (process_->state() != QProcess::NotRunning) {
                process_->kill();
                process_->waitForFinished(800);
            }
            process_->deleteLater();
            process_ = nullptr;
        }
        list_->clear();
        message("Reading the index…", "zypper is running in the background. No system changes are being made.");
        count_->setText("READING");
        footerStatus_->setText("QUERY IN PROGRESS");

        auto *proc = new QProcess(this);
        process_ = proc;
        proc->setProgram("zypper");
        proc->setArguments(args);
        proc->setProcessChannelMode(QProcess::SeparateChannels);
        connect(proc, &QProcess::finished, this, [this, proc, section](int exitCode, QProcess::ExitStatus exitStatus) {
            if (process_ != proc) return;
            const QString out = QString::fromLocal8Bit(proc->readAllStandardOutput());
            const QString err = QString::fromLocal8Bit(proc->readAllStandardError());
            process_ = nullptr;
            proc->deleteLater();
            if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                message("Could not read package records.", friendlyError(err, exitCode));
                count_->setText("QUERY FAILED");
                footerStatus_->setText("ERROR");
                return;
            }
            const auto packages = parsePackages(out);
            populate(packages, section);
            count_->setText(QString("%1 ENTRIES").arg(packages.size()));
            footerStatus_->setText("INDEX UPDATED");
        });
        connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
            if (process_ != proc || error != QProcess::FailedToStart) return;
            process_ = nullptr;
            proc->deleteLater();
            message("zypper could not be started.", "Check that zypper is installed and available in PATH.");
            count_->setText("QUERY FAILED");
            footerStatus_->setText("ERROR");
        });
        proc->start();
    }

    static QList<Package> parsePackages(const QString &output) {
        QList<Package> result;
        QStringList headers;
        int nameCol = -1, summaryCol = -1, versionCol = -1, archCol = -1, repoCol = -1, availableCol = -1, statusCol = 0;
        const auto lines = output.split('\n');
        for (const QString &line : lines) {
            const QString trimmed = line.trimmed();
            if (!trimmed.contains('|') || trimmed.startsWith("--")) continue;
            QStringList cells = trimmed.split('|');
            for (auto &cell : cells) cell = cell.trimmed();
            if (headers.isEmpty()) {
                if (!cells.join(' ').toLower().contains("name")) continue;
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
            if (nameCol < 0 || cells.size() <= nameCol) continue;
            Package p;
            p.name = cells.value(nameCol);
            if (p.name.isEmpty() || p.name.startsWith("--")) continue;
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

    void populate(const QList<Package> &packages, int section) {
        list_->clear();
        if (packages.isEmpty()) {
            message(section == 0 ? "No matches." : section == 1 ? "No installed packages found." : "No updates reported.",
                    section == 0 ? "Try another search term." : "The query returned no package records.");
            clearDetails();
            return;
        }
        int n = 1;
        for (const auto &p : packages) {
            auto *item = new QListWidgetItem(list_);
            item->setData(Qt::UserRole, QStringList{p.name, p.summary, p.version, p.availableVersion, p.architecture, p.repository, p.status});
            item->setSizeHint(QSize(0, 65));
            list_->setItemWidget(item, new PackageLine(p, n++));
        }
        list_->setCurrentRow(0);
    }

    void showPackage(QListWidgetItem *item) {
        if (!item) return;
        const auto d = item->data(Qt::UserRole).toStringList();
        if (d.size() < 7) return;
        detailNumber_->setText(QString("ENTRY  /  %1").arg(list_->row(item) + 1, 3, 10, QChar('0')));
        detailName_->setText(d[0]);
        detailSummary_->setText(fallback(d[1], "No description was supplied by the repository."));
        current_->setText(fallback(d[2]));
        available_->setText(fallback(d[3]));
        architecture_->setText(fallback(d[4]));
        repository_->setText(fallback(d[5]));
        state_->setText(fallback(d[6]));
    }

    void clearDetails() {
        detailNumber_->setText("—");
        detailName_->setText("Nothing selected");
        detailSummary_->setText("Search the index to inspect a package.");
        for (auto *v : {current_, available_, architecture_, repository_, state_}) v->setText("—");
    }

    void message(const QString &title, const QString &body) {
        list_->clear();
        auto *item = new QListWidgetItem(list_);
        auto *panel = new QWidget;
        auto *layout = new QVBoxLayout(panel);
        layout->setContentsMargins(12, 24, 12, 24);
        layout->setSpacing(6);
        auto *t = new QLabel(title);
        t->setObjectName("messageTitle");
        auto *b = new QLabel(body);
        b->setObjectName("messageBody");
        b->setWordWrap(true);
        layout->addWidget(t);
        layout->addWidget(b);
        item->setFlags(Qt::NoItemFlags);
        item->setSizeHint(QSize(0, 100));
        list_->setItemWidget(item, panel);
        clearDetails();
    }

    static QString friendlyError(const QString &stderrText, int code) {
        const QString e = stderrText.trimmed();
        if (e.contains("No repositories defined", Qt::CaseInsensitive))
            return "No software repositories are configured. Configure a repository in openSUSE, then try again.";
        if (e.contains("Permission denied", Qt::CaseInsensitive))
            return "The package query was denied. FYR made no changes to your system.";
        if (!e.isEmpty())
            return "zypper could not complete the query. Check repository configuration and try again.";
        return QString("The query ended with status %1. No changes were made.").arg(code);
    }

    void applyStyle() {
        setStyleSheet(R"(
            QWidget#paper { background:#e9e6dc; color:#202421; }
            QLabel#wordmark { color:#171c19; font-size:22px; font-weight:950; letter-spacing:-1px; }
            QLabel#edition, QLabel#shortcutHint, QLabel#foot { color:#777c72; font-size:9px; font-weight:800; letter-spacing:1.3px; }
            QLabel#readOnly { color:#315d4a; border:1px solid #9eafa1; padding:5px 8px; font-size:8px; font-weight:900; letter-spacing:1px; }
            QFrame#rule { background:#c9c8bc; max-height:1px; }
            QPushButton#mode, QPushButton#modeActive { border:0; border-bottom:2px solid transparent; border-radius:0; padding:0 0 8px 0; background:transparent; color:#777c72; font-size:9px; font-weight:900; letter-spacing:1.1px; }
            QPushButton#mode:hover { color:#202421; }
            QPushButton#modeActive { color:#202421; border-bottom:2px solid #315d4a; }
            QLabel#sectionLabel { color:#315d4a; font-size:9px; font-weight:900; letter-spacing:1.4px; }
            QLabel#headline { color:#171c19; font-size:29px; font-weight:850; letter-spacing:-1px; }
            QLineEdit#search { background:#f4f1e9; color:#202421; border:1px solid #c7c7bb; border-radius:0; padding:11px 13px; font-size:11px; selection-background-color:#315d4a; }
            QLineEdit#search:focus { border:1px solid #315d4a; }
            QPushButton#goButton { background:#315d4a; color:#f4f1e9; border:0; border-radius:0; padding:0 23px; font-size:9px; font-weight:900; letter-spacing:1.2px; }
            QPushButton#goButton:hover { background:#244a3a; }
            QSplitter::handle { background:#c9c8bc; width:1px; }
            QWidget#indexPane, QWidget#detailPane { background:transparent; }
            QLabel#columnLabel { color:#315d4a; font-size:9px; font-weight:950; letter-spacing:1.5px; }
            QLabel#count { color:#777c72; font-size:8px; font-weight:800; letter-spacing:1px; }
            QListWidget#indexList { background:transparent; border:0; outline:0; }
            QListWidget#indexList::item { border-bottom:1px solid #d0cfc4; }
            QListWidget#indexList::item:hover { background:#e1e1d6; }
            QListWidget#indexList::item:selected { background:#dce3d8; }
            QFrame#packageLine { background:transparent; }
            QLabel#lineIndex { color:#8b9085; font-size:9px; font-weight:800; }
            QLabel#lineName { color:#202421; font-size:12px; font-weight:850; }
            QLabel#lineSummary { color:#73796f; font-size:10px; }
            QLabel#lineVersion { color:#73796f; font-size:9px; }
            QLabel#detailNumber { color:#315d4a; font-size:9px; font-weight:900; letter-spacing:1.4px; }
            QLabel#detailName { color:#171c19; font-size:25px; font-weight:850; }
            QLabel#detailSummary { color:#686f65; font-size:11px; }
            QLabel#metaKey { color:#858a80; font-size:8px; font-weight:900; letter-spacing:1px; }
            QLabel#metaValue { color:#242b26; font-size:11px; font-weight:650; }
            QLabel#note { color:#777c72; font-size:9px; }
            QLabel#messageTitle { color:#202421; font-size:14px; font-weight:850; }
            QLabel#messageBody { color:#73796f; font-size:10px; }
            QLabel#footStatus { color:#315d4a; font-size:8px; font-weight:900; letter-spacing:1px; }
            QScrollBar:vertical { background:transparent; width:8px; }
            QScrollBar::handle:vertical { background:#c1c4b7; min-height:24px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
        )");
    }

    QPushButton *catalogue_{}, *installed_{}, *updates_{};
    QLabel *sectionLabel_{}, *headline_{}, *count_{}, *detailNumber_{}, *detailName_{}, *detailSummary_{};
    QLabel *current_{}, *available_{}, *architecture_{}, *repository_{}, *state_{}, *footerStatus_{};
    QLineEdit *search_{};
    QPushButton *searchButton_{};
    QListWidget *list_{};
    QProcess *process_{};
    int section_ = 0;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("FYR");
    app.setOrganizationName("FYR");
    FyrWindow window;
    window.show();
    return app.exec();
}
