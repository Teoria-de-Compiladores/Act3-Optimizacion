# Informe Técnico — Compilador ANTLR4 + LLVM con Optimizaciones

## 📘 Introducción

Este proyecto implementa un **compilador simple de expresiones aritméticas**
utilizando **ANTLR4** como *frontend* para el análisis léxico y sintáctico, y **LLVM**
como *backend* para la generación de código intermedio (LLVM IR).  
El objetivo es demostrar:

1. Cómo integrar ANTLR4 + LLVM en un compilador real.
2. Cómo generar código IR que represente asignaciones, operaciones y evaluaciones.
3. Cómo aplicar un conjunto de **optimizaciones LLVM-PM** para mejorar la calidad del IR.
4. Comparar el IR sin optimizar vs optimizado mediante tres ejemplos.

---

## 🧩 Arquitectura general

El compilador consta de:

### **Frontend (ANTLR4)**  
- Gramática `Calc.g4`
- Genera:
  - `CalcLexer`
  - `CalcParser`
  - `CalcBaseVisitor`

### **Middle-End (CalcDriver)**
Implementado en C++, responsable de:

- Interpretar el AST usando el Visitor.
- Generar LLVM IR usando `IRBuilder`.
- Administrar variables mediante `alloca`, `store`, `load`.
- Emitir llamadas a `printf`.
- Opcionalmente aplicar optimizaciones.

### **Backend (LLVM)**
El IR puede:

- Guardarse en archivos `.ll`
- Compilarse a ejecutables vía `clang`
- Ser optimizado usando el Pass Manager moderno.

---

# ⚙️ Optimizaciones Aplicadas

El proyecto integra los siguientes passes:

- **InstCombinePass**  
  Fusiona operaciones triviales. Ej.: `(x + 0)` → `x`.

- **ReassociatePass**  
  Reasocia expresiones para facilitar CSE.  
  Ej.: `(a + b) + c` → `a + (b + c)`.

- **GVNPass (Global Value Numbering)**  
  Elimina cálculos redundantes.  
  Ej.: si `a*b` se repite, solo se computa una vez.

- **SimplifyCFGPass**  
  Simplifica bloques básicos, elimina saltos innecesarios.

Estas optimizaciones permiten demostrar cómo LLVM mejora automáticamente el IR producido.

---

# 🧪 Ejemplos Evaluados

A continuación se presentan los tres ejemplos usados para comparar
IR no optimizado vs optimizado.

---

## ⭐ Ejemplo 1 — `simple.expr`

```
1 + 2
3 * 4
```

### Objetivo
Mostrar optimizaciones triviales:
- Eliminación de instrucciones innecesarias.
- Evaluación constante aplicada parcialmente.
- Simplificación de expresiones.

### Resultado esperado
El IR optimizado elimina redundancias y fusiona operaciones simples donde es posible.

---

## ⭐ Ejemplo 2 — `cse.expr`

```
a = 10
b = a + a
b + (a + a)
```

### Objetivo
Demostrar **CSE (Common Subexpression Elimination)**

- Sin optimización → dos evaluaciones de `a + a`.
- Con optimización → LLVM detecta que `(a+a)` es la misma expresión → se reutiliza.

### Resultado esperado
El IR optimizado debe mostrar una sola instrucción que calcula `a + a`,
mientras el resto hace referencia a dicho valor.

---

## ⭐ Ejemplo 3 — `harder.expr`

```
a = 10
b = a * 2
b + 1
```

### Objetivo
Demostrar:
- Manejo de variables con alloca/store/load.
- Eliminación de operaciones triviales.
- Posible propagación de constantes.

### Resultado esperado
El IR optimizado deberá:

- Propagar `a = 10`.
- Calcular `b = 20`.
- Reemplazar `b + 1` por el literal `21`.

---

# 📊 Comparación General

| Ejemplo | Sin optimización | Con optimización |
|--------|-------------------|------------------|
| simple | Más instrucciones, subexpresiones explícitas | Fusiones de operaciones básicas |
| cse    | Repetición de cálculos | Eliminación de subexpresiones redundantes |
| harder | Variables cargadas desde memoria | Propagación de constantes y simplificación |

---

# 🧾 Conclusiones

1. **ANTLR4 + LLVM** permite construir compiladores educativos y profesionales con una arquitectura clara y modular.  
2. Las optimizaciones de LLVM **mejoran la calidad del IR** sin cambiar la semántica del programa.  
3. Los tres ejemplos muestran distintos tipos de optimización:
   - Simplificación algebraica
   - Eliminación de redundancia
   - Propagación de constantes
4. La separación frontend/middleend/backend facilita ampliar el lenguaje en el futuro:
   - Control de flujo (if, while)
   - Funciones
   - Tipos adicionales

---

# Instrucciones
[Instrucciones de Compilación y Ejecución realizadas](instrucciones.md)