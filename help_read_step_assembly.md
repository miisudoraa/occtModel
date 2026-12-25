# 读取 STEP 装配体并自动拆分部件

## 1. 现状

项目里已有的 `CADModel::AddPart(QString strPartfile, QString strPartName)` 已经能读取单个 `.stp/.step` 文件，但它会把整个文件当成**一个 Part**。如果你的 `cad.stp` 是一个装配体，里面包含多个零件，你需要额外写一段代码来遍历 STEP 的装配结构，把每个子部件单独注册为 `modelPartDefinition` 和 `modelPartInstance`。

## 2. 核心思路

OpenCASCADE 读取带装配结构的 STEP 要用 `STEPCAFControl_Reader`，它会解析出 XCAF 文档。之后通过 `XCAFDoc_ShapeTool` 可以判断一个节点是**装配体**还是**零件**，并递归获取子部件和位姿。

关键 API：

| 功能                | API                                                 |
| ----------------- | --------------------------------------------------- |
| 读取 STEP 到 XCAF 文档 | `STEPCAFControl_Reader::ReadFile` + `Transfer`      |
| 获取根节点             | `XCAFDoc_ShapeTool::GetFreeShapes`                  |
| 判断是否为装配体          | `XCAFDoc_ShapeTool::IsAssembly(label)`              |
| 获取子部件             | `XCAFDoc_ShapeTool::GetComponents(label, children)` |
| 获取 shape          | `XCAFDoc_ShapeTool::GetShape(label, shape)`         |
| 获取位姿              | `XCAFDoc_ShapeTool::GetLocation(label)`             |
| 读取名称              | `TDataStd_Name` 属性                                  |

## 3. 代码示例

下面示例建议加到 `ModelFunc` 类中（`modelFunc.h` / `modelFunc.cpp`），然后在 `CADModel` 里暴露一个接口调用它。

### 3.1 在 modelFunc.h 中添加声明

```cpp
public:
    // 读取 STEP 装配体，自动拆分每个零件为 Part/Instance
    bool importStepAssembly(const QString& stepPath, ModelManager* modelManager);

private:
    // 递归遍历 STEP 装配树
    void exploreStepAssembly(const TDF_Label& label,
                             Handle(XCAFDoc_ShapeTool) shapeTool,
                             const TopLoc_Location& parentLoc,
                             const QString& parentName,
                             ModelManager* modelManager);
```

### 3.2 在 modelFunc.cpp 中实现

```cpp
#include <STEPCAFControl_Reader.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <TDocStd_Document.hxx>
#include <TDataStd_Name.hxx>
#include <TCollection_ExtendedString.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <TopoDS_Iterator.hxx>

bool ModelFunc::importStepAssembly(const QString& stepPath, ModelManager* modelManager)
{
    if (!QFile::exists(stepPath))
    {
        qWarning() << "STEP file not exist:" << stepPath;
        return false;
    }

    STEPCAFControl_Reader reader;
    reader.SetNameMode(Standard_True);
    reader.SetColorMode(Standard_True);
    reader.SetLayerMode(Standard_True);
    reader.SetPropsMode(Standard_True);

    IFSelect_ReturnStatus stat = reader.ReadFile(stepPath.toStdString().c_str());
    if (stat != IFSelect_RetDone)
    {
        qWarning() << "Failed to read STEP file:" << stepPath;
        return false;
    }

    Handle(TDocStd_Document) doc;
    Handle(XCAFApp_Application) app = XCAFApp_Application::GetApplication();
    app->NewDocument("MDTV-XCAF", doc);

    if (!reader.Transfer(doc))
    {
        qWarning() << "Failed to transfer STEP to XCAF document.";
        return false;
    }

    Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());

    TDF_LabelSequence freeShapes;
    shapeTool->GetFreeShapes(freeShapes);

    for (Standard_Integer i = 1; i <= freeShapes.Length(); ++i)
    {
        exploreStepAssembly(freeShapes.Value(i), shapeTool, TopLoc_Location(), "", modelManager);
    }

    return true;
}

void ModelFunc::exploreStepAssembly(const TDF_Label& label,
                                    Handle(XCAFDoc_ShapeTool) shapeTool,
                                    const TopLoc_Location& parentLoc,
                                    const QString& parentName,
                                    ModelManager* modelManager)
{
    // 读取当前节点名称
    QString nodeName;
    Handle(TDataStd_Name) nameAttr;
    if (label.FindAttribute(TDataStd_Name::GetID(), nameAttr))
    {
        TCollection_ExtendedString extName = nameAttr->Get();
        nodeName = QString::fromWCharArray(extName.ToExtString());
    }
    if (nodeName.isEmpty())
    {
        nodeName = QString("part_%1").arg(partDefs.size());
    }

    // 防止重名
    QString uniqueName = nodeName;
    int suffix = 1;
    while (partDefs.contains(uniqueName) || instanceSets.contains(uniqueName))
    {
        uniqueName = QString("%1_%2").arg(nodeName).arg(suffix++);
    }

    // 累积当前节点的位姿
    TopLoc_Location loc = shapeTool->GetLocation(label);
    TopLoc_Location combinedLoc = parentLoc * loc;

    if (shapeTool->IsAssembly(label))
    {
        // 是装配体，递归子部件
        TDF_LabelSequence components;
        shapeTool->GetComponents(label, components);
        for (Standard_Integer i = 1; i <= components.Length(); ++i)
        {
            exploreStepAssembly(components.Value(i), shapeTool, combinedLoc, uniqueName, modelManager);
        }
        return;
    }

    // 是零件，提取 TopoDS_Shape
    TopoDS_Shape shape;
    shapeTool->GetShape(label, shape);
    if (shape.IsNull())
    {
        qWarning() << "Null shape for:" << uniqueName;
        return;
    }

    // 将 shape 移动到最终位姿（装配坐标系下）
    if (!combinedLoc.IsIdentity())
    {
        shape.Move(combinedLoc);
    }

    // 创建 modelPartDefinition
    auto partDef = PartBuilderManager::Instance().createPartDefinition(uniqueName, Generate_Export, shape);
    if (!partDef)
    {
        qWarning() << "Failed to create part definition for:" << uniqueName;
        return;
    }
    partDef->partPath.clear(); // 来自 STEP 装配体，不是独立文件
    partDefs.insert(uniqueName, partDef);

    // 创建 modelPartInstance
    modelPartInstance inst;
    inst.instanceId = uniqueName;
    inst.def = partDef;

    // 从 combinedLoc 提取平移和旋转（可选）
    gp_Trsf tr = combinedLoc.Transformation();
    gp_XYZ trans = tr.TranslationPart();
    inst.position.Xo = trans.X();
    inst.position.Yo = trans.Y();
    inst.position.Zo = trans.Z();

    // 欧拉角提取比较麻烦，如果你的场景不需要再编辑位姿，可以只保留 identity
    // 这里先把实例的变换置为 0，因为已经把 shape 移动过了
    inst.position.Alpha = 0.0;
    inst.position.Beta = 0.0;
    inst.position.Gamma = 0.0;

    instanceSets.insert(uniqueName, inst);

    // 如果有 ModelManager，可以把它加进根装配
    if (modelManager)
    {
        // 你需要先确保 modelManager 里已经有根装配，例如：
        // TDF_Label rootAsm = modelManager->createRootAssembly(...);
        // inst.instanceLabel = modelManager->addInstance(rootAsm, inst);
    }

    qDebug() << "Imported STEP part:" << uniqueName;
}
```

### 3.3 在 CADModel 中暴露接口

在 `CADModel.h` 中添加：

```cpp
int AddStepAssembly(QString strStepFile);
```

在 `CADModel.cpp` 中实现：

```cpp
int CADModel::AddStepAssembly(QString strStepFile)
{
    bool ok = ModelFunc::Instance().importStepAssembly(strStepFile, nullptr);
    return ok ? 0 : -1;
}
```

如果你希望把导入的部件自动挂到 `ModelManager` 的某个根装配下，需要把根装配的 `TDF_Label` 传进去。

## 4. 与现有 AddPart 的区别

| 场景                        | 调用方式                                |
| ------------------------- | ----------------------------------- |
| `cad.stp` 是单个零件           | 继续用 `CADModel::AddPart(file, name)` |
| `cad.stp` 是装配体，要拆成多个 Part | 用上面的 `AddStepAssembly(file)`        |

## 5. 注意事项

1. **重名处理**：STEP 中多个子部件可能同名，示例里加了后缀 `_1`、`_2` 来避免键冲突。
2. **位姿处理**：示例把累积变换直接应用到 shape 上，实例的位姿设为 0。如果你后续还需要在 UI 里移动/旋转，建议保留 `inst.position` 并把 shape 保持原位，然后让 `ModelManager::addInstance` 去处理 Location。
3. **颜色/材质**：示例没有读取 STEP 中的颜色。如果需要，可以用 `XCAFDoc_ColorTool` 遍历并设置到 `inst.visual`。
4. **中文名称**：如果 STEP 里部件名含中文，OCCT 的 `TCollection_ExtendedString` 通常能保留，转成 `QString::fromWCharArray` 即可。

## 6. 最小验证流程

1. 把上面的函数加到 `ModelFunc` / `CADModel`。
2. 调用 `AddStepAssembly("E:/.../cad.stp")`。
3. 调用 `ModelFunc::Instance().getinstanceSets()` 查看是否已生成多个 instance。
4. 调用 `ProductList()` 查看部件名列表。

