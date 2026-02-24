#pragma once
#include <string>
#include <vector>
#include <functional>
#include <memory>
#include "Params.h"
#include "Value.h"

using ExecFn = std::function<int(const std::vector<Value>& in,
                                 std::vector<Value>& out)>;

struct Subgraph;

struct NodeDefinition {
  std::string id;
  std::string label;
  std::string category;
  std::vector<ParamSpec> params;
  std::vector<int> inParams;
  std::vector<int> outParams;
  ExecFn exec;
  std::shared_ptr<Subgraph> subgraph;

  void BuildParamMaps() {
    inParams.clear();
    outParams.clear();
    for (int i = 0; i < static_cast<int>(params.size()); ++i) {
      if (params[i].dir != ParamDir::Out) inParams.push_back(i);
      if (params[i].dir != ParamDir::In) outParams.push_back(i);
    }
  }
};
