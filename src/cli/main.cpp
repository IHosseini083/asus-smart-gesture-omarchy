#include "cli/cli.h"

#include <QCoreApplication>

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("asus-smart-gesture"));
    return asg::run_cli(argc, argv);
}
