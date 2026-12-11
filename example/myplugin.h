/**
 * Example Strawberry plugin.
 *
 * Demonstrates the pieces every plugin needs:
 *   - the StrawberryPlugin interface and the Qt plugin metadata
 *   - receiving the StrawberryPluginHost and using it to add a menu
 *   - a dock widget that shows the currently playing track
 *
 * Build it, drop the resulting DLL into Strawberry's "plugins" directory and
 * restart Strawberry. The menu "Example Plugin" then appears in the menu bar.
 */

#ifndef MYPLUGIN_H
#define MYPLUGIN_H

#include <QObject>
#include <QPointer>

#include "strawberryplugin.h"

class QAction;
class QLabel;
class QDockWidget;

class MyPlugin : public QObject, public StrawberryPlugin {
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.strawberrymusicplayer.StrawberryPlugin/1.0" FILE "myplugin.json")
  Q_INTERFACES(StrawberryPlugin)

 public:
  MyPlugin() = default;
  ~MyPlugin() override;

  QString Name() const override;
  QString Description() const override;
  QString Version() const override;

  bool Initialize(Application *app, StrawberryPluginHost *host) override;
  void Shutdown() override;

 private Q_SLOTS:
  void ShowTrackInfo();
  void TogglePlayback();

 private:
  StrawberryPluginHost *host_ = nullptr;
  QPointer<QDockWidget> dock_;
  QPointer<QLabel> label_;
  QPointer<QAction> action_;
  QPointer<QAction> action_play_;
};

#endif  // MYPLUGIN_H
