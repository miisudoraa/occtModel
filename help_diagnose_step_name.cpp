// 独立诊断程序：读取 cad.stp，打印 XCAF 装配树中每个节点的名称和类型
// 用法：把这段代码复制到一个临时 Qt/OCCT 工程里编译运行，或加到你的项目里临时调用一次。

#include <QDebug>
#include <QString>

#include <STEPCAFControl_Reader.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <TDocStd_Document.hxx>
#include <TDataStd_Name.hxx>
#include <TCollection_ExtendedString.hxx>
#include <TDF_Tool.hxx>
#include <TDF_LabelSequence.hxx>
#include <TopoDS_Shape.hxx>

static QString labelName(const TDF_Label& label)
{
    Handle(TDataStd_Name) nameAttr;
    if (!label.FindAttribute(TDataStd_Name::GetID(), nameAttr))
        return QString();

    TCollection_ExtendedString extName = nameAttr->Get();
    // OCCT 7.7 中 TCollection_ExtendedString 内部是 UTF-16
    return QString::fromUtf16(reinterpret_cast<const char16_t*>(extName.ToExtString()));
}

static QString labelEntry(const TDF_Label& label)
{
    TCollection_AsciiString entry;
    TDF_Tool::Entry(label, entry);
    return QString(entry.ToCString());
}

static void printTree(const TDF_Label& label,
                      Handle(XCAFDoc_ShapeTool) shapeTool,
                      const TopLoc_Location& parentLoc,
                      int depth)
{
    QString indent(depth * 2, ' ');
    QString name = labelName(label);
    QString entry = labelEntry(label);
    bool isAssembly = shapeTool->IsAssembly(label);
    bool isReference = shapeTool->IsReference(label);
    bool isShape = shapeTool->IsShape(label);

    TopoDS_Shape shape;
    shapeTool->GetShape(label, shape);

    TopLoc_Location loc = shapeTool->GetLocation(label);
    TopLoc_Location combined = parentLoc * loc;
    gp_Trsf tr = combined.Transformation();
    gp_XYZ t = tr.TranslationPart();

    qDebug().noquote() << indent
                       << "Entry:" << entry
                       << "Name:" << name
                       << "Assembly:" << isAssembly
                       << "Reference:" << isReference
                       << "Shape:" << isShape
                       << "Null:" << shape.IsNull()
                       << "Pos:" << t.X() << t.Y() << t.Z();

    if (isAssembly)
    {
        TDF_LabelSequence components;
        shapeTool->GetComponents(label, components);
        for (Standard_Integer i = 1; i <= components.Length(); ++i)
        {
            printTree(components.Value(i), shapeTool, combined, depth + 1);
        }
    }
    else if (isReference)
    {
        // reference label 指向真正的 part definition
        TDF_Label referred;
        if (shapeTool->GetReferredShape(label, referred))
        {
            printTree(referred, shapeTool, combined, depth + 1);
        }
    }
}

int main(int argc, char* argv[])
{
    QString stepPath = "E:/personal/MyLibs/MyQVTKRenderWidget/QOcctToVtk2026-4-3/cad.stp";

    STEPCAFControl_Reader reader;
    reader.SetNameMode(Standard_True);
    reader.SetColorMode(Standard_True);
    reader.SetLayerMode(Standard_True);
    reader.SetPropsMode(Standard_True);

    IFSelect_ReturnStatus stat = reader.ReadFile(stepPath.toStdString().c_str());
    if (stat != IFSelect_RetDone)
    {
        qWarning() << "ReadFile failed";
        return -1;
    }

    Handle(TDocStd_Document) doc;
    Handle(XCAFApp_Application) app = XCAFApp_Application::GetApplication();
    app->NewDocument("MDTV-XCAF", doc);

    if (!reader.Transfer(doc))
    {
        qWarning() << "Transfer failed";
        return -1;
    }

    Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());

    TDF_LabelSequence freeShapes;
    shapeTool->GetFreeShapes(freeShapes);
    qDebug() << "Free shapes count:" << freeShapes.Length();

    for (Standard_Integer i = 1; i <= freeShapes.Length(); ++i)
    {
        printTree(freeShapes.Value(i), shapeTool, TopLoc_Location(), 0);
    }

    return 0;
}
