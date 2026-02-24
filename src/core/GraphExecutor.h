#pragma once
#include <atomic>
#include <unordered_map>
#include "Graph.h"

class GraphExecutor {
public:
  explicit GraphExecutor(Graph* graph);

  int RunOnce();
  int RunNode(NodeId id, int times = 1);
  void Stop();
  void ClearLastValues();

private:
  int ExecuteNode(NodeInstance& node,
                  const std::unordered_map<PinId, PinId>& inputToOutput);

  Graph* graph_ = nullptr;
  std::atomic<bool> stop_{false};
  std::unordered_map<PinId, Value> lastPinValues_;
};
