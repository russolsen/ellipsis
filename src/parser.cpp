#include "parser.h"
#include "ellipsis.h"
#include <circle/util.h>

CParser::CParser(CCharReader *char_reader, bool debug) {
  m_CharReader = char_reader;
  m_Debug = debug;
  m_Pushed = -1;
}

CCell *CParser::ReadValue(CLisp *lisp) {
  TokenType tt = ReadToken();
  CCell *result = lisp->Eof();

  switch (tt) {
  case TT_EOF:
    result = lisp->Eof();
    break;
  case TT_NUMBER:
    result = lisp->MakeInt(atoi(m_Token));
    break;
  case TT_QUOTE:
    result = lisp->MakeListZ(lisp->Quote(), ReadValue(lisp), 0);
    break;
  case TT_SYMBOL:
    result = lisp->Intern(m_Token);
    break;
  case TT_STRING:
    result = lisp->MakeString(m_Token);
    break;
  case TT_PAR:
    result = ReadList(lisp);
    break;
   case TT_BRA:
    result = ReadVector(lisp);
    break;
  case TT_REN:
  case TT_KET:
    result = lisp->Intern(m_Token);
    break;
  }

  return result;
}

CCons *CParser::ReadCollection(CLisp *lisp, CCell *end_value) {
  CCons *result = (CCons *)Nil;
  CCons *tail = (CCons *)Nil;
  CCell *v = ReadValue(lisp);

  while ((v != end_value) && (v != lisp->Eof())) {
    CCons *new_link = lisp->Cons(v);
    if (IsNil(result)) {
      result = tail = new_link;
    } else {
      tail->SetRest(new_link);
      tail = new_link;
    }
    v = ReadValue(lisp);
  }
  return result;
}

CCons *CParser::ReadList(CLisp *lisp) {
  return ReadCollection(lisp, lisp->SymRen());
}

CVector *CParser::ReadVector(CLisp *lisp) {
  CCons *col = ReadCollection(lisp, lisp->SymKet());
  int n = col ? col->Count() : 0;
  if (!col) {
    return lisp->Vector(nullptr, 0);
  }

  PCell *contents = new PCell[n];

  for(int i=0; i<n; i++) {
    contents[i] = col->First();
    col = (CCons *)col->Rest();
  }
  return lisp->Vector(contents, n); 
}

TokenType CParser::ReadToken(void) {
  SkipSpace();
  m_Token[0] = 0;

  int ch = PeekChar();

  //if (m_Debug)
   // Print("1st char is %c (%d)\n", ch, ch);

  if (ch <= 0) {
    return TT_EOF;
  }

  if (strchr("()'[]", ch)) {
    m_Token[0] = GetChar();
    m_Token[1] = 0;
    return (TokenType)ch;
  }

  if (ch == '"') {
    ReadString();
    return TT_STRING;
  }

  if (IsDigit(ch) || ch == '+' || ch == '-') {
    ReadDelimited();
    // Ugly special case to catch + and - symbols.
    if ((strcmp(m_Token, "+") == 0) || ((strcmp(m_Token, "-") == 0))) {
      return TT_SYMBOL;
    }
    return TT_NUMBER;
  }

  ReadDelimited();
  return TT_SYMBOL;
}

int CParser::GetChar(void) {
  int result = m_Pushed;
  if (result >= 0) {
    m_Pushed = -1;
    return result;
  }
  return m_CharReader->GetChar();
}

void CParser::UnGetChar(int ch) { m_Pushed = ch; }

int CParser::PeekChar(void) {
  int ch = GetChar();
  UnGetChar(ch);
  return ch;
}

void CParser::SkipSpace() {
  SkipWhiteSpace();

  int ch = GetChar();
  while (ch == ';') {
    SkipEOL();
    SkipWhiteSpace();
    ch = GetChar();
  }
  if (ch > 0) {
    UnGetChar(ch);
  }
}

void CParser::SkipEOL() {
  int ch = GetChar();
  while ((ch > 0) && (ch != '\n')) {
    ch = GetChar();
  }
}

void CParser::SkipWhiteSpace() {
  int ch = GetChar();
  while (IsSpace(ch)) {
    ch = GetChar();
  }
  if (ch > 0) {
    UnGetChar(ch);
  }
}

char *CParser::ReadDelimited() {
  int i = 0;
  int ch = GetChar();
  while (ch > 0) {
    if (IsSpace(ch))
      break;
    if (strchr("()'[]", ch)) {
      UnGetChar(ch);
      break;
    }
    m_Token[i++] = ch;
    ch = GetChar();
  }
  m_Token[i] = 0;
  return m_Token;
}

char *CParser::ReadString() {
  int quote = GetChar();

  int i = 0;
  int ch = GetChar();
  while (ch != quote) {
    if (ch <= 0) {
      break;
    } else if (ch == '\\') {
      ch = ToLower(GetChar());
      if (ch == 'n')
        m_Token[i++] = '\n';
      else if (ch == 'e')
        m_Token[i++] = '\x1b';
      else if (ch == '0')
        m_Token[i++] = ReadOctalChar();
      else if (ch == 'x')
        m_Token[i++] = ReadHexChar();
      else if (ch == 't')
        m_Token[i++] = '\t';
      else
        m_Token[i++] = ch;
    } else {
      m_Token[i++] = ch;
    }
    ch = GetChar();
  }

  m_Token[i] = 0;
  return m_Token;
}

char CParser::ReadOctalChar() {
  char result = 0;
  for (int i = 0; i < 3; i++) {
    int ch = GetChar();
    if (!IsOctalDigit(ch)) {
      UnGetChar(ch);
      break;
    }
    result *= 8;
    result += (ch - '0');
  }
  return result;
}

char CParser::ReadHexChar() {
  char result = 0;
  for (int i = 0; i < 2; i++) {
    int ch = GetChar();
    if (!IsHexDigit(ch)) {
      UnGetChar(ch);
      break;
    }
    result *= 16;
    if (IsDigit(ch))
      result += (ch - '0');
    else
      result += (ch - 'a') + 10;
  }
  return result;
}
