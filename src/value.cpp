#include "value.h"
#include "kernel.h"

CCell *Nil = 0;

const char *BAD_STRING = "*Bad String*";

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
