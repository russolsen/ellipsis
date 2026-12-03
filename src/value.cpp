#include "value.h"
#include "kernel.h"
#include "manager.h"

CCell *Nil = 0;

static CError _error;
CError *Error = &_error;

const char *BAD_STRING = "*Bad String*";

CSequence *CCell::Seq(CMemoryManager *) {
  return Error;
}

void CCons::Print(CPrintFer *pr) {
  if (!IsProperList(this)) {
    pr->PrintF("%v.%v", Head(), Tail());
    return;
  }

  pr->PrintF("(");
  for(CCons *this_one = this; this_one; this_one = this_one->Tail()) {
    CCell *first = this_one->Car();
    CCell *rest = this_one->Cdr();
    pr->PrintF("%v", first);
    if (rest) {
      if(IsCons(rest)) pr->PrintF(" ");
      else pr->PrintF(".%v", rest);
    }
  }
  pr->PrintF(")");
}

void CVector::Print(CPrintFer *pr) {
  pr->PrintF("[");
  for(int i=0; i<m_Length; i++) {
    pr->PrintF("%v ", m_Contents[i]);
  }
  pr->PrintF("]");
}

void CVector::Release() {
  delete m_Contents;
  m_Contents = nullptr;
  CCell::Release();
}

CSequence *CVector::Seq(CMemoryManager *mm) {
  CCell *cell = mm->Allocate();
  return AsVectorSequence(cell, this, 0);
}

CSequence *CVectorSequence::Rest(CMemoryManager *mm) {
  if (m_Offset >= (m_Vector->Count() -1 )) {
    return 0;
  }
  CCell *cell = mm->Allocate();
  return AsVectorSequence(cell, m_Vector, m_Offset+1);
}

void CVectorSequence::Print(CPrintFer *p) {
  const PCell *contents = m_Vector->Contents();
  int n = m_Vector->Count();

  p->PrintF("(");
  for(int i=m_Offset; i < n; i++) {
    p->PrintF("%v ", contents[i]);
  }
  p->PrintF(")");
}


void CBaseString::Release() {
  delete m_String;
  m_String = nullptr;
  CCell::Release();
}

void CEnv::Print(CPrintFer *pr) {
  pr->PrintF("%v", GetBindings());
}

void CPrimitive::Print(CPrintFer *pr) {
  pr->PrintF("#Prim(%x)", (int)m_Primitive);
}

void CFunction::Print(CPrintFer *pr) {
  pr->PrintF("(fn %v %v)", Def()->Car(), Def()->Cdr());
}

void CMacro::Print(CPrintFer *pr) {
  CCell *f_args = Def()->First();
  CCell *f_body = Def()->Tail()->First();
  pr->PrintF("(macro %v %v)", f_args, f_body);
}
