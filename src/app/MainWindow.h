#pragma once
#include <QMainWindow>
#include <QLibrary>
#include <memory>
#include <vector>
#include "core/Graph.h"
#include "core/GraphExecutor.h"
#include "core/License.h"
#include "core/NodeRegistry.h"

class CanvasView;
class ToolboxWidget;
class PropertyPanel;
class LogPanel;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  MainWindow();

private slots:
  void NewProject();
  void OpenProject();
  void SaveProject();
  void SaveProjectAs();
  void RunGraph();
  void StopGraph();
  void RunNode(NodeId id, int times);
  void OnLinksRemoved(const std::vector<LinkId>& ids);

private:
  void SetupUi();
  void SetupActions();
  void LoadPlugins();
  void CheckLicense();

  NodeRegistry* registry_ = nullptr;
  std::unique_ptr<Graph> graph_;
  std::unique_ptr<GraphExecutor> executor_;

  CanvasView* canvas_ = nullptr;
  ToolboxWidget* toolbox_ = nullptr;
  PropertyPanel* props_ = nullptr;
  LogPanel* log_ = nullptr;

  QString currentFile_;
  bool readOnly_ = false;

  std::vector<std::unique_ptr<QLibrary>> pluginLibs_;
  LicenseManager license_;
};
