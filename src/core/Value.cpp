#include "Value.h"
#include <sstream>

Value::Value() : data_(nullptr), type_{typeid(void), "void"} {}

std::string Value::ToString() const {
  if (!data_) return "";
  if (type_.name == "int") return std::to_string(As<int>());
  if (type_.name == "double") {
    std::ostringstream oss;
    oss << As<double>();
    return oss.str();
  }
  if (type_.name == "bool") return As<bool>() ? "true" : "false";
  if (type_.name == "string") return As<std::string>();
  return "<binary>";
}

Value Value::FromString(const std::string& s, const TypeId& type) {
  try {
    if (type.name == "int") return Value(std::stoi(s));
    if (type.name == "double") return Value(std::stod(s));
    if (type.name == "bool") {
      if (s == "true" || s == "1") return Value(true);
      if (s == "false" || s == "0") return Value(false);
      return Value(false);
    }
    if (type.name == "string") return Value(s);
  } catch (...) {
    return Value();
  }
  return Value();
}
