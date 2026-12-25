#include "ModelManager.h"
#include <TopoDS_Iterator.hxx>
#include <QDebug>
#include <gp_Quaternion.hxx>
//

//位置转换函数
static TopLoc_Location toLocation(const modelPositionParams& p)
{
	//定义平移矩阵
	gp_Trsf tr;
	tr.SetTranslation(gp_Vec(p.Xo, p.Yo, p.Zo));
	//定义旋转矩阵
	gp_Trsf rx, ry, rz;
	rx.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), p.Alpha);
	ry.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 1, 0)), p.Beta);
	rz.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), p.Gamma);

	//组合变换矩阵
	tr = tr * rz * ry * rx ;
	return TopLoc_Location(tr);
}



/**
 * @brief 构造函数，用于创建XCAF文档
 * @param
 * @return
 */
ModelManager::ModelManager()
{
	//创建xCAF文档
	Handle(TDocStd_Application) app = XCAFApp_Application::GetApplication();
	app->NewDocument("MDTV-XCAF", m_doc);
	//获取形状、颜色数据管理工具
	m_shapeTool = XCAFDoc_DocumentTool::ShapeTool(m_doc->Main());
	m_colorTool = XCAFDoc_DocumentTool::ColorTool(m_doc->Main());
}

/**
 * @brief 创建零件定义
 * @param def 零件定义参数
 * @return 零件定义的TDF_Label
 */
TDF_Label ModelManager::createPartDefinition(modelPartDefinition& def)
{
	//构建几何
	def.builder->Build();
	QMap<QString, TopoDS_Shape> shape = def.builder->Shape();
	def.shape = shape;
	TopoDS_Compound assembly;
	BRep_Builder bbuilder;
	bbuilder.MakeCompound(assembly);
	for (auto it : shape)
	{
		bbuilder.Add(assembly,it);
	}
	TDF_Label partLabel = m_shapeTool->AddShape(assembly, Standard_False);
	if (!def.name.isEmpty())
	{
		TCollection_ExtendedString ext(def.name.toStdWString().c_str());
		TDataStd_Name::Set(partLabel, ext);
	}
	def.shapeLabel = partLabel;
	return partLabel;
}
/**
 * @brief 创建装配体定义
 * @param name 装配体名称
 * @return 装配体的TDF_Label
 */
TDF_Label ModelManager::createAssemblyDefinition(const QString& name)
{
	TopoDS_Compound comp;
	BRep_Builder builder;
	builder.MakeCompound(comp);
	TDF_Label asmLabel = m_shapeTool->AddShape(comp, Standard_True);
	if (!name.isEmpty())
	{
		TDataStd_Name::Set(
			asmLabel,
			TCollection_ExtendedString(name.toStdWString().c_str())
		);
	}
	return asmLabel;
}
/**
 * @brief 创建装配体
 * @param name 装配体名称
 * @return 装配体的TDF_Label
 */
TDF_Label ModelManager::createRootAssembly(const TDF_Label& asmDef)
{
	// 创建真实几何
	TopoDS_Compound rootComp;
	BRep_Builder builder;
	builder.MakeCompound(rootComp);

	// 关键：root 必须绑定真实 Shape
	TDF_Label root = m_shapeTool->AddShape(rootComp, Standard_True);

	// 把装配定义挂进去
	m_shapeTool->AddComponent(root, asmDef, TopLoc_Location());

	return root;
}

/**
 * @brief 创建子装配体
 * @param parent 父装配体
 * @param name 子装配体名称
 * @return 装配体的TDF_Label
 */
TDF_Label ModelManager::createSubAssemblyInstance(const TDF_Label& parentInst, const TDF_Label& subAsmDef, const QString& name, const TopLoc_Location& loc)
{
	TDF_Label inst = m_shapeTool->AddComponent(parentInst, subAsmDef, loc);
	//设置Label名称
	if (!name.isEmpty())
	{
		TCollection_ExtendedString extStr(name.toStdWString().c_str());
		TDataStd_Name::Set(inst, extStr);
	}
	return inst;
}


/**
 * @brief 添加装配实例
 * @param assembly 装配体
 * @param instance 装配实例参数
 * @param name 子装配体名称
 * @return 装配体的TDF_Label
 */
TDF_Label ModelManager::addInstance(const TDF_Label& assembly, modelPartInstance& instance)
{
	const TDF_Label& partDefLabel = instance.def->shapeLabel;


	modelPositionParams pos;
	pos.Xo = instance.position.Xo;
	pos.Yo = instance.position.Yo;
	pos.Zo = instance.position.Zo;
	pos.Alpha = instance.position.Alpha * PI / 180.0;
	pos.Beta = instance.position.Beta * PI / 180.0;
	pos.Gamma = instance.position.Gamma * PI / 180.0;
	TopLoc_Location loc = toLocation(pos);
	
	TDF_Label comp = m_shapeTool->AddComponent(assembly, partDefLabel, loc);
	if (!instance.instanceId.isEmpty())
	{
		TCollection_ExtendedString extStr(instance.instanceId.toStdWString().c_str());
		TDataStd_Name::Set(comp, extStr);
	}
	
	Quantity_Color col(instance.visual.R,instance.visual.G,instance.visual.B,Quantity_TOC_RGB);
	m_colorTool->SetColor(comp, col, XCAFDoc_ColorGen);
	m_colorTool->SetVisibility(comp, instance.visual.IsVisible);

	return comp;
}

/**
 * @brief 重置xcaf文档
 * @return
 */
void ModelManager::resetModelManager()
{
	Handle(TDocStd_Document) newDoc;
	XCAFApp_Application::GetApplication()->NewDocument("MDTV-XCAF", newDoc);
	m_doc = newDoc;
	m_shapeTool = XCAFDoc_DocumentTool::ShapeTool(m_doc->Main());
	m_colorTool = XCAFDoc_DocumentTool::ColorTool(m_doc->Main());
}

