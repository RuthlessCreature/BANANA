#pragma once
#include <memory>
#include <string>
#include <typeindex>
#include <utility>
#include "Types.h"

template<typename T>
inline std::string TypeName() { return typeid(T).name(); }

template<>
inline std::string TypeName<int>() { return "int"; }

template<>
inline std::string TypeName<double>() { return "double"; }

template<>
inline std::string TypeName<bool>() { return "bool"; }

template<>
inline std::string TypeName<std::string>() { return "string"; }

class Value {
public:
  Value();

  template<typename T>
  explicit Value(T v)
    : data_(std::make_shared<T>(std::move(v))),
      type_{typeid(T), TypeName<T>()} {}

  template<typename T>
  static Value FromTyped(const TypeId& type, T v) {
    Value val;
    val.data_ = std::make_shared<T>(std::move(v));
    val.type_ = type;
    return val;
  }

  template<typename T>
  const T& As() const { return *static_cast<const T*>(data_.get()); }

  const TypeId& Type() const { return type_; }
  bool IsValid() const { return data_ != nullptr; }

  std::string ToString() const;
  static Value FromString(const std::string& s, const TypeId& type);

private:
  std::shared_ptr<void> data_;
  TypeId type_;
};
