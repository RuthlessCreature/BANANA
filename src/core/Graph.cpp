#include "Graph.h"

NodeInstance::NodeInstance(NodeId id, const NodeDefinition* def) : id_(id), def_(def) {
  if (!def_) return;
  paramValues_.resize(def_->params.size());
  exposePins_.resize(def_->params.size());
  for (size_t i = 0; i < def_->params.size(); ++i) {
    paramValues_[i] = def_->params[i].defaultValue;
    bool expose = def_->params[i].exposeAsPin || def_->params[i].dir != ParamDir::In;
    exposePins_[i] = expose;
  }
}

void NodeInstance::SetParamValue(int index, const Value& v) {
  if (!def_) return;
  if (index < 0 || index >= static_cast<int>(paramValues_.size())) return;
  paramValues_[index] = v;
}

const Value& NodeInstance::GetParamValue(int index) const {
  static Value empty;
  if (!def_) return empty;
  if (index < 0 || index >= static_cast<int>(paramValues_.size())) return empty;
  return paramValues_[index];
}

void NodeInstance::SetExposePin(int index, bool enabled) {
  if (!def_) return;
  if (index < 0 || index >= static_cast<int>(exposePins_.size())) return;
  exposePins_[index] = enabled;
}

bool NodeInstance::IsExposePin(int index) const {
  if (!def_) return false;
  if (index < 0 || index >= static_cast<int>(exposePins_.size())) return false;
  return exposePins_[index];
}

bool NodeInstance::IsInputExposed(int index) const {
  if (!def_) return false;
  if (index < 0 || index >= static_cast<int>(exposePins_.size())) return false;
  return exposePins_[index];
}

bool NodeInstance::HasPin(int index, ParamDir dir) const {
  if (!def_) return false;
  if (index < 0 || index >= static_cast<int>(def_->params.size())) return false;
  ParamDir pd = def_->params[index].dir;
  if (dir == ParamDir::In) {
    if (pd == ParamDir::In || pd == ParamDir::InOut) return exposePins_[index];
    return false;
  }
  if (dir == ParamDir::Out) {
    return (pd == ParamDir::Out || pd == ParamDir::InOut);
  }
  return false;
}

Pin NodeInstance::BuildPin(int index, ParamDir dir) const {
  Pin p;
  p.nodeId = id_;
  p.paramIndex = index;
  p.dir = dir;
  p.type = def_->params[index].type;
  p.id = EncodePinId(id_, index, dir);
  return p;
}

std::vector<Pin> NodeInstance::BuildPins() const {
  std::vector<Pin> out;
  if (!def_) return out;
  for (int i = 0; i < static_cast<int>(def_->params.size()); ++i) {
    ParamDir pd = def_->params[i].dir;
    if (pd == ParamDir::In) {
      if (exposePins_[i]) out.push_back(BuildPin(i, ParamDir::In));
    } else if (pd == ParamDir::Out) {
      out.push_back(BuildPin(i, ParamDir::Out));
    } else if (pd == ParamDir::InOut) {
      if (exposePins_[i]) out.push_back(BuildPin(i, ParamDir::In));
      out.push_back(BuildPin(i, ParamDir::Out));
    }
  }
  return out;
}

NodeId Graph::AddNode(const NodeDefinition* def) {
  if (!def) return 0;
  NodeId id = nextNodeId_++;
  nodes_.emplace(id, NodeInstance(id, def));
  return id;
}

NodeId Graph::AddNodeWithId(const NodeDefinition* def, NodeId id) {
  if (!def) return 0;
  nodes_.emplace(id, NodeInstance(id, def));
  if (id >= nextNodeId_) nextNodeId_ = id + 1;
  return id;
}

std::vector<LinkId> Graph::RemoveNode(NodeId id) {
  std::vector<LinkId> removed;
  nodes_.erase(id);

  for (auto it = links_.begin(); it != links_.end();) {
    PinKey f = DecodePinId(it->second.from);
    PinKey t = DecodePinId(it->second.to);
    if (f.nodeId == id || t.nodeId == id) {
      removed.push_back(it->first);
      it = links_.erase(it);
    } else {
      ++it;
    }
  }
  return removed;
}

void Graph::Clear() {
  nodes_.clear();
  links_.clear();
  nextNodeId_ = 1;
  nextLinkId_ = 1;
}

bool Graph::PinExists(const NodeInstance& node, const PinKey& key) const {
  return node.HasPin(key.paramIndex, key.dir);
}

TypeId Graph::PinType(const NodeInstance& node, const PinKey& key) const {
  return node.Def()->params[key.paramIndex].type;
}

LinkId Graph::AddLink(PinId from, PinId to) {
  PinKey f = DecodePinId(from);
  PinKey t = DecodePinId(to);

  if (f.dir != ParamDir::Out || t.dir != ParamDir::In) return 0;
  auto itFrom = nodes_.find(f.nodeId);
  auto itTo = nodes_.find(t.nodeId);
  if (itFrom == nodes_.end() || itTo == nodes_.end()) return 0;

  if (!PinExists(itFrom->second, f)) return 0;
  if (!PinExists(itTo->second, t)) return 0;

  TypeId tf = PinType(itFrom->second, f);
  TypeId tt = PinType(itTo->second, t);
  if (tf != tt) return 0;

  for (const auto& kv : links_) {
    if (kv.second.to == to) return 0;
  }

  LinkId id = nextLinkId_++;
  links_[id] = {id, from, to};
  return id;
}

bool Graph::RemoveLink(LinkId id) {
  return links_.erase(id) > 0;
}

std::vector<LinkId> Graph::RemoveLinksByPin(PinId pinId) {
  std::vector<LinkId> removed;
  for (auto it = links_.begin(); it != links_.end();) {
    if (it->second.from == pinId || it->second.to == pinId) {
      removed.push_back(it->first);
      it = links_.erase(it);
    } else {
      ++it;
    }
  }
  return removed;
}

NodeInstance* Graph::GetNodeMutable(NodeId id) {
  auto it = nodes_.find(id);
  if (it == nodes_.end()) return nullptr;
  return &it->second;
}

const NodeInstance* Graph::GetNode(NodeId id) const {
  auto it = nodes_.find(id);
  if (it == nodes_.end()) return nullptr;
  return &it->second;
}

std::vector<Link> Graph::Links() const {
  std::vector<Link> out;
  out.reserve(links_.size());
  for (const auto& kv : links_) out.push_back(kv.second);
  return out;
}

std::vector<NodeInstance> Graph::Nodes() const {
  std::vector<NodeInstance> out;
  out.reserve(nodes_.size());
  for (const auto& kv : nodes_) out.push_back(kv.second);
  return out;
}
