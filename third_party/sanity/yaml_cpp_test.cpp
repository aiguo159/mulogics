/*
@file yaml_cpp_test.cpp
@brief Sanity test for yaml-cpp library.
*/

#include <string>
#include <sstream>

#include "yaml-cpp/yaml.h"
#include "gtest/gtest.h"

TEST(YamlCppTest, ParseSimple) {
  YAML::Node node = YAML::Load("name: test\nvalue: 42");

  EXPECT_EQ("test", node["name"].as<std::string>());
  EXPECT_EQ(42, node["value"].as<int>());
}

TEST(YamlCppTest, ParseSequence) {
  YAML::Node node = YAML::Load("[1, 2, 3, 4, 5]");

  EXPECT_TRUE(node.IsSequence());
  EXPECT_EQ(5u, node.size());
  EXPECT_EQ(1, node[0].as<int>());
  EXPECT_EQ(5, node[4].as<int>());
}

TEST(YamlCppTest, ParseMap) {
  YAML::Node node = YAML::Load("{a: 1, b: 2, c: 3}");

  EXPECT_TRUE(node.IsMap());
  EXPECT_EQ(1, node["a"].as<int>());
  EXPECT_EQ(2, node["b"].as<int>());
  EXPECT_EQ(3, node["c"].as<int>());
}

TEST(YamlCppTest, Emit) {
  YAML::Node node;
  node["name"] = "test";
  node["value"] = 42;
  node["items"].push_back("a");
  node["items"].push_back("b");

  std::stringstream ss;
  ss << node;
  std::string yaml = ss.str();

  EXPECT_NE(std::string::npos, yaml.find("name"));
  EXPECT_NE(std::string::npos, yaml.find("test"));
  EXPECT_NE(std::string::npos, yaml.find("42"));
}

TEST(YamlCppTest, NestedStructure) {
  std::string yaml = R"(
server:
  host: localhost
  port: 8080
database:
  connection: postgres://localhost/db
)";

  YAML::Node node = YAML::Load(yaml);
  EXPECT_EQ("localhost", node["server"]["host"].as<std::string>());
  EXPECT_EQ(8080, node["server"]["port"].as<int>());
  EXPECT_EQ("postgres://localhost/db", node["database"]["connection"].as<std::string>());
}
