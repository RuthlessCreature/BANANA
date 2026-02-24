#include "MainWindow.h"
#include "CanvasView.h"
#include "ToolboxWidget.h"
#include "PropertyPanel.h"
#include "LogPanel.h"
#include "ProjectSerializer.h"
#include "core/NodeRegistry.h"
#include "core/Logger.h"
#include "core/PluginAPI.h"
#include "modules/builtin/BuiltinModules.h"

#include <QSplitter>
#include <QFileDialog>
#include <QMessageBox>
#include <QMenuBar>
#include <QStatusBar>
#include <QDir>
#include <QLibrary>
#include <QCoreApplication>

MainWindow::MainWindow() {
  registry_ = &NodeRegistry::Instance();
  RegisterBuiltinModules(*registry_);

  graph_ = std::make_unique<Graph>();
  executor_ = std::make_unique<GraphExecutor>(graph_.get());

  SetupUi();
  SetupActions();

  LoadPlugins();
  toolbox_->SetRegistry(registry_);
  CheckLicense();

  Logger::Instance().SetFile(QCoreApplication::applicationDirPath().toStdString() + "/app.log");
  Logger::Instance().SetSink([this](LogLevel, const std::string& msg) {
    QMetaObject::invokeMethod(log_, [this, msg]() {
      log_->Append(QString::fromStdString(msg));
    }, Qt::QueuedConnection);
  });
}

void MainWindow::SetupUi() {
  toolbox_ = new ToolboxWidget(this);
  canvas_ = new CanvasView(graph_.get(), registry_, this);
  props_ = new PropertyPanel(graph_.get(), this);
  log_ = new LogPanel(this);

  auto* rightSplit = new QSplitter(Qt::Vertical, this);
  rightSplit->addWidget(props_);
  rightSplit->addWidget(log_);
  rightSplit->setStretchFactor(0, 2);
  rightSplit->setStretchFactor(1, 1);

  auto* mainSplit = new QSplitter(Qt::Horizontal, this);
  mainSplit->addWidget(toolbox_);
  mainSplit->addWidget(canvas_);
  mainSplit->addWidget(rightSplit);
  mainSplit->setStretchFactor(0, 1);
  mainSplit->setStretchFactor(1, 4);
  mainSplit->setStretchFactor(2, 2);

  setCentralWidget(mainSplit);

  connect(canvas_, &CanvasView::NodeSelected, props_, &PropertyPanel::SetNode);
  connect(props_, &PropertyPanel::NodeUpdated, canvas_, &CanvasView::RefreshNode);
  connect(props_, &PropertyPanel::LinksRemoved, this, &MainWindow::OnLinksRemoved);
  connect(canvas_, &CanvasView::RequestRunNode, this, &MainWindow::RunNode);
  connect(canvas_, &CanvasView::LogMessage, log_, &LogPanel::Append);
  connect(canvas_, &CanvasView::RegistryChanged, this, [this]() {
    toolbox_->SetRegistry(registry_);
  });
}

void MainWindow::SetupActions() {
  auto* fileMenu = menuBar()->addMenu("File");
  auto* actNew = fileMenu->addAction("New");
  auto* actOpen = fileMenu->addAction("Open");
  auto* actSave = fileMenu->addAction("Save");
  auto* actSaveAs = fileMenu->addAction("Save As");
  fileMenu->addSeparator();
  auto* actExit = fileMenu->addAction("Exit");

  connect(actNew, &QAction::triggered, this, &MainWindow::NewProject);
  connect(actOpen, &QAction::triggered, this, &MainWindow::OpenProject);
  connect(actSave, &QAction::triggered, this, &MainWindow::SaveProject);
  connect(actSaveAs, &QAction::triggered, this, &MainWindow::SaveProjectAs);
  connect(actExit, &QAction::triggered, this, &QMainWindow::close);

  auto* runMenu = menuBar()->addMenu("Run");
  auto* actRun = runMenu->addAction("Run Graph");
  auto* actStop = runMenu->addAction("Stop");
  connect(actRun, &QAction::triggered, this, &MainWindow::RunGraph);
  connect(actStop, &QAction::triggered, this, &MainWindow::StopGraph);

  statusBar()->showMessage("Ready");

  auto* editMenu = menuBar()->addMenu("Edit");
  auto* actGroup = editMenu->addAction("Group as Subgraph");
  connect(actGroup, &QAction::triggered, canvas_, &CanvasView::GroupSelectionAsSubgraph);
}

void MainWindow::LoadPlugins() {
  QString pluginDir = QCoreApplication::applicationDirPath() + "/plugins";
  QDir dir(pluginDir);
  if (!dir.exists()) return;

  QStringList filters;
#if defined(_WIN32)
  filters << "*.dll";
#elif defined(__APPLE__)
  filters << "*.dylib";
#else
  filters << "*.so";
#endif

  for (const QString& file : dir.entryList(filters, QDir::Files)) {
    auto lib = std::make_unique<QLibrary>(dir.absoluteFilePath(file));
    if (!lib->load()) continue;
    auto fn = reinterpret_cast<RegisterModuleFn>(lib->resolve("RegisterModule"));
    if (fn) fn(*registry_);
    pluginLibs_.push_back(std::move(lib));
  }
}

void MainWindow::CheckLicense() {
  LicenseInfo info;
  QString reason;
  QString path = QCoreApplication::applicationDirPath() + "/license.lic";
  LicenseStatus st = license_.CheckLicense(path, &info, &reason);

  if (st != LicenseStatus::Valid) {
    readOnly_ = true;
    canvas_->SetReadOnly(true);
    log_->Append("License invalid; running in read-only demo mode.");
    log_->Append("Reason: " + reason);
  } else {
    log_->Append("License OK. Expires: " + info.expires.toString("yyyy-MM-dd"));
  }
}

void MainWindow::NewProject() {
  if (readOnly_) return;
  graph_->Clear();
  canvas_->ClearScene();
  currentFile_.clear();
}

void MainWindow::OpenProject() {
  QString file = QFileDialog::getOpenFileName(this, "Open", QString(), "BananaFlow (*.json)");
  if (file.isEmpty()) return;

  QHash<NodeId, QPointF> pos;
  if (!ProjectSerializer::Load(file, graph_.get(), &pos, *registry_)) {
    QMessageBox::warning(this, "Open", "Failed to load file.");
    return;
  }

  canvas_->BuildFromGraph(pos);
  currentFile_ = file;
}

void MainWindow::SaveProject() {
  if (readOnly_) return;
  if (currentFile_.isEmpty()) {
    SaveProjectAs();
    return;
  }
  ProjectSerializer::Save(currentFile_, *graph_, canvas_->NodePositions(), *registry_);
}

void MainWindow::SaveProjectAs() {
  if (readOnly_) return;
  QString file = QFileDialog::getSaveFileName(this, "Save", QString(), "BananaFlow (*.json)");
  if (file.isEmpty()) return;
  currentFile_ = file;
  ProjectSerializer::Save(currentFile_, *graph_, canvas_->NodePositions(), *registry_);
}

void MainWindow::RunGraph() {
  if (readOnly_) return;
  int rc = executor_->RunOnce();
  if (rc != 0) statusBar()->showMessage("Run failed");
  else statusBar()->showMessage("Run completed");
}

void MainWindow::StopGraph() {
  executor_->Stop();
}

void MainWindow::RunNode(NodeId id, int times) {
  if (readOnly_) return;
  executor_->RunNode(id, times);
}

void MainWindow::OnLinksRemoved(const std::vector<LinkId>& ids) {
  canvas_->RemoveLinks(ids);
}
