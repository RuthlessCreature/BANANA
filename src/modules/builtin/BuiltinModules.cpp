#include "BuiltinModules.h"
#include "core/Types.h"
#include "core/Value.h"

struct Image { int dummy = 0; };
struct PointCloud { int dummy = 0; };

static TypeId ImageType() { return {typeid(Image), "Image"}; }
static TypeId PointCloudType() { return {typeid(PointCloud), "PointCloud"}; }

void RegisterBuiltinModules(NodeRegistry& registry) {
  {
    NodeDefinition def;
    def.id = "math.add";
    def.label = "Add";
    def.category = "Math";
    def.params = {
      {"a", Types::Int(), ParamDir::In, false, Value(0)},
      {"b", Types::Int(), ParamDir::In, false, Value(0)},
      {"sum", Types::Int(), ParamDir::Out, true, Value(0)}
    };
    def.exec = [](const std::vector<Value>& in, std::vector<Value>& out) -> int {
      int sum = in[0].As<int>() + in[1].As<int>();
      out = { Value(sum) };
      return 0;
    };
    registry.Register(def);
  }

  {
    NodeDefinition def;
    def.id = "math.mul";
    def.label = "Multiply";
    def.category = "Math";
    def.params = {
      {"a", Types::Double(), ParamDir::In, false, Value(1.0)},
      {"b", Types::Double(), ParamDir::In, false, Value(1.0)},
      {"product", Types::Double(), ParamDir::Out, true, Value(0.0)}
    };
    def.exec = [](const std::vector<Value>& in, std::vector<Value>& out) -> int {
      double v = in[0].As<double>() * in[1].As<double>();
      out = { Value(v) };
      return 0;
    };
    registry.Register(def);
  }

  {
    NodeDefinition def;
    def.id = "logic.if";
    def.label = "If";
    def.category = "Logic";
    def.params = {
      {"cond", Types::Bool(), ParamDir::In, false, Value(false)},
      {"a", Types::Int(), ParamDir::In, false, Value(0)},
      {"b", Types::Int(), ParamDir::In, false, Value(0)},
      {"out", Types::Int(), ParamDir::Out, true, Value(0)}
    };
    def.exec = [](const std::vector<Value>& in, std::vector<Value>& out) -> int {
      int v = in[0].As<bool>() ? in[1].As<int>() : in[2].As<int>();
      out = { Value(v) };
      return 0;
    };
    registry.Register(def);
  }

  {
    NodeDefinition def;
    def.id = "string.concat";
    def.label = "Concat";
    def.category = "String";
    def.params = {
      {"a", Types::String(), ParamDir::In, false, Value(std::string(""))},
      {"b", Types::String(), ParamDir::In, false, Value(std::string(""))},
      {"out", Types::String(), ParamDir::Out, true, Value(std::string(""))}
    };
    def.exec = [](const std::vector<Value>& in, std::vector<Value>& out) -> int {
      std::string v = in[0].As<std::string>() + in[1].As<std::string>();
      out = { Value(v) };
      return 0;
    };
    registry.Register(def);
  }

  {
    NodeDefinition def;
    def.id = "vision.blur";
    def.label = "Blur";
    def.category = "Vision";
    def.params = {
      {"input", ImageType(), ParamDir::In, true, Value::FromTyped(ImageType(), Image{0})},
      {"radius", Types::Int(), ParamDir::In, false, Value(3)},
      {"output", ImageType(), ParamDir::Out, true, Value::FromTyped(ImageType(), Image{0})}
    };
    def.exec = [](const std::vector<Value>&, std::vector<Value>& out) -> int {
      out = { Value::FromTyped(ImageType(), Image{0}) };
      return 0;
    };
    registry.Register(def);
  }

  {
    NodeDefinition def;
    def.id = "pointcloud.pass";
    def.label = "PointCloud Pass";
    def.category = "PointCloud";
    def.params = {
      {"input", PointCloudType(), ParamDir::In, true, Value::FromTyped(PointCloudType(), PointCloud{0})},
      {"output", PointCloudType(), ParamDir::Out, true, Value::FromTyped(PointCloudType(), PointCloud{0})}
    };
    def.exec = [](const std::vector<Value>&, std::vector<Value>& out) -> int {
      out = { Value::FromTyped(PointCloudType(), PointCloud{0}) };
      return 0;
    };
    registry.Register(def);
  }
}
