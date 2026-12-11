#include "myplugin.h"

#include <QAction>
#include <QDateTime>
#include <QDockWidget>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>

MyPlugin::~MyPlugin() = default;

QString MyPlugin::Name() const {
  return QStringLiteral("Example Plugin");
}

QString MyPlugin::Description() const {
  return QStringLiteral("Shows the currently playing track in a dock widget.");
}

QString MyPlugin::Version() const {
  return QStringLiteral("1.0");
}

bool MyPlugin::Initialize(Application *app, StrawberryPluginHost *host) {

  Q_UNUSED(app)

  // Never keep a null host: without it the plugin cannot reach the UI.
  if (!host) {
    return false;
  }
  host_ = host;

  // Require the minimum version this example was written for. Never test for
  // an exact version: the interface is append-only, so a plugin written for
  // version N keeps working on N+1, N+2, ...
  if (host_->api_version() < 1) {
    return false;
  }

  // 1. A menu in the menu bar.
  QMenu *menu = host_->AddMenu(QStringLiteral("Example Plugin"));
  if (menu) {
    action_ = menu->addAction(QStringLiteral("Show current track"));
    connect(action_, &QAction::triggered, this, &MyPlugin::ShowTrackInfo);

    // Feature-gate on the version instead of refusing to load: playback control
    // only exists from interface version 2 on.
    if (host_->api_version() >= 2) {
      action_play_ = menu->addAction(QStringLiteral("Play / pause"));
      connect(action_play_, &QAction::triggered, this, &MyPlugin::TogglePlayback);
    }
  }

  // 2. A dock widget is the usual place for plugin UI.
  label_ = new QLabel(QStringLiteral("Nothing playing."), nullptr);
  label_->setWordWrap(true);
  dock_ = host_->AddDockWidget(QStringLiteral("Example Plugin"), label_, Qt::RightDockWidgetArea);
  if (dock_) {
    dock_->setVisible(false);  // stay out of the way until the user asks for it
  }

  return true;
}

void MyPlugin::Shutdown() {

  if (host_ && dock_) {
    host_->RemoveDockWidget(dock_);
  }
  dock_ = nullptr;
  label_ = nullptr;
  action_ = nullptr;
  action_play_ = nullptr;
  host_ = nullptr;
}

void MyPlugin::TogglePlayback() {

  if (host_ && host_->api_version() >= 2) {
    host_->PlayPause();
  }

}

void MyPlugin::ShowTrackInfo() {

  if (!host_) {
    return;
  }

  const StrawberryTrackInfo track = host_->CurrentTrack();
  QString text;
  if (track.title.isEmpty()) {
    text = QStringLiteral("Nothing playing.");
  }
  else {
    text = QStringLiteral("%1\n%2\n%3").arg(track.title, track.artist, track.album);
    const qint64 pos = host_->PositionMs();
    const qint64 len = track.length_ms;
    if (len > 0) {
      text += QStringLiteral("\n%1 / %2").arg(pos / 1000).arg(len / 1000);
    }
    else {
      text += QStringLiteral("\n%1").arg(pos / 1000);
    }
    text += host_->IsPlaying() ? QStringLiteral("\n(playing)") : QStringLiteral("\n(paused)");
  }

  if (label_) {
    label_->setText(text);
  }
  if (dock_) {
    dock_->setVisible(true);
  }
}
