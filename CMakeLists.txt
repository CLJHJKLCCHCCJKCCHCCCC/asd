cmake_minimum_required(VERSION 3.15)
project(ClickOnSteps INPUT_LANGUAGES CXX)

find_package(Geode REQUIRED)

add_executable(click-on-steps MOD)
target_link_libraries(click-on-steps PRIVATE Geode::Geode)

geode_mod_exec(click-on-steps)