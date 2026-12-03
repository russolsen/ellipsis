#include <circle/devicenameservice.h>
#include "lisp.h"
#include "prims_basic.h"
#include "ellipsis.h"
#include "prim_utils.h"

PRIM(FGC) {
  lisp->DoGC();
  return Nil;
}

PRIM(FFreeCount) {
  return lisp->MakeInt(lisp->Manager()->FreeCount());
}

PRIM(FInfo) {
  lisp->GetPrintFer()->PrintF("Size of CCell: %d ", sizeof(CCell));
  lisp->GetPrintFer()->PrintF("CFunction: %d  ", sizeof(CFunction));
  lisp->GetPrintFer()->PrintF("CCons: %d ", sizeof(CCons));
  lisp->GetPrintFer()->PrintF("CPrimitive: %d ", sizeof(CPrimitive));
  lisp->GetPrintFer()->PrintF("CEnv: %d ", sizeof(CEnv));
  lisp->GetPrintFer()->PrintF("\n");
  lisp->GetPrintFer()->PrintF("Num free cells: %d\n", lisp->Manager()->FreeCount());
  lisp->GetPrintFer()->PrintF("\n");
  lisp->GetPrintFer()->PrintF("Devices:\n");
  CDeviceNameService *dns = CDeviceNameService::Get();
  dns->ListDevices(GetKernelP()->GetConsoleP(), true);
  return Nil;
}

PRIM(FAdd) {
  UNPACK2_INTS(a, b)
  return lisp->MakeInt(a->GetInt() + b->GetInt());
}

PRIM(FSub) {
  UNPACK2_INTS(a, b)
  return lisp->MakeInt(a->GetInt() - b->GetInt());
}

PRIM(FMul) {
  UNPACK2_INTS(a, b)
  return lisp->MakeInt(a->GetInt() * b->GetInt());
}

PRIM(FDiv) {
  UNPACK2_INTS(a, b)
  return lisp->MakeInt(a->GetInt() / b->GetInt());
}

PRIM(FDouble) {
  UNPACK1(arg)
  int a = ((CInt *)arg)->GetInt();
  return lisp->MakeInt(a * 2);
}

PRIM(FCount) {
  UNPACK1(col)
  CSequence *seq = lisp->Seq(col);
  if (seq == Error) {
    return seq;
  }
  return lisp->MakeInt(seq->Count());
}


PRIM(FMap) {
  UNPACK2(f, col)
  CSequence *seq = lisp->Seq(col);
  if (seq == Error) {
    return seq;
  }
  return lisp->Map(f, seq, env);
}

PRIM(FDo) {
  return lisp->Last(args);
}

PRIM(FDoAll) {
  UNPACK2(f, lst)
  CCell *result = Nil;

  for (CSequence *l = (CSequence *)lst; l; l = lisp->Rest(l)) {
    result = lisp->Apply(f, lisp->Cons(l->First()), env);
  }
  return result;
}

PRIM(FReduce) {
  UNPACK2(f, lst)
  return lisp->Reduce(f, (CCons *)lst, env);
}

PRIM(FList) { return args; }

PRIM(FEval) {
  CK_ARG_RANGE(1, 2)

  if (argc == 2) {
    env = (CEnv *)args->Second();
  }

  return lisp->Eval(args->First(), env);
}

PRIM(FApply) {
  UNPACK2(f, lst)
  return lisp->Apply(f, (CCons *)lst, env);
}

PRIM(FBaseEnv) { return lisp->Env()->GetBindings(); }

PRIM(FEnv) { return env->GetBindings(); }

PRIM(FSeq) {
  ARG1_AS(v, CCell *);
  return lisp->Seq(v);
}

PRIM(FFirst) {
  UNPACK1(col)
  CSequence *seq = lisp->Seq(col);
  
  if (seq == Error) {
    return seq;
  }

  return (lisp->First(seq));
}

PRIM(FRest) {
  UNPACK1(col)
  CSequence *seq = lisp->Seq(col);
  
  if (seq == Error) {
    return seq;
  }

  return lisp->Rest(seq);
}

PRIM(FSecond) {
  UNPACK1(col)
  CSequence *seq = lisp->Seq(col);
  
  if (seq == Error) {
    return seq;
  }

  return seq->Second();
}

PRIM(FThird) {
  UNPACK1(col)
  CSequence *seq = lisp->Seq(col);
  
  if (seq == Error) {
    return seq;
  }

  return seq->Third();
}

PRIM(FType) {
  UNPACK1(v)
  return lisp->MakeInt(TypeOf(v));
}

PRIM(FIdentical) {
  UNPACK2(a, b)
  return (a == b) ? lisp->True() : Nil;
}

PRIM(FEqual) {
  UNPACK2(a, b)
  if (a == b)
    return lisp->True();

  return lisp->Equal(a, b);
}

PRIM(FDefinedQ) {
  CK_ARGS(1)
  ARG1_AS(sym, CSymbol *)

  return lisp->MakeBool(env->FindBinding(sym));
}

PRIM(FStrlen) {
  CK_ARGS(1)
  ARG1_AS(s, CCharString *)

  int n = strlen(s->String());
  return lisp->MakeInt(n);
}

void InitBasicPrimitives(CLisp *lisp) {
  lisp->DefinePrimitive("gc", FGC);
  lisp->DefinePrimitive("free-count", FFreeCount);
  lisp->DefinePrimitive("*info*", FInfo);
  lisp->DefinePrimitive("+", FAdd);
  lisp->DefinePrimitive("-", FSub);
  lisp->DefinePrimitive("*", FMul);
  lisp->DefinePrimitive("/", FDiv);
  lisp->DefinePrimitive("double", FDouble);
  lisp->DefinePrimitive("map", FMap);
  lisp->DefinePrimitive("count", FCount);
  lisp->DefinePrimitive("do", FDo);
  lisp->DefinePrimitive("doall", FDoAll);
  lisp->DefinePrimitive("reduce", FReduce);
  lisp->DefinePrimitive("list", FList);
  lisp->DefinePrimitive("eval", FEval);
  lisp->DefinePrimitive("apply", FApply);
  lisp->DefinePrimitive("*env*", FBaseEnv);
  lisp->DefinePrimitive("env", FEnv);
  lisp->DefinePrimitive("seq", FSeq);
  lisp->DefinePrimitive("first", FFirst);
  lisp->DefinePrimitive("rest", FRest);
  lisp->DefinePrimitive("second", FSecond);
  lisp->DefinePrimitive("third", FThird);
  lisp->DefinePrimitive("type", FType);
  lisp->DefinePrimitive("identical?", FIdentical);
  lisp->DefinePrimitive("=", FEqual);
  lisp->DefinePrimitive("defined?", FDefinedQ);
  lisp->DefinePrimitive("strlen", FStrlen);
}
