# BaseModel 实体/壳体生成开关改造指南

## 一、现状梳理

`src/basemodel/` 下所有模型构建器都继承自 `IPartBuilder`，目前**默认全部生成实体（Solid）**，但代码里大量把 shape key 命名为 `"壳体"`，存在信息不一致。需要统一加一个开关，让用户选择生成 **实体(Solid)** 还是 **壳体(Shell)**。

### 1.1 各模型当前生成方式

| 文件 | 生成方式 | 当前 shape key | 是否支持直接开关 |
|------|----------|----------------|------------------|
| `BaseBody1~5.cpp` | `BRepPrimAPI_MakeRevol(..., Standard_True)` | `"壳体"` | 是，改第 4 参数 |
| `BaseHead0~4 / BaseHead0_2~4_2.cpp` | `BRepPrimAPI_MakeRevol(..., Standard_True)` | `"壳体"` | 是，改第 4 参数 |
| `BaseWing0.cpp` | `BRepOffsetAPI_ThruSections(Standard_True, ...)` | `"壳体"` | 是，改第 1 参数 |
| `BaseWing1/2.cpp` | 手动拼 `TopoDS_Shell` | `"壳体"` | 已是壳体，保持 |
| `SolidEngine.cpp` | `BRepPrimAPI_MakeRevol(..., Standard_True)` | `"Engine"`/`"Propellant"` | 是，改第 4 参数 |
| `LiquidEngine.cpp` | `BRepPrimAPI_MakeRevol(..., Standard_True)` | `"Engine"` | 是，改第 4 参数 |
| `Prism.cpp / Pyramid.cpp` | `BRepOffsetAPI_ThruSections(Standard_True, ...)` | `"Prism"`/`"Pyramid"` | 是，改第 1 参数 |
| `Cube.cpp / Cylinder.cpp / Sphere.cpp / CircularCone.cpp / CircularTruncatedCone.cpp` | OCCT 原生实体构造 | 对应英文名 | 否，需要后处理抽壳 |
| `HollowCylinder.cpp` | 布尔差得到空心实体 | `"HollowCylinder"` | 否，需要后处理提取外表面 |

> 注：`BRepPrimAPI_MakeRevol` 和 `BRepOffsetAPI_ThruSections` 的 `Standard_True` 表示封闭成实体，`Standard_False` 表示只生成壳面。

---

## 二、改造方案

### 2.1 核心思路

1. 在 `IPartBuilder` 基类里增加一个开关成员 `m_isSolid`，默认 `true`（向后兼容）。
2. 提供 `SetSolid(bool)` / `IsSolid()` 公共接口。
3. 增加一个基类工具函数 `TopoDS_Shape ExtractShell(const TopoDS_Shape& shape)`，用于把实体后处理成壳体（供 Cube/Cylinder/Sphere 等原生实体使用）。
4. 在 `PartBuilderManager::createPartDefinition` 中读取 `"是否实体"` 参数并设置开关。
5. 各 `Build()` 函数根据开关决定：
   - 对旋转/放样模型：直接把构造器里的 `Standard_True` 改成 `m_isSolid ? Standard_True : Standard_False`。
   - 对原生实体模型：先构造实体，再调用 `ExtractShell` 转换。
6. 统一 shape key 命名：
   - 实体模式：key 用 `"实体"` 或保持原英文 key。
   - 壳体模式：key 用 `"壳体"`。
   - 为最小化对下游影响，建议 key 仍保持 `"壳体"`（因为历史代码大量使用），但通过新增接口 `IsSolid()` 让调用方知道真实类型。

### 2.2 修改文件清单

**必须修改：**
- `include/IPartBuilder.h`
- `src/basemodel/PartBuilderManager.cpp`
- `src/basemodel/BaseBody1.cpp` ~ `BaseBody5.cpp`
- `src/basemodel/BaseHead0.cpp` ~ `BaseHead4.cpp`
- `src/basemodel/BaseHead0_2.cpp` ~ `BaseHead4_2.cpp`
- `src/basemodel/BaseWing0.cpp`
- `src/basemodel/SolidEngine.cpp`
- `src/basemodel/LiquidEngine.cpp`
- `src/basemodel/Prism.cpp`
- `src/basemodel/Pyramid.cpp`

**可选修改（原生实体类，也需要支持壳体）：**
- `src/basemodel/Cube.cpp`
- `src/basemodel/Cylinder.cpp`
- `src/basemodel/Sphere.cpp`
- `src/basemodel/CircularCone.cpp`
- `src/basemodel/CircularTruncatedCone.cpp`
- `src/basemodel/HollowCylinder.cpp`

---

## 三、具体代码修改

### 3.1 修改 `include/IPartBuilder.h`

在 `class IPartBuilder` 中添加开关成员和辅助函数。

```cpp
// 在 #include 区域补充下面两个头（如果还没有）
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepBuilderAPI_Copy.hxx>

class IPartBuilder
{
public:
    virtual ~IPartBuilder() = default;

    // ... 原有接口保持不变 ...

    /**
    * @brief 设置是否生成实体；false 表示生成壳体
    */
    virtual void SetSolid(bool isSolid) { m_isSolid = isSolid; }

    /**
    * @brief 返回当前是否为实体模式
    */
    virtual bool IsSolid() const { return m_isSolid; }

protected:
    /**
    * @brief 将实体（或复合形状）转换为壳体
    * @param shape 输入 TopoDS_Shape，通常为 SOLID/COMPOUND
    * @return 提取并缝合后的 TopoDS_Shell；失败返回 Null shape
    */
    TopoDS_Shape ExtractShell(const TopoDS_Shape& shape) const
    {
        if (shape.IsNull())
            return TopoDS_Shape();

        // 如果本身已经是壳体，直接返回
        if (shape.ShapeType() == TopAbs_SHELL)
            return shape;

        BRepBuilderAPI_Sewing sewing(1.0e-6);
        TopExp_Explorer exp(shape, TopAbs_FACE);
        int faceCount = 0;
        while (exp.More())
        {
            TopoDS_Face face = TopoDS::Face(exp.Current());
            if (!face.IsNull())
            {
                sewing.Add(face);
                ++faceCount;
            }
            exp.Next();
        }
        if (faceCount == 0)
            return TopoDS_Shape();

        sewing.Perform();
        TopoDS_Shape sewed = sewing.SewedShape();
        if (sewed.IsNull())
            return TopoDS_Shape();

        // 将结果统一转换为 Shell
        if (sewed.ShapeType() == TopAbs_SHELL)
            return sewed;

        TopExp_Explorer shellExp(sewed, TopAbs_SHELL);
        if (shellExp.More())
            return shellExp.Current();

        return sewed;
    }

    bool m_isSolid = true;  // 默认实体
};
```

### 3.2 修改 `src/basemodel/PartBuilderManager.cpp`

在创建 builder 后、调用 `Build()` 前，根据参数表里的 `"是否实体"` 设置开关。

```cpp
std::shared_ptr<modelPartDefinition> PartBuilderManager::createPartDefinition(
    const QString partName, PartType parttype, TopoDS_Shape shape)
{
    auto partDef = std::make_shared<modelPartDefinition>();
    partDef->name = partName;
    partDef->type = static_cast<int>(parttype);
    partDef->builder = Create(parttype);
    if (!partDef->builder)
        return nullptr;

    // 从参数表中读取实体/壳体开关（1=实体，0=壳体）
    for (const auto& p : partDef->builder->Params())
    {
        if (p.name == QStringLiteral("是否实体"))
        {
            partDef->builder->SetSolid(static_cast<int>(p.value) != 0);
            break;
        }
    }

    if (parttype == Generate_Export)
    {
        if (!partDef->builder->Build(shape))
            return nullptr;
    }
    else
    {
        if (!partDef->builder->Build())
            return nullptr;
    }

    partDef->shape = partDef->builder->Shape();
    return partDef;
}
```

> 说明：如果想让 UI 能显示这个开关，需要在各 builder 的构造函数里把 `{QStringLiteral("是否实体"), 1, ""}` 加入 `builderInfos`。详见 3.4。

### 3.3 修改旋转/放样类（以 `BaseBody1.cpp` 为例）

所有 `BaseBody*`、`BaseHead*`、`SolidEngine`、`LiquidEngine`、`BaseWing0`、`Prism`、`Pyramid` 都按此模板改。

```cpp
bool BaseBody1::Build()
{
    //构造母线
    TopoDS_Wire generatrix = this->BuildSectionLine(
        builderInfos[0].value, builderInfos[1].value, builderInfos[2].value);
    gp_Ax1 axis(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));

    // 根据开关选择生成实体还是壳体
    BRepPrimAPI_MakeRevol revol(generatrix, axis, 2.0 * M_PI,
                                m_isSolid ? Standard_True : Standard_False);
    if (!revol.IsDone())
        return false;

    TopoDS_Shape result = revol.Shape();
    // 当 shell 模式且 OCCT 仍返回 solid 时，兜底抽壳（通常不会走到这里）
    if (!m_isSolid && result.ShapeType() == TopAbs_SOLID)
        result = ExtractShell(result);

    m_shape.insert(QStringLiteral("壳体"), result);
    return true;
}
```

需要把原来的注释 `"绕x轴旋转成实体"` 改成 `"绕x轴旋转生成几何（实体/壳体由开关决定）"`。

**同类文件列表及关键修改点：**

| 文件 | 关键代码行替换 |
|------|----------------|
| `BaseBody1~5.cpp` | `BRepPrimAPI_MakeRevol revol(generatrix, axis, 2.0 * M_PI, m_isSolid ? Standard_True : Standard_False);` |
| `BaseHead0~4.cpp`、`BaseHead0_2~4_2.cpp` | 同上 |
| `SolidEngine.cpp` | 同上；变量 `shellShape` 建议改名为 `engineShape`；key `"Engine"` 保持不变 |
| `LiquidEngine.cpp` | 同上 |
| `BaseWing0.cpp` | `BRepOffsetAPI_ThruSections loft(m_isSolid ? Standard_True : Standard_False, Standard_True, 1.0e-6);` |
| `Prism.cpp`、`Pyramid.cpp` | `BRepOffsetAPI_ThruSections loft(m_isSolid ? Standard_True : Standard_False, Standard_False, 1.0e-6);` |

### 3.4 给参数表增加 `"是否实体"` 参数（推荐）

以 `BaseBody1` 为例，在构造函数里加一项：

```cpp
BaseBody1::BaseBody1()
{
    builderInfos.push_back({"Length1", 40, "mm"});
    builderInfos.push_back({"Radius0", 50, "mm"});
    builderInfos.push_back({"Radius1", 60, "mm"});
    builderInfos.push_back({ QStringLiteral("是否实体"), 1, "" });  // 1=实体，0=壳体
}
```

所有需要支持壳体的 builder 都按同样方式在参数表末尾追加这一项。这样 UI 会自动显示一个开关，且参数可以保存/加载。

### 3.5 修改原生实体类（以 `Cube.cpp` 为例）

原生实体类没有直接生成壳体的构造参数，需要先生成实体再调用 `ExtractShell`。

```cpp
bool Cube::Build()
{
    double length = builderInfos[0].value;
    double width  = builderInfos[1].value;
    double height = builderInfos[2].value;

    if (length <= 0.0 || height <= 0.0 || width <= 0)
        return false;

    BRepPrimAPI_MakeBox cube = BuildCube(length, width, height);
    TopoDS_Shape shape = cube.Shape();
    gp_Trsf trsf;
    trsf.SetTranslation(gp_Vec(0, -height / 2, -height / 2));
    TopoDS_Shape result = BRepBuilderAPI_Transform(shape, trsf).Shape();

    if (!m_isSolid)
        result = ExtractShell(result);

    m_shape.insert(QStringLiteral("Cube"), result);
    return true;
}
```

**同类文件：**
- `Cylinder.cpp`
- `Sphere.cpp`
- `CircularCone.cpp`
- `CircularTruncatedCone.cpp`
- `HollowCylinder.cpp`（若选择壳体模式，建议提取外表面 shell）

### 3.6 `HollowCylinder` 的说明

当前 `HollowCylinder` 是“空心实体”（内外圆柱布尔差）。开关语义建议：
- `m_isSolid == true`：保持现有空心实体。
- `m_isSolid == false`：提取外圆柱表面作为一个 `TopoDS_Shell`。

若需求是“壳体=只保留外表面”，可按如下方式：

```cpp
TopoDS_Shape HollowCylinder::BuildHollowCylinder(double outerRadius, double innerRadius, double height) const
{
    if (m_isSolid)
    {
        // 原有逻辑
        TopoDS_Shape outer = BRepPrimAPI_MakeCylinder(outerRadius, height).Shape();
        TopoDS_Shape inner = BRepPrimAPI_MakeCylinder(innerRadius, height).Shape();
        BRepAlgoAPI_Cut cut(outer, inner);
        cut.Build();
        if (!cut.IsDone())
            return TopoDS_Shape();
        return cut.Shape();
    }
    else
    {
        // 壳体模式：只保留外圆柱面
        TopoDS_Shape outer = BRepPrimAPI_MakeCylinder(outerRadius, height).Shape();
        return ExtractShell(outer);
    }
}
```

> 注意：`BuildHollowCylinder` 是 `const` 成员函数，`m_isSolid` 是 `mutable` 或普通成员均可读。上一步已在基类中把 `m_isSolid` 声明为 `protected`，子类可直接读取。

---

## 四、信息一致性修改点

### 4.1 代码注释

把所有 `"绕x轴旋转成实体"` 改为 `"绕x轴旋转生成几何（实体/壳体由开关决定）"` 或类似表述。

涉及文件：
- `BaseBody1~5.cpp`
- `BaseHead0~4.cpp`、`BaseHead0_2~4_2.cpp`
- `SolidEngine.cpp`
- `LiquidEngine.cpp`

### 4.2 变量名

- `SolidEngine.cpp` 第 35 行：`TopoDS_Shape shellShape = revol.Shape();` 建议改为 `TopoDS_Shape engineShape = revol.Shape();`，避免壳体模式时变量名与类型不符。

### 4.3 参数单位与默认值

- `"是否实体"` 参数值用 `1`/`0`，单位留空 `""`。
- 默认值设为 `1`，保证现有工程打开后仍按实体渲染。

### 4.4 STEP 导出

`src/modelmanager/modelFunc.cpp` 中的 `transferRecursive` 已经同时接受 `TopAbs_SOLID` 和 `TopAbs_SHELL`，**不需要修改**。

### 4.5 质量/体积计算

如果项目里有根据 `shape.ShapeType()` 判断体积/表面积的代码，需要区分：
- `TopAbs_SOLID`：调用 `BRepGProp::VolumeProperties` 计算体积。
- `TopAbs_SHELL`：只计算表面积，体积为 0。

请检查 `Gmesh/` 或 `modelmanager/` 下是否有类似逻辑，必要时增加分支。

---

## 五、最小改造示例（仅改 `SolidEngine`）

如果只想先验证效果，可以最小化只改 `SolidEngine`：

1. 在 `IPartBuilder.h` 里加 `m_isSolid`、`SetSolid/IsSolid` 和 `ExtractShell`。
2. 在 `SolidEngine.cpp` 里：
   - 构造函数追加 `{QStringLiteral("是否实体"), 1, ""}`。
   - `Build()` 中 `BRepPrimAPI_MakeRevol(..., m_isSolid ? Standard_True : Standard_False)`。
   - 注释 `"绕x轴旋转成实体"` 更新。
3. 在 `PartBuilderManager::createPartDefinition` 中读取 `"是否实体"` 参数。

编译运行后，在 UI 把 `是否实体` 从 `1` 改为 `0`，即可看到发动机模型从实体变为壳体。

---

## 六、编译与验证建议

1. 重新编译 `QOcctToVtk` 工程。
2. 打开一个基础模型（如 `BaseBody1` 或 `SolidEngine`）。
3. 在参数面板找到 `是否实体`，分别设为 `1` 和 `0`，观察：
   - 模型是否仍然成功生成。
   - `shape.ShapeType()` 是否为 `TopAbs_SOLID` / `TopAbs_SHELL`。
   - STEP 导出是否仍包含几何。
4. 对原生实体类（Cube/Cylinder 等）重点验证壳体模式下的缝合质量。

---

## 七、常见问题

**Q1: 为什么 `BRepPrimAPI_MakeRevol` 第四个参数设为 `Standard_False` 后得到的是 shell？**  
A: 因为母线（generatrix）是开口 wire，未包含旋转轴。`Standard_True` 会在旋转后自动加上两个端面形成 solid；`Standard_False` 只生成旋转曲面，结果是 shell。

**Q2: 原生实体类（Cube 等）能否直接生成 shell？**  
A: OCCT 的 `BRepPrimAPI_MakeBox`/`MakeCylinder` 等没有直接生成 shell 的参数，所以采用“生成实体 + 提取所有面 + 缝合”的后处理方式。

**Q3: `BaseWing1/2` 本来就是 shell，还需要改吗？**  
A: 不需要改生成逻辑，但建议确认它们是否也加入 `"是否实体"` 参数。若用户强制选择实体模式，当前实现无法封闭成 solid，需要额外补上下表面，这属于新需求，不在本次最小改造范围。

**Q4: 信息一致性具体还要改哪些地方？**  
A: 主要是：
- 注释中“实体”字样。
- 变量名 `shellShape` 等。
- 参数表增加 `"是否实体"`。
- 如果 UI 或报告中有根据 `TopAbs_SOLID`/`TopAbs_SHELL` 显示“实体/壳体”字样的地方，也要同步。
