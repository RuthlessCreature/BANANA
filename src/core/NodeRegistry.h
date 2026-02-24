#pragma once
#include <unordered_map>
#include <vector>
#include <string>
#include "NodeDef.h"

class NodeRegistry {
public:
  static NodeRegistry& Instance();
  void Register(NodeDefinition def);
  const NodeDefinition* Find(const std::string& id) const;
  std::vector<const NodeDefinition*> All() const;

private:
  std::unordered_map<std::string, NodeDefinition> defs_;
};
