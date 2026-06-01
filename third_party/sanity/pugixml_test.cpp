/*
@file pugixml_test.cpp
@brief Sanity test for pugixml library.
*/

#include <string>
#include <sstream>

#include "pugixml.hpp"
#include "gtest/gtest.h"

TEST(PugixmlTest, ParseSimple) {
  const char* xml = "<root><item>value</item></root>";

  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_string(xml);

  EXPECT_TRUE(result);
  EXPECT_STREQ("root", doc.child("root").name());
  EXPECT_STREQ("value", doc.child("root").child("item").text().get());
}

TEST(PugixmlTest, ParseWithAttributes) {
  const char* xml = R"(<root><item id="1" name="test">content</item></root>)";

  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_string(xml);

  EXPECT_TRUE(result);

  pugi::xml_node item = doc.child("root").child("item");
  EXPECT_EQ(1, item.attribute("id").as_int());
  EXPECT_STREQ("test", item.attribute("name").as_string());
  EXPECT_STREQ("content", item.text().get());
}

TEST(PugixmlTest, CreateDocument) {
  pugi::xml_document doc;

  pugi::xml_node root = doc.append_child("config");
  root.append_child("setting").append_attribute("value") = 42;
  root.append_child("name").text().set("test_app");

  std::ostringstream oss;
  doc.save(oss, "", pugi::format_raw);
  std::string xml = oss.str();

  EXPECT_NE(std::string::npos, xml.find("config"));
  EXPECT_NE(std::string::npos, xml.find("42"));
  EXPECT_NE(std::string::npos, xml.find("test_app"));
}

TEST(PugixmlTest, XpathQuery) {
  const char* xml = R"(
    <books>
      <book id="1"><title>Book A</title></book>
      <book id="2"><title>Book B</title></book>
    </books>
  )";

  pugi::xml_document doc;
  doc.load_string(xml);

  pugi::xpath_node_set books = doc.select_nodes("//book");
  EXPECT_EQ(2u, books.size());

  pugi::xpath_node book1 = doc.select_node("//book[@id='1']");
  EXPECT_STREQ("Book A", book1.node().child("title").text().get());
}

TEST(PugixmlTest, Iteration) {
  const char* xml = "<list><item>a</item><item>b</item><item>c</item></list>";

  pugi::xml_document doc;
  doc.load_string(xml);

  int count = 0;
  for (pugi::xml_node item : doc.child("list").children("item")) {
    ++count;
    EXPECT_FALSE(std::string(item.text().get()).empty());
  }
  EXPECT_EQ(3, count);
}
