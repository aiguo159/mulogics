/*
@file tinyxml2_test.cpp
@brief Sanity test for tinyxml2 library.
*/

#include <string>

#include "tinyxml2.h"
#include "gtest/gtest.h"

using namespace tinyxml2;

TEST(Tinyxml2Test, ParseSimple) {
  const char* xml = "<root><item>value</item></root>";

  XMLDocument doc;
  XMLError err = doc.Parse(xml);

  EXPECT_EQ(XML_SUCCESS, err);
  EXPECT_STREQ("root", doc.RootElement()->Name());
  EXPECT_STREQ("value", doc.RootElement()->FirstChildElement("item")->GetText());
}

TEST(Tinyxml2Test, ParseWithAttributes) {
  const char* xml = R"(<root><item id="1" name="test">content</item></root>)";

  XMLDocument doc;
  XMLError err = doc.Parse(xml);

  EXPECT_EQ(XML_SUCCESS, err);

  XMLElement* item = doc.RootElement()->FirstChildElement("item");
  EXPECT_EQ(1, item->IntAttribute("id"));
  EXPECT_STREQ("test", item->Attribute("name"));
  EXPECT_STREQ("content", item->GetText());
}

TEST(Tinyxml2Test, CreateDocument) {
  XMLDocument doc;

  XMLElement* root = doc.NewElement("config");
  doc.InsertFirstChild(root);

  XMLElement* setting = doc.NewElement("setting");
  setting->SetAttribute("value", 42);
  root->InsertEndChild(setting);

  XMLElement* name = doc.NewElement("name");
  name->SetText("test_app");
  root->InsertEndChild(name);

  XMLPrinter printer;
  doc.Print(&printer);
  std::string xml = printer.CStr();

  EXPECT_NE(std::string::npos, xml.find("config"));
  EXPECT_NE(std::string::npos, xml.find("42"));
  EXPECT_NE(std::string::npos, xml.find("test_app"));
}

TEST(Tinyxml2Test, Iteration) {
  const char* xml = "<list><item>a</item><item>b</item><item>c</item></list>";

  XMLDocument doc;
  doc.Parse(xml);

  int count = 0;
  for (XMLElement* item = doc.RootElement()->FirstChildElement("item");
       item != nullptr;
       item = item->NextSiblingElement("item")) {
    ++count;
    EXPECT_NE(nullptr, item->GetText());
  }
  EXPECT_EQ(3, count);
}

TEST(Tinyxml2Test, QueryValues) {
  const char* xml = R"(<data int="42" float="3.14" bool="true"/>)";

  XMLDocument doc;
  doc.Parse(xml);

  XMLElement* data = doc.RootElement();

  int intVal = 0;
  data->QueryIntAttribute("int", &intVal);
  EXPECT_EQ(42, intVal);

  float floatVal = 0.0f;
  data->QueryFloatAttribute("float", &floatVal);
  EXPECT_NEAR(3.14f, floatVal, 0.01f);

  bool boolVal = false;
  data->QueryBoolAttribute("bool", &boolVal);
  EXPECT_TRUE(boolVal);
}
