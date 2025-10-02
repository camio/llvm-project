// RUN: %clang_cc1 -triple x86_64-unknown-unknown %s -emit-llvm -o - | FileCheck %s
//
// This test demonstrates where vtable pointers are set during object construction.
// See docs/VTablePointerInitialization.rst for detailed documentation.

namespace SimpleCase {
  // Basic example: vtable pointer is set after base init, before member init
  struct Base {
    virtual void f();
    int base_member;
    Base() : base_member(1) {}
  };
  
  struct Derived : Base {
    int derived_member;
    virtual void f();
    Derived() : derived_member(2) {}
  };
  
  // CHECK-LABEL: define void @_ZN10SimpleCase7DerivedC2Ev
  // Check that we call the base constructor first
  // CHECK: call void @_ZN10SimpleCase4BaseC2Ev
  // Then check that we set the vtable pointer for Derived
  // CHECK: store {{.*}} @_ZTVN10SimpleCase7DerivedE
  // Then check that we initialize the member
  // CHECK: store i32 2
  // CHECK: ret void
}

namespace EarlyInitCase {
  // Example where vtable must be set early because base constructor
  // argument requires calling a virtual function
  struct Base {
    Base(int x);
  };
  
  struct Derived : Base {
    virtual int compute();
    // Constructor calls compute() (a virtual function) to initialize Base
    Derived();
  };
  
  // CHECK-LABEL: define void @_ZN13EarlyInitCase7DerivedC2Ev
  // Vtable pointer must be set BEFORE calling Base constructor
  // because Base constructor argument calls a virtual function
  // CHECK: store {{.*}} @_ZTVN13EarlyInitCase7DerivedE
  // CHECK: call i32 @_ZN13EarlyInitCase7Derived7computeEv
  // CHECK: call void @_ZN13EarlyInitCase4BaseC2Ei
  // Vtable pointer is set again after Base constructor
  // CHECK: store {{.*}} @_ZTVN13EarlyInitCase7DerivedE
  // CHECK: ret void
  Derived::Derived() : Base(compute()) {}
}

namespace MultipleInheritance {
  // Example with multiple inheritance - multiple vtable pointers
  struct Base1 {
    virtual void f1();
  };
  
  struct Base2 {
    virtual void f2();
  };
  
  struct Derived : Base1, Base2 {
    virtual void f1();
    virtual void f2();
    Derived();
  };
  
  // CHECK-LABEL: define void @_ZN19MultipleInheritance7DerivedC2Ev
  // Both base constructors called first
  // CHECK: call void @_ZN19MultipleInheritance5Base1C2Ev
  // CHECK: call void @_ZN19MultipleInheritance5Base2C2Ev
  // Then vtable pointers are set for both base subobjects
  // The primary vtable pointer (for Base1 subobject)
  // CHECK: store {{.*}} @_ZTVN19MultipleInheritance7DerivedE
  // The secondary vtable pointer (for Base2 subobject)  
  // CHECK: store {{.*}} @_ZTVN19MultipleInheritance7DerivedE
  // CHECK: ret void
}

// Definitions to make the test compile
namespace SimpleCase {
  void Base::f() {}
  void Derived::f() {}
}

namespace EarlyInitCase {
  Base::Base(int) {}
  int Derived::compute() { return 42; }
}

namespace MultipleInheritance {
  void Base1::f1() {}
  void Base2::f2() {}
  void Derived::f1() {}
  void Derived::f2() {}
  Derived::Derived() {}
}
