CMAKE_MINIMUM_REQUIRED (VERSION 2.8.3)
PROJECT(enactor)

add_compile_options(-std=c++11)

###########################################################################
## Find catkin and any catkin packages
FIND_PACKAGE(catkin REQUIRED COMPONENTS roscpp std_msgs genmsg roslib messages archlib libbsn)

###########################################################################
# Export catkin package.
CATKIN_PACKAGE(
    INCLUDE_DIRS include
    LIBRARIES ${PROJECT_NAME}
    CATKIN_DEPENDS messages message_runtime archlib libbsn
)

###########################################################################
# Set catkin directory.
INCLUDE_DIRECTORIES(${catkin_INCLUDE_DIRS})

# Set include directory.
INCLUDE_DIRECTORIES(include)

###########################################################################
if(CATKIN_ENABLE_TESTING)
  find_package(rostest REQUIRED)
  add_rostest_gtest(controller_margin_test test/unit/controller_margin_test.launch
    test/unit/controller_margin_test.cpp src/Controller.cpp src/Enactor.cpp)
  if(TARGET controller_margin_test)
    target_link_libraries(controller_margin_test ${catkin_LIBRARIES})
    add_dependencies(controller_margin_test ${catkin_EXPORTED_TARGETS})
  endif()
endif()

# Build this project.
FILE(GLOB ${PROJECT_NAME}-src "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

SET(enactor-src "${CMAKE_CURRENT_SOURCE_DIR}/src/Controller.cpp")
ADD_EXECUTABLE (enactor "${CMAKE_CURRENT_SOURCE_DIR}/apps/controller.cpp" ${${PROJECT_NAME}-src} ${enactor-src} ${CMAKE_CURRENT_SOURCE_DIR}/src/Enactor.cpp)
TARGET_LINK_LIBRARIES (enactor ${catkin_LIBRARIES} ${LIBRARIES})
ADD_DEPENDENCIES(enactor messages_generate_messages_cpp)