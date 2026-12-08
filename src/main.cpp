#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QProcess>
#include <QMessageBox>
#include <QTimer>
#include <QFontDatabase>

class FyrWindow final : public QMainWindow {
    Q_OBJECT
public:
    FyrWindow() {
        setWindowTitle("FYR — Package Manager");
        resize(1040, 700);
        setMinimumSize(760, 520);

        auto *root = new QWidget;
        root->setObjectName("root");
        auto *layout = new QVBoxLayout(root);
        layout->setContentsMargins(28, 24, 28, 24);
        layout->setSpacing(18);

        auto *top = new QHBoxLayout;
        auto *brand = new QVBoxLayout;
        auto *name = new QLabel("FYR");
        name->setObjectName("brand");
        auto *tagline = new QLabel("PACKAGE CONTROL, WITHOUT THE CEREMONY.");
        tagline->setObjectName("muted");
        brand->addWidget(name);
        brand->addWidget(tagline);
        top->addLayout(brand);
        top->addStretch();
        status_ = new QLabel("●  READY");
        status_->setObjectName("status");
        top->addWidget(status_, 0, Qt::AlignVCenter);
        layout->addLayout(top);

        auto *rule = new QFrame;
        rule->setFrameShape(QFrame::HLine);
        rule->setObjectName("rule");
        layout->addWidget(rule);

        tabs_ = new QTabWidget;
        tabs_->addTab(makeSearchPage(), "DISCOVER");
        tabs_->addTab(makeOutputPage(), "INSTALLED");
        tabs_->addTab(makeOutputPage(), "UPDATES");
        layout->addWidget(tabs_, 1);
        setCentralWidget(root);

        connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
            if (index == 1) runReadOnly("zypper", {"--non-interactive", "search", "--installed-only", "--details"}, "Loading installed packages…");
            if (index == 2) runReadOnly("zypper", {"--non-interactive", "list-updates"}, "Checking available updates…");
        });
        applyStyle();
    }

private:
    QWidget *makeSearchPage() {
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(4, 18, 4, 4);
        layout->setSpacing(14);
        auto *heading = new QLabel("Find what you need.");
        heading->setObjectName("heading");
        auto *sub = new QLabel("Search package names and descriptions from your enabled repositories.");
        sub->setObjectName("muted");
        layout->addWidget(heading);
        layout->addWidget(sub);
        auto *bar = new QHBoxLayout;
        search_ = new QLineEdit;
        search_->setPlaceholderText("Search packages…");
        auto *button = new QPushButton("SEARCH");
        button->setObjectName("primary");
        bar->addWidget(search_, 1);
        bar->addWidget(button);
        layout->addLayout(bar);
        output_ = new QPlainTextEdit;
        output_->setReadOnly(true);
        output_->setPlaceholderText("Search results will appear here.");
        layout->addWidget(output_, 1);
        connect(button, &QPushButton::clicked, this, &FyrWindow::searchPackages);
        connect(search_, &QLineEdit::returnPressed, this, &FyrWindow::searchPackages);
        return page;
    }

    QWidget *makeOutputPage() {
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(4, 18, 4, 4);
        auto *placeholder = new QLabel("Results load when this tab is opened.");
        placeholder->setObjectName("muted");
        auto *view = new QPlainTextEdit;
        view->setReadOnly(true);
        view->setPlaceholderText("Waiting for query…");
        layout->addWidget(placeholder);
        layout->addWidget(view, 1);
        outputs_.append(view);
        return page;
    }

    void searchPackages() {
        const QString term = search_->text().trimmed();
        if (term.isEmpty()) {
            output_->setPlainText("Enter a package name or search term.");
            return;
        }
        runReadOnly("zypper", {"--non-interactive", "search", "--details", term}, "Searching repositories…", output_);
    }

    void runReadOnly(const QString &program, const QStringList &args, const QString &message, QPlainTextEdit *target = nullptr) {
        if (process_ && process_->state() != QProcess::NotRunning) {
            process_->kill();
            process_->waitForFinished(1000);
        }
        activeOutput_ = target ? target : (tabs_->currentIndex() == 1 ? outputs_.value(0) : outputs_.value(1));
        activeOutput_->setPlainText(message);
        status_->setText("●  WORKING");
        auto *proc = new QProcess(this);
        process_ = proc;
        proc->setProgram(program);
        proc->setArguments(args);
        connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc] {
            if (activeOutput_) activeOutput_->setPlainText(QString::fromLocal8Bit(proc->readAllStandardOutput()));
        });
        connect(proc, &QProcess::readyReadStandardError, this, [this, proc] {
            const auto error = QString::fromLocal8Bit(proc->readAllStandardError());
            if (!error.isEmpty() && activeOutput_) activeOutput_->appendPlainText(error);
        });
        connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
                [this, proc](int code, QProcess::ExitStatus) {
            if (activeOutput_ && code != 0) activeOutput_->appendPlainText(QString("\nCommand exited with status %1.").arg(code));
            status_->setText("●  READY");
            proc->deleteLater();
            process_ = nullptr;
        });
        connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                if (activeOutput_) activeOutput_->setPlainText("Could not start zypper. Is it installed and available in PATH?");
                status_->setText("●  ERROR");
                proc->deleteLater();
                process_ = nullptr;
            }
        });
        proc->start();
    }

    void applyStyle() {
        setStyleSheet(R"(
            QWidget#root { background: #101216; color: #e9edf2; }
            QLabel#brand { color: #f5f7fa; font-size: 34px; font-weight: 900; letter-spacing: 3px; }
            QLabel#heading { font-size: 25px; font-weight: 700; }
            QLabel#muted { color: #858d99; font-size: 12px; }
            QLabel#status { color: #a7d68a; font-size: 11px; font-weight: 700; letter-spacing: 1px; }
            QFrame#rule { color: #282d35; }
            QTabWidget::pane { border: 1px solid #292e37; border-radius: 8px; top: -1px; }
            QTabBar::tab { background: transparent; color: #858d99; padding: 13px 20px; font-size: 11px; font-weight: 700; letter-spacing: 1px; }
            QTabBar::tab:selected { color: #f0a34a; border-bottom: 2px solid #f0a34a; }
            QLineEdit, QPlainTextEdit { background: #171b21; border: 1px solid #303641; border-radius: 6px; padding: 12px; color: #e9edf2; selection-background-color: #a45e24; }
            QPlainTextEdit { font-family: monospace; font-size: 12px; }
            QPushButton { background: #282e37; color: #e9edf2; border: 0; border-radius: 6px; padding: 12px 20px; font-weight: 700; }
            QPushButton#primary { background: #e58d37; color: #17130e; }
            QPushButton:hover { background: #3a424e; }
            QPushButton#primary:hover { background: #f2a24e; }
        )");
    }

    QTabWidget *tabs_{};
    QLineEdit *search_{};
    QPlainTextEdit *output_{};
    QPlainTextEdit *activeOutput_{};
    QList<QPlainTextEdit*> outputs_;
    QLabel *status_{};
    QProcess *process_{};
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    FyrWindow window;
    window.show();
    return app.exec();
}

#include "main.moc"
