#include "core/NodeRegistry.h"
#include "core/Types.h"
#include "core/Value.h"

#if defined(_WIN32)
#define EXPORT_FN __declspec(dllexport)
#else
#define EXPORT_FN __attribute__((visibility("default")))
#endif

extern "C" EXPORT_FN
void RegisterModule(NodeRegistry& registry) {
  NodeDefinition def;
  def.id = "sample.echo";
  def.label = "Echo";
  def.category = "Sample";
  def.params = {
    {"in", Types::String(), ParamDir::In, true, Value(std::string(""))},
    {"out", Types::String(), ParamDir::Out, true, Value(std::string(""))}
  };
  def.exec = [](const std::vector<Value>& in, std::vector<Value>& out) -> int {
    out = { Value(in[0].As<std::string>()) };
    return 0;
  };
  registry.Register(def);
}
