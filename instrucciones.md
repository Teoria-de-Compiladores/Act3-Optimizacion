# Instrucciones de Uso — Compilador ANTLR4 + LLVM + Optimizaciones

Este documento describe paso a paso cómo compilar, ejecutar y generar código LLVM IR
con y sin optimizaciones, usando el proyecto `expr_calc`.

---

## 📌 Requisitos

- Linux / WSL (Arch o Ubuntu)
- LLVM 21 instalado
- Clang instalado
- ANTLR4 (se descarga automáticamente)
- CMake 3.30+

---

## 📁 Estructura esperada del proyecto

```
expr_calc/
 ├── src/
 │    ├── Calc.g4
 │    ├── CalcDriver.h
 │    ├── CalcMain.cpp
 │    └── CMakeLists.txt
 ├── simple.expr
 ├── cse.expr
 ├── harder.expr
 └── build/ (se genera)
```

---

# 1️⃣ Compilar el proyecto

```
mkdir -p build
cd build
cmake ../src -DLLVM_DIR=/usr/lib/cmake/llvm
cmake --build .
```

---

# 2️⃣ Ejecutar el compilador

La forma de uso es:

```
./Calc <archivo.expr> [0|1]

0 → sin optimización (por defecto)
1 → con optimización
```

---

# 3️⃣ Generar IR para los 3 ejemplos

## Ejemplo 1 — `simple.expr`

### Sin optimización
```
./Calc ../simple.expr 0
./Calc ../simple.expr 0 > simple_noopt.ll
```

### Con optimización
```
./Calc ../simple.expr 1
./Calc ../simple.expr 1 > simple_opt.ll
```

---

## Ejemplo 2 — `cse.expr`

### Sin optimización
```
./Calc ../cse.expr 0
./Calc ../cse.expr 0 > cse_noopt.ll
```

### Con optimización
```
./Calc ../cse.expr 1
./Calc ../cse.expr 1 > cse_opt.ll
```

---

## Ejemplo 3 — `harder.expr`

### Sin optimización
```
./Calc ../harder.expr 0
./Calc ../harder.expr 0 > harder_noopt.ll
```

### Con optimización
```
./Calc ../harder.expr 1
./Calc ../harder.expr 1 > harder_opt.ll
```

---

# 4️⃣ Compilar el IR usando Clang

### Ejemplo 1
```
clang simple_opt.ll -o simple_opt
./simple_opt
```

### Ejemplo 2
```
clang cse_opt.ll -o cse_opt
./cse_opt
```

### Ejemplo 3
```
clang harder_opt.ll -o harder_opt
./harder_opt
```

---

# 5️⃣ Notas

- Si se modifica la gramática o el driver (CalcDriver.h), volver a ejecutar:
```
rm -rf build
mkdir build
cd build
cmake ../src -DLLVM_DIR=/usr/lib/cmake/llvm
cmake --build .
```

- Los optimizadores incluidos son:
  - InstCombine
  - Reassociate
  - GVN
  - SimplifyCFG

Estos provienen del Pass Manager moderno de LLVM (LLVM-PM).

---

