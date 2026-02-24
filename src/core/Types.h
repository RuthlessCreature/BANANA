#pragma once
#include <typeindex>
#include <string>
#include <utility>

struct TypeId {
  TypeId() : idx(typeid(void)), name("void") {}
  TypeId(std::type_index i, std::string n) : idx(i), name(std::move(n)) {}
  std::type_index idx;
  std::string name;

  bool operator==(const TypeId& other) const { return name == other.name; }
  bool operator!=(const TypeId& other) const { return !(*this == other); }
};

namespace Types {
inline TypeId Int() { return {typeid(int), "int"}; }
inline TypeId Double() { return {typeid(double), "double"}; }
inline TypeId Bool() { return {typeid(bool), "bool"}; }
inline TypeId String() { return {typeid(std::string), "string"}; }
inline TypeId Void() { return {typeid(void), "void"}; }
}
