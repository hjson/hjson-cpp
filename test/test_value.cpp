#include <hjson.h>
#include <cmath>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <cstdio>
#include "hjson_test.h"


template<typename F>
static bool _throwsCircularReference(F f) {
  try {
    f();
  } catch (const Hjson::circular_reference&) {
    return true;
  }
  return false;
}


static std::string _test_string_param(std::string param) {
  return param;
}


void test_value() {
  {
    Hjson::Value valVec(Hjson::Type::Vector);
    assert(valVec.type() == Hjson::Type::Vector);
    Hjson::Value valMap(Hjson::Type::Map);
    assert(valMap.type() == Hjson::Type::Map);
  }

  {
    Hjson::Value val(true);
    assert(val.type() == Hjson::Type::Bool);
    assert(val);
    assert(val == true);
    assert(val != false);
    assert(true == (bool) val);
    assert(false != (bool) val);
    assert(val && val);
    // The assignment statement must not be performed (short-circuit of ||).
    assert(val || (val = false));
    assert(!!val);
    {
      std::stringstream ss;
      ss << val;
      assert(ss.str() == "true");
    }
    val = false;
    assert(!val);
    assert(!val.empty());
    // size() is the number of child elements, can only be > 0 for Vector or Map. 
    assert(val.size() == 0);
    assert(val.to_string() == "false");
    assert(val.to_double() == 0);
    assert(val.to_int64() == 0);
    val = true;
    assert(val.to_double() == 1);
    assert(val.to_int64() == 1);
    assert(val.to_string() == "true");
    // The result of the comparison is undefined in C++11.
    // assert(val.begin() == val.end());
  }

  {
    Hjson::Value val(Hjson::Type::Null);
    assert(val.type() == Hjson::Type::Null);
    assert(!val);
    assert(val.empty());
    assert(val.size() == 0);
    Hjson::Value val2(Hjson::Type::Null);
    assert(val == val2);
    Hjson::Value val3;
    assert(val != val3);
    assert(val.to_double() == 0);
    assert(val.to_int64() == 0);
    assert(val.to_string() == "null");
    {
      std::stringstream ss;
      ss << val;
      assert(ss.str() == "null");
    }
    assert(val3.to_double() == 0);
    assert(val3.to_int64() == 0);
    assert(val3.to_string() == "");
    // The result of the comparison is undefined in C++11.
    // assert(val.begin() == val.end());
    // assert(val3.begin() == val3.end());
  }

  {
    const Hjson::Value val = 3.0;
    assert(val == 3.0);
    assert(val != 4.0);
    assert(3.0 == val);
    assert(4.0 != val);
    double third = val;
    int fourth = val;
    assert(fourth == 3);
    third = static_cast<int>(val);
    assert(third == 3.0);
    assert(val == 3);
    assert(val != 2);
    assert(3 == val);
    assert(2 != val);
    assert(val < 4);
    assert(4 > val);
    assert(val < 4.0);
    assert(4.0 > val);
    assert(val * 3 == 9);
    third = val * 3;
    assert(third == 9);
    third = 3 * val;
    assert(third == 9);
    assert(3 * val == 9);
    assert(val * 3.0 == 9.0);
    assert(3.0 * val == 9.0);
    assert(val / 3 == 1);
    assert(3 / val == 1);
    assert(val / 3.0 == 1.0);
    assert(3.0 / val == 1.0);
    assert(val + 1 == 4);
    assert(1 + val == 4);
    assert(val + 1.0 == 4.0);
    assert(1.0 + val == 4.0);
    assert(val - 1 == 2);
    assert(1 - val == -2);
    assert(val - 1.0 == 2.0);
    assert(1.0 - val == -2.0);
    assert(val.to_double() == 3);
    assert(val.to_int64() == 3);
    assert(val.to_string() == "3.0");
    {
      std::stringstream ss;
      ss << val;
      assert(ss.str() == "3.0");
    }
    assert(val.type() != Hjson::Type::Int64);
    // The result of the comparison is undefined in C++11.
    // assert(val.begin() == val.end());
  }

  {
    Hjson::Value val = 3.0;
    Hjson::Value val2 = 3.0;
    assert(val == val2);
    assert(val != val2 + 1);
    assert(val2 + 1 != val);
    double third = val + val2;
    assert(third == 6.0);
    val2 = 6;
    assert(val * val2 == 18);
    assert(val2 / val == 2.0);
    assert(val + val2 == 9);
    assert(val - val2 == -3.0);
  }

  {
    Hjson::Value val = 1;
    assert(val == 1);
    assert(val != 2);
    assert(val != 2.0);
    assert(val.to_double() == 1.0);
    assert(val.to_int64() == 1);
    assert(val.to_string() == "1");
    {
      std::stringstream ss;
      ss << val;
      assert(ss.str() == "1");
    }
    assert(val.type() == Hjson::Type::Int64);
    int i = 2;
    Hjson::Value val2(i);
    assert(val2 != val);
    assert(val2 > val);
    assert(val < val2);
    assert(val2 > 1);
    assert(val2 < 3);
    assert(1 < val2);
    assert(3 > val2);
    assert(3 > val2.to_int64());
    assert(val2 == i);
    assert((val2 + 1) == static_cast<double>(i + 1));
    assert((val2 - 1) == static_cast<double>(i - 1));
    char i3 = 4;
    Hjson::Value val3(i3);
    assert(val3 == 4);
    assert(4 == val3);
    assert(val3 == i3);
    assert(i3 == val3);
    assert(!(i3 > val3));
    assert(!(val3 > i3));
    assert(!(i3 < val3));
    assert(!(val3 < i3));
    i3 = val3;
    assert(i3 == 4);
    Hjson::Value val4("-1");
    assert(val4.to_double() == -1);
    assert(val4.to_int64() == -1);
    assert(val4.to_string() == "-1");
    {
      std::stringstream ss;
      ss << val4;
      assert(ss.str() == "\"-1\"");
    }
    Hjson::Value val5(-1);
    assert(val5 == -1);
    assert(val5 < val);
    assert(val5 < 1.0);
    short i6 = -28;
    Hjson::Value val6(i6);
    assert(val6 == -28);
    assert(-28 == val6);
    assert(val6 == i6);
    assert(i6 == val6);
    assert(!(val6 > i6));
    assert(!(i6 > val6));
    assert(!(val6 < i6));
    assert(!(i6 < val6));
    i6 = val6;
    assert(i6 == -28);
    i6 = -val6;
    assert(i6 == 28);
    i6 = +val6;
    assert(i6 == -28);
    val6 += i6;
    assert(val6 == -56);
    val6 -= i6;
    assert(val6 == -28);
    unsigned short i7 = 29;
    Hjson::Value val7(i7);
    assert(val7 == 29);
    assert(29 == val7);
    assert(val7 == i7);
    assert(i7 == val7);
    assert(!(val7 > i7));
    assert(!(i7 > val7));
    assert(!(val7 < i7));
    assert(!(i7 < val7));
    val7 -= i7;
    assert(val7 == 0);
    unsigned char i8 = 4;
    Hjson::Value val8(i8);
    assert(val8 == 4);
    assert(4 == val8);
    assert(val8 == i8);
    assert(i8 == val8);
    assert(!(i8 > val8));
    assert(!(val8 > i8));
    assert(!(i8 < val8));
    assert(!(val8 < i8));
    unsigned int i9 = 4;
    Hjson::Value val9(i9);
    assert(val9 == 4);
    assert(4 == val9);
    assert(val9 == i9);
    assert(i9 == val9);
    assert(!(i9 > val9));
    assert(!(val9 > i9));
    assert(!(i9 < val9));
    assert(!(val9 < i9));
    i9 = val9;
    assert(i9 == 4);
  }

  {
    unsigned char i1 = 250;
    char i2 = 100;
    Hjson::Value val1(i1);
    Hjson::Value val2 = i2;
    assert(val1 + val2 == 350);
    assert(350 == val2 + val1);
    assert(i1 + val1 == 500);
    assert(val1 * val2 == 25000);
    assert(val1 / val2 == (250 / 100));
  }

  {
    Hjson::Value val(144115188075855873);
    assert(val.type() == Hjson::Type::Int64);
    assert(val == Hjson::Value(144115188075855873));
    assert(val != Hjson::Value(144115188075855874));
    assert(val.to_int64() == 144115188075855873);
    assert(static_cast<std::int64_t>(val) == 144115188075855873);
    val = Hjson::Value(9223372036854775807);
    assert(val.to_string() == "9223372036854775807");
    assert(val == Hjson::Value(9223372036854775807));
    assert(val != Hjson::Value(9223372036854775806));
    assert(val.to_int64() == 9223372036854775807);
    assert(val > Hjson::Value(9223372036854775806));
    std::int64_t i = 9223372036854775806;
    std::int64_t i2 = 9223372036854775806;
    Hjson::Value val2(i);
    assert(val2 == Hjson::Value(i));
    assert(val2 != val);
    assert(val2 < val);
    assert(val > val2);
    assert(val2 < Hjson::Value(9223372036854775807));
    assert(9223372036854775807 > val2);
    assert(9223372036854775807 > val2.to_int64());
    // These two assertions fail in GCC 5.4, which is ok because doubles can
    // only represent integers up to 9007199254000000 (2^53) without precision
    // loss.
    //assert((val2 + 1) == static_cast<double>(i + 1));
    //assert((val2 - 1) == static_cast<double>(i - 1));
    Hjson::Value val6 = 9223372036854775807;
    assert(val6 == 9223372036854775807);
    Hjson::Value val7("-9223372036854775806");
    assert(val7.to_int64() == -9223372036854775806);
    assert(val7.to_string() == "-9223372036854775806");
    Hjson::Value val8(-9223372036854775806);
    assert(val8 == Hjson::Value(-9223372036854775806));
    assert(val8.to_int64() == -9223372036854775806);
    assert(val8 < val);
    assert(val8 < 1.0);
    std::int64_t i3 = 144115188075855873;
    Hjson::Value val9 = i3;
    assert(val9 == i3);
    assert(i3 == val9);
    assert(!(val9 > i3));
    assert(!(val9 < i3));
    assert(!(i3 > val9));
    assert(!(i3 > val9));
    assert(val9 >= i3);
    assert(val9 <= i3);
    assert(i3 >= val9);
    assert(i3 >= val9);
    i3 = val9;
    assert(i3 == 144115188075855873);
    std::int64_t i4 = 1;
    assert(i4 != val9);
    assert(val9 != i4);
    assert(val9 + i4 == 144115188075855874);
    assert(i4 + val9 == 144115188075855874);
    val9 += i4;
    assert(val9 == 144115188075855874);
    assert(val9 - i4 == 144115188075855873);
    assert(i4 - val9  == -144115188075855873);
    val9 -= i4;
    assert(val9 == 144115188075855873);
    assert(val9 / i4 == val9);
    assert(i4 / val9 == 0);
    val9 /= i4;
    assert(val9 == 144115188075855873);
    assert(val9 % i4 == 0);
    assert(i4 % val9 == 1);
    val9 %= i4;
    assert(val9 == 0);
  }

  {
    Hjson::Value val1("92233720368547758073829419051489548484843823585675828488686");
    Hjson::Value val2("92233720368547758073829419051489548484843823585675828488686.0");
    Hjson::Value val3(92233720368547758073829419051489548484843823585675828488686.0);
    assert(val1.to_double() == val2.to_double());
    assert(val1.to_double() == val3.to_double());
  }

  {
    Hjson::Value val1 = 3;
    val1 += 1;
    assert(val1 == 4);
    assert(++val1 == 5);
    assert(val1 == 5);
    assert(val1++ == 5);
    assert(val1 == 6);
    val1 += 1.0;
    assert(val1 == 7);
    val1 -= 1;
    assert(val1 == 6);
    val1 -= 1.0;
    assert(val1 == 5);
    assert(--val1 == 4);
    assert(val1 == 4);
    assert(val1-- == 4);
    assert(val1 == 3);
  }

  {
    Hjson::Value val("alpha");
    Hjson::Value val2 = "alpha";
    assert(val == val2);
    assert(val != "beta");
    assert("beta" != val);
    assert(_test_string_param(val) == "alpha");
    val = std::string("alpha");
    std::string st = val;
    assert(st == val);
    assert(val == st);
    assert(val == val2);
    assert(val2 == std::string("alpha"));
    assert(val2 != std::string("beta"));
    assert(std::string("alpha") == val2.operator std::string());
    assert(std::string("beta") != val2.operator std::string());
    assert(val.to_double() == 0);
    assert(val.to_int64() == 0);
    assert(val.to_string() == "alpha");
    st = val + "beta";
    assert(st == "alphabeta");
    val2 = val + "beta";
    assert(val2 == "alphabeta");
    val2 = val + std::string("beta");
    assert(val2 == "alphabeta");
    val2 = "beta" + val;
    assert(val2 == "betaalpha");
    val2 = std::string("beta") + val;
    assert(val2 == "betaalpha");
    val += "beta";
    assert(val == "alphabeta");
    val += st;
    assert(val == "alphabetaalphabeta");
    val = 3;
    assert("a" + val == "a3");
    val = 3.0;
    assert("a" + val == "a3.0");
    // The result of the comparison is undefined in C++11.
    // assert(val.begin() == val.end());
  }

  {
    Hjson::Value val("alpha");
    Hjson::Value val2 = "beta";
    assert(val < val2);
    assert(val2 > val);
    assert(val + val2 == "alphabeta");
    assert(val < "beta");
    assert("beta" > val.to_string());
    assert(val + "beta" == "alphabeta");
    assert("alpha" + val2.to_string() == "alphabeta");
    // The result of the comparison is undefined in C++11.
    // assert(val.begin() == val.end());
  }

  {
    Hjson::Value val("3.0");
    assert(val.to_double() == 3);
    assert(val.to_int64() == 3);
    Hjson::Value val2(3.0);
    assert(val != val2);
    assert(!(val == val2));
    try {
      bool a = val > val2;
      assert(!"Did not throw error when using < operator on values of different types.");
    } catch(const Hjson::type_mismatch& e) {}
    try {
      bool a = val < val2;
      assert(!"Did not throw error when using < operator on values of different types.");
    } catch(const Hjson::type_mismatch& e) {}
    try {
      std::string a = val + val2;
      assert(!"Did not throw error when using + operator on values of different types.");
    } catch(const Hjson::type_mismatch& e) {}
    try {
      double a = val2 - val;
      assert(!"Did not throw error when using - operator on values of different types.");
    } catch(const Hjson::type_mismatch& e) {}
    try {
      Hjson::Value val3 = val - Hjson::Value("0");
      assert(!"Did not throw error when using - operator on value of type STRING.");
    } catch(const Hjson::type_mismatch& e) {}
  }

  {
    Hjson::Value val;
    val["first"] = "leaf1";
    Hjson::Value val2 = val["first"];
    val["second"] = val["first"];
    val["fourth"] = 4.0;
    const Hjson::Value& valC = val;
    double fourth = valC.operator[]("fourth");
    assert(fourth == valC["fourth"]);
    assert(fourth == valC.at("fourth"));
    assert(!valC["fifth"].defined());
    try {
      double fifth = valC.at("fifth");
      assert(!"Did not throw error when calling at() with invalid key.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    fourth = val["fourth"];
    assert(fourth == val["fourth"]);
    assert(fourth == val.at("fourth"));
    try {
      double fifth = val.at("fifth");
      assert(!"Did not throw error when calling at() with invalid key.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    try {
      std::string fourthString = val["fourth"];
      assert(!"Did not throw error when assigning double to string.");
    } catch(const Hjson::type_mismatch& e) {}
    std::string leaft1 = val["first"];
    assert(leaft1 == "leaf1");
    assert(val[std::string("first")] == "leaf1");
    assert(val.at(std::string("first")) == "leaf1");
    assert(val["first"] == "leaf1");
    assert(!strcmp("leaf1", val["first"]));

    auto it = val.begin();
    assert(it->first == "first");
    assert(it->second == "leaf1");
    ++it;
    assert(it->first == "fourth");
    assert(it->second == 4);
    ++it;
    assert(it->first == "second");
    assert(it->second == "leaf1");
    ++it;
    assert(it == val.end());

    const Hjson::Value valConst = val;
    std::map<std::string, Hjson::Value>::const_iterator itConst = valConst.begin();
    assert(itConst->first == "first");
    assert(itConst->second == "leaf1");
    ++itConst;
    assert(itConst->first == "fourth");
    assert(itConst->second == 4);
    ++itConst;
    assert(itConst->first == "second");
    assert(itConst->second == "leaf1");
    ++itConst;
    assert(itConst == valConst.end());
  }

  {
    Hjson::Value val;
    val["first"] = "leaf1";
    char szKey[20];
    snprintf(szKey, 20, "first");
    assert(val[szKey] == "leaf1");
    char *szKey2 = szKey;
    assert(val[szKey2] == "leaf1");
  }

  {
    Hjson::Value val;

    val["one"] = "uno";
    val["two"] = "due";
    assert(val["one"] == "uno");
    val["one"].clear();
    // clear() does nothing for a string, only affects vector and map.
    assert(!val.at("one").empty());
    assert(val["two"] == "due");
    auto ptr = &val.at("two");
    assert(*ptr == "due");
    val["two"] = 2;
    assert(*ptr == 2);
    val.clear();
    assert(val.empty());
  }

  {
    Hjson::Value val;

    val.push_back(3);
    val.push_back(4);
    assert(val.size() == 2);
    auto ptr = &val[0];
    assert(*ptr == 3);
    val[0] = 5;
    assert(*ptr == 5);
    val.clear();
    assert(val.empty());
  }

  try {
    Hjson::Value val;
    val["first"] = "leaf1";
    Hjson::Value undefined = val["first"]["down1"]["down2"];
    assert(!"Did not throw error when using brackets on string Value.");
  } catch (const Hjson::type_mismatch& e) {}

  {
    const Hjson::Value val;
    Hjson::Value undefined = val["down1"]["down2"]["down3"];
    assert(undefined.type() == Hjson::Type::Undefined);
    assert(!val.defined());
  }

  {
    Hjson::Value val;
    Hjson::Value undefined = val["down1"]["down2"]["down3"];
    assert(undefined.type() == Hjson::Type::Undefined);
    // The type of val is set to Map because a MapProxy is created, no easy way
    // to avoid that.
    //assert(!val.defined());
  }

  {
    Hjson::Value val;
    val["down1"]["down2"]["down3"] = "three levels deep!";
    std::string tld = val["down1"]["down2"]["down3"];
    assert(tld == "three levels deep!");
    assert(val["down1"]["down2"]["down3"] == "three levels deep!");
  }

  {
    Hjson::Value root;
    root["one"] = 1;
    {
      Hjson::Value test1 = root["one"];
      root.erase(0);
    }
    assert(root.empty());
  }

  {
    Hjson::Value val1, val2;

    val2 = val1;
    val2["test1"] = "t1";
    std::string t1 = val1["test1"];
    // Assert that the assignment "val2 = val1" was by reference, not by value.
    assert(t1 == "t1");
    assert(val1["test1"] == "t1");
    assert(val1["test1"] == std::string("t1"));
    assert(val2["test1"] == "t1");
    assert(val2["test1"] == std::string("t1"));
  }

  {
    Hjson::Value root;
    root["key1"]["key2"]["key3"]["A"] = 4;
    Hjson::Value val2 = root["key1"]["key2"]["key3"];
    val2["B"] = 5;
    assert(root["key1"]["key2"]["key3"]["B"] == 5);
  }

  {
    int a = 0;
    char *szBrackets = new char[19];
    for (; a < 10; a++) {
      szBrackets[a] = '[';
      szBrackets[++a] = '\n';
    }
    --a;
    for (; a < 18; a++) {
      szBrackets[a] = ']';
      szBrackets[++a] = '\n';
    }
    szBrackets[18] = 0;
    auto root = Hjson::Unmarshal(szBrackets);

    Hjson::EncoderOptions opt;
    opt.indentBy = "";
    auto res = Hjson::Marshal(root, opt);

    assert(!std::strcmp(res.c_str(), szBrackets));

    delete[] szBrackets;
  }

  {
    std::ostringstream oss;
    for (int a = 0; a < 10; ++a) {
      oss << "a: {\n";
    }
    oss << "a: {}\n";
    for (int a = 0; a < 10; ++a) {
      oss << "}\n";
    }
    const std::string in = oss.str();
    Hjson::DecoderOptions decOpt;
    decOpt.comments = true;
    decOpt.whitespaceAsComments = true;
    Hjson::Value root = Hjson::Unmarshal(in);

    Hjson::EncoderOptions opt;
    opt.comments = true;
    opt.omitRootBraces = true;
    opt.indentBy = "";
    const std::string out = Hjson::Marshal(root, opt) + "\n";

    assert(out == in);
  }

  {
    Hjson::Value node;
    node["a"] = 1;
    {
      Hjson::Value root;
      root["n"] = node;
    }
    assert(node.size() == 1);
  }

  {
    Hjson::Value node;
    node["a"] = 1;
    node["a2"] = 2;
    {
      Hjson::Value node2;
      node2["b"] = node;
      node2["c"] = "alfa";
      node2["d"] = Hjson::Value(Hjson::Type::Undefined);
      {
        Hjson::Value root;
        root["n"] = node2;
      }
      assert(node2.size() == 3);
    }
    assert(node.size() == 2);
  }

  {
    Hjson::Value val;
    try {
      val[0] = 0;
      assert(!"Did not throw error when trying to assign Value to Type::Vector index that is out of bounds.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    try {
      const Hjson::Value val2;
      const auto val3 = val2[0];
      assert(!"Did not throw error when trying to access Type::Vector index that is out of bounds.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    try {
      if (val[0].empty()) {
        assert(!"Did not throw error when trying to access Type::Vector index that is out of bounds.");
      }
      assert(!"Did not throw error when trying to access Type::Vector index that is out of bounds.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    val.push_back("first");
    val.push_back(2);
    std::string f = val[0];
    Hjson::Value val2 = val[0];
    assert(val2 == std::string("first"));
    assert(val2 == "first");
    try {
      val2.push_back(0);
      assert(!"Did not throw error when trying to push_back() on Value that is not a Type::Vector.");
    } catch(const Hjson::type_mismatch& e) {}
    assert(val[1] == 2);
    assert(val[1].type() == Hjson::Type::Int64);
    val[0] = 3;
    assert(val[0] == 3);
    assert(val.size() == 2);
    try {
      val[2] = 2;
      assert(!"Did not throw error when trying to assign Value to Type::Vector index that is out of bounds.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    try {
      if (val[2].empty()) {
        assert(!"Did not throw error when trying to access Type::Vector index that is out of bounds.");
      }
      assert(!"Did not throw error when trying to access Type::Vector index that is out of bounds.");
    } catch(const Hjson::index_out_of_bounds& e) {}
  }

  {
    Hjson::Value val;
    {
      Hjson::Value val2;
      val2.push_back("first");
      val = val2[0];
    }
    assert(val == "first");
  }

  {
    Hjson::Value val;
    Hjson::Value val2 = val["åäö"];
    assert(!val2.defined());
    assert(val["åäö"].type() == Hjson::Type::Undefined);
    // Assert that the comparison didn't create an element.
    assert(val.size() == 0);
    Hjson::Value sub1, sub2;
    val["abc"] = sub1;
    val["åäö"] = sub2;
    assert(val["åäö"].type() == Hjson::Type::Undefined);
    assert(!val["åäö"].defined());
    // Assert that explicit assignment creates an element.
    assert(val.size() == 2);
    std::string generatedHjson = Hjson::Marshal(val);
    assert(generatedHjson == "{}");
    Hjson::EncoderOptions options;
    options.preserveInsertionOrder = false;
    generatedHjson = Hjson::Marshal(val, options);
    assert(generatedHjson == "{}");
    sub1["sub1"] = "abc";
    sub2["sub2"] = "åäö";
    generatedHjson = Hjson::Marshal(val);
    assert(generatedHjson == "{\n  abc: {\n    sub1: abc\n  }\n  åäö: {\n    sub2: åäö\n  }\n}");
    {
      std::stringstream ss;
      ss << val;
      assert(ss.str() == "{\n  abc: {\n    sub1: abc\n  }\n  åäö: {\n    sub2: åäö\n  }\n}");
    }
    Hjson::Value val3 = Hjson::Unmarshal(generatedHjson.c_str(), generatedHjson.size());
    assert(val3["abc"].defined());
    assert(val3["åäö"]["sub2"] == val["åäö"]["sub2"]);
    assert(val3.deep_equal(val));
    sub2["sub3"] = "sub3";
    assert(!val3.deep_equal(val));
  }

  {
    Hjson::Value val;
    if (val) {
      val.push_back(0);
    }
    assert(val.empty());
    if (!val) {
      val.push_back(0);
    }
    assert(!val.empty());
    assert(val.size() == 1);
    assert(val[0] == 0);
    if (val[0]) {
      assert(!"A 0 Value should be treated as false in boolean expressions.");
    }
    assert(!val[0].empty());
    assert(!val[0]);
    int val0 = val[0];
    assert(val0 == 0);
    double valD = val[0];
    assert(valD == 0);
    // The result of the comparison is undefined in C++11.
    // assert(val.begin() == val.end());
  }

  {
    Hjson::Value val;
    if (val.erase("key1")) {
      assert(!"Returned non-zero number when trying to do Type::Map erase on Type::Undefined Value.");
    }
    val["key1"] = "first";
    val["key2"] = "second";
    val.erase("key1");
    assert(val.size() == 1);
    assert(val["key1"].empty());
    if (val.erase("key1")) {
      assert(!"Returned non-zero number when trying to do Type::Map erase with a non-existing key.");
    }
    val.erase(std::string("key2"));
    assert(val.empty());
    if (val.erase("key1")) {
      assert(!"Returned non-zero number when trying to do Type::Map erase on an empty Type::Map.");
    }
    Hjson::Value val2("secondVal");
    try {
      val2.erase("key1");
      assert(!"Did not throw error when trying to do Type::Map erase on a STRING Value.");
    } catch(const Hjson::type_mismatch& e) {}
  }

  {
    Hjson::Value val;
    try {
      val.erase(1);
      assert(!"Did not throw error when trying to do Type::Vector erase on Type::Undefined Value.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    val.push_back("first");
    val.push_back("second");
    Hjson::Value val2;
    val2["down1"] = "third";
    val.push_back(val2);
    assert(val[2]["down1"] == "third");
    val.erase(2);
    val.erase(0);
    assert(val.size() == 1);
    try {
      val.erase(1);
      assert(!"Did not throw error when trying to do Type::Vector erase with an out-of-bounds index.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    val.erase(0);
    assert(val.empty());
    try {
      val.erase(0);
      assert(!"Did not throw error when trying to do Type::Vector erase on an empty Type::Vector.");
    } catch(const Hjson::index_out_of_bounds& e) {}
    Hjson::Value val3(3);
    try {
      val3.erase(0);
      assert(!"Did not throw error when trying to do Type::Vector erase on a Type::Double Value.");
    } catch(const Hjson::type_mismatch& e) {}
  }

  {
    Hjson::Value root = Hjson::Unmarshal("[3,4,5]", 8);
    assert(root[0] == 3);
    assert(root[1] == 4);
    assert(root[2] == 5);
    assert(root.size() == 3);
    std::string generatedHjson = Hjson::Marshal(root);
    assert(generatedHjson == "[\n  3\n  4\n  5\n]");
    Hjson::Value root2;
    root2.push_back(3);
    root2.push_back(4);
    root2.push_back(5);
    assert(root2.deep_equal(root));
  }

  {
    // The input data does not need to be zero terminated. Chars after
    // dataSize that could be part of a number must not be read.
    const char bufInt[] = {'a', ':', '1', '2'};
    Hjson::Value root = Hjson::Unmarshal(bufInt, 3);
    assert(root["a"].type() == Hjson::Type::Int64);
    assert(root["a"] == 1);

    const char bufRoot[] = {'1', '2'};
    root = Hjson::Unmarshal(bufRoot, 1);
    assert(root.type() == Hjson::Type::Int64);
    assert(root == 1);

    const char bufDouble[] = {'a', ':', '1', '.', '5', 'e', '9'};
    root = Hjson::Unmarshal(bufDouble, 5);
    assert(root["a"].type() == Hjson::Type::Double);
    assert(root["a"] == 1.5);

    const char bufExp[] = {'a', ':', '2', 'e', '1', '0', '0', '0'};
    root = Hjson::Unmarshal(bufExp, 5);
    assert(root["a"].type() == Hjson::Type::Double);
    assert(root["a"] == 20.0);
  }

  {
    Hjson::Value val1;
    Hjson::Value val2;
    assert(val1 == val2);

    val1 = 3;
    val2 = 3;
    assert(val1 == val2);

    val1 = "alpha";
    val2 = "alpha";
    assert(val1 == val2);
  }

  {
    Hjson::Value root, val(0);
    root.push_back(1.0/val);
    root.push_back(std::sqrt(-1));
    std::string generatedHjson = Hjson::Marshal(root);
    assert(generatedHjson == "[\n  null\n  null\n]");
  }

  {
    Hjson::Value val1, val2;
    assert(val1.deep_equal(val2));
    val1 = 1;
    assert(!val1.deep_equal(val2));
    val2 = 1;
    assert(val1.deep_equal(val2));
    val1 = Hjson::Value();
    val1.push_back(2);
    assert(!val1.deep_equal(val2));
    val2 = Hjson::Value();
    val2["2"] = 2;
    assert(!val1.deep_equal(val2));
    val1 = Hjson::Value(Hjson::Type::Vector);
    val2 = Hjson::Value(Hjson::Type::Vector);
    assert(val1.deep_equal(val2));
    val1 = Hjson::Value(Hjson::Type::Map);
    assert(!val1.deep_equal(val2));
    val2 = Hjson::Value(Hjson::Type::Map);
    assert(val1.deep_equal(val2));
    val1["a"] = 1;
    val2["b"] = 1;
    // Same values but different keys.
    assert(!val1.deep_equal(val2));
    val1["b"] = 1;
    val2["a"] = 1;
    // Same keys and values, but different insertion order.
    assert(val1.deep_equal(val2));
  }

  {
    // Bool, Double, Int64 and String are copy on write: changing a copy must
    // not change the original, and vice versa.
    Hjson::Value i1 = 5;
    Hjson::Value i2 = i1;
    i2 += 1;
    assert(i1 == 5 && i2 == 6);
    ++i2;
    i2++;
    --i2;
    i2--;
    i2 -= 1;
    i2 *= 3;
    i2 /= 3;
    i2 %= 4;
    i2 += 1.5;
    i2 *= 2.0;
    i2 /= 2.0;
    assert(i1 == 5 && i2 == 2);
    Hjson::Value i3 = i1;
    i1 += 10;
    assert(i1 == 15 && i3 == 5);

    Hjson::Value d1 = 1.5;
    Hjson::Value d2 = d1;
    d2 += 1;
    ++d2;
    d2++;
    --d2;
    d2--;
    d2 -= 1.0;
    d2 *= 2;
    d2 /= 4;
    assert(d1 == 1.5 && d2 == 0.75);

    Hjson::Value s1 = "abc";
    const char *szS1 = s1;
    Hjson::Value s2 = s1;
    s2 += "def";
    s2 += std::string("g");
    s2 += Hjson::Value("h");
    assert(s1 == "abc" && s2 == "abcdefgh");
    // The char pointer is still valid, the change was made in a copy.
    assert(!std::strcmp(szS1, "abc"));

    // A Value that is not shared is changed in place.
    Hjson::Value x = 1;
    x += 1;
    assert(x == 2);
    x += x;
    assert(x == 4);
    Hjson::Value y = x;
    x += y;
    assert(x == 8 && y == 4);

    // clone() of a single value.
    Hjson::Value c = i1.clone();
    c += 1;
    assert(i1 == 15 && c == 16);

    // Elements in a map or vector.
    auto root = Hjson::Unmarshal("{n: 1, s: \"a\", v: [1]}");
    Hjson::Value n = root["n"];
    n += 10;
    assert(n == 11 && root["n"] == 1);
    root["n"] += 5;
    assert(n == 11 && root["n"] == 6);
    root.at("n")++;
    assert(n == 11 && root["n"] == 7);
    Hjson::Value s = root["s"];
    root["s"] += "b";
    assert(s == "a" && root["s"] == "ab");
    Hjson::Value v0 = root["v"][0];
    root["v"][0] += 1;
    assert(v0 == 1 && root["v"][0] == 2);
    v0 -= 1;
    assert(v0 == 0 && root["v"][0] == 2);
    auto rootClone = root.clone();
    rootClone["n"] += 1;
    rootClone["v"][0] += 1;
    assert(root["n"] == 7 && root["v"][0] == 2);
    assert(rootClone["n"] == 8 && rootClone["v"][0] == 3);

    // Vector and Map are still passed by reference, and so is Undefined.
    Hjson::Value vec = root["v"];
    vec.push_back(5);
    assert(root["v"].size() == 2);
    Hjson::Value map = root;
    map["new"] = 1;
    assert(root["new"] == 1);
    Hjson::Value u1;
    Hjson::Value u2 = u1;
    u2["k"] = 1;
    assert(u1.type() == Hjson::Type::Map && u1["k"] == 1);
  }

  {
    // Empty vectors and maps must be kept by clone() and Merge().
    auto root = Hjson::Unmarshal("{a: [], b: {}, c: [[], {}], d: {e: {}}}");
    auto rootStr = Hjson::Marshal(root);
    auto rootClone = root.clone();
    assert(rootClone["a"].type() == Hjson::Type::Vector);
    assert(rootClone["b"].type() == Hjson::Type::Map);
    assert(rootClone["c"][0].type() == Hjson::Type::Vector);
    assert(rootClone["c"][1].type() == Hjson::Type::Map);
    assert(rootClone["d"]["e"].type() == Hjson::Type::Map);
    assert(rootClone.deep_equal(root));
    assert(Hjson::Marshal(rootClone) == rootStr);
    assert(Hjson::Value(Hjson::Type::Vector).clone().type() == Hjson::Type::Vector);
    assert(Hjson::Value(Hjson::Type::Map).clone().type() == Hjson::Type::Map);

    assert(Hjson::Marshal(Hjson::Merge(root, Hjson::Value())) == rootStr);
    assert(Hjson::Marshal(Hjson::Merge(Hjson::Value(Hjson::Type::Map), root)) == rootStr);
    assert(Hjson::Marshal(Hjson::Merge(root, root)) == rootStr);
    auto merged = Hjson::Merge(Hjson::Value(Hjson::Type::Map),
      Hjson::Value(Hjson::Type::Map));
    assert(merged.type() == Hjson::Type::Map);
  }

  {
    Hjson::Value val1;
    val1["first"] = 1;
    Hjson::Value val2 = val1.clone();
    val1["second"] = 2;
    assert(val2.size() == 1);
    val1["third"]["first"] = 3;
    val2 = val1.clone();
    val2["third"]["second"] = 4;
    // size() is the number of child elements, can only be > 0 for Vector or Map. 
    assert(val1["first"].size() == 0);
  }

  {
    Hjson::Value val1;
    val1["zeta"] = 1;
    val1["y"] = 2;
    val1["xerxes"]["first"] = 3;
    assert(val1[0] == 1);
    val1[0] = 99;
    assert(val1["zeta"] == 99);
    assert(val1.key(2) == "xerxes");
    val1.move(0, 3);
    assert(val1.key(0) == "y");
    assert(val1[2] == 99);
    val1.move(1, 0);
    auto str = Hjson::Marshal(val1);
    assert(str == "{\n  xerxes: {\n    first: 3\n  }\n  y: 2\n  zeta: 99\n}");
    assert(val1[0]["first"] == 3);
    assert(val1.key(1) == "y");
  }

  {
    Hjson::Value val1;
    val1.push_back(1);
    Hjson::Value val2 = val1.clone();
    val1.push_back(2);
    assert(val2.size() == 1);
    val1.push_back(val2);
    val2 = val1.clone();
    val2[2].push_back(3);
    assert(val1[2].size() == 1);
  }

  {
    std::string baseStr = R"({
  debug: false
  rect: {
    x: 0
    y: 0
    width: 800
    height: 600
  }
  path: C:/temp
  seq: [
    0
    1
    2
  ]
  scale: 3
  window: {
    x: 13
    y: 37
    width: 200
    height: 200
  }
})";
    Hjson::Value base = Hjson::Unmarshal(baseStr);

    Hjson::Value ext = Hjson::Unmarshal(R"(
{
  debug: true
  rect: {
    x: 0
    y: 0
    height: 480
  }
  path: /tmp
  seq: [
    8
    9
  ]
  otherWindow: {
    x: 17
  }
}
)");

    Hjson::Value merged = Hjson::Merge(base, ext);
    assert(merged["debug"] == true);
    assert(merged["rect"]["width"] == 800);
    assert(merged["rect"]["height"] == 480);
    assert(merged["path"] == "/tmp");
    assert(merged["seq"].size() == 2);
    assert(merged["seq"][1] == 9);
    assert(merged["scale"] == 3);
    assert(merged["window"]["y"] == 37);
    assert(merged["otherWindow"]["x"] == 17);
    // The insertion order must have been kept in the merge.
    assert(merged.key(1) == "rect");
    // The insertion order must have been kept in the clone.
    auto baseClone = base.clone();
    auto baseCloneStr = Hjson::Marshal(baseClone);
    assert(baseCloneStr == baseStr);
    Hjson::EncoderOptions options;
    options.bracesSameLine = true;
    options.preserveInsertionOrder = true;
    baseCloneStr = Hjson::Marshal(baseClone, options);
    assert(baseCloneStr == baseStr);
  }

  {
    Hjson::Value val1;
    val1.push_back(1);
    Hjson::Value val2 = val1.clone();
    val1.push_back(2);
    assert(val2.size() == 1);
    val1.push_back(val2);
    val2 = val1.clone();
    val2[2].push_back(3);
    assert(val1[2].size() == 1);
  }

  {
    std::string baseStr = R"(// base 1
debug: false # base 2
# Still base 2
extraKey: yes
// base 2.1
rect: {
// base 3
  x: 0 // base 4
  // base 5
  y: 0
# base 6
  width: 800
  /* base 7 */
  height: 600
  // base 8
}
// base 9
path: C:/temp
// base 10
seq: [
  // base 11
  0
  # base 12
  1   /* base 13 */
  2
/* base 14 */
]
// base 15
scale: 3
// base 16
window: {
    # base 17
  x: 13
  y: 37
  width: 200
  height: 200
}

// base 18


)";

    std::string extStr = R"(

/* ext 1*/

debug: true
    /* ext 2 */
rect: {
// ext 3
  x: 0
  y: 0
  height: 480
    # ext 4
} // ext 5
path: /tmp
// ext 6
seq: [
  8
  9
]
// ext 8
otherWindow: {
  x: 17
}
)";

    std::string mergedStr = R"(

/* ext 1*/

debug: true
    /* ext 2 */
rect: {
// ext 3
  x: 0
  y: 0
  height: 480
    # ext 4

# base 6
  width: 800
} // ext 5
path: /tmp
// ext 6
seq: [
  8
  9
]
// ext 8
otherWindow: {
  x: 17
}

# Still base 2
extraKey: yes
// base 15
scale: 3
// base 16
window: {
    # base 17
  x: 13
  y: 37
  width: 200
  height: 200
}

// base 18


)";

    Hjson::DecoderOptions decOpt;
    decOpt.whitespaceAsComments = true;
    Hjson::Value base = Hjson::Unmarshal(baseStr, decOpt);
    Hjson::Value ext = Hjson::Unmarshal(extStr, decOpt);
    Hjson::Value merged = Hjson::Merge(base, ext);
    assert(merged["debug"] == true);
    assert(merged["rect"]["width"] == 800);
    assert(merged["rect"]["height"] == 480);
    assert(merged["path"] == "/tmp");
    assert(merged["seq"].size() == 2);
    assert(merged["seq"][1] == 9);
    assert(merged["scale"] == 3);
    assert(merged["window"]["y"] == 37);
    assert(merged["otherWindow"]["x"] == 17);
    // The insertion order of "ext" must have been kept in the merge.
    assert(merged.key(1) == "rect");
    // The comments from "ext" must have been kept in the merge.
    assert(merged["rect"].get_comment_after() == " // ext 5");
    // The insertion order and comments must have been kept in the clone.
    auto baseClone = base.clone();
    Hjson::EncoderOptions encOpt;
    encOpt.bracesSameLine = true;
    encOpt.preserveInsertionOrder = true;
    encOpt.omitRootBraces = true;
    auto baseCloneStr = Hjson::Marshal(baseClone, encOpt);
    assert(baseCloneStr == baseStr);
    auto extClone = ext.clone();
    auto extCloneStr = Hjson::Marshal(extClone, encOpt);
    assert(extCloneStr == extStr);
    auto mergedStrResult = Hjson::Marshal(merged, encOpt);
    assert(mergedStrResult == mergedStr);
  }

  {
    auto noRootBraces = R"(alfa: a
beta: b
obj: {
  number: 1
}
arr: [
  0
  1
  2
])";

    Hjson::EncoderOptions options;
    options.bracesSameLine = true;
    options.preserveInsertionOrder = true;
    options.omitRootBraces = true;

    auto root = Hjson::Unmarshal(noRootBraces);
    auto newStr = Hjson::Marshal(root, options);
    assert(newStr == noRootBraces);
  }

  {
    auto noLineFeedAtEnd = R"(alfa: a  // cm 1
beta: a// cm 2)";

    Hjson::DecoderOptions decOpt;
    decOpt.whitespaceAsComments = true;
    auto root = Hjson::Unmarshal(noLineFeedAtEnd, decOpt);

    auto newStr = Hjson::Marshal(root);

    auto expectedStr = R"({
  alfa: a  // cm 1
beta: a// cm 2
})";

    assert(newStr == expectedStr);

    auto lineFeedAtEnd = R"(alfa: a  // cm 1
beta: a// cm 2
)";

    root = Hjson::Unmarshal(lineFeedAtEnd, decOpt);
    newStr = Hjson::Marshal(root);
    assert(newStr == expectedStr);
  }

  {
    const char *szTmp = "tmpTestFile.hjson";

    auto root1 = Hjson::UnmarshalFromFile("assets/charset_test.hjson");
    assert(!root1.empty());
    try {
      root1 = Hjson::UnmarshalFromFile("does_not_exist");
      assert(!"Did not throw error for trying to open non-existing file");
    } catch(const Hjson::file_error& e) {}

    Hjson::MarshalToFile(root1, szTmp);
    try {
      Hjson::MarshalToFile(root1, "");
      assert(!"Did not throw error for trying to write to invalid filename");
    } catch(const Hjson::file_error& e) {}

    auto root2 = Hjson::UnmarshalFromFile(szTmp);
    assert(root2.deep_equal(root1));
    std::remove(szTmp);
  }

  {
    // A UTF-8 byte order mark (BOM) at the start of the input is ignored.
    const std::string bom = "\xef\xbb\xbf";

    auto root = Hjson::Unmarshal(bom + "a: 1\nb: 2");
    assert(root.size() == 2);
    assert(root.key(0) == "a");
    assert(root["a"] == 1);
    root = Hjson::Unmarshal(bom + "{a: 1}");
    assert(root.type() == Hjson::Type::Map && root["a"] == 1);
    root = Hjson::Unmarshal(bom + "{\n  a: 1\n}");
    assert(root.type() == Hjson::Type::Map && root["a"] == 1);
    root = Hjson::Unmarshal(bom + "[1, 2]");
    assert(root.type() == Hjson::Type::Vector && root.size() == 2);
    root = Hjson::Unmarshal(bom + "5");
    assert(root.type() == Hjson::Type::Int64 && root == 5);
    root = Hjson::Unmarshal(bom + "\"text\"");
    assert(root == "text");
    root = Hjson::Unmarshal(bom);
    assert(root.deep_equal(Hjson::Unmarshal("")));
    root = Hjson::Unmarshal((bom + "a: 1").c_str());
    assert(root["a"] == 1);

    // The BOM must not end up in comments, and is not written by Marshal.
    Hjson::DecoderOptions decOpt;
    decOpt.whitespaceAsComments = true;
    Hjson::EncoderOptions encOpt;
    encOpt.omitRootBraces = true;
    const std::string commented = "# config\na: 1\nb: 2";
    root = Hjson::Unmarshal(bom + commented, decOpt);
    assert(Hjson::Marshal(root, encOpt) == commented);

    // Error positions are the same as without the BOM.
    const std::string bad = "a: 1\nb c: 2";
    std::string errNoBom, errBom;
    try {
      Hjson::Unmarshal(bad);
      assert(!"Did not throw error for key containing whitespace");
    } catch (const Hjson::syntax_error& e) {
      errNoBom = e.what();
    }
    try {
      Hjson::Unmarshal(bom + bad);
      assert(!"Did not throw error for key containing whitespace");
    } catch (const Hjson::syntax_error& e) {
      errBom = e.what();
    }
    assert(errNoBom.find("line 2") != std::string::npos);
    assert(errBom == errNoBom);

    // Only a BOM at the very start is ignored. U+FEFF anywhere else is data.
    root = Hjson::Unmarshal(bom + bom + "a: 1");
    assert(root.key(0) == bom + "a");
    root = Hjson::Unmarshal("a: x" + bom);
    assert(root["a"] == "x" + bom);

    // From a file and from a stream.
    const char *szTmp = "tmpTestFileBom.hjson";
    {
      std::ofstream outFile(szTmp, std::ofstream::binary);
      outFile << bom << "a: 1\r\nb: 2\r\n";
    }
    root = Hjson::UnmarshalFromFile(szTmp);
    std::remove(szTmp);
    assert(root.key(0) == "a" && root["a"] == 1 && root["b"] == 2);
    std::stringstream ss(bom + "a: 1");
    Hjson::Value streamRoot;
    ss >> streamRoot;
    assert(streamRoot.key(0) == "a" && streamRoot["a"] == 1);
  }

  {
    // Input starting with a UTF-16 or UTF-32 BOM causes a syntax error.
    const struct {
      std::string input;
      const char *encoding;
    } cases[] = {
      {std::string("\xff\xfe" "a\0:\0 \0" "1\0", 10), "UTF-16LE"},
      {std::string("\xfe\xff\0a\0:\0 \0" "1", 10), "UTF-16BE"},
      {std::string("\xff\xfe\0\0" "a\0\0\0", 8), "UTF-32LE"},
      {std::string("\0\0\xfe\xff\0\0\0" "a", 8), "UTF-32BE"},
      {std::string("\xff\xfe", 2), "UTF-16LE"},
    };
    for (const auto& c : cases) {
      try {
        Hjson::Unmarshal(c.input);
        assert(!"Did not throw error for UTF-16 or UTF-32 input");
      } catch (const Hjson::syntax_error& e) {
        assert(std::string(e.what()).find(c.encoding) != std::string::npos);
      }
    }
  }

  {
    const char *szTmp = "tmpTestFile.hjson";
    Hjson::DecoderOptions decOpt;
    Hjson::EncoderOptions encOpt;

    decOpt.comments = true;
    encOpt.comments = true;

    auto root1 = Hjson::UnmarshalFromFile("assets/comments6_test.hjson", decOpt);
    assert(!root1.empty());

    Hjson::MarshalToFile(root1, szTmp, encOpt);
    auto root2 = Hjson::UnmarshalFromFile(szTmp, decOpt);
    assert(root2.deep_equal(root1));
    assert(root2.get_comment_after() == root1.get_comment_after());
    std::remove(szTmp);
  }

  {
    Hjson::Value val1(1), val2(2);

    assert(val1.get_comment_after() == "");

    val1.set_comment_after("after1");
    val2.set_comment_after("after2");

    val1 = val2;
    assert(val1.get_comment_after() == "after1");
    val1 = 3;
    assert(val1.get_comment_after() == "after1");
    assert(val2.get_comment_after() == "after2");

    Hjson::Value val3;
    val3["one"] = val1;
    val3["one"].set_comment_after("afterOne");
    val3["one"] = val2;
    assert(val3["one"].get_comment_after() == "afterOne");
    assert(val2.get_comment_after() == "after2");
    val2 = val3["one"];
    assert(val2.get_comment_after() == "after2");

    auto fnValOne = [](const Hjson::Value& val) {
      return val;
    };

    Hjson::Value val4 = fnValOne(val1);
    // val4 was created, should get the comments.
    assert(val4.get_comment_after() == "after1");

    val4 = fnValOne(val2);
    // val4 already existed, should not get new comments.
    assert(val4.get_comment_after() == "after1");

    auto fnValTwo = [](Hjson::Value val) {
      return val;
    };

    Hjson::Value val5 = fnValTwo(val1);
    // val5 was created, should get the comments.
    assert(val5.get_comment_after() == "after1");

    val5 = fnValTwo(val2);
    // val5 already existed, should not get new comments.
    assert(val5.get_comment_after() == "after1");

    Hjson::Value val6 = val1;
    // val6 was created, should get the comments.
    assert(val6.get_comment_after() == "after1");

    val6 = val2;
    // val6 already existed, should not get new comments.
    assert(val6.get_comment_after() == "after1");

    Hjson::Value val7;
    val7.push_back(val1);
    assert(val7[0].get_comment_after() == "after1");
    val7[0] = val2;
    assert(val7[0].get_comment_after() == "after1");

    val1.clear_comments();
    assert(val1.get_comment_after() == "");
    assert(val6.get_comment_after() == "after1");
    assert(val7[0].get_comment_after() == "after1");

    val5.set_comment_after("after5");
    assert(val6.get_comment_after() == "after1");
    assert(val7[0].get_comment_after() == "after1");

    val1.set_comments(val3["one"]);
    assert(val1.get_comment_after() == "afterOne");

    val3["one"].set_comment_after("after3");
    assert(val1.get_comment_after() == "afterOne");

    val1.set_comments(val2);
    val2.set_comment_after("afterTwo");
    assert(val1.get_comment_after() == "after2");

    Hjson::Value val8;
    val1.set_comments(val8);
    assert(val1.get_comment_after() == "");

    Hjson::Value val9;
    val8.set_comments(val9);
    assert(val8.get_comment_after() == "");
  }

  {
    Hjson::Value rootA;
    rootA["one"] = "uno";
    rootA["one"].set_comment_after("afterOne");

    {
      Hjson::Value val1 = rootA["one"];
      rootA["one"].set_comment_after("afterTwo");
      assert(rootA["one"].get_comment_after() == "afterTwo");
      assert(val1.get_comment_after() == "afterOne");

      Hjson::Value val2(rootA["one"]);
      rootA["one"].set_comment_after("afterThree");
      assert(rootA["one"].get_comment_after() == "afterThree");
      assert(val2.get_comment_after() == "afterTwo");

      // Comments are not changed in this assignment, val2 is not undefined.
      val2 = rootA["one"];
      rootA["one"].set_comment_after("afterFour");
      assert(rootA["one"].get_comment_after() == "afterFour");
      assert(val2.get_comment_after() == "afterTwo");
    }

    assert(rootA["one"].get_comment_after() == "afterFour");
  }

  {
    Hjson::Value root(Hjson::Type::Map);
    root.set_comment_inside("\n  // comment inside\n");
    root["one"] = 1;
    root["one"].set_comment_after(" # afterOne");
    root["two"] = 2;
    root["twoB"] = "2b";
    root["twoC"] = "2c";
    root["twoC"].set_comment_key("\n  // key comment for 2c\n  ");
    root["three"] = 3;
    root["three"].set_comment_before("\n  # beforeThree\n  ");
    root["three"] = 3; // Should not remove the comment
    root["three"].set_comment_after("\n  # final comment\n");
    Hjson::EncoderOptions opt;
    opt.separator = true;
    auto str = Hjson::Marshal(root, opt);
    assert(str == R"({
  // comment inside
  one: 1, # afterOne
  two: 2,
  twoB: "2b",
  twoC:
  // key comment for 2c
  "2c",
  # beforeThree
  three: 3
  # final comment
})");
  }

  {
    Hjson::Value root(Hjson::Type::Vector);
    root.set_comment_inside("\n  // comment inside\n");
    root.push_back(1);
    root[0].set_comment_after(" # afterOne");
    root.push_back(2);
    root.push_back("2b");
    root.push_back("2c");
    root[3].set_comment_key("\n  // key comment for 2c\n  ");
    root.push_back(3);
    root[4].set_comment_before("\n  # beforeThree\n  ");
    root[4] = 3; // Should not remove the comment
    root[4].set_comment_after("\n  # final comment\n");
    Hjson::EncoderOptions opt;
    opt.separator = true;
    auto str = Hjson::Marshal(root, opt);
    assert(str == R"([
  // comment inside
  1, # afterOne
  2,
  "2b",
  // key comment for 2c
  "2c",
  # beforeThree
  3
  # final comment
])");
  }

  {
    auto txt = R"([ 0, 1, 'c', 3, /*4, 5,*/ 6, 'h', /*'i', */'j', 'k' ])";

    Hjson::DecoderOptions decOpt;
    decOpt.whitespaceAsComments = true;
    auto root = Hjson::Unmarshal(txt, decOpt);

    Hjson::EncoderOptions encOpt;
    encOpt.separator = true;
    auto newStr = Hjson::Marshal(root, encOpt);

    auto expectedStr = R"([ 0, 1, "c", 3, /*4, 5,*/ 6, "h", /*'i', */"j", "k" ])";
    assert(newStr == expectedStr);

    encOpt.separator = false;
    newStr = Hjson::Marshal(root, encOpt);

    expectedStr = R"([
   0
   1
   c
   3
   /*4, 5,*/ 6
   h
   /*'i', */j
   k 
])";
    assert(newStr == expectedStr);

    decOpt.whitespaceAsComments = false;
    root = Hjson::Unmarshal(txt, decOpt);
    newStr = Hjson::Marshal(root, encOpt);

    expectedStr = R"([
  0
  1
  c
  3
   /*4, 5,*/ 6
  h
   /*'i', */j
  k
])";
    assert(newStr == expectedStr);

    encOpt.separator = true;
    newStr = Hjson::Marshal(root, encOpt);

    expectedStr = R"([
  0,
  1,
  "c",
  3, /*4, 5,*/ 6,
  "h", /*'i', */"j",
  "k"
])";
    assert(newStr == expectedStr);
  }

  {
    auto txt = R"({ k1: 0, k2:1, k3: 'c', k4: 3, /*k5:4, k6 : 5,*/ k7 : 6, k8:'h', /*k9:'i', */k10:'j', k11 : 'k' })";

    Hjson::DecoderOptions decOpt;
    decOpt.whitespaceAsComments = true;
    auto root = Hjson::Unmarshal(txt, decOpt);

    Hjson::EncoderOptions encOpt;
    encOpt.separator = true;
    auto newStr = Hjson::Marshal(root, encOpt);

    auto expectedStr = R"({ k1: 0, k2: 1, k3: "c", k4: 3, /*k5:4, k6 : 5,*/ k7: 6, k8: "h", /*k9:'i', */k10: "j", k11: "k" })";
    assert(newStr == expectedStr);

    encOpt.separator = false;
    newStr = Hjson::Marshal(root, encOpt);

    expectedStr = R"({ k1: 0
   k2: 1
   k3: c
   k4: 3
   /*k5:4, k6 : 5,*/ k7: 6
   k8: h
   /*k9:'i', */k10: j
   k11: k 
})";
    assert(newStr == expectedStr);

    decOpt.whitespaceAsComments = false;
    root = Hjson::Unmarshal(txt, decOpt);
    newStr = Hjson::Marshal(root, encOpt);

    expectedStr = R"({
  k1: 0
  k2: 1
  k3: c
  k4: 3
   /*k5:4, k6 : 5,*/ k7: 6
  k8: h
   /*k9:'i', */k10: j
  k11: k
})";
    assert(newStr == expectedStr);

    encOpt.separator = true;
    newStr = Hjson::Marshal(root, encOpt);

    expectedStr = R"({
  k1: 0,
  k2: 1,
  k3: "c",
  k4: 3, /*k5:4, k6 : 5,*/ k7: 6,
  k8: "h", /*k9:'i', */k10: "j",
  k11: "k"
})";
    assert(newStr == expectedStr);
  }

  {
    Hjson::Value val("");
    val.set_comment_key("// key comment\n");
    val.set_comment_after("\n# comment after");
    auto str = Hjson::Marshal(val);
    assert(str == R"(// key comment
""
# comment after)");
  }

  {
    Hjson::Value val("");
    val.set_comment_key("// key comment\n");
    val.set_comment_before("\n# comment before\n");
    val.set_comment_inside("/* comment inside */");
    auto str = Hjson::Marshal(val);
    assert(str == R"(
# comment before
// key comment
"")");
  }

  {
    std::string str = R"(

 [

awfoen
3
   # comment
{
  a: a
   b:   b
  #yes
 c: "c" // c-comment
}
[
1
2
]
]
)";
    Hjson::DecoderOptions decOpt;
    decOpt.whitespaceAsComments = true;
    auto root = Hjson::Unmarshal(str, decOpt);
    auto str2 = Hjson::Marshal(root);
    assert(str2 == str);
  }

  {
    auto str1 = R"(#comment a
alfa: "a"
beta: "b")";

    auto strPlain = R"({#comment a
alfa: a
  beta: b
})";

    Hjson::DecoderOptions decOpt;
    decOpt.comments = true;
    auto root = Hjson::Unmarshal(str1, decOpt);
    std::ostringstream oss;
    Hjson::EncoderOptions encOpt;
    encOpt.quoteAlways = true;
    encOpt.omitRootBraces = true;
    oss << Hjson::StreamEncoder(root, encOpt);
    auto str2 = oss.str();
    assert(str2 == str1);
    oss.str("");
    oss << root;
    str2 = oss.str();
    assert(str2 == strPlain);
    Hjson::Value root2;
    std::stringstream ss(str1);
    ss >> root2;
    assert(root2.deep_equal(root));
    ss.str(str1);
    ss >> Hjson::StreamDecoder(root2, decOpt);
    assert(root2.deep_equal(root));
    str2 = Hjson::Marshal(root2, encOpt);
    assert(str2 == str1);
    Hjson::StreamEncoder se(root, encOpt);
    oss.str("");
    oss << se;
    str2 = oss.str();
    assert(str2 == str1);
    Hjson::StreamDecoder sd(root2, decOpt);
    ss.str(str1);
    ss >> sd;
    assert(root2.deep_equal(root));
  }

  {
    // Writing \u escapes must neither depend on nor change the format flags
    // of the caller's stream.
    Hjson::Value root;
    root["k"] = std::string("a\x01" "b\x7f" "c\xef\xbb\xbf" "d");
    const std::string expected = "{\n  k: \"a\\u0001b\\u007fc\\ufeffd\"\n} 255 ab";
    std::ostringstream oss;
    oss << root << " " << 255 << " " << std::setw(2) << "ab";
    assert(oss.str() == expected);
    oss.str("");
    oss << std::left << std::uppercase << std::showbase << std::setfill('x') <<
      root << " " << std::dec << 255 << " " << std::setw(2) << "ab";
    assert(oss.str() == expected);
    oss.str("");
    oss.flags(std::ios::dec);
    oss.fill(' ');
    const auto flagsBefore = oss.flags();
    oss << Hjson::StreamEncoder(root, Hjson::EncoderOptions());
    assert(oss.flags() == flagsBefore);
    assert(oss.fill() == ' ');
    oss << " " << 255 << " ab";
    assert(oss.str() == expected);
  }

  {
    std::string str = R"(
key: val1
key: val2
)";
    auto root = Hjson::Unmarshal(str);
    try {
      Hjson::DecoderOptions decOpt;
      decOpt.duplicateKeyException = true;
      root = Hjson::Unmarshal(str, decOpt);
      assert(!"Did not throw error for duplicate key");
    } catch(const Hjson::syntax_error& e) {}
  }

  {
    auto root = Hjson::Unmarshal("");
    assert(Hjson::Marshal(root) == "{}");
  }

  {
    std::string str = R"(
key1:)";
    auto root = Hjson::Unmarshal(str);
    assert(root == "key1:");
  }

  {
    std::string str = R"(
key1: val1
key2:)";
    try {
      auto root = Hjson::Unmarshal(str);
      assert(!"Did not throw error for missing value after key");
    } catch(const Hjson::syntax_error& e) {}
  }

  {
    std::string str = R"(
{key1:)";
    try {
      auto root = Hjson::Unmarshal(str);
      assert(!"Did not throw error for missing value after key");
    } catch(const Hjson::syntax_error& e) {}
  }

  {
    std::string str = R"(
[1,)";
    try {
      auto root = Hjson::Unmarshal(str);
      assert(!"Did not throw error for missing value in array");
    } catch(const Hjson::syntax_error& e) {}
  }

  {
    // Doubles written with an exponent get no ".0" suffix, and are read back
    // as the same doubles.
    double values[] = {1e21, -1e22, 1e-7, 2.5e-10};
    for (auto d : values) {
      Hjson::Value val(d);
      auto str = val.to_string();
      assert(str.find('e') != std::string::npos);
      assert(str.find(".0") == std::string::npos);
      auto root = Hjson::Unmarshal(Hjson::Marshal(val));
      assert(root.type() == Hjson::Type::Double);
      assert(root.to_double() == d);
      root = Hjson::Unmarshal("[" + Hjson::MarshalJson(val) + "]");
      assert(root[0].type() == Hjson::Type::Double);
      assert(root[0].to_double() == d);
    }
    assert(Hjson::Value(1e21).to_string() == "1e+21");
    assert(Hjson::Value(100.0).to_string() == "100.0");
  }

  {
    // A decimal point must be followed by at least one digit, otherwise the
    // value is a quoteless string.
    std::string values[] = {"1.", "1.e2", "-1.", "1.e", "0.", "1.E+5"};
    for (const auto& str : values) {
      auto root = Hjson::Unmarshal("{\n  k: " + str + "\n  a: [\n    " + str + "\n  ]\n}");
      assert(root["k"].type() == Hjson::Type::String);
      assert(root["k"] == str);
      assert(root["a"][0] == str);
      // Written without quotes, and read back as the same string.
      Hjson::Value val;
      val["k"] = str;
      auto out = Hjson::Marshal(val);
      assert(out == "{\n  k: " + str + "\n}");
      assert(Hjson::Unmarshal(out)["k"] == str);
    }
    auto root = Hjson::Unmarshal("{\n  a: 1.5\n  b: -0.5e2\n  c: 1.0\n}");
    assert(root["a"].type() == Hjson::Type::Double && root["a"] == 1.5);
    assert(root["b"].type() == Hjson::Type::Double && root["b"] == -50.0);
    assert(root["c"].type() == Hjson::Type::Double && root["c"] == 1.0);
  }

  {
    // Strings containing \r cannot be written as multiline strings (parsers
    // ignore \r in those), but must still be read back unchanged.
    std::string values[] = {"a\r\nb", "a\rb", "a\r", "\r", "\r\n",
      "line 1\r\nline 2\r\n", "a\\b\r\nc", "\r\n\r\n"};
    for (const auto& str : values) {
      Hjson::Value val;
      val["key"] = str;
      val["vec"].push_back(str);
      auto out = Hjson::Marshal(val);
      assert(out.find("'''") == std::string::npos);
      auto root = Hjson::Unmarshal(out);
      assert(root["key"] == str);
      assert(root["vec"][0] == str);
      root = Hjson::Unmarshal(Hjson::Marshal(Hjson::Value(str)));
      assert(root == str);
    }
    // Strings with \n but no \r are still written as multiline strings.
    Hjson::Value val;
    val["key"] = "line 1\nline 2";
    auto out = Hjson::Marshal(val);
    assert(out.find("'''") != std::string::npos);
    assert(Hjson::Unmarshal(out)["key"] == "line 1\nline 2");
  }

#if !defined(HJSON_USE_CHARCONV) || !HJSON_USE_CHARCONV
  {
    double a = 0.1 + 0.2;
    auto out = Hjson::Marshal(a);
    // Would not be true if 17 significant digits were used instead of 15.
    assert(out == "0.3");
  }
#endif

  {
    // Long strings must not cause a stack overflow when deciding how they
    // should be encoded (the std::regex implementation that was used before
    // overflowed for these strings, at around 10000 characters on Windows).
    const size_t n = 200000;
    std::string values[] = {
      // Starts with a keyword followed by a comma, so must be quoted.
      "true," + std::string(n, 'x'),
      // Only whitespace, so cannot be a multiline string.
      std::string(n, ' ') + "\n",
    };
    for (const auto& str : values) {
      Hjson::Value val;
      val["key"] = str;
      auto root = Hjson::Unmarshal(Hjson::Marshal(val));
      assert(root["key"] == str);
    }
  }

  {
    // A Value that contains itself cannot be marshalled, cloned or merged,
    // but can be compared.
    Hjson::Value map1;
    map1["a"] = 1;
    map1["self"] = map1;
    assert(map1["self"]["self"]["a"] == 1);

    // Contains itself through a vector and a map.
    Hjson::Value vec, map2;
    vec.push_back(1);
    map2["v"] = vec;
    vec.push_back(map2);

    // Contains itself further down.
    Hjson::Value map3;
    map3["b"]["c"] = map3;

    Hjson::Value cyclic[] = {map1, vec, map2, map3};
    for (const auto& val : cyclic) {
      assert(_throwsCircularReference([&]() { Hjson::Marshal(val); }));
      assert(_throwsCircularReference([&]() { Hjson::MarshalJson(val); }));
      assert(_throwsCircularReference([&]() {
        std::ostringstream oss;
        oss << val;
      }));
      assert(_throwsCircularReference([&]() { val.clone(); }));
      assert(_throwsCircularReference([&]() { Hjson::Merge(val, Hjson::Value()); }));
      assert(_throwsCircularReference([&]() { Hjson::Merge(Hjson::Value(), val); }));
      assert(_throwsCircularReference([&]() { Hjson::Merge(val, val); }));
      assert(val.deep_equal(val));
    }
    // The other Values in the vector are not affected.
    Hjson::Value withCyclic;
    withCyclic.push_back(1);
    withCyclic.push_back(map1);
    assert(_throwsCircularReference([&]() { Hjson::Marshal(withCyclic); }));
    assert(_throwsCircularReference([&]() { withCyclic.clone(); }));

    // deep_equal() compares the trees, even if they contain themselves.
    Hjson::Value same, different;
    same["a"] = 1;
    same["self"] = same;
    different["a"] = 2;
    different["self"] = different;
    assert(map1.deep_equal(same));
    assert(same.deep_equal(map1));
    assert(!map1.deep_equal(different));
    assert(!map1.deep_equal(map2));

    // A tree that contains itself far down (deeper than where deep_equal()
    // starts to keep track of the path).
    auto makeChain = [](int value) {
      Hjson::Value root, cur = root, back;
      for (int i = 0; i < 100; i++) {
        if (i == 80) {
          back = cur;
        }
        cur["next"]["i"] = i;
        cur = cur["next"];
      }
      cur["value"] = value;
      cur["back"] = back;
      return root;
    };
    Hjson::Value chain1 = makeChain(1), chain2 = makeChain(1), chain3 = makeChain(2);
    assert(chain1.deep_equal(chain2));
    assert(!chain1.deep_equal(chain3));
    assert(_throwsCircularReference([&]() { Hjson::Marshal(chain1); }));
    assert(_throwsCircularReference([&]() { chain1.clone(); }));
    assert(_throwsCircularReference([&]() { Hjson::Merge(chain1, chain2); }));
    for (auto chain : {chain1, chain2, chain3}) {
      Hjson::Value cur = chain;
      while (cur["next"].defined()) {
        cur = cur["next"];
      }
      cur.erase("back");
    }

    // Merging is possible if the part of "base" that contains itself is
    // replaced by "ext".
    Hjson::Value ext;
    ext["self"] = 2;
    Hjson::Value merged = Hjson::Merge(map1, ext);
    assert(Hjson::Marshal(merged) == "{\n  self: 2\n  a: 1\n}");
    Hjson::Value ext2;
    ext2["self"]["self"] = 3;
    merged = Hjson::Merge(map1, ext2);
    assert(Hjson::Marshal(merged) == "{\n  self: {\n    self: 3\n    a: 1\n  }\n  a: 1\n}");

    // The same vector or map can occur several times in a tree, as long as
    // it does not contain itself.
    Hjson::Value shared;
    shared["x"].push_back(1);
    Hjson::Value root;
    root["a"] = shared;
    root["b"] = shared;
    root["v"].push_back(shared);
    root["v"].push_back(shared);
    root["v"].push_back(root["a"]["x"]);
    const std::string expected = "{\n  a: {\n    x: [\n      1\n    ]\n  }\n"
      "  b: {\n    x: [\n      1\n    ]\n  }\n  v: [\n    {\n      x: [\n"
      "        1\n      ]\n    }\n    {\n      x: [\n        1\n      ]\n"
      "    }\n    [\n      1\n    ]\n  ]\n}";
    assert(Hjson::Marshal(root) == expected);
    Hjson::Value rootClone = root.clone();
    assert(Hjson::Marshal(rootClone) == expected);
    assert(rootClone.deep_equal(root));
    // The clone does not share anything.
    rootClone["a"]["x"].push_back(2);
    assert(rootClone["b"]["x"].size() == 1);
    assert(root["a"]["x"].size() == 1);
    assert(Hjson::Marshal(Hjson::Merge(root, root)) == expected);

    // Break the cycles, otherwise the Values are never deleted.
    map1.erase("self");
    vec.erase(1);
    map3.erase("b");
    same.erase("self");
    different.erase("self");
  }

  {
    const std::pair<const char*, const char*> errorTests[] = {
      // The column of the first character on the first line is 1.
      {"{:}", "Found ':' but no key name (for an empty key name use quotes) at line 1,2 >>> {:}"},
      {"\n{:}", "Found ':' but no key name (for an empty key name use quotes) at line 2,2 >>> {:}"},
      {"/* abc", "Unterminated block comment at line 1,1 >>> /* abc"},
      // An unterminated block comment is reported for every kind of root value,
      // also when the input could be read as a quoteless string.
      {"3 /*", "Unterminated block comment at line 1,3 >>> 3 /*"},
      {"a: 1 /* x", "Unterminated block comment at line 1,6 >>> a: 1 /* x"},
      {"a: b\nc: 1 /*", "Unterminated block comment at line 2,6 >>> c: 1 /*"},
      {"[1, 2 /*", "Unterminated block comment at line 1,7 >>> [1, 2 /*"},
    };
    for (const auto& test : errorTests) {
      std::string what;
      try {
        Hjson::Unmarshal(test.first);
      } catch (const Hjson::syntax_error& e) {
        what = e.what();
      }
      assert(what == test.second);
    }
  }
}
