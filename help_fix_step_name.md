# STEP 中实例名称变成数字的排查与修复

## 1. `cad.stp` 格式检查

先看 #609 这一行：

```step
#609 = NEXT_ASSEMBLY_USAGE_OCCURRENCE('2','飞控舱','',#5,#528,$);
```

STEP 里 `NEXT_ASSEMBLY_USAGE_OCCURRENCE` 的字段含义是：

| 参数位置 | 值       | 含义                      |
| ---- | ------- | ----------------------- |
| 1    | `'2'`   | occurrence id（装配实例编号）   |
| 2    | `'飞控舱'` | occurrence name（装配实例名称） |
| 3    | `''`    | description             |
| 4    | `#5`    | 父 PRODUCT\_DEFINITION   |
| 5    | `#528`  | 子 PRODUCT\_DEFINITION   |
| 6    | `$`     | 额外标识                    |

同时 `#528` 链路上：

```step
#528 = PRODUCT_DEFINITION('design','',#529,#532);
#529 = PRODUCT_DEFINITION_FORMATION('','',#530);
#530 = PRODUCT('飞控舱','飞控舱','',(#531));
```

所以 **STEP 文件本身格式是对的**： occurrence name 是 `飞控舱`，PRODUCT 名称也是 `飞控舱`。问题出在读取/导出环节。

## 2. 问题定位

你之前的 `exploreStepAssembly` 里是这样读名称的：

```cpp
Handle(TDataStd_Name) nameAttr;
if (label.FindAttribute(TDataStd_Name::GetID(), nameAttr))
{
    TCollection_ExtendedString extName = nameAttr->Get();
    nodeName = QString::fromUtf16(reinterpret_cast<const ushort*>(extName.ToExtString()));
}
```

这段代码读取的是 **component label 上的** **`TDataStd_Name`** **属性**。OCCT 的 `STEPCAFControl_Reader` 在解析 STEP 装配结构时，到底把 NAUO 的哪个字段写到这个属性上，取决于它内部实现：

* 正常情况：应该写 NAUO 的 **name**（即 `'飞控舱'`）。

* 你遇到的情况：写成了 NAUO 的 **id**（即 `'2'`），所以 `instanceId` 变成了 `"2"`。

为了确认到底是哪种情况，可以用我放在项目根目录的独立诊断程序：

[help\_diagnose\_step\_name.cpp](computer://e:\personal\MyLibs\MyQVTKRenderWidget\QOcctToVtk2026-4-3\help_diagnose_step_name.cpp)

把它复制到一个临时工程里跑一次，重点看输出中 `飞控舱` 对应那一行的 `Name:` 字段：

* 如果输出 `Name: 2` → 确认是 OCCT 把 id 写成了 label name。

* 如果输出 `Name: Placement` → 确认是 OCCT 把 `PRODUCT_DEFINITION_SHAPE` 的 name 写成了 label name。

* 如果输出 `Name: 飞控舱` → 那问题在 export 阶段，而不是 import 阶段。

## 3. 修复 `exploreStepAssembly` 的 name 读取逻辑

不管 OCCT 把名称写到了哪一层 label 上，最稳妥的做法是：**同时尝试读取 component label 本身和它所 reference 的 part definition label 的名称，优先取非空、非纯数字的那个。**

把 `exploreStepAssembly` 里的名称读取部分改成下面这样：

```cpp
static QString readLabelName(const TDF_Label& label)
{
    Handle(TDataStd_Name) nameAttr;
    if (!label.FindAttribute(TDataStd_Name::GetID(), nameAttr))
        return QString();

    TCollection_ExtendedString extName = nameAttr->Get();
    // OCCT 7.7 内部是 UTF-16，转 QString
    return QString::fromUtf16(reinterpret_cast<const char16_t*>(extName.ToExtString()));
}

static bool looksLikeAutoId(const QString& s)
{
    bool ok = false;
    s.toInt(&ok);
    return ok; // 纯数字就当成自动 id
}

void ModelFunc::exploreStepAssembly(const TDF_Label& label,
                                    Handle(XCAFDoc_ShapeTool) shapeTool,
                                    const TopLoc_Location& parentLoc,
                                    const QString& parentName,
                                    ModelManager* modelManager)
{
    // 1. 读当前 label 名称（component 上的 name）
    QString nodeName = readLabelName(label);

    // 2. 如果是 reference，再读被引用 part definition 的 name
    if (shapeTool->IsReference(label))
    {
        TDF_Label referred;
        if (shapeTool->GetReferredShape(label, referred))
        {
            QString refName = readLabelName(referred);
            // 优先使用非空、非纯数字的名称
            if (!refName.isEmpty() && (nodeName.isEmpty() || looksLikeAutoId(nodeName)))
            {
                nodeName = refName;
            }
        }
    }

    // 3. 如果还是空/数字，fallback 到父名+序号
    if (nodeName.isEmpty() || looksLikeAutoId(nodeName))
    {
        nodeName = QString("part_%1").arg(partDefs.size());
    }

    // 4. 去重
    QString uniqueName = nodeName;
    int suffix = 1;
    while (partDefs.contains(uniqueName) || instanceSets.contains(uniqueName))
    {
        uniqueName = QString("%1_%2").arg(nodeName).arg(suffix++);
    }

    // ... 后面的位姿、shape 处理保持不变 ...
}
```

关键改动：

* 用 `readLabelName` 统一封装名称读取，避免 `reinterpret_cast` 类型用错。

* 对 reference label 额外读取 `GetReferredShape` 指向的 part definition 名称。

* 如果 component name 是纯数字（如 `"2"`），就用 part definition 的 name（如 `"飞控舱"`）。

## 4. 检查 `exportStep`

你 `modelFunc.cpp` 里的 `exportStep` 写法如下：

```cpp
bool ModelFunc::exportStep(const QString& stepPath)
{
    Interface_Static::SetIVal("write.step.assembly", 1);
    Interface_Static::SetCVal("write.step.schema", "AP214");
    QFileInfo fileInfo(stepPath);
    QString fileName = fileInfo.fileName();
    ModelManager modelManager = ModelManager();
    TDF_Label rootInstance = createHeadAssembly(fileName, &modelManager);

    for (auto partDef : partDefs)
    {
        partDef->shapeLabel = modelManager.createPartDefinition(*partDef);
        for (auto Instance : instanceSets)
        {
            if (Instance.def->name != partDef->name)
                continue;
            Instance.instanceLabel = modelManager.addInstance(rootInstance, Instance);
        }
    }
    modelManager.shapeTool()->UpdateAssemblies();
    // ... writer.Transfer / Write ...
}
```

### 4.1 当前 exportStep 没有直接导致 name 变数字

`modelManager.addInstance(rootInstance, Instance)` 内部会把 `Instance.instanceId` 写到 component label 的 `TDataStd_Name` 上：

```cpp
TCollection_ExtendedString extStr(instance.instanceId.toStdWString().c_str());
TDataStd_Name::Set(comp, extStr);
```

所以**只要 import 时** **`instanceId`** **正确写成了** **`"飞控舱"`，export 出来的 NAUO name 字段就会是** **`"飞控舱"`**。

### 4.2 建议顺手改两个小问题

#### （1）循环按引用，否则 instanceLabel 白写了

```cpp
for (auto& Instance : instanceSets)   // 加 &
{
    if (Instance.def->name != partDef->name)
        continue;
    Instance.instanceLabel = modelManager.addInstance(rootInstance, Instance);
}
```

你原来 `for (auto Instance : instanceSets)` 是按值拷贝，修改 `Instance.instanceLabel` 不会影响 `instanceSets` 里的原始对象。

#### （2）把实例加到真正的 root assembly instance 下

`createHeadAssembly` 返回的是 **assembly definition label**，不是 instance label。更规范的做法是：

```cpp
TDF_Label asmDef = modelManager.createAssemblyDefinition(fileName);
TDF_Label rootInstance = modelManager.createRootAssembly(asmDef);
// 然后在这里 addInstance
```

不过如果你现在的导出结果能被正确读取，这一步不急。

## 5. 推荐修改顺序

1. 先运行 `help_diagnose_step_name.cpp` 确认 OCCT 到底把名称写到了哪里。
2. 按第 3 节修改 `exploreStepAssembly`，确保 import 时 `instanceId = "飞控舱"`。
3. 按第 4.2 节修改 `exportStep` 的循环引用和 root instance 创建方式。
4. 重新导出 `cad.stp`，检查 #609 那一行是否变成 `('2','飞控舱',...)` 或类似 `('N','飞控舱',...)`。注意：**第一个参数是 OCCT 自动分配的 occurrence id，不一定是原来的** **`'2'`，只要第二个参数是** **`'飞控舱'`** **就没问题。**

