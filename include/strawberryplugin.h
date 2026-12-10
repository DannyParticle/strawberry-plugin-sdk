/*
 * Strawberry Music Player
 * Copyright 2026, Jonas Kvinge <jonas@jkvinge.net>
 *
 * Strawberry is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Strawberry is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Strawberry.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef STRAWBERRYPLUGIN_H
#define STRAWBERRYPLUGIN_H

#include <QtPlugin>
#include <Qt>
#include <QString>

class Application;
class QWidget;
class QMainWindow;
class QMenu;
class QDockWidget;

/// Snapshot of the track that is currently loaded in the player.
struct StrawberryTrackInfo {
  qint64 id = -1;
  QString title;
  QString artist;
  QString album;
  /// Absolute path of the local media file, empty for streams and remote tracks.
  QString file_path;
  /// Track length in milliseconds, 0 when unknown.
  qint64 length_ms = 0;
  /// True when the song metadata already contains embedded (unsynchronized) lyrics.
  bool has_embedded_lyrics = false;
};

/**
 * Stable, C++-ABI-safe bridge between a plugin DLL and the player.
 *
 * Everything a plugin needs from the application goes through this pure
 * virtual interface, so a plugin never has to link against Strawberry's
 * symbols.  Qt classes (QString/QWidget/QMenu/...) are safe to pass because
 * both sides use the Qt DLLs shipped next to strawberry.exe.
 *
 * All methods must be called from the GUI thread.
 */
class StrawberryPluginHost
{
 public:
  virtual ~StrawberryPluginHost() = default;

  /// Version of this host interface. Plugins can refuse to initialise when it is too old.
  virtual int api_version() const { return 1; }

  /// Main application window, for plugins that need to parent widgets or menus.
  virtual QMainWindow *main_window() = 0;

  /// Metadata and local file path of the track currently loaded in the player.
  virtual StrawberryTrackInfo CurrentTrack() const = 0;

  /// Playback position of the current track in milliseconds.
  virtual qint64 PositionMs() const = 0;

  /// True while audio is actually playing (not paused or stopped).
  virtual bool IsPlaying() const = 0;

  /// Seek the current track to \a position_ms milliseconds.
  virtual void SeekToMs(const qint64 position_ms) = 0;

  /// Add (or return the existing) top-level menu with \a title to the menu bar.
  virtual QMenu *AddMenu(const QString &title) = 0;

  /// Wrap \a content into a dock widget attached to the main window.
  virtual QDockWidget *AddDockWidget(const QString &title, QWidget *content, Qt::DockWidgetArea area) = 0;

  /// Remove and delete a dock widget previously returned by AddDockWidget().
  virtual void RemoveDockWidget(QDockWidget *dock) = 0;

  /// Per-user writable data directory (the same one Strawberry uses for its database).
  virtual QString DataDirectory() const = 0;

  /// Directory containing strawberry.exe.
  virtual QString ApplicationDirectory() const = 0;
};

/**
 * Interface every Strawberry plugin must implement.
 *
 * A plugin is a shared library dropped into the "plugins" directory next to
 * strawberry.exe. Strawberry scans that directory at startup and hands each
 * plugin the Application pointer and a StrawberryPluginHost bridge.
 *
 * A minimal plugin looks like this:
 *
 *   #include "plugins/strawberryplugin.h"
 *
 *   class MyPlugin : public QObject, public StrawberryPlugin {
 *     Q_OBJECT
 *     Q_PLUGIN_METADATA(IID "org.strawberrymusicplayer.StrawberryPlugin/1.0" FILE "myplugin.json")
 *     Q_INTERFACES(StrawberryPlugin)
 *    public:
 *     QString Name() const override        { return QStringLiteral("My plugin"); }
 *     QString Description() const override { return QStringLiteral("What it does."); }
 *     QString Version() const override     { return QStringLiteral("1.0"); }
 *     bool Initialize(Application *app, StrawberryPluginHost *host) override { Q_UNUSED(app); Q_UNUSED(host); return true; }
 *     void Shutdown() override             {}
 *   };
 *
 * The IID must stay exactly as written here so Strawberry can recognise the
 * library as a plugin rather than as an unrelated Qt plugin.
 */
class StrawberryPlugin
{
 public:
  virtual ~StrawberryPlugin() = default;

  /// Human-readable name, shown in the plugin manager.
  virtual QString Name() const = 0;

  /// One-line description, shown in the plugin manager.
  virtual QString Description() const = 0;

  /// Plugin version string.
  virtual QString Version() const = 0;

  /// Called once after the main window has been created.
  /// Return false to make Strawberry unload the plugin again.
  virtual bool Initialize(Application *app, StrawberryPluginHost *host) = 0;

  /// Called before shutdown, after the plugin has been marked inactive.
  virtual void Shutdown() = 0;

  /// Optional: return a widget Strawberry should show for this plugin, or nullptr.
  virtual QWidget *CreateWidget(QWidget *parent) {
    Q_UNUSED(parent)
    return nullptr;
  }
};

Q_DECLARE_INTERFACE(StrawberryPlugin, "org.strawberrymusicplayer.StrawberryPlugin/1.0")

#endif  // STRAWBERRYPLUGIN_H
