#ifndef _value_h_
#define _value_h_

#include <circle/util.h>
#include "ellipsis.h"
#include "printfer.h"

extern const char *BAD_STRING;

class CError;
class CCell;
class CMemoryManager;
class CCons;
class CSequence;
class CEnv;
class CLisp;

extern CError *Error;
extern CCell *Nil;

enum ValueType : unsigned char {
  LISP_NIL,
  LISP_ERROR,
  LISP_CONS,
  LISP_INTEGER,
  LISP_SYMBOL,
  LISP_STRING,
  LISP_PRIMITIVE,
  LISP_FUNCTION,
  LISP_MACRO,
  LISP_ENV,
  LISP_VECTOR,
  LISP_SHORT_STRING,
  LISP_SHORT_SYMBOL,
  LISP_EMPTY = 0xcc,
  LISP_RAWCELL = 0xfe,
  LISP_INVALID = 0xff,
};

typedef CCell *(*Primitive)(CLisp *, CSequence *, CEnv *);

const int FREED_BIT = 0;
const int MARKED_BIT = 1;

class CCell {
public:
  virtual void Allocate(void) {
    SetFreed(0);
    SetMarked(0);
  }

  virtual void Release(void) {
    SetFreed(1);
    SetMarked(0);
  }

  virtual ValueType Type() { return LISP_RAWCELL; }

  virtual CSequence *Seq(CMemoryManager *);

  virtual void Print(CPrintFer *p) { 
    p->PrintF("Cell");
  }

  unsigned char Freed(void) { return m_Flags & 0x01; }

  void SetFreed(unsigned char f) {
    if(f) {
      m_Flags |= (1 << FREED_BIT);
    } else {
      m_Flags &= ~(1 << FREED_BIT);
    }
  }

  unsigned char Marked(void) { return m_Flags & 0x02; }

  void SetMarked(unsigned char f) {
    if(f) {
      m_Flags |= (1 << MARKED_BIT);
    } else {
      m_Flags &= ~(1 << MARKED_BIT);
    }
  }

protected:
  unsigned short m_IExtra;
  unsigned char m_CEXTRA;
  unsigned char m_Flags;
};

class CSequence : public CCell {
  public:
  virtual CSequence *Seq(CMemoryManager *)   { return this; }

  virtual CCell *First() = 0;
  virtual CCell *Next(CMemoryManager *) = 0;
  virtual CSequence *Rest(CMemoryManager *) = 0;

  virtual int Count() = 0;
  virtual CCell *Second() = 0;
  virtual CCell *Third()  = 0;
  virtual CCell *Last() = 0;
};

class CError : public CSequence {
public:
  CError() {
  }

  virtual ValueType Type() { return LISP_ERROR; }

  virtual CCell *First()  {return Nil; }
  virtual CCell *Next(CMemoryManager *)  {return Nil; }
  virtual CSequence *Rest(CMemoryManager *)  {return nullptr; }

  virtual int Count() { return 0; }
  virtual CCell *Second()  {return Nil; }
  virtual CCell *Third()   {return Nil; }
  virtual CCell *Last()  {return Nil; }

  virtual void Print(CPrintFer *p) {
    p->PrintF("*error*");
  }
};


class CCons : public CSequence {
public:
  CCons(CCell *car = Nil, CCell *cdr = Nil) {
    m_Car = car;
    m_Cdr = cdr;
  }

  void* operator new(size_t st, CCons* p ) { return p; }

  ValueType Type() { return LISP_CONS; }

  void Print(CPrintFer *p);

  // Sequence interface.

  CSequence *Seq()   { return (CSequence *)this; }

  CCell *First() { return m_Car; }
  CCell *Next(CMemoryManager *) { return m_Cdr; }
  CSequence *Rest(CMemoryManager *) { return (CSequence *)m_Cdr; }

  void SetCar(CCell *p) { m_Car = p; }
  void SetCdr(CCell *p) { m_Cdr = p; }

  CCell *Car() { return m_Car; }
  CCell *Cdr() { return m_Cdr; }
  CCons *Head() { return (CCons *)m_Car; };
  CCons *Tail() { return (CCons *)m_Cdr; };

  int Count() {
    int result = 0;
    for(CCons *p=this; p; p = p->Tail()) {
      result++;
    }
    return result;
  }

  CCell *Second() {
    return Tail()->Car();
  }

  CCell *Third() {
    return Tail()->Tail()->Car();
  }

  CCell *Last() {
    CCell *result = 0;
    for(CCons *p=this; p; p = p->Tail()) {
      result = p->Car();
    }
    return result;
  }

 private:
  CCell *m_Car;
  CCell *m_Cdr;
};

inline CCons *AsCons(CCell *v, CCell *car = 0, CCell *cdr = 0) {
  CCons *c = new((CCons *)v) CCons(car, cdr);
  return c;
}

class CInt : public CCell {
public:
  CInt(long v) {
    m_Int = v;
  }

  CInt() {
    m_Int = 0;
  }

  void* operator new(size_t st, CInt* p ) { return p; }

  ValueType Type() { return LISP_INTEGER; }

  void Print(CPrintFer *p) { p->PrintF("%d", m_Int); }

  long GetInt(void) { return m_Int; }

private:
  long m_Int;
};

inline CInt *AsInt(CCell *v, long l)
{
  CInt *c = new((CInt *)v) CInt(l);
  return c;
}

class CPrimitive : public CCell {
public:
  CPrimitive(Primitive prim) {
    m_Primitive = prim;
  }

  void* operator new(size_t st, CPrimitive* p ) { return p; }

  ValueType Type() { return LISP_PRIMITIVE; }

  virtual void Print(CPrintFer *p);

  Primitive GetPFunc(void) { return m_Primitive; }

private:
  Primitive m_Primitive;
};

inline CPrimitive *AsPrimitive(CCell *v, Primitive prim) {
  CPrimitive *p = new((CPrimitive *)v) CPrimitive(prim);
  return p;
}

class CBaseString : public CCell {
public:
  CBaseString(const char *name) {
    const unsigned int l = strlen(name) + 1;
    char *contents = new char[l];
    strcpy(contents, name);
    m_String = contents;
  }

  virtual void Release(void);

  const char *String(void) { return m_String; }

private:
  char *m_String;
};

class CCharString : public CBaseString {
  public:

  CCharString(const char *name) : CBaseString(name) {}

  void* operator new( size_t, CCharString* p ) { return p; }

  ValueType Type() { return LISP_STRING; }

  void Print(CPrintFer *p) { p->PrintF("\"%s\"", String()); }
};

inline CCharString *AsString(CCell *v, const char *name) {
  CCharString *s = new((CCharString *)v) CCharString(name);
  return s;
}

class CSymbol : public CBaseString {
public:
  void* operator new( size_t, CSymbol* p ) { return p; }

  CSymbol(const char *name) : CBaseString(name) {}

  ValueType Type() { return LISP_SYMBOL; }

  void Print(CPrintFer *p) { p->PrintF("%s", String()); }
};

inline CSymbol *AsSymbol(CCell *v, const char *name) {
  CSymbol *s = new((CSymbol *)v) CSymbol(name);
  return s;
}

typedef CCell *PCell;

class CVector : public CCell {
public:
  CVector(CCell *contents[], int len) {
    m_Contents = contents;
    m_Length = len;
  }

  ValueType Type() { return LISP_VECTOR; }

  CSequence *Seq(CMemoryManager *);

  void* operator new( size_t, CVector* p ) { return p; }

  virtual void Release(void);

  const PCell *Contents(void) { return m_Contents; }

  void Print(CPrintFer *p);

  int Count() { return m_Length; }

  CCell *Last() { return m_Contents[m_Length-1]; }

private:
  PCell *m_Contents;
  int m_Length;
};

inline CVector *AsVector(CCell *v, CCell *values[], int len) {
  CVector *s = new((CVector *)v) CVector(values, len);
  return s;
}

inline ValueType TypeOf(CCell *v) {
  if (!v) {
    return LISP_NIL;
  }
  return ((CCell *)v)->Type();
}

class CVectorSequence : public CSequence {
  public:

  void* operator new(size_t st, CVectorSequence* vs ) { return vs; }

  CVectorSequence(CVector *vec = 0, int offset=0) {
    m_Vector = vec;
    m_Offset = offset;
  }

  void Print(CPrintFer *p);

  CCell *First() {
    return m_Vector->Contents()[m_Offset];
  }

  CCell *Next(CMemoryManager *m) {
    return Rest(m);
  }

  CSequence *Rest(CMemoryManager *);

  int Count() {
    return m_Vector->Count() - m_Offset;
  }

  CCell *Second() {
    if (m_Offset >= m_Vector->Count() - 1) {
      return Error;
    }
    return m_Vector->Contents()[m_Offset+1];
  }

  CCell *Third() {
    if (m_Offset >= m_Vector->Count() - 2) {
      return Error;
    }
    return m_Vector->Contents()[m_Offset+2];
  }

  CCell *Last() { return m_Vector->Last(); }

  private:
    CVector *m_Vector;
    int m_Offset;
};

inline CVectorSequence *AsVectorSequence(CCell *c, CVector *vector, int offset) {
  CVectorSequence *vs = new((CVectorSequence *)c) CVectorSequence(vector, offset);
  return vs;
}

inline bool IsNil(CCell *v) { return TypeOf(v) == LISP_NIL; }
inline bool NotNil(void *v) { return v != 0; }

class CEnv : public CCell {
public:
  CEnv(CCons *bindings, CEnv *parent = 0) {
    m_Bindings = bindings;
    m_Parent = parent;
  }

  void* operator new( size_t, CEnv* p ) { return p; }

  ValueType Type() { return LISP_ENV; };

  virtual void Print(CPrintFer *p);

  void SetBindings(CCons *b) { m_Bindings = b; }
  CCons *GetBindings(void) { return m_Bindings; }
  CEnv *GetParent(void) { return m_Parent; }

  bool FindBinding(CCell *sym, CCons **result=nullptr) {
    for (CCons *p = m_Bindings; NotNil(p); p = p->Tail()) {
      CCons *binding = (CCons *)p->Head();
      if (binding->Car() == sym) {
	if (result) *result = binding;
        return true;
      }
    }

    if (NotNil(m_Parent)) {
      return m_Parent->FindBinding(sym, result);
    } else {
      if (result) *result = (CCons *)Nil;
      return false;
    }
  }

private:
  CCons *m_Bindings;
  CEnv *m_Parent;
};

inline CEnv *AsEnv(CCell *v, CCons *bindings, CEnv *parent = 0) {
  CEnv *e = new((CEnv *)v) CEnv(bindings, parent);
  //CEnv *e = new(v) CEnv(bindings, parent);
  return e;
}


class CFunction : public CCell {
public:
  CFunction(CCons *fdef, CEnv *env) {
    m_Def = fdef;
    m_Env = env;
  }

  void* operator new( size_t, CFunction* p ) { return p; }

  ValueType Type() { return LISP_FUNCTION; };

  virtual void Print(CPrintFer *p);

  CCons *Def() { return m_Def; }
  CEnv *Env() { return m_Env; }

private:
  CCons *m_Def;
  CEnv *m_Env;
};

inline CFunction *AsFunction(CCell *v, CCons *fdef, CEnv *env) {
  CFunction *f = new((CFunction *)v) CFunction(fdef, env);
  return f;
}

class CMacro : public CFunction {
  public:
    CMacro(CCons *fdef, CEnv *env) : CFunction(fdef, env) {}

    void *operator new( size_t, CMacro *p) { return p; }

    ValueType Type() { return LISP_MACRO; };

    virtual void Print(CPrintFer *p);
};

inline CMacro *AsMacro(CCell *v, CCons *fdef, CEnv *env) {
  CMacro *f = new((CMacro *)v) CMacro(fdef, env);
  return f;
}

inline bool IsTruthy(CCell *v) { return v != Nil; }

inline bool IsInt(CCell *v) { return TypeOf(v) == LISP_INTEGER; }

inline bool IsCons(CCell *v) { return TypeOf(v) == LISP_CONS; }

inline bool IsCell(CCell *v) { return !IsInt(v); }

inline bool IsProperList(CCell *v) {
  if (!IsCons(v))
    return false;

  CCons *l = (CCons *)v;

  if (TypeOf(l->Tail()) == LISP_CONS)
    return true;
  else if (IsNil(l->Tail()))
    return true;
  return false;
}

#endif
