#include "test_util.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

#include <filesystem>
#include <iostream>
#include <unistd.h>

namespace {

struct RunResult {
    int exit_code = -1;
    QString stdout_text;
    QString stderr_text;
};

RunResult run_cli(const QStringList& args) {
    QProcess proc;
    proc.start(QStringLiteral(ASG_CLI_BINARY), args);
    ASG_CHECK(proc.waitForFinished(5000));
    return {
        proc.exitCode(),
        QString::fromUtf8(proc.readAllStandardOutput()),
        QString::fromUtf8(proc.readAllStandardError()),
    };
}

}  // namespace

int main() {
    // 1. version
    const auto ver = run_cli({"version"});
    ASG_CHECK(ver.exit_code == 0);
    ASG_CHECK(ver.stdout_text.contains("asus-smart-gesture 0.2.0"));

    // 2. devices --json
    const auto devs = run_cli({"devices", "--json"});
    ASG_CHECK(devs.exit_code == 0);
    const auto devs_doc = QJsonDocument::fromJson(devs.stdout_text.toUtf8());
    ASG_CHECK(devs_doc.isObject());
    ASG_CHECK(devs_doc.object().contains("touchpads"));
    ASG_CHECK(devs_doc.object().contains("backlights"));

    // 3. config init + validate + show in temp path
    const auto tmp_dir = std::filesystem::temp_directory_path() /
                         ("asg-cli-test-" + std::to_string(getpid()));
    const QString cfg_path = QString::fromStdString((tmp_dir / "config.toml").string());

    const auto init = run_cli({"config", "init", "--config", cfg_path});
    ASG_CHECK(init.exit_code == 0);

    const auto val = run_cli({"config", "validate", "--config", cfg_path});
    ASG_CHECK(val.exit_code == 0);
    ASG_CHECK(val.stdout_text.contains("Valid"));

    const auto show = run_cli({"config", "show", "--config", cfg_path});
    ASG_CHECK(show.exit_code == 0);
    ASG_CHECK(show.stdout_text.contains("[edges.left]"));
    ASG_CHECK(show.stdout_text.contains("volume_up"));

    // 4. diagnose --json produces valid JSON report
    const auto diag = run_cli({"diagnose", "--json", "--config", cfg_path});
    const auto diag_doc = QJsonDocument::fromJson(diag.stdout_text.toUtf8());
    ASG_CHECK(diag_doc.isObject());
    ASG_CHECK(diag_doc.object().contains("checks"));

    std::error_code ec;
    std::filesystem::remove_all(tmp_dir, ec);
    std::cout << "All CLI tests passed.\n";
    return 0;
}
