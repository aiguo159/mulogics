/*
@file rapidjson_test.cpp
@brief Sanity test for rapidjson library.
*/

#include <string>

#include "rapidjson/document.h"
#include "rapidjson/writer.h"
#include "rapidjson/stringbuffer.h"

#include "gtest/gtest.h"

TEST(RapidjsonTest, ParseObject) {
  const char* json = R"({"name": "test", "value": 42, "flag": true})";

  rapidjson::Document doc;
  doc.Parse(json);

  EXPECT_FALSE(doc.HasParseError());
  EXPECT_TRUE(doc.IsObject());
  EXPECT_STREQ("test", doc["name"].GetString());
  EXPECT_EQ(42, doc["value"].GetInt());
  EXPECT_TRUE(doc["flag"].GetBool());
}

TEST(RapidjsonTest, ParseArray) {
  const char* json = R"([1, 2, 3, 4, 5])";

  rapidjson::Document doc;
  doc.Parse(json);

  EXPECT_FALSE(doc.HasParseError());
  EXPECT_TRUE(doc.IsArray());
  EXPECT_EQ(5u, doc.Size());
  EXPECT_EQ(1, doc[0].GetInt());
  EXPECT_EQ(5, doc[4].GetInt());
}

TEST(RapidjsonTest, CreateAndSerialize) {
  rapidjson::Document doc;
  doc.SetObject();

  auto& allocator = doc.GetAllocator();
  doc.AddMember("key", "value", allocator);
  doc.AddMember("num", 123, allocator);

  rapidjson::StringBuffer buffer;
  rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
  doc.Accept(writer);

  std::string output = buffer.GetString();
  EXPECT_NE(std::string::npos, output.find("key"));
  EXPECT_NE(std::string::npos, output.find("value"));
  EXPECT_NE(std::string::npos, output.find("123"));
}

TEST(RapidjsonTest, NestedObject) {
  const char* json = R"({"outer": {"inner": "nested_value"}})";

  rapidjson::Document doc;
  doc.Parse(json);

  EXPECT_FALSE(doc.HasParseError());
  EXPECT_TRUE(doc["outer"].IsObject());
  EXPECT_STREQ("nested_value", doc["outer"]["inner"].GetString());
}
