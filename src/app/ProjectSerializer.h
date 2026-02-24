#pragma once
#include <QString>
#include <QHash>
#include <QPointF>
#include "core/Graph.h"
#include "core/NodeRegistry.h"

class ProjectSerializer {
public:
  static bool Save(const QString& path, const Graph& graph,
                   const QHash<NodeId, QPointF>& positions,
                   const NodeRegistry& registry);

  static bool Load(const QString& path, Graph* graph,
                   QHash<NodeId, QPointF>* positions,
                   NodeRegistry& registry);
};
