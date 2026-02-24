set(SRC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

add_library(core
  core/Types.h
  core/Value.h core/Value.cpp
  core/Params.h
  core/NodeDef.h
  core/NodeRegistry.h core/NodeRegistry.cpp
  core/Graph.h core/Graph.cpp
  core/GraphExecutor.h core/GraphExecutor.cpp
  core/Logger.h core/Logger.cpp
  core/License.h core/License.cpp
  core/PluginAPI.h
  core/Subgraph.h
  modules/builtin/BuiltinModules.h modules/builtin/BuiltinModules.cpp
)

target_include_directories(core PUBLIC ${SRC_ROOT})

target_link_libraries(core PUBLIC ${QT_LIBS})

set_target_properties(core PROPERTIES
  AUTOMOC OFF
  AUTOUIC OFF
  AUTORCC OFF
)

add_executable(BananaFlow
  main.cpp
  app/MainWindow.h app/MainWindow.cpp
  app/CanvasView.h app/CanvasView.cpp
  app/NodeItem.h app/NodeItem.cpp
  app/PinItem.h app/PinItem.cpp
  app/LinkItem.h app/LinkItem.cpp
  app/ToolboxWidget.h app/ToolboxWidget.cpp
  app/PropertyPanel.h app/PropertyPanel.cpp
  app/LogPanel.h app/LogPanel.cpp
  app/ProjectSerializer.h app/ProjectSerializer.cpp
  app/Styles.h app/Styles.cpp
)

target_link_libraries(BananaFlow PRIVATE core ${QT_LIBS})

add_custom_command(TARGET BananaFlow POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:BananaFlow>/plugins
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:sample_plugin>
          $<TARGET_FILE_DIR:BananaFlow>/plugins/$<TARGET_FILE_NAME:sample_plugin>
)
