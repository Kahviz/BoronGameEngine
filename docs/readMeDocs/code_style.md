Code style to BoronProjects

Use this format in:
- in getters **getFoo()** and **getBoo()**
- in non const getters **getFooMod()** and **getBooMod()**
- in setters **setFoo()** and **setBoo()**
- in is functions **isFoo()** and **isBoo()**
- in functions **Init()** and **Destroy()**
- use if you include third party libs like #include <imgui.h> if they are from boron use #include **BoronMathLibrary.h**
- Type member variables **m_variable**
- Type parametre variables **p_variable**
- Type global variables **g_variable** 
- Type static variables **s_variable** 
- use attribute syntax like: **[[unlikely]]**, **[[likely]]**, **[[nodiscard]]** and **[[deprecated]]**
- dont use the **auto** keyword

- Use **camelCase**
- if you see that my **Kahviz_** written code doesnt have those its because the code_style has been changed a lot in this year