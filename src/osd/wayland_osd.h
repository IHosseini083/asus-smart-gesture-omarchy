#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

class QQmlApplicationEngine;
class QQuickWindow;

namespace asg {

class OmarchyTheme;

class WaylandOsdController : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.omarchy.AsusSmartGesture.Osd")

    Q_PROPERTY(QString iconGlyph READ iconGlyph NOTIFY updated)
    Q_PROPERTY(QString message READ message NOTIFY updated)
    Q_PROPERTY(int progress READ progress NOTIFY updated)
    Q_PROPERTY(bool hasProgress READ hasProgress NOTIFY updated)
    Q_PROPERTY(double scale READ scale NOTIFY updated)
    Q_PROPERTY(bool showing READ showing NOTIFY updated)

public:
    explicit WaylandOsdController(OmarchyTheme* theme, QObject* parent = nullptr);

    void register_dbus();

    QString iconGlyph() const { return icon_glyph_; }
    QString message() const { return message_; }
    int progress() const { return progress_; }
    bool hasProgress() const { return progress_ >= 0; }
    double scale() const { return scale_; }
    bool showing() const { return showing_; }

public slots:
    Q_SCRIPTABLE void Show(const QString& icon,
                           const QString& message,
                           int progress,
                           const QString& position,
                           double scale,
                           int durationMs);

signals:
    void updated();
    void dismissed();

private:
    void ensure_window();
    void apply_layer_shell_position(const QString& position);
    static QString glyph_for_icon(const QString& icon);

    OmarchyTheme* theme_ = nullptr;
    QQmlApplicationEngine* engine_ = nullptr;
    QQuickWindow* window_ = nullptr;
    QTimer hide_timer_;

    QString icon_glyph_{""};
    QString message_;
    int progress_ = -1;
    double scale_ = 1.0;
    bool showing_ = false;
};

}  // namespace asg
