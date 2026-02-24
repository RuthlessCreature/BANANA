#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "NodeDef.h"

using NodeId = uint32_t;
using PinId = uint64_t;
using LinkId = uint64_t;

struct PinKey {
  NodeId nodeId;
  int paramIndex;
  ParamDir dir;
};

inline PinId EncodePinId(NodeId nodeId, int paramIndex, ParamDir dir) {
  return (static_cast<PinId>(nodeId) << 32) |
         (static_cast<PinId>(paramIndex) << 2) |
         (static_cast<PinId>(dir) & 0x3);
}

inline PinKey DecodePinId(PinId id) {
  PinKey key;
  key.nodeId = static_cast<NodeId>((id >> 32) & 0xFFFFFFFF);
  key.paramIndex = static_cast<int>((id >> 2) & 0x3FFFFFFF);
  key.dir = static_cast<ParamDir>(id & 0x3);
  return key;
}

struct Pin {
  PinId id;
  NodeId nodeId;
  int paramIndex;
  ParamDir dir;
  TypeId type;
};

struct Link {
  LinkId id;
  PinId from;
  PinId to;
};

class NodeInstance {
public:
  NodeInstance() = default;
  NodeInstance(NodeId id, const NodeDefinition* def);

  NodeId Id() const { return id_; }
  const NodeDefinition* Def() const { return def_; }

  void SetParamValue(int index, const Value& v);
  const Value& GetParamValue(int index) const;

  void SetExposePin(int index, bool enabled);
  bool IsExposePin(int index) const;
  bool IsInputExposed(int index) const;

  bool HasPin(int index, ParamDir dir) const;
  Pin BuildPin(int index, ParamDir dir) const;
  std::vector<Pin> BuildPins() const;

  const std::vector<Value>& ParamValues() const { return paramValues_; }
  const std::vector<bool>& ExposePins() const { return exposePins_; }

private:
  NodeId id_ = 0;
  const NodeDefinition* def_ = nullptr;
  std::vector<Value> paramValues_;
  std::vector<bool> exposePins_;
};

class Graph {
public:
  NodeId AddNode(const NodeDefinition* def);
  NodeId AddNodeWithId(const NodeDefinition* def, NodeId id);
  std::vector<LinkId> RemoveNode(NodeId id);
  void Clear();

  LinkId AddLink(PinId from, PinId to);
  bool RemoveLink(LinkId id);
  std::vector<LinkId> RemoveLinksByPin(PinId pinId);

  NodeInstance* GetNodeMutable(NodeId id);
  const NodeInstance* GetNode(NodeId id) const;

  std::vector<Link> Links() const;
  std::vector<NodeInstance> Nodes() const;

  const std::unordered_map<NodeId, NodeInstance>& NodeMap() const { return nodes_; }
  const std::unordered_map<LinkId, Link>& LinkMap() const { return links_; }

private:
  NodeId nextNodeId_ = 1;
  LinkId nextLinkId_ = 1;
  std::unordered_map<NodeId, NodeInstance> nodes_;
  std::unordered_map<LinkId, Link> links_;

  bool PinExists(const NodeInstance& node, const PinKey& key) const;
  TypeId PinType(const NodeInstance& node, const PinKey& key) const;
};
