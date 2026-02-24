#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Graph.h"
#include "GraphExecutor.h"

struct SubgraphPin {
  std::string name;
  TypeId type;
  ParamDir dir;
  NodeId innerNode;
  int innerParamIndex;
};

struct Subgraph {
  Graph graph;
  std::vector<SubgraphPin> inputs;
  std::vector<SubgraphPin> outputs;
};

inline NodeDefinition BuildSubgraphDefinition(const std::string& id,
                                              const std::string& label,
                                              const std::string& category,
                                              const std::shared_ptr<Subgraph>& sg) {
  NodeDefinition def;
  def.id = id;
  def.label = label;
  def.category = category;
  def.subgraph = sg;

  for (const auto& p : sg->inputs) {
    def.params.push_back({p.name, p.type, ParamDir::In, true, Value()});
  }
  for (const auto& p : sg->outputs) {
    def.params.push_back({p.name, p.type, ParamDir::Out, true, Value()});
  }

  def.exec = [sg](const std::vector<Value>& in, std::vector<Value>& out) -> int {
    if (!sg) return -1;

    for (size_t i = 0; i < sg->inputs.size(); ++i) {
      const SubgraphPin& pin = sg->inputs[i];
      NodeInstance* node = sg->graph.GetNodeMutable(pin.innerNode);
      if (!node) continue;
      if (i < in.size()) node->SetParamValue(pin.innerParamIndex, in[i]);
    }

    GraphExecutor exec(&sg->graph);
    int rc = exec.RunOnce();
    if (rc != 0) return rc;

    out.resize(sg->outputs.size());
    for (size_t i = 0; i < sg->outputs.size(); ++i) {
      const SubgraphPin& pin = sg->outputs[i];
      const NodeInstance* node = sg->graph.GetNode(pin.innerNode);
      if (!node) continue;
      out[i] = node->GetParamValue(pin.innerParamIndex);
    }
    return 0;
  };

  def.BuildParamMaps();
  return def;
}
