#include "GraphExecutor.h"
#include <queue>
#include "Logger.h"

GraphExecutor::GraphExecutor(Graph* graph) : graph_(graph) {}

void GraphExecutor::Stop() {
  stop_ = true;
}

void GraphExecutor::ClearLastValues() {
  lastPinValues_.clear();
}

int GraphExecutor::ExecuteNode(NodeInstance& node,
                               const std::unordered_map<PinId, PinId>& inputToOutput) {
  if (!node.Def() || !node.Def()->exec) return -1;

  std::vector<Value> inputs;
  inputs.reserve(node.Def()->inParams.size());

  for (int idx : node.Def()->inParams) {
    Value v = node.GetParamValue(idx);
    if (node.IsInputExposed(idx)) {
      PinId inPin = EncodePinId(node.Id(), idx, ParamDir::In);
      auto it = inputToOutput.find(inPin);
      if (it != inputToOutput.end()) {
        auto itVal = lastPinValues_.find(it->second);
        if (itVal != lastPinValues_.end()) v = itVal->second;
      }
    }
    inputs.push_back(v);
  }

  std::vector<Value> outputs;
  int rc = node.Def()->exec(inputs, outputs);
  if (rc != 0) return rc;

  for (size_t i = 0; i < node.Def()->outParams.size(); ++i) {
    int paramIndex = node.Def()->outParams[i];
    if (i >= outputs.size()) break;
    node.SetParamValue(paramIndex, outputs[i]);
    PinId outPin = EncodePinId(node.Id(), paramIndex, ParamDir::Out);
    lastPinValues_[outPin] = outputs[i];
  }

  return 0;
}

int GraphExecutor::RunOnce() {
  if (!graph_) return -1;
  stop_ = false;
  lastPinValues_.clear();

  std::unordered_map<NodeId, int> indeg;
  std::unordered_map<NodeId, std::vector<NodeId>> adj;

  for (const auto& kv : graph_->NodeMap()) {
    indeg[kv.first] = 0;
  }

  for (const auto& kv : graph_->LinkMap()) {
    PinKey f = DecodePinId(kv.second.from);
    PinKey t = DecodePinId(kv.second.to);
    if (f.nodeId == t.nodeId) continue;
    adj[f.nodeId].push_back(t.nodeId);
    indeg[t.nodeId] += 1;
  }

  std::queue<NodeId> q;
  for (const auto& kv : indeg) {
    if (kv.second == 0) q.push(kv.first);
  }

  std::vector<NodeId> order;
  while (!q.empty()) {
    NodeId n = q.front();
    q.pop();
    order.push_back(n);
    for (NodeId m : adj[n]) {
      indeg[m] -= 1;
      if (indeg[m] == 0) q.push(m);
    }
  }

  if (order.size() != indeg.size()) {
    Logger::Instance().Log(LogLevel::Error, "Graph has cycles; execution aborted.");
    return -1;
  }

  std::unordered_map<PinId, PinId> inputToOutput;
  for (const auto& kv : graph_->LinkMap()) {
    inputToOutput[kv.second.to] = kv.second.from;
  }

  for (NodeId id : order) {
    if (stop_) return -1;
    NodeInstance* node = graph_->GetNodeMutable(id);
    if (!node) continue;
    int rc = ExecuteNode(*node, inputToOutput);
    if (rc != 0) {
      Logger::Instance().Log(LogLevel::Error, "Node execution failed; graph stopped.");
      return rc;
    }
  }

  return 0;
}

int GraphExecutor::RunNode(NodeId id, int times) {
  if (!graph_) return -1;
  NodeInstance* node = graph_->GetNodeMutable(id);
  if (!node) return -1;

  std::unordered_map<PinId, PinId> inputToOutput;
  for (const auto& kv : graph_->LinkMap()) {
    inputToOutput[kv.second.to] = kv.second.from;
  }

  for (int i = 0; i < times; ++i) {
    if (stop_) return -1;
    int rc = ExecuteNode(*node, inputToOutput);
    if (rc != 0) {
      Logger::Instance().Log(LogLevel::Error, "Node execution failed; run stopped.");
      return rc;
    }
  }
  return 0;
}
