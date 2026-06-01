/*
@file protobuf_test.cpp
@brief Sanity test for protobuf library.
*/

#include <string>

#include "google/protobuf/util/json_util.h"
#include "google/protobuf/struct.pb.h"
#include "gtest/gtest.h"

TEST(ProtobufTest, StructToJson) {
  google::protobuf::Struct s;
  auto* fields = s.mutable_fields();
  (*fields)["name"].set_string_value("test");
  (*fields)["value"].set_number_value(42.0);

  std::string json;
  auto status = google::protobuf::util::MessageToJsonString(s, &json);
  EXPECT_TRUE(status.ok());
  EXPECT_NE(std::string::npos, json.find("test"));
  EXPECT_NE(std::string::npos, json.find("42"));
}

TEST(ProtobufTest, JsonToStruct) {
  std::string json = R"({"key": "value", "num": 123})";
  google::protobuf::Struct s;
  auto status = google::protobuf::util::JsonStringToMessage(json, &s);
  EXPECT_TRUE(status.ok());
  EXPECT_EQ("value", s.fields().at("key").string_value());
  EXPECT_EQ(123.0, s.fields().at("num").number_value());
}
