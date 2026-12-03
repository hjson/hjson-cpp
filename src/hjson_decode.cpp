#include "hjson.h"
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <limits>


namespace Hjson {


enum class ParseState {
  ValueBegin,
  ValueEnd,
  VectorBegin,
  VectorElemEnd,
  MapBegin,
  MapElemBegin,
  MapElemEnd,
};


class CommentInfo {
public:
  CommentInfo() : hasComment(false), cmStart(0), cmEnd(0) {}

  bool hasComment;
  // cmStart is the first char of the key, cmEnd is the first char after the key.
  int cmStart, cmEnd;
};


class DecodeParent {
public:
  Value val;
  CommentInfo ciBefore, ciKey, ciElemBefore, ciElemExtra;
  std::string key;
};


// The maximum size in bytes of the input to the parser. The parser stores
// positions in int variables, and moves a few positions past the end of the
// input, so leave a small margin below INT_MAX.
static const size_t _maxInputSize = std::numeric_limits<int>::max() - 16;


class Parser {
public:
  const unsigned char *data;
  size_t dataSize;
  int indexNext;
  unsigned char ch;
  bool withoutBraces;
  DecoderOptions opt;
  std::vector<ParseState> vState;
  std::vector<DecodeParent> vParent;
  // True if an unterminated block comment has been found.
  bool unterminatedComment;
};


bool tryParseNumber(Value *pNumber, const char *text, size_t textSize, bool stopAtNext);


static inline void _setComment(Value& val, void (Value::*fp)(const std::string&),
  Parser *p, const CommentInfo& ci)
{
  if (ci.hasComment) {
    (val.*fp)(std::string(p->data + ci.cmStart, p->data + ci.cmEnd));
  }
}


static inline void _setComment(Value& val, void (Value::*fp)(const std::string&),
  Parser *p, const CommentInfo& ciA, const CommentInfo& ciB)
{
  if (ciA.hasComment && ciB.hasComment) {
    (val.*fp)(std::string(p->data + ciA.cmStart, p->data + ciA.cmEnd) +
      std::string(p->data + ciB.cmStart, p->data + ciB.cmEnd));
  } else if (!ciA.hasComment && !ciB.hasComment) {
    (val.*fp)("");
  } else {
    _setComment(val, fp, p, ciA);
    _setComment(val, fp, p, ciB);
  }
}


static bool _next(Parser *p) {
  // get the next character.
  if (p->indexNext < p->dataSize) {
    p->ch = p->data[p->indexNext++];
    return true;
  }

  ++p->indexNext;
  p->ch = 0;

  return false;
}


static bool _prev(Parser *p) {
  // get the previous character.
  if (p->indexNext > 1) {
    p->ch = p->data[p->indexNext-- - 2];
    return true;
  }

  return false;
}


static void _resetAt(Parser *p) {
  p->indexNext = 0;
  _next(p);
}


static bool _isPunctuatorChar(char c) {
  return c == '{' || c == '}' || c == '[' || c == ']' || c == ',' || c == ':';
}


static std::string _errAt(Parser *p, const std::string& message) {
  if (p->dataSize && p->indexNext <= p->dataSize) {
    size_t decoderIndex = std::max(static_cast<size_t>(1), std::min(p->dataSize,
      static_cast<size_t>(p->indexNext))) - 1;
    // The column of the first character on a line is 1.
    size_t i = decoderIndex + 1, col = 0, line = 1;

    for (; i > 0 && p->data[i - 1] != '\n'; i--) {
      col++;
    }

    const size_t lineStart = i;

    for (; i > 0; i--) {
      if (p->data[i - 1] == '\n') {
        line++;
      }
    }

    size_t samEnd = std::min((size_t)20, p->dataSize - lineStart);

    return message + " at line " + std::to_string(line) + "," +
      std::to_string(col) + " >>> " + std::string((char*)p->data + lineStart, samEnd);
  } else {
    return message;
  }
}


static unsigned char _peek(Parser *p, int offs) {
  int pos = p->indexNext + offs;

  if (pos >= 0 && pos < p->dataSize) {
    return p->data[pos];
  }

  return 0;
}


static unsigned char _escapee(unsigned char c) {
  switch (c)
  {
  case '"':
  case '\'':
  case '\\':
  case '/':
    return c;
  case 'b':
    return '\b';
  case 'f':
    return '\f';
  case 'n':
    return '\n';
  case 'r':
    return '\r';
  case 't':
    return '\t';
  }

  return 0;
}


// Parse a multiline string value.
static std::string _readMLString(Parser *p) {
  // Store the string in a new vector, because the length of it might be
  // different than the length in the input data.
  std::vector<char> res;
  int triple = 0;

  // we are at ''' +1 - get indent
  int indent = 0;

  for (;;) {
    auto c = _peek(p, -indent - 5);
    if (c == 0 || c == '\n') {
      break;
    }
    indent++;
  }

  auto skipIndent = [&]() {
    auto skip = indent;
    while (p->ch > 0 && p->ch <= ' ' && p->ch != '\n' && skip > 0) {
      skip--;
      _next(p);
    }
  };

  // skip white/to (newline)
  while (p->ch > 0 && p->ch <= ' ' && p->ch != '\n') {
    _next(p);
  }
  if (p->ch == '\n') {
    _next(p);
    skipIndent();
  }

  // When parsing multiline string values, we must look for ' characters.
  bool lastLf = false;
  for (;;) {
    if (p->ch == 0) {
      throw syntax_error(_errAt(p, "Bad multiline string"));
    } else if (p->ch == '\'') {
      triple++;
      _next(p);
      if (triple == 3) {
        auto sres = res.data();
        if (lastLf) {
          return std::string(sres, res.size() - 1); // remove last EOL
        }
        return std::string(sres, res.size());
      }
      continue;
    } else {
      while (triple > 0) {
        res.push_back('\'');
        triple--;
        lastLf = false;
      }
    }
    if (p->ch == '\n') {
      res.push_back('\n');
      lastLf = true;
      _next(p);
      skipIndent();
    } else {
      if (p->ch != '\r') {
        res.push_back(p->ch);
        lastLf = false;
      }
      _next(p);
    }
  }
}


static void _toUtf8(Parser *p, std::vector<char> &res, uint32_t uIn) {
  if (uIn < 0x80) {
    res.push_back(uIn);
  } else if (uIn < 0x800) {
    res.push_back(0xc0 | ((uIn >> 6) & 0x1f));
    res.push_back(0x80 | (uIn & 0x3f));
  } else if (uIn < 0x10000) {
    res.push_back(0xe0 | ((uIn >> 12) & 0xf));
    res.push_back(0x80 | ((uIn >> 6) & 0x3f));
    res.push_back(0x80 | (uIn & 0x3f));
  } else if (uIn < 0x110000) {
    res.push_back(0xf0 | ((uIn >> 18) & 0x7));
    res.push_back(0x80 | ((uIn >> 12) & 0x3f));
    res.push_back(0x80 | ((uIn >> 6) & 0x3f));
    res.push_back(0x80 | (uIn & 0x3f));
  } else {
    throw syntax_error(_errAt(p, "Invalid unicode code point"));
  }
}


// Read the four hex digits of a \u escape. The caller has already consumed
// the 'u'.
static uint32_t _readHex4(Parser *p) {
  uint32_t uffff = 0;

  for (int i = 0; i < 4; i++) {
    _next(p);
    unsigned char hex;
    if (p->ch >= '0' && p->ch <= '9') {
      hex = p->ch - '0';
    } else if (p->ch >= 'a' && p->ch <= 'f') {
      hex = p->ch - 'a' + 0xa;
    } else if (p->ch >= 'A' && p->ch <= 'F') {
      hex = p->ch - 'A' + 0xa;
    } else {
      throw syntax_error(_errAt(p, std::string("Bad \\u char ") + (char)p->ch));
    }
    uffff = uffff * 16 + hex;
  }

  return uffff;
}


// Parse a string value.
// callers make sure that (ch === '"' || ch === "'")
// When parsing for string values, we must look for " and \ characters.
static std::string _readString(Parser *p, bool allowML) {
  // Store the string in a new vector, because the length of it might be
  // different than the length in the input data.
  std::vector<char> res;

  char exitCh = p->ch;
  while (_next(p)) {
    if (p->ch == exitCh) {
      _next(p);
      if (allowML && exitCh == '\'' && p->ch == '\'' && res.size() == 0) {
        // ''' indicates a multiline string
        _next(p);
        return _readMLString(p);
      } else {
        return std::string(res.data(), res.size());
      }
    }
    if (p->ch == '\\') {
      unsigned char ech;
      _next(p);
      if (p->ch == 'u') {
        uint32_t uffff = _readHex4(p);

        if (uffff >= 0xd800 && uffff < 0xdc00 && _peek(p, 0) == '\\' &&
          _peek(p, 1) == 'u')
        {
          // A high surrogate followed by \u: if that is a low surrogate, the
          // two escapes are one code point (UTF-16 surrogate pair).
          size_t indexAfterHigh = p->indexNext;
          _next(p);
          _next(p);
          uint32_t lo = _readHex4(p);

          if (lo >= 0xdc00 && lo < 0xe000) {
            uffff = 0x10000 + ((uffff - 0xd800) << 10) + (lo - 0xdc00);
          } else {
            // Not a pair, read the second escape again on its own.
            p->indexNext = indexAfterHigh - 1;
            _next(p);
          }
        }

        if (uffff >= 0xd800 && uffff < 0xe000) {
          // A lone surrogate cannot be encoded in UTF-8.
          uffff = 0xfffd;
        }

        _toUtf8(p, res, uffff);
      } else if ((ech = _escapee(p->ch))) {
        res.push_back(ech);
      } else {
        throw syntax_error(_errAt(p, std::string("Bad escape \\") + (char)p->ch));
      }
    } else if (p->ch == '\n' || p->ch == '\r') {
      throw syntax_error(_errAt(p, "Bad string containing newline"));
    } else {
      res.push_back(p->ch);
    }
  }

  throw syntax_error(_errAt(p, "Bad string"));
}


// quotes for keys are optional in Hjson
// unless they include {}[],: or whitespace.
static std::string _readKeyname(Parser *p) {
  if (p->ch == '"' || p->ch == '\'') {
    return _readString(p, false);
  }

  // keyStart is the index for the first char of the key.
  size_t keyStart = p->indexNext - 1;
  // keyEnd is the index for the first char after the key (i.e. not included in the key).
  size_t keyEnd = keyStart;
  int firstSpace = -1;
  for (;;) {
    if (p->ch == ':') {
      if (keyEnd <= keyStart) {
        throw syntax_error(_errAt(p, "Found ':' but no key name (for an empty key name use quotes)"));
      } else if (firstSpace >= 0 && firstSpace != keyEnd) {
        p->indexNext = firstSpace + 1;
        throw syntax_error(_errAt(p, "Found whitespace in your key name (use quotes to include)"));
      }
      return std::string(reinterpret_cast<const char*>(p->data) + keyStart, keyEnd - keyStart);
    } else if (p->ch <= ' ') {
      if (p->ch == 0) {
        throw syntax_error(_errAt(p, "Found EOF while looking for a key name (check your syntax)"));
      }
      if (firstSpace < 0) {
        firstSpace = p->indexNext - 1;
      }
    } else {
      if (_isPunctuatorChar(p->ch)) {
        throw syntax_error(_errAt(p, std::string("Found '") + (char)p->ch + std::string(
          "' where a key name was expected (check your syntax or use quotes if the key name includes {}[],: or whitespace)")));
      }
      keyEnd = p->indexNext;
    }
    _next(p);
  }
}


// Skips a block comment. p->ch must be the '/' of "/*".
static void _skipBlockComment(Parser *p) {
  const int commentStart = p->indexNext;
  _next(p);
  _next(p);
  while (p->ch > 0 && !(p->ch == '*' && _peek(p, 0) == '/')) {
    _next(p);
  }
  if (p->ch == 0) {
    p->unterminatedComment = true;
    // Report the position where the comment starts.
    p->indexNext = commentStart;
    throw syntax_error(_errAt(p, "Unterminated block comment"));
  }
  _next(p);
  _next(p);
}


static CommentInfo _white(Parser *p) {
  CommentInfo ci;
  ci.cmStart = p->indexNext - 1;

  while (p->ch > 0) {
    // Skip whitespace.
    while (p->ch > 0 && p->ch <= ' ') {
      _next(p);
    }
    // Hjson allows comments
    if (p->ch == '#' || (p->ch == '/' && _peek(p, 0) == '/')) {
      if (p->opt.comments) {
        ci.hasComment = true;
      }
      while (p->ch > 0 && p->ch != '\n') {
        _next(p);
      }
    } else if (p->ch == '/' && _peek(p, 0) == '*') {
      if (p->opt.comments) {
        ci.hasComment = true;
      }
      _skipBlockComment(p);
    } else {
      break;
    }
  }

  // cmEnd is the first char after the comment (i.e. not included in the comment).
  ci.cmEnd = p->indexNext - 1;

  ci.hasComment = (ci.hasComment || (p->opt.whitespaceAsComments &&
    (ci.cmEnd > ci.cmStart)));

  return ci;
}


static CommentInfo _getCommentAfter(Parser *p) {
  CommentInfo ci;
  ci.hasComment = p->opt.whitespaceAsComments;
  ci.cmStart = p->indexNext - 1;

  while (p->ch > 0) {
    // Skip whitespace, but only until EOL.
    while (p->ch > 0 && p->ch <= ' ' && p->ch != '\n') {
      _next(p);
    }
    // Hjson allows comments
    if (p->ch == '#' || (p->ch == '/' && _peek(p, 0) == '/')) {
      if (p->opt.comments) {
        ci.hasComment = true;
      }
      while (p->ch > 0 && p->ch != '\n') {
        _next(p);
      }
    } else if (p->ch == '/' && _peek(p, 0) == '*') {
      if (p->opt.comments) {
        ci.hasComment = true;
      }
      _skipBlockComment(p);
    } else {
      break;
    }
  }

  // cmEnd is the first char after the comment (i.e. not included in the comment).
  ci.cmEnd = p->indexNext - 1;

  return ci;
}


// Hjson strings can be quoteless
// returns string, true, false, or null.
static Value _readTfnns2(Parser *p, size_t &valEnd) {
  if (_isPunctuatorChar(p->ch)) {
    throw syntax_error(_errAt(p, std::string("Found a punctuator character '") +
      (char)p->ch + std::string("' when expecting a quoteless string (check your syntax)")));
  }
  size_t valStart = p->indexNext - 1;

  if (std::isspace(p->ch)) {
    ++valStart;
  } else {
    // valEnd is the first char after the value.
    valEnd = p->indexNext;
  }

  for (;;) {
    _next(p);
    bool isEol = (p->ch == '\r' || p->ch == '\n' || p->ch == 0);
    if (isEol ||
      p->ch == ',' || p->ch == '}' || p->ch == ']' ||
      p->ch == '#' ||
      (p->ch == '/' && (_peek(p, 0) == '/' || _peek(p, 0) == '*')))
    {
      if (valEnd <= valStart || valStart >= p->dataSize || valEnd > p->dataSize) {
        throw syntax_error(_errAt(p, "End of input when expecting value"));
      }

      const char *pVal = reinterpret_cast<const char*>(p->data) + valStart;
      size_t valLen = valEnd - valStart;

      switch (*pVal)
      {
      case 'f':
        if (valLen == 5 && !std::strncmp(pVal, "false", 5)) {
          return false;
        }
        break;
      case 'n':
        if (valLen == 4 && !std::strncmp(pVal, "null", 4)) {
          return Value(Type::Null);
        }
        break;
      case 't':
        if (valLen == 4 && !std::strncmp(pVal, "true", 4)) {
          return true;
        }
        break;
      default:
        if (*pVal == '-' || (*pVal >= '0' && *pVal <= '9')) {
          Value number;
          if (tryParseNumber(&number, pVal, valLen, false)) {
            return number;
          }
        }
      }
      if (isEol) {
        return std::string(pVal, valLen);
      }
    }
    if (std::isspace(p->ch)) {
      if (valEnd <= valStart) {
        ++valStart;
      }
    } else {
      // valEnd is the first char after the value.
      valEnd = p->indexNext;
    }
  }
}


static Value _readTfnns(Parser *p) {
  size_t valEnd = 0;
  auto ret = _readTfnns2(p, valEnd);
  // Make sure that we include whitespace after the value in the after-comment.
  p->indexNext = static_cast<int>(valEnd);
  _next(p);
  return ret;
}


// Parse an array value.
// assuming ch == '['
static void _readArrayBegin(Parser* p) {
  // Skip '['.
  _next(p);

  p->vParent.back().val = Value(Type::Vector);
  p->vParent.back().ciElemBefore = _white(p);
  p->vParent.back().ciElemExtra = CommentInfo();

  if (p->ch == ']') {
    _setComment(p->vParent.back().val, &Value::set_comment_inside, p, p->vParent.back().ciElemBefore);
    _next(p);
    p->vState.back() = ParseState::ValueEnd;
  } else {
    p->vState.back() = ParseState::VectorElemEnd;
    p->vState.push_back(ParseState::ValueBegin);
  }
}


static void _readArrayElemEnd(Parser* p) {
  Value elem = p->vParent.back().val;
  p->vParent.pop_back();

  _setComment(elem, &Value::set_comment_before, p, p->vParent.back().ciElemBefore, p->vParent.back().ciElemExtra);
  auto ciAfter = _white(p);
  // in Hjson the comma is optional and trailing commas are allowed
  if (p->ch == ',') {
    _next(p);
    // It is unlikely that someone writes a comment after the value but
    // before the comma, so we include any such comment in "comment_after".
    p->vParent.back().ciElemExtra = _white(p);
  } else {
    p->vParent.back().ciElemExtra = CommentInfo();
  }
  if (p->ch == ']') {
    auto existingAfter = elem.get_comment_after();
    _setComment(elem, &Value::set_comment_after, p, ciAfter, p->vParent.back().ciElemExtra);
    if (!existingAfter.empty()) {
      elem.set_comment_after(existingAfter + elem.get_comment_after());
    }
    _next(p);
    p->vState.back() = ParseState::ValueEnd;
  } else {
    if (p->ch == 0) {
      throw syntax_error(_errAt(p, "End of input while parsing an array (did you forget a closing ']'?)"));
    }
    p->vParent.back().ciElemBefore = ciAfter;
    p->vState.push_back(ParseState::ValueBegin);
  }
  p->vParent.back().val.push_back(elem);
}


static void _readObjectBegin(Parser *p) {
  p->vParent.back().val = Value(Type::Map);

  if (p->ch == '{') {
    _next(p);
    p->vParent.back().ciElemBefore = _white(p);
  } else {
    p->vParent.back().ciElemBefore = p->vParent.back().ciBefore;
    p->vParent.back().ciBefore = CommentInfo();
  }


  if (p->ch == '}' && !(p->vParent.size() == 1 && p->withoutBraces)) {
    _setComment(p->vParent.back().val, &Value::set_comment_inside, p, p->vParent.back().ciElemBefore);
    _next(p);
    p->vState.back() = ParseState::ValueEnd;
  } else {
    p->vState.back() = ParseState::MapElemBegin;
  }
}


static void _readObjectElemBegin(Parser* p) {
  Value &object = p->vParent.back().val;

  if (p->ch == 0) {
    if (p->vParent.size() == 1 && p->withoutBraces) {
      if (object.empty()) {
        _setComment(object, &Value::set_comment_inside, p, p->vParent.back().ciElemBefore);
      } else {
        _setComment(object[static_cast<int>(object.size() - 1)],
          &Value::set_comment_after, p, p->vParent.back().ciElemBefore, p->vParent.back().ciElemExtra);
      }
      p->vState.back() = ParseState::ValueEnd;
      return;
    } else {
      throw syntax_error(_errAt(p, "End of input while parsing an object (did you forget a closing '}'?)"));
    }
  }

  p->vParent.back().key = _readKeyname(p);
  if (p->opt.duplicateKeyException && object[p->vParent.back().key].defined()) {
    throw syntax_error(_errAt(p, "Found duplicate of key '" + p->vParent.back().key + "'"));
  }
  p->vParent.back().ciKey = _white(p);
  if (p->ch != ':') {
    throw syntax_error(_errAt(p, std::string(
      "Expected ':' instead of '") + (char)(p->ch) + "'"));
  }
  _next(p);
  p->vState.back() = ParseState::MapElemEnd;
  p->vState.push_back(ParseState::ValueBegin);
}


static void _readObjectElemEnd(Parser *p) {
  Value elem = p->vParent.back().val;
  p->vParent.pop_back();
  _setComment(elem, &Value::set_comment_key, p, p->vParent.back().ciKey);
  if (!elem.get_comment_before().empty()) {
    elem.set_comment_key(elem.get_comment_key() +
      elem.get_comment_before());
    elem.set_comment_before("");
  }
  _setComment(elem, &Value::set_comment_before, p, p->vParent.back().ciElemBefore, p->vParent.back().ciElemExtra);
  auto ciAfter = _white(p);

  // in Hjson the comma is optional and trailing commas are allowed
  if (p->ch == ',') {
    _next(p);
    // It is unlikely that someone writes a comment after the value but
    // before the comma, so we include any such comment in "comment_after".
    p->vParent.back().ciElemExtra = _white(p);
  } else {
    p->vParent.back().ciElemExtra = {};
  }

  if (p->ch == '}' && !(p->vParent.size() == 1 && p->withoutBraces)) {
    auto existingAfter = elem.get_comment_after();
    _setComment(elem, &Value::set_comment_after, p, ciAfter, p->vParent.back().ciElemExtra);
    if (!existingAfter.empty()) {
      elem.set_comment_after(existingAfter + elem.get_comment_after());
    }
    p->vParent.back().val[p->vParent.back().key].assign_with_comments(std::move(elem));
    _next(p);
    p->vState.back() = ParseState::ValueEnd;
  } else {
    p->vParent.back().val[p->vParent.back().key].assign_with_comments(std::move(elem));
    p->vParent.back().ciElemBefore = ciAfter;
    p->vState.back() = ParseState::MapElemBegin;
  }
}


// Parse a Hjson value. It could be an object, an array, a string, a number or a word.
static void _readValueBegin(Parser *p) {
  p->vParent.push_back(DecodeParent());
  p->vParent.back().ciBefore = _white(p);

  switch (p->ch) {
  case '{':
    p->vState.back() = ParseState::MapBegin;
    break;
  case '[':
    p->vState.back() =  ParseState::VectorBegin;
    break;
  case '"':
  case '\'':
    p->vParent.back().val.assign_with_comments(_readString(p, true));
    p->vState.back() = ParseState::ValueEnd;
    break;
  default:
    p->vParent.back().val.assign_with_comments(_readTfnns(p));
    p->vState.back() = ParseState::ValueEnd;
    break;
  }
}


static void _readValueEnd(Parser *p) {
  auto ciAfter = _getCommentAfter(p);

  _setComment(p->vParent.back().val, &Value::set_comment_before, p, p->vParent.back().ciBefore);
  _setComment(p->vParent.back().val, &Value::set_comment_after, p, ciAfter);

  p->vState.pop_back();
}


static Value _hasTrailing(Parser *p, CommentInfo *ci) {
  *ci = _white(p);
  return p->ch > 0;
}


static void _parseLoop(Parser* p) {
  while (!p->vState.empty()) {
    switch (p->vState.back()) {
    case ParseState::ValueBegin:
      _readValueBegin(p);
      break;
    case ParseState::ValueEnd:
      _readValueEnd(p);
      break;
    case ParseState::MapBegin:
      _readObjectBegin(p);
      break;
    case ParseState::MapElemBegin:
      _readObjectElemBegin(p);
      break;
    case ParseState::MapElemEnd:
      _readObjectElemEnd(p);
      break;
    case ParseState::VectorBegin:
      _readArrayBegin(p);
      break;
    case ParseState::VectorElemEnd:
      _readArrayElemEnd(p);
      break;
    }
  }
}


// Braces for the root object are optional
static Value _rootValue(Parser *p) {
  CommentInfo ciExtra;

  p->vParent.push_back(DecodeParent());
  p->vParent.back().ciBefore = _white(p);

  if (p->ch == '[') {
    p->vState.push_back(ParseState::VectorBegin);
  } else {
    if (p->ch != '{') {
      // Assume root object without braces
      p->withoutBraces = true;
    }
    p->vState.push_back(ParseState::MapBegin);
  }

  try {
    _parseLoop(p);
    if (_hasTrailing(p, &ciExtra)) {
      throw syntax_error(_errAt(p, "Syntax error, found trailing characters"));
    }
  } catch (const syntax_error& e1) {
    // An unterminated block comment is an error whatever the root value is.
    // Reading the input again as a single value could otherwise take the
    // comment as part of a quoteless string.
    if (p->withoutBraces && !p->unterminatedComment) {
      // test if we are dealing with a single JSON value instead (true/false/null/num/"")
      _resetAt(p);
      p->vParent.clear();
      p->vState.clear();
      p->vState.push_back(ParseState::ValueBegin);
      try {
        _parseLoop(p);
        if (_hasTrailing(p, &ciExtra)) {
          throw syntax_error(_errAt(p, "Syntax error, found trailing characters"));
        }
      } catch (const syntax_error&) {
        // The unterminated block comment is a better explanation than
        // whatever went wrong when reading a root object without braces.
        if (p->unterminatedComment) {
          throw;
        }
        throw e1;
      }
    } else {
      throw e1;
    }
  }

  Value ret = p->vParent.back().val;
  if (ciExtra.hasComment) {
    auto existingAfter = ret.get_comment_after();
    _setComment(ret, &Value::set_comment_after, p, ciExtra);
    if (!existingAfter.empty()) {
      ret.set_comment_after(existingAfter + ret.get_comment_after());
    }
  }

  return ret;
}


static bool _startsWith(const char *data, size_t dataSize, const char *prefix,
  size_t prefixSize)
{
  return dataSize >= prefixSize && !std::memcmp(data, prefix, prefixSize);
}


// Skips a UTF-8 byte order mark (BOM) at the start of the input, since some
// editors and tools (e.g. Windows PowerShell 5.1) write one. Throws
// syntax_error if the input starts with a UTF-16 or UTF-32 BOM, because the
// input must be UTF-8 and would otherwise be parsed into garbage. The bytes
// 0xfe and 0xff are never part of valid UTF-8, so a UTF-8 input cannot be
// mistaken for UTF-16 or UTF-32.
static void _skipByteOrderMark(const char **pData, size_t *pDataSize) {
  if (_startsWith(*pData, *pDataSize, "\xef\xbb\xbf", 3)) {
    *pData += 3;
    *pDataSize -= 3;
    return;
  }

  const char *encoding = 0;

  // Check UTF-32 first, since the UTF-32LE BOM starts with the UTF-16LE BOM.
  if (_startsWith(*pData, *pDataSize, "\x00\x00\xfe\xff", 4)) {
    encoding = "UTF-32BE";
  } else if (_startsWith(*pData, *pDataSize, "\xff\xfe\x00\x00", 4)) {
    encoding = "UTF-32LE";
  } else if (_startsWith(*pData, *pDataSize, "\xfe\xff", 2)) {
    encoding = "UTF-16BE";
  } else if (_startsWith(*pData, *pDataSize, "\xff\xfe", 2)) {
    encoding = "UTF-16LE";
  }

  if (encoding) {
    throw syntax_error(std::string("The input starts with a ") + encoding +
      " byte order mark, but Hjson input must be UTF-8 encoded");
  }
}


// Unmarshal parses the Hjson-encoded data and returns a tree of Values.
//
// Unmarshal uses the inverse of the encodings that Marshal uses.
//
Value Unmarshal(const char *data, size_t dataSize, const DecoderOptions& options) {
  _skipByteOrderMark(&data, &dataSize);

  if (dataSize > _maxInputSize) {
    throw syntax_error("The input is too large (" + std::to_string(dataSize) +
      " bytes), the maximum size is " + std::to_string(_maxInputSize) + " bytes");
  }

  Parser parser = {
    (const unsigned char*) data,
    dataSize,
    0,
    ' ',
    false,
    options,
    {},
    {},
    false
  };

  if (parser.opt.whitespaceAsComments) {
    parser.opt.comments = true;
  }

  _resetAt(&parser);
  return _rootValue(&parser);
}


Value Unmarshal(const char *data, const DecoderOptions& options) {
  if (!data) {
    return Value();
  }

  return Unmarshal(data, std::strlen(data), options);
}


Value Unmarshal(const std::string &data, const DecoderOptions& options) {
  return Unmarshal(data.c_str(), data.size(), options);
}


Value UnmarshalFromFile(const std::string &path, const DecoderOptions& options) {
  std::ifstream infile(path, std::ifstream::ate | std::ifstream::binary);
  if (!infile.is_open()) {
    throw file_error("Could not open file '" + path + "' for reading");
  }
  const std::streamoff fileSize = infile.tellg();
  if (fileSize < 0) {
    throw file_error("Could not get the size of file '" + path + "'");
  }
  // Checked here too, so that a file that is too large is not read into
  // memory before Unmarshal() rejects it.
  if (static_cast<unsigned long long>(fileSize) > _maxInputSize) {
    throw file_error("The file '" + path + "' is too large (" +
      std::to_string(fileSize) + " bytes), the maximum size is " +
      std::to_string(_maxInputSize) + " bytes");
  }
  std::string inStr;
  size_t len = static_cast<size_t>(fileSize);
  inStr.resize(len);
  infile.seekg(0, std::ios::beg);
  infile.read(&inStr[0], inStr.size());
  if (static_cast<size_t>(infile.gcount()) != len) {
    throw file_error("Could not read file '" + path + "'");
  }
  infile.close();

  while (len > 0 && inStr.at(len - 1) == '\0') {
    --len;
  }

  if (len > 0 && inStr.at(len - 1) == '\n') {
    --len;
  }
  if (len > 0 && inStr.at(len - 1) == '\r') {
    --len;
  }

  return Unmarshal(inStr.c_str(), len, options);
}


StreamDecoder::StreamDecoder(Value& _v, const DecoderOptions& _o)
  : v(_v), o(_o)
{
}


std::istream &operator >>(std::istream& in, StreamDecoder& sd) {
  std::string inStr{ std::istreambuf_iterator<char>(in),
    std::istreambuf_iterator<char>() };
  sd.v.assign_with_comments(Unmarshal(inStr, sd.o));

  return in;
}


std::istream &operator >>(std::istream& in, StreamDecoder&& sd) {
  return operator >>(in, sd);
}


std::istream &operator >>(std::istream& in, Value& v) {
  return in >> StreamDecoder(v, DecoderOptions());
}


}
