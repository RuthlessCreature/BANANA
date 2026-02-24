#include "NodeRegistry.h"

NodeRegistry& NodeRegistry::Instance() {
  static NodeRegistry inst;
  return inst;
}

void NodeRegistry::Register(NodeDefinition def) {
  def.BuildParamMaps();
  defs_[def.id] = std::move(def);
}

const NodeDefinition* NodeRegistry::Find(const std::string& id) const {
  auto it = defs_.find(id);
  if (it == defs_.end()) return nullptr;
  return &it->second;
}

std::vector<const NodeDefinition*> NodeRegistry::All() const {
  std::vector<const NodeDefinition*> out;
  out.reserve(defs_.size());
  for (const auto& kv : defs_) out.push_back(&kv.second);
  return out;
}
