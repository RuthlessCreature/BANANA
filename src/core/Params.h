#pragma once
#include <string>
#include "Types.h"
#include "Value.h"

enum class ParamDir { In = 0, Out = 1, InOut = 2 };

struct ParamSpec {
  std::string name;
  TypeId type;
  ParamDir dir;
  bool exposeAsPin = false;
  Value defaultValue;
};
