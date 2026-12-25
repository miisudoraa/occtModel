#include "modelFunc.h"
#include <QDebug>
#include <QDir>
#include <QRegularExpression>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <Message_PrinterOStream.hxx>
#include <Message_PrinterSystemLog.hxx>
#include <Message_PrinterToReport.hxx>
#include <TopExp_Explorer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <GProp_PrincipalProps.hxx>
#include <Precision.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include "gmsh.h"
#include <map>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <utility>
#include <unordered_map>
//分区信息结构体
struct PartitionInfo
{
	std::string name;

	double xmin;
	double ymin;
	double zmin;

	double xmax;
	double ymax;
	double zmax;
};
//工具函数：位置结构体转换世界位置
static TopLoc_Location toLocation(const modelPositionParams& p)
{
	gp_Trsf trMove;
	trMove.SetTranslation(gp_Vec(p.Xo, p.Yo, p.Zo));

	gp_Trsf rx, ry, rz;
	rx.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), p.Alpha * M_PI / 180);
	ry.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 1, 0)), p.Beta * M_PI / 180);
	rz.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), p.Gamma * M_PI / 180);

	gp_Trsf tr = trMove * rz * ry * rx;
	return TopLoc_Location(tr);
}

ModelFunc::ModelFunc()//:modelManager(new ModelManager)
{
	//关闭默认打印信息
	Handle(Message_Messenger) messenger = Message::DefaultMessenger();
	messenger->RemovePrinters(STANDARD_TYPE(Message_PrinterOStream));
	messenger->RemovePrinters(STANDARD_TYPE(Message_PrinterSystemLog));
	messenger->RemovePrinters(STANDARD_TYPE(Message_PrinterToReport));
}

ModelFunc::~ModelFunc()
{
	//delete modelManager;
	//modelManager = nullptr;
}
void ModelFunc::setProductName(const QString productName)
{
	QString name = QFileInfo(productName).fileName();
	this->cur_productName = name;
}
void ModelFunc::setProductPath(const QString productPath)
{
	this->cur_productPath = productPath;
}
QString ModelFunc::getProductName()
{
	return this->cur_productName;
}
QString ModelFunc::getProductPath()
{
	return this->cur_productPath;
}
/**
 * @brief   创建总装配体
 * @param
 * - name 装配体名
 * @return name 装配体名
 */
TDF_Label ModelFunc::createHeadAssembly(const QString& name, ModelManager* modelManager)
{
	TDF_Label asmDef = modelManager->createAssemblyDefinition(name);
	assemblyDefs.insert(name, asmDef);
	return asmDef;
}

/**
 * @brief 创建part
 * @param
 * - name part名
 * - type part类型
 * - params 指定构建参数结构体
 * - mgr 模型管理器
 * @return modelPartDefinition定义的part指针
 */
std::shared_ptr<modelPartDefinition> ModelFunc::createPart(const QString partPath, const QString name, const PartType type)
{
	QString aimPartName = name;
	/*if (partDefs.contains(name))
	{
		aimPartName = name + "_1";
	}*/
	//内部构建模型
	if (partPath == "")
	{
		auto partDef = PartBuilderManager::Instance().createPartDefinition(aimPartName, type);
		if (!partDef)
			return nullptr;
		partDef->partPath = partPath;
		if (partDef->shape.isEmpty())
		{
			return nullptr;
		}
		partDefs.append(partDef);
		return partDef;
	}
	//外部导入构建模型
	if (type == Generate_Export)
	{
		QString partName = name;
		//读取step文件
		STEPCAFControl_Reader reader;
		reader.SetNameMode(Standard_True);
		reader.SetColorMode(Standard_True);
		reader.SetLayerMode(Standard_True);
		reader.SetPropsMode(Standard_True);
		IFSelect_ReturnStatus stat = reader.ReadFile(partPath.toStdString().c_str());
		if (stat != IFSelect_RetDone)
		{
			qWarning() << "Failed to read .step file：" << partPath;
			return nullptr;
		}
		//将step转成xcaf文档
		Handle(TDocStd_Document) doc;
		Handle(XCAFApp_Application) app = XCAFApp_Application::GetApplication();
		app->NewDocument("MDTV-XCAF", doc);
		reader.Transfer(doc);
		Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());
		//获取freeshape
		TDF_LabelSequence labels;
		shapeTool->GetFreeShapes(labels);
		if (labels.Length() == 0)
		{
			qWarning() << "STEP dont have free shapes：" << partPath;
			return nullptr;
		}
		//读取name，判断类型
		TDF_Label shapeLabel = labels.Value(1);
		QString productName;
		Handle(TDataStd_Name) nameAttr;
		if (shapeLabel.FindAttribute(TDataStd_Name::GetID(), nameAttr))
		{
			TCollection_ExtendedString extName = nameAttr->Get();
			productName = QString::fromUtf16((const ushort*)extName.ToExtString());
		}
		TopoDS_Shape shape;
		shapeTool->GetShape(shapeLabel, shape);
		auto partDef = PartBuilderManager::Instance().createPartDefinition(partName, toPartType(productName), shape);
		partDef->partPath = partPath;
		partDefs.append(partDef);

		return partDef;
	}
	return nullptr;
}



/**
 * @brief 创建实例
 * @param
 * - parentInst 父级
 * - partName part名
 * - targetAssemblyName 目标装配体名
 * - instName 实例id
 * - loc 位姿信息
 * @return OCCT类型，子装标签，该实例标签
 */
TDF_Label ModelFunc::createInstance(const QString& partName, const QString& instName)
{
	modelPartInstance inst;
	inst.instanceId = instName;
	for (auto& part : partDefs)
	{
		if (part->name == partName)
			inst.def = part;
	}
	if (inst.def->builder)
		inst.paramInfos = inst.def->builder->Params();
	instanceSets.append(inst);
	return inst.instanceLabel;
}
/**
 * @brief 获取实例容器
 * @param
 * @return QMap<QString, modelPartInstance>实例容器
 */
QVector<modelPartInstance>& ModelFunc::getinstanceSets()
{
	//if (instanceSets.isEmpty())
	//{
	//	QMap<QString, modelPartInstance> emptyMap;
	//	return emptyMap;
	//}
	return instanceSets;
}

bool ModelFunc::exportInstance(const QString& Path)
{
	QFileInfo fileInfo(Path);
	QString baseName = fileInfo.baseName();  //不带扩展名
	//创建 XCAF 文档
	Handle(TDocStd_Document) doc;
	Handle(XCAFApp_Application) app = XCAFApp_Application::GetApplication();
	app->NewDocument("MDTV-XCAF", doc);
	//ShapeTool
	Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());
	//获取导出的基模
	bool hasmodel = false;
	for (const auto& instance : instanceSets)
	{
		if (instance.instanceId == baseName)
		{
			if (instance.def)
			{
				QMap<QString, TopoDS_Shape> shape = instance.def->shape;
				if (shape.isEmpty())
					return false;
				TDF_Label assembly;
				for (auto it = shape.begin(); it != shape.end(); it++)
				{
					TDF_Label partlabel = shapeTool->AddShape(it.value());
					TDF_Label isntlabel = shapeTool->AddComponent(assembly, partlabel, gp_Trsf());
				}
				//模型标记
				PartType partType = static_cast<PartType>(instance.def->type);
				QString typeName = PartTypeToString(partType);
				TDataStd_Name::Set(assembly, TCollection_ExtendedString(typeName.toStdString().c_str()));
				//导出
				STEPCAFControl_Writer writer;
				writer.SetColorMode(Standard_True);
				writer.SetNameMode(Standard_True);
				writer.SetLayerMode(Standard_True);
				writer.SetPropsMode(Standard_True);
				if (!writer.Transfer(doc, STEPControl_AsIs))
					return false;
				QString exportPath = Path;
				IFSelect_ReturnStatus stat = writer.Write(exportPath.toStdString().c_str());
				return stat == IFSelect_RetDone;
			}
			else
			{
				qDebug() << "instance without def.";
				return false;
			}
			hasmodel = true;
			break;
		}
	}
	if (!hasmodel)
	{
		qDebug() << "no specified instance.";
		return false;
	}

}
/**
 * @brief 更新Part形状
 * @param
 * @return
 * true 更新成功
 * false 更新失败
 */
bool ModelFunc::updateShape(const QString instanceId)
{
	bool hasInstance = false;
	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			if (instance.def)
			{
				instance.def->builder->Build();
				instance.def->shape = instance.def->builder->Shape();
				hasInstance = true;
			}
		}
	}
	if (!hasInstance)
	{
		qWarning() << "no Part exist .";
		return false;
	}
	return hasInstance;
}

/**
 * @brief 清除所有容器
 * @param
 * @return
 */
void ModelFunc::ClearAllSet()
{
	assemblyDefs.clear();
	partDefs.clear();
	instanceSets.clear();
	//modelManager->resetModelManager();
}
/**
 * @brief 计算质量参数
 * @param
 * - instanceId 实例id
 * - density 密度
 * @return
 */
MassProperty ModelFunc::calcularMassParam(const QString instanceId, double density)
{
	MassProperty mp;
	mp.type = 3;
	bool hasInstance = false;
	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			for (auto it = instance.def->shape.begin(); it != instance.def->shape.end(); it++)
			{
				mp.Name = it.key();
				mp.Density = density;
				double density_kilopercube = density / 1000000;//  kg/m^3
				const double epsilon = Precision::Confusion();   //  occt允许误差
				if (!instance.def)
				{
					qWarning() << "instance without def .";
					mp.type = -1;
					return mp;
				}
				if (it.key() == QStringLiteral("壳体"))
				{
					GProp_GProps gprops;
					//BRepGProp::SurfaceProperties(it.value(), gprops);
					TopoDS_Shape wshape = it.value().Located(toLocation(instance.position));
					BRepGProp::SurfaceProperties(wshape, gprops);
					GProp_GProps signalParam;
					signalParam.Add(gprops, 1);
					mp.EqThick = instance.equivalentThickness / 1000;
					mp.Area = signalParam.Mass() / 1000000;
					if(instance.equivalentThickness!= -1)
						mp.V = mp.Area* instance.equivalentThickness / 1000;
					GProp_GProps fullParam;
					fullParam.Add(gprops, density_kilopercube);
					mp.Mass = mp.V *mp.Density;
					gp_Pnt centerofmass = fullParam.CentreOfMass();
					double localcenterx = centerofmass.X();
					double localcentery = centerofmass.Y();
					double localcenterz = centerofmass.Z();

					mp.Xc = localcenterx / 1000;
					mp.Yc = localcentery / 1000;
					mp.Zc = localcenterz / 1000;
					gp_Mat inertiaMatrix = fullParam.MatrixOfInertia();
					double Ixx = inertiaMatrix(1, 1);
					double Iyy = inertiaMatrix(2, 2);
					double Izz = inertiaMatrix(3, 3);
					double Ixy = inertiaMatrix(1, 2);
					double Iyz = inertiaMatrix(2, 3);
					double Izx = inertiaMatrix(3, 1);
					mp.Ixx = Ixx / 10000;
					mp.Iyy = Iyy / 10000;
					mp.Izz = Izz / 10000;
					mp.Ixy = Ixy / 10000;
					mp.Iyz = Iyz / 10000;
					mp.Izx = Izx / 10000;
					gp_Dir dir1(1, 0, 0);
					gp_Dir dir2(0, 1, 0);
					gp_Dir dir3(0, 0, 1);
					gp_Ax1 axis1(centerofmass, dir1);
					gp_Ax1 axis2(centerofmass, dir2);
					gp_Ax1 axis3(centerofmass, dir3);
					double M1 = fullParam.MomentOfInertia(axis1);
					double M2 = fullParam.MomentOfInertia(axis2);
					double M3 = fullParam.MomentOfInertia(axis3);
					mp.M1 = M1 / 1000000;
					mp.M2 = M2 / 1000000;
					mp.M3 = M3 / 1000000;
					mp.ix = instance.position.Xo;
					mp.iy = instance.position.Yo;
					mp.iz = instance.position.Zo;
					mp.jx = instance.position.Xo;
					mp.jy = instance.position.Yo;
					mp.jz = instance.position.Zo;
				}
				else
				{
					GProp_GProps gprops;
					//BRepGProp::SurfaceProperties(it.value(), gprops);
					TopoDS_Shape wshape = it.value().Located(toLocation(instance.position));
					BRepGProp::VolumeProperties(wshape, gprops);
					GProp_GProps fullParam;
					GProp_GProps signalParam;
					signalParam.Add(gprops, 1);
					mp.EqThick = -1;
					mp.Area = signalParam.Mass() / 1000000;
					mp.V = signalParam.Mass() / 1000000000;
					fullParam.Add(gprops, density_kilopercube);
					mp.Mass = mp.V * mp.Density;
					gp_Pnt centerofmass = fullParam.CentreOfMass();
					double localcenterx = centerofmass.X();
					double localcentery = centerofmass.Y();
					double localcenterz = centerofmass.Z();
					mp.Xc = localcenterx / 1000;
					mp.Yc = localcentery / 1000;
					mp.Zc = localcenterz / 1000;
					gp_Mat inertiaMatrix = fullParam.MatrixOfInertia();
					double Ixx = inertiaMatrix(1, 1);
					double Iyy = inertiaMatrix(2, 2);
					double Izz = inertiaMatrix(3, 3);
					double Ixy = inertiaMatrix(1, 2);
					double Iyz = inertiaMatrix(2, 3);
					double Izx = inertiaMatrix(1, 3);
					mp.Ixx = Ixx / 1000;
					mp.Iyy = Iyy / 1000;
					mp.Izz = Izz / 1000;
					mp.Ixy = Ixy / 1000;
					mp.Iyz = Iyz / 1000;
					mp.Izx = Izx / 1000;
					gp_Dir dir1(1, 0, 0);
					gp_Dir dir2(0, 1, 0);
					gp_Dir dir3(0, 0, 1);
					gp_Ax1 axis1(centerofmass, dir1);
					gp_Ax1 axis2(centerofmass, dir2);
					gp_Ax1 axis3(centerofmass, dir3);
					double M1 = fullParam.MomentOfInertia(axis1);
					double M2 = fullParam.MomentOfInertia(axis2);
					double M3 = fullParam.MomentOfInertia(axis3);
					mp.M1 = M1;
					mp.M2 = M2;
					mp.M3 = M3;
					mp.ix = instance.position.Xo;
					mp.iy = instance.position.Yo;
					mp.iz = instance.position.Zo;
					mp.jx = instance.position.Xo;
					mp.jy = instance.position.Yo;
					mp.jz = instance.position.Zo;
				}
			}
			hasInstance = true;
			break;
		}
	}

	if (!hasInstance)
	{
		qWarning() << "no instance exist .";
		mp.type = -1;
		return mp;
	}

	return mp;
}
/**
 * @brief 计算整体质量参数
 * @param
 * -  mps 整体数组
 * - density 密度
 * @return
 */
MassProperty ModelFunc::calcularAssemblyMassParam(std::vector<MassProperty> mps)
{

}
/**
 * @brief 设置指定实例参数
 * @param
 * -  strPartName 实例id
 * - bodyname 组成shape的单元
 * - mp 质量参数结构体
 * @return
 */
int ModelFunc::SetPartMassProperty(QString strPartName, QString bodyname, MassProperty mp)
{
	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == strPartName)
		{
			for (auto it = instance.def->shape.begin(); it != instance.def->shape.end(); it++)
			{
				if (it.key() == bodyname)
				{
					instance.massProp[bodyname] = mp;
					return 0;
				}
			}
			return -1;
		}
	}
	return -1;
}

int ModelFunc::RemoveByClass(const QString& partclass)
{
	for (auto it = instanceSets.begin(); it != instanceSets.end();)
	{
		if (it->infoProp.partInfoClass == partclass)
		{
			QString partName = it->instanceId;
			removeInstance(partName);
		}
		else
			it++;
	}
	return 0;

}

int ModelFunc::RemoveBySource(const QString& partsource)
{
	for (auto it = instanceSets.begin(); it != instanceSets.end();)
	{
		if (it->infoProp.partInfoSource == partsource)
		{
			QString partName = it->instanceId;
			removeInstance(partName);
		}
		else
			it++;
	}

	return 0;
}


/**
 * @brief TopoDS_Shape直接生成生成网格
 * @param
 * - meshPath 网格导出路径
 * - segAccuracy 网格切分精度，如0.1标识以100mm为特称长度，100*0.1为网格网格特征长度
 * @return
 */
int ModelFunc::generateMesh(const QString& meshPath, double segAccuracy)
{
	//计算切分精度
	double PlaneSize = segAccuracy * 100;
	//变量
	std::vector<TopoDS_Shape*> shapePtrs;//shape指针
	std::map<std::string, std::vector<int>> groupMap;//分组
	std::map<std::string, int> meshInfo;//额外存储的部件信息
	//初始化gmsh
	if (!gmsh::isInitialized())
	{
		gmsh::initialize();
	}
	gmsh::option::setNumber("General.Terminal", 1);
	gmsh::model::add("assembly");
	//检测shape
	for (const auto& inst : instanceSets)
	{
		if (inst.def == nullptr)
		{
			qWarning()
				<< "instance def is nullptr";
			continue;
		}
		if (inst.def->shape.isEmpty())
		{
			qWarning() << inst.instanceId << " is empty";
			continue;
		}
		TopoDS_Compound assembly;
		BRep_Builder bbuilder;
		bbuilder.MakeCompound(assembly);
		for (auto it : inst.def->shape)
		{
			if (it.IsNull())
				continue;
			bbuilder.Add(assembly, it);
		}
		TopoDS_Shape worldShape = assembly.Located(toLocation(inst.position));
		TopoDS_Shape* shapePtr = new TopoDS_Shape(worldShape);
		shapePtrs.push_back(shapePtr);
		//TodoDS_Shaoe转gmsh
		gmsh::vectorpair localTags;//局部标签
		gmsh::model::occ::importShapesNativePointer((void*)shapePtr, localTags, false);
		for (auto t : localTags)
		{
			if (t.first != 2)
				continue;
			groupMap[inst.instanceId.toLocal8Bit().constData()].push_back(t.second);
		}
		//截取部件信息
		meshInfo[inst.instanceId.toLocal8Bit().constData()] = inst.def->type;

	}
	//设置网格精度等参数
	gmsh::model::occ::synchronize();
	gmsh::option::setNumber("Mesh.CharacteristicLengthMin", PlaneSize);
	gmsh::option::setNumber("Mesh.CharacteristicLengthMax", PlaneSize * 1.8);
	gmsh::option::setNumber("Mesh.Optimize", 1);
	gmsh::option::setNumber("Mesh.OptimizeNetgen", 1);
	gmsh::model::mesh::generate(2);
	//提取mesh进行分组
	std::vector<MeshPart> meshParts;
	int groupId = 1;
	size_t partId = 1;
	for (const auto& g : groupMap)
	{
		MeshPart part;
		part.id = partId++;
		part.partName = g.first;
		part.partType = meshInfo[g.first];
		std::unordered_map<size_t, size_t> nodeMap;//顶点去重映射
		size_t faceId = 1;
		//提取面
		for (int surfaceTag : g.second)
		{
			std::vector<std::size_t> nodeTags;//点标签
			std::vector<double> coords;//点坐标
			std::vector<double> params;//点参数
			gmsh::model::mesh::getNodes(nodeTags, coords, params, 2, surfaceTag, true, false);
			//节点存储
			for (size_t i = 0; i < nodeTags.size(); i++)
			{
				size_t tag = nodeTags[i];
				if (nodeMap.count(tag))
					continue;
				MeshPoint p;
				p.id = tag;
				p.x = coords[3 * i];
				p.y = coords[3 * i + 1];
				p.z = coords[3 * i + 2];
				part.nodes.push_back(p);
				nodeMap[tag] = part.nodes.size() - 1;
			}
			//面存储
			std::vector<int> elementTypes;
			std::vector<std::vector<size_t>> elementTags;
			std::vector<std::vector<size_t>> elementNodeTags;
			gmsh::model::mesh::getElements(elementTypes, elementTags, elementNodeTags, 2, surfaceTag);
			for (size_t k = 0; k < elementTypes.size(); k++)
			{
				if (elementTypes[k] != 2)
					continue;
				const auto& elemTags = elementTags[k];
				const auto& elemNodes = elementNodeTags[k];
				for (size_t i = 0; i < elemNodes.size(); i += 3)
				{
					MeshFace face;
					face.id = faceId++;
					face.n1 = elemNodes[i];
					face.n2 = elemNodes[i + 2];
					face.n3 = elemNodes[i + 1];
					part.faces.push_back(face);
				}
			}
		}
		meshParts.push_back(std::move(part));
	}
	gmsh::finalize();
	for (auto ptr : shapePtrs)
	{
		delete ptr;
	}
	shapePtrs.clear();
	if (writeMeshFile(meshPath, meshParts) != 0)
		return -1;
	return 0;
}
/**
 * @brief stp生成生成网格
 * @param
 * - stpFile stp文件路径
 * - meshPath 网格导出路径
 * - segAccuracy 网格切分精度(单元网格最大尺寸)
 * @return
 */
int ModelFunc::generateMesh(const QString& stpFile, const QString& meshPath, double segAccuracy)
{
	//计算切分精度
	double PlaneSize = segAccuracy * 100;
	ModelManager* modelManager = new ModelManager();
	QFileInfo fileInfo(meshPath);
	QString baseName = fileInfo.baseName();
	if (buildAssemblyStructure(baseName, modelManager) != 0)
	{
		qWarning() << "failed to build assembly structure";
		return -1;
	}
	std::vector<PartitionInfo> partitions;
	for (auto inst : instanceSets)
	{
		Bnd_Box box;
		if (inst.def->shape.isEmpty())
		{
			qWarning() << "shape is nullptr";
		}
		TopoDS_Compound assembly;
		BRep_Builder bbuilder;
		bbuilder.MakeCompound(assembly);
		for (auto it : inst.def->shape)
		{
			bbuilder.Add(assembly, it);
		}
		TopoDS_Shape worldShape = assembly.Located(toLocation(inst.position));
		BRepBndLib::Add(worldShape, box);
		double xmin, ymin, zmin;
		double xmax, ymax, zmax;
		box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
		partitions.push_back({ inst.instanceId.toLocal8Bit().constData(),xmin,ymin,zmin,xmax,ymax,zmax });
	}
	if (!gmsh::isInitialized())
	{
		gmsh::initialize();
	}
	gmsh::option::setNumber("General.Terminal", 1);
	gmsh::model::add("assembly");
	gmsh::vectorpair dimTags;
	gmsh::model::occ::importShapes(QString(stpFile).toLocal8Bit().constData(), dimTags, false);
	gmsh::model::occ::synchronize();
	gmsh::option::setNumber("Mesh.CharacteristicLengthMin", PlaneSize);
	gmsh::option::setNumber("Mesh.CharacteristicLengthMax", PlaneSize * 2);
	gmsh::model::mesh::generate(2);
	gmsh::vectorpair surfaces;
	gmsh::model::getEntities(surfaces, 2);
	std::map<std::string, std::vector<int>> groupMap;
	double tol = 1e-3;
	for (const auto& surf : surfaces)
	{
		int tag = surf.second;
		double xmin, ymin, zmin;
		double xmax, ymax, zmax;
		gmsh::model::getBoundingBox(2, tag, xmin, ymin, zmin, xmax, ymax, zmax);
		for (const auto& part : partitions)
		{
			bool inside =
				xmin >= part.xmin - tol &&
				ymin >= part.ymin - tol &&
				zmin >= part.zmin - tol &&
				xmax <= part.xmax + tol &&
				ymax <= part.ymax + tol &&
				zmax <= part.zmax + tol;
			if (!inside)
				continue;
			groupMap[part.name].push_back(tag);
			break;
		}
	}
	int groupId = 1;
	for (const auto& g : groupMap)
	{
		if (g.second.empty())
			continue;
		gmsh::model::addPhysicalGroup(2, g.second, groupId);
		gmsh::model::setPhysicalName(2, groupId, g.first);
		std::cout << g.first << "：" << g.second.size() << " surfaces" << std::endl;
		groupId++;
	}
	gmsh::option::setNumber("Mesh.SaveGroupsOfElements", 1);
	gmsh::write(QString(meshPath).toLocal8Bit().constData());
	gmsh::finalize();
	delete modelManager;
	return 0;
}

/**
 * @brief TopoDS_Shape直接生成实体或壳体网格
 * @param
 * - meshPath 网格导出路径
 * - meshAccuracy 所有部件网格切分精度，first：Id second ：网格精度;如0.1标识以100mm为特称长度，100*0.1为网格网格特征长度
 * - isSolid 是否为实体网格
 * @return
 */
int ModelFunc::generateMesh(const QString& meshPath, const QVector<QPair<QString, double>>& meshAccuracy, bool isSolid)
{
	if (isSolid)
	{
		setOverLapForAero(3.0,true);
	}
	else
	{
		setOverLapForAero(0, false);
	}
	auto& instanceSetsForMesh = instanceSets;
	//变量
	std::vector<TopoDS_Shape*> shapePtrs;//shape指针
	std::map<std::string, std::vector<int>> groupMap;//分组
	std::map<std::string, int> meshInfo;//额外存储的部件信息
	std::map<std::string, double> meshSizeMap;	//网格尺寸
	for (const auto& item : meshAccuracy)
	{
		const QString& instanceId = item.first;
		double segAccuracy = item.second;
		meshSizeMap[instanceId.toLocal8Bit().constData()] = segAccuracy * 100;
	}
	//初始化gmsh
	if (!gmsh::isInitialized())
	{
		gmsh::initialize();
	}
	gmsh::option::setNumber("General.Terminal", 1);
	gmsh::option::setNumber("Geometry.Tolerance", 1e-6);
	gmsh::option::setNumber("Geometry.ToleranceBoolean", 1e-6);
	gmsh::model::add("assembly");
	//检测shape
	for (const auto& inst : instanceSetsForMesh)
	{
		if (inst.def == nullptr)
		{
			qWarning()
				<< "instance def is nullptr";
			continue;
		}
		if (inst.def->shape.isEmpty())
		{
			qWarning() << inst.instanceId << " is empty";
			continue;
		}
		//检查是否存在模型
		auto meshIt = meshSizeMap.find(inst.instanceId.toLocal8Bit().constData());
		if (meshIt == meshSizeMap.end())
		{
			qWarning() << "No isntance found for mesh:" << inst.instanceId;
			continue;
		}
		//生成组合体
		TopoDS_Compound assembly;
		BRep_Builder bbuilder;
		bbuilder.MakeCompound(assembly);
		for (auto it : inst.def->shape)
		{
			if (it.IsNull())
				continue;
			bbuilder.Add(assembly, it);
		}
		TopoDS_Shape worldShape = assembly.Located(toLocation(inst.position));
		TopoDS_Shape* shapePtr = new TopoDS_Shape(worldShape);
		shapePtrs.push_back(shapePtr);
		//TodoDS_Shaoe转gmsh
		gmsh::vectorpair localTags;//局部标签
		gmsh::model::occ::importShapesNativePointer((void*)shapePtr, localTags, false);
		for (auto t : localTags)
		{
			if (t.first != 2)
				continue;
			groupMap[inst.instanceId.toLocal8Bit().constData()].push_back(t.second);
		}
		//截取部件信息
		meshInfo[inst.instanceId.toLocal8Bit().constData()] = inst.def->type;
	}
	//设置网格精度等参数
	gmsh::model::occ::synchronize();
	double globalMinSize = std::numeric_limits<double>::max();
	double globalMaxSize = 0;
	for (const auto& item : meshSizeMap)
	{
		globalMinSize = std::min(globalMinSize, item.second);
		globalMaxSize = std::max(globalMaxSize, item.second);
	}
	gmsh::option::setNumber("Mesh.CharacteristicLengthMin", globalMinSize);
	gmsh::option::setNumber("Mesh.CharacteristicLengthMax", globalMaxSize * 1.8);
	//对不同部件设置网格尺寸
	//对每个面取边界点，再对这些点设置尺寸
	for (const auto& group : groupMap)
	{
		const std::string& instanceId = group.first;
		const std::vector<int>& surfaceTags = group.second;//当前部件所有面的索引
		auto meshIt = meshSizeMap.find(instanceId);
		if (meshIt == meshSizeMap.end()) continue;
		double meshSize = meshIt->second;

		// 把所有 surface 改成对边界点设置尺寸
		for (int surfaceTag : surfaceTags)
		{
			gmsh::vectorpair faceDimTags = { {2, surfaceTag} };
			gmsh::vectorpair boundary;
			gmsh::model::getBoundary(faceDimTags, boundary, false, false, true);//recursive=true，将当前部件展开到点，

			//提取dim = 0的点，用于设置尺寸
			gmsh::vectorpair pointTags;//保存点的索引《dim类型，点tag(索引)》
			for (const auto& b : boundary)
			{
				if (b.first == 0)  // dim == 0 表示点
				{
					pointTags.push_back(b);
				}
			}
			// 对该面所有边界点设置网格尺寸，Gmsh 插值时会在此面附近采用该尺寸
			if (!pointTags.empty())
			{
				gmsh::model::mesh::setSize(pointTags, meshSize);
			}
		}
	}
	//全局网格参数

	gmsh::option::setNumber("Mesh.Optimize", 1);
	gmsh::option::setNumber("Mesh.OptimizeNetgen",1);
	gmsh::model::mesh::generate(2);
	
	gmsh::model::mesh::removeDuplicateNodes();
	gmsh::model::mesh::removeDuplicateElements();
	//提取mesh进行分组
	std::vector<MeshPart> meshParts;
	int groupId = 1;
	size_t partId = 1;

	for (const auto& g : groupMap)
	{
		size_t triangleCount = 0;
		MeshPart part;
		part.id = partId++;
		part.partName = g.first;
		part.partType = meshInfo[g.first];
		std::unordered_map<size_t, size_t> nodeMap;//顶点去重映射


		//重复坐标检测
		std::unordered_map<std::string, size_t> coordinateMap;
		size_t duplicateCount = 0;
		size_t totalNodeCount = 0;
		//量化精度1e-6
		auto quantize = [](double value)->long long {
			return static_cast<long long>(std::llround(value * 1e6));
			};

		size_t faceId = 1;
		//提取面
		for (int surfaceTag : g.second)
		{
			std::vector<std::size_t> nodeTags;//点标签
			std::vector<double> coords;//点坐标
			std::vector<double> params;//点参数
			gmsh::model::mesh::getNodes(nodeTags, coords, params, 2, surfaceTag, true, false);
			//节点存储
			for (size_t i = 0; i < nodeTags.size(); i++)
			{
				size_t tag = nodeTags[i];

				double x = coords[3 * i];
				double y = coords[3 * i + 1];
				double z = coords[3 * i + 2];
				totalNodeCount++;
				std::string key = std::to_string(quantize(x)) + "_" + std::to_string(quantize(y)) + "_" + std::to_string(quantize(z));
				auto coordIt = coordinateMap.find(key);
				if (coordIt != coordinateMap.end())
				{
					duplicateCount++;
				}
				else
				{
					coordinateMap.emplace(key, tag);
				}

				if (nodeMap.count(tag))
					continue;
				MeshPoint p;
				p.id = tag;
				p.x = coords[3 * i];
				p.y = coords[3 * i + 1];
				p.z = coords[3 * i + 2];
				part.nodes.push_back(p);
				nodeMap[tag] = part.nodes.size() - 1;
			}
			//面存储
			std::vector<int> elementTypes;
			std::vector<std::vector<size_t>> elementTags;
			std::vector<std::vector<size_t>> elementNodeTags;
			gmsh::model::mesh::getElements(elementTypes, elementTags, elementNodeTags, 2, surfaceTag);
			for (size_t k = 0; k < elementTypes.size(); k++)
			{
				if (elementTypes[k] != 2)
					continue;
				const auto& elemTags = elementTags[k];
				const auto& elemNodes = elementNodeTags[k];
				triangleCount += elementTags[k].size();
				for (size_t i = 0; i < elemNodes.size(); i += 3)
				{
					MeshFace face;
					face.id = faceId++;
					face.n1 = elemNodes[i];
					face.n2 = elemNodes[i + 1];
					face.n3 = elemNodes[i + 2];
					part.faces.push_back(face);
				}
			}
		}
		//qDebug() << "========== Mesh Node Statistics ==========";
		//qDebug() << "Instance ID:" << QString::fromStdString(g.first);
		//qDebug() << "Surface Count:" << g.second.size();
		//qDebug() << "Total Read Nodes:" << totalNodeCount;
		//qDebug() << "Unique Coordinate Nodes:" << coordinateMap.size();
		//qDebug() << "Duplicate Coordinate Nodes:" << duplicateCount;
		//qDebug() << "Final Stored Nodes:" << part.nodes.size();
		//qDebug() << "==========================================";
		meshParts.push_back(std::move(part));
	}
	// ===== 部件闭合性与法向朝向自检（调试用，取消注释即可）=====
	// 判读：edges!=2 必须为 0；signedVolume 应为正（法向朝外），且等于该部件实际体积
	// 注意：part.nodes 的 id 不是全局升序（gmsh 先做1D再2D，跨面后 tag 会回跳），
	//       必须建 id->下标 映射查点，不能用 lower_bound 二分
	auto checkClosed = [](const MeshPart& part) {
		std::unordered_map<long long, int> edgeUse; // 有序点对 -> 计数
		std::unordered_map<size_t, size_t> index;   // 节点id -> nodes下标
		index.reserve(part.nodes.size());
		for (size_t i = 0; i < part.nodes.size(); ++i)
			index[part.nodes[i].id] = i;
		double vol6 = 0.0;
		auto key = [](size_t a, size_t b) {
			if (a > b) std::swap(a, b);
			return (static_cast<long long>(a) << 32) | static_cast<long long>(b);
		};
		auto& n = part.nodes;
		for (const auto& f : part.faces) {
			auto ia = index.find(f.n1), ib = index.find(f.n2), ic = index.find(f.n3);
			if (ia == index.end() || ib == index.end() || ic == index.end()) return false;
			edgeUse[key(f.n1, f.n2)]++;
			edgeUse[key(f.n2, f.n3)]++;
			edgeUse[key(f.n3, f.n1)]++;
			// 6V = v0 · (v1 × v2)
			const MeshPoint& p0 = n[ia->second], & p1 = n[ib->second], & p2 = n[ic->second];
			vol6 += p0.x * (p1.y * p2.z - p1.z * p2.y)
				- p0.y * (p1.x * p2.z - p1.z * p2.x)
				+ p0.z * (p1.x * p2.y - p1.y * p2.x);
		}
		size_t bad = 0;
		for (const auto& kv : edgeUse)
			if (kv.second != 2) bad++;
		qDebug() << QString::fromStdString(part.partName)
			<< "edges!=2:" << bad << "signedVolume:" << vol6 / 6.0;
		return bad == 0;
	};
	for (const auto& part : meshParts)
		checkClosed(part);
	gmsh::finalize();
	for (auto ptr : shapePtrs)
	{
		delete ptr;
	}
	shapePtrs.clear();
	if (writeMeshFile(meshPath, meshParts) != 0)
		return -1;
	setOverLapForAero(0,true);
	return 0;
}

/**
 * @brief 获取Parts
 * @param
 * @return createdParts 返回part容器
 */
QVector<std::shared_ptr<modelPartDefinition>>& ModelFunc::getCreatedParts()
{

	return this->partDefs;
}

/**
 * @brief 重命名Parts
 * @param
 * - oldName
 * - newName
 * @return createdParts 返回part容器
 */
bool ModelFunc::renamePart(QString oldName, QString newName)
{
	if (oldName == newName)
		return true;
	bool hasPart = false;
	//检查newName是否存在
	for (auto& partDef : partDefs)
	{
		if (partDef->name == newName)
		{
			qWarning() << "part already exist :" << newName;
			return false;
		}
	}
	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == newName)
		{
			qWarning() << "instance already exist :" << newName;
			return false;
		}
	}
	for (auto& partDef : partDefs)
	{
		if (oldName == partDef->name)
		{
			partDef->name = newName;
			hasPart = true;
		}
	}
	for (auto& instance : instanceSets)
	{
		if (oldName == instance.instanceId)
		{
			instance.instanceId = newName;
			hasPart = true;
		}
	}
	if (!hasPart)
	{
		qWarning() << "can't find part:" << oldName;
		return false;
	}
	return hasPart;
}

/**
 * @brief 获取实例构建参数
 * @param instanceId 实例id
 * @return 参数表
 */
QVector<ParaInfo> ModelFunc::getBuildParams(const QString& instanceId)
{
	for (const auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			if (!instance.def || !instance.def->builder)
			{
				qWarning() << "instance has no builder:" << instanceId;
				return { {"", 0, ""} };
			}

			QVector<ParaInfo> vec;
			const auto& params = instance.def->builder->Params();
			for (const ParaInfo& param : params)
			{
				ParaInfo info = param;
				if (info.unit == "mm")
				{
					info.unit = "m";
					info.value = info.value / 1000;
				}
				else if (info.unit == "DEG")
				{
					info.unit = "rad";
					info.value = info.value * PI / 180;
				}
				vec.push_back(info);
			}
			return vec;
		}
	}

	qWarning() << "cant't find instance:" << instanceId;
	return { {"", 0, ""} };
}

/**
 * @brief 设置构建参数
 * @param instanceId 实例id
 * @params params 新的构建参数
 * @return
 */
int ModelFunc::setBuildParams(QString instanceId, QString strParaName, double strValue)
{
	for (auto& inst : instanceSets)
	{
		if (inst.instanceId == instanceId)
		{
			if (!inst.def || !inst.def->builder)
			{
				qWarning() << "instance builder is invalid:" << instanceId;
				return -1;
			}

			QMap<QString,ParaInfo> params = inst.def->builder->Params();
			int hasParam = 0;
			for (auto& param : params)
			{
				if(param.name == strParaName)
					{
					if (param.unit == "" || param.unit == "m2")
					{
						param.value = strValue;
					}
					else if (param.unit == "DEG")
					{
						param.value = strValue / PI * 180;
					}
					else
					{
						param.value = strValue * 1000;
					}
					hasParam += 1;
				}
			}
			if (hasParam == 0)
			{
				return -2;
			}

			inst.paramInfos = params;

			try
			{
				inst.def->builder->SetParams(params);
			}
			catch (const std::exception& e)
			{
				qWarning() << " failed to Set Params:" << e.what();
			}

			return 0;
		}
	}

	qWarning() << "cant't find instance:" << instanceId;
	return -1;
}

/**
 * @brief 设置构建参数
 * @param instanceId 实例id
 * @params strValues 曲线构建参考点
 * @return
 */
int ModelFunc::setBuildParams(QString instanceId, QString strParaName, QVector<double> strValues)
{
	for (auto& inst : instanceSets)
	{
		if (inst.instanceId == instanceId)
		{
			if (!inst.def || !inst.def->builder)
			{
				qWarning() << "instance builder is invalid:" << instanceId;
				return -1;
			}

			QMap<QString,ParaInfo> params = inst.def->builder->Params();
			for (auto& param : params)
			{
				if(param.name == strParaName)
				{
					param.PointSet.clear();
					if (param.unit == "mm")
					{
						for (int i = 0; i < strValues.size(); i++)
						{
							param.PointSet.append(strValues[i] * 1000);
						}
						break;
					}
					else
					{
						param.PointSet = strValues;
						break;
					}
					
				}
			}

			inst.paramInfos = params;
			try
			{
				inst.def->builder->SetParams(params);
			}
			catch (const std::exception& e)
			{
				qWarning() << " failed to Set Params:" << e.what();
			}

			return 0;
		}
	}
	qWarning() << "failed to find instance:" << instanceId;
	return -3;
}



/**
 * @brief 设置位置参数
 * @param
 * - instanceId 目标实例
 * - x x坐标
 * - y y坐标
 * - z z坐标
 * @return modelPositionParams位置参数结构
 */
modelPartInstance ModelFunc::setPositionParams(const QString& instanceId, double x, double y, double z)
{
	for (auto& instance : instanceSets)
	{
		if (instanceId == instance.instanceId)
		{
			instance.position.Xo = x;
			instance.position.Yo = y;
			instance.position.Zo = z;
			return instance;
		}
	}
	qWarning() << "cant't find instance:" << instanceId;
	return modelPartInstance();
}
/**
 * @brief 设置旋转参数
 * @param
 * - instanceId 目标实例
 * - Alpha 绕x轴旋转角度
 * - Beta 绕y轴旋转角度
 * - Gamma 绕z轴旋转角度
 * @return modelPositionParams位置参数结构
 */
modelPartInstance ModelFunc::setRotateParams(const QString& instanceId, double Alpha, double Beta, double Gamma)
{
	for (auto& instance : instanceSets)
	{
		if (instanceId == instance.instanceId)
		{
			instance.position.Alpha = Alpha;
			instance.position.Beta = Beta;
			instance.position.Gamma = Gamma;
			return instance;
		}
	}
	qWarning() << "cant't find instance:" << instanceId;
	return modelPartInstance();
}
/**
 * @brief 获取位置参数
 * @param instanceId 指定实例id
 * @return modelPositionParams位置参数结构体
 */
modelPositionParams ModelFunc::getPositionParams(const QString& instanceId)
{
	for (auto& instance : instanceSets)
	{
		if (instanceId == instance.instanceId)
		{
			return instance.position;
		}
	}
	qWarning() << "failed to find instance:" << instanceId;
	return modelPositionParams();
}
/**
 * @brief 设置可视化参数
 * @param
 * - instanceId 目标实例
 * - IsVisible 可见性
 * - R
 * - G
 * - B
 * - Opacity 透明度
 * @return modelPositionParams位置参数结构
 */
modelPartInstance ModelFunc::setVisualParams(const QString& instanceId, bool IsVisible, double R, double G, double B, double Opacity)
{
	for (auto& instance : instanceSets)
	{
		if (instanceId == instance.instanceId)
		{
			modelVisualParams v;
			v.IsVisible = IsVisible;
			v.R = R;
			v.G = G;
			v.B = B;
			v.Opacity = Opacity;
			instance.visual = v;
			return instance;
		}
	}
	qWarning() << "Visual:failed to find instance:" << instanceId;
	return modelPartInstance();
}
/**
 * @brief 获取可视化参数
 * @param instanceId 指定实例id
 * @return modelVisualParams
 */
modelVisualParams ModelFunc::getVisualParams(const QString& instanceId)
{
	for (auto& instance : instanceSets)
	{
		if (instanceId == instance.instanceId)
		{
			return instance.visual;
		}
	}
	qWarning() << "Visual:failed to find instance:" << instanceId;
	return modelVisualParams();
}

/**
 * @brief 获取几何参数
 * @param
 * - strPartName 实例名
 * - strBodyName 弹体名
 * @return
 */
GeomProperty ModelFunc::GetGeomProperty(QString instanceId, QString strBodyName)
{
	for (auto& instance : instanceSets)
	{
		if (instanceId == instance.instanceId)
		{
			return instance.geomProp;
		}
	}
	qWarning() << "Geom:failed to find instance:" << instanceId;
	return {};
}

/**
 * @brief 获取几何参数
 * @param
 * - strPartName 实例名
 * - strBodyName 弹体名
 * - density 密度
 * @return
 */
MassProperty ModelFunc::GetMassProperty(QString instanceId, QString strBodyName, double density)
{
	for (const auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			if (!instance.massProp.contains(strBodyName))
			{
				MassProperty massProperty;
				massProperty.type = -1;
				return massProperty;
			}
			return instance.massProp[strBodyName];
		}
	}

	qWarning() << "Mass:failed to find instance:" << instanceId;
	MassProperty massProperty;
	massProperty.type = -1;
	return massProperty;
}

int ModelFunc::setDescriptionParam(const QString& instanceId, const DescriptionParam desParams)
{
	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			instance.infoProp = desParams;
			return 0;
		}
	}

	qWarning() << "Description:failed to find instance:" << instanceId;
	return -1;
}

/**
 * @brief 获取描述信息
 * @param instanceId 指定实例id
 * @return DescriptionParam
 */
DescriptionParam ModelFunc::getDescriptionParam(const QString& instanceId)
{
	for (const auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			return instance.infoProp;
		}
	}

	qWarning() << "Description:failed to find instance:" << instanceId;
	return {};
}

double ModelFunc::getEquivalentThickness(const QString& instanceId)
{
	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			return instance.equivalentThickness;
		}
	}
	qWarning() << "EquivalentThickness : failed to find instance : " << instanceId;
	return 0.0;
}

/**
 * @brief 设置部件等效厚度
 * @param instanceId 指定实例id value等效厚度(mm)
 * @return DescriptionParam
 */
int ModelFunc::setEquivalentThickness(const QString& instanceId, double value)
{

	for (auto& instance : instanceSets)
	{
		if (instance.instanceId == instanceId)
		{
			if(instance.def->builder->getSolid())
				instance.equivalentThickness = -1;
			else
				instance.equivalentThickness = value*1000;
			return 0;
		}
	}
	qWarning() << "EquivalentThickness : failed to find instance : " << instanceId;
	return 0;
}

/**
 * @brief 移除实例
 * @param instanceId 指定实例id
 * @return
 */
bool ModelFunc::removeInstance(const QString& instanceId)
{
	for (int i = 0; i < instanceSets.size(); ++i)
	{
		if (instanceSets[i].instanceId == instanceId)
		{
			auto inst = instanceSets[i];
			if (!inst.def)
			{
				qWarning() << "remove:instance has no definition:" << instanceId;
				return false;
			}

			instanceSets.removeAt(i);

			for (int j = 0; j < partDefs.size(); ++j)
			{
				if (partDefs[j]->name == inst.def->name)
				{
					partDefs.removeAt(j);
					break;
				}
			}
			return true;
		}
	}

	qWarning() << "remove:failed to find instance:" << instanceId;
	return false;
}



/**
 * @brief 模型导出
 * @param
 * - xmlPath 导出xml
 * - stepPath 导出stp
 * @return
 * - true 导出成功
 * - false 导出失败
 */
bool ModelFunc::exportModel(const QString& xmlPath)
{

	if (!exportXml(xmlPath))
	{
		qWarning() << "failed to export param file";
		return false;
	}


	return true;
}

/**
 * @brief 模型导入
 * @param
 * - projectPath 产品xml路径
 * @return
 * - true 导出成功
 * - false 导出失败
 */
bool ModelFunc::importModel(const QString& projectPath)
{
	QFileInfo fileInfo(projectPath);
	QString failName = fileInfo.fileName();
	QString baseName = fileInfo.baseName();
	QDir parentDir = fileInfo.dir();
	QString xmlPath = parentDir.filePath(baseName + ".xml");
	//清空容器
	ClearAllSet();
	//-------------读取xml--------------------
	QFile file(xmlPath);
	if (!file.open(QIODevice::ReadOnly)) {
		qWarning() << "Cannot open file:" << xmlPath;
		return false;
	}
	QDomDocument xmldoc;
	if (!xmldoc.setContent(&file)) {
		qWarning() << "Invalid XML file";
		return false;
	}
	file.close();
	QDomElement root = xmldoc.documentElement();
	//读取root
	QDomElement& rootElem = root;
	//读取Parts
	QDomElement PartsList = root.firstChildElement("Parts");
	for (QDomElement p = PartsList.firstChildElement("Part"); !p.isNull(); p = p.nextSiblingElement("Part"))
	{
		QString name = getTextFromXml(p, "Name");
		int type = getIntFromXml(p, "Type");

		QString partPath = getTextFromXml(p, "PartPath");
		//创建part定义:该创建为外部导
		std::shared_ptr<modelPartDefinition> partDef;
		if (partPath == "")
		{
			partDef = createPart(partPath, name, static_cast<PartType>(type));
		}
		else
		{
			partDef = createPart(partPath, name, Generate_Export);
			partDef->partPath = partPath;
		}



		//读取 BuilderParams
		QDomElement paramsElem = p.firstChildElement("BuilderParams");
		QMap<QString,ParaInfo> builderParams;
		if (!paramsElem.isNull() && paramsElem.hasChildNodes())
		{
			for (QDomElement param = paramsElem.firstChildElement("Param"); !param.isNull(); param = param.nextSiblingElement("Param"))
			{
				ParaInfo partinfo;
				QString pname = param.attribute("name");
				double value = param.attribute("value").toDouble();
				QString unit = param.attribute("unit");
				QString PointsStr = param.attribute("points");
				QVector<double> pointsSet;
				for (const QString& s : PointsStr.split(' ', QString::SkipEmptyParts))
				{
					bool ok;
					double point = s.toDouble(&ok);
					if (ok)
						pointsSet.append(point);
				}
				partinfo.name = pname;
				partinfo.value = value;
				partinfo.unit = unit;
				partinfo.PointSet = pointsSet;
				builderParams.insert(pname, partinfo);
			}
		}
		partDef->builder->SetParams(builderParams);
		partDef->builder->Build();
		partDef->shape = partDef->builder->Shape();
	}
	//读取Instance
	QDomElement InstancesList = root.firstChildElement("Instances");
	for (QDomElement p = InstancesList.firstChildElement("Instance"); !p.isNull(); p = p.nextSiblingElement("Instance"))
	{
		modelPartInstance modelInstance;
		//读取实例id
		QString id = p.attribute("id");
		QString DefRef = getTextFromXml(p, "DefRef");
		//创建实例
		modelInstance.instanceId = id;

		// 在 QVector 中查找对应 partDef
		bool foundDef = false;
		for (const auto& partDef : partDefs)
		{
			if (partDef->name == DefRef)
			{
				modelInstance.def = partDef;
				foundDef = true;
				break;
			}
		}
		if (!foundDef)
		{
			qWarning() << "importModel: failed to find part definition:" << DefRef;
			continue;
		}

		if (modelInstance.def && modelInstance.def->builder)
		{
			modelInstance.paramInfos = modelInstance.def->builder->Params();
		}

		//Position
		modelPositionParams modelPosition;
		QDomElement posElem = p.firstChildElement("Position");
		modelPosition.Xo = getDoubleFromXml(posElem, "X");
		modelPosition.Yo = getDoubleFromXml(posElem, "Y");
		modelPosition.Zo = getDoubleFromXml(posElem, "Z");
		modelPosition.Alpha = getDoubleFromXml(posElem, "Alpha");
		modelPosition.Beta = getDoubleFromXml(posElem, "Beta");
		modelPosition.Gamma = getDoubleFromXml(posElem, "Gamma");
		modelInstance.position = modelPosition;
		//Visual
		modelVisualParams modelVisual;
		QDomElement visElem = p.firstChildElement("Visual");
		modelVisual.IsVisible = getTextFromXml(visElem, "Visible") == "true" ? true : false;
		modelVisual.R = visElem.firstChildElement("Color").attribute("r").toDouble();
		modelVisual.G = visElem.firstChildElement("Color").attribute("g").toDouble();
		modelVisual.B = visElem.firstChildElement("Color").attribute("b").toDouble();
		modelVisual.Opacity = getDoubleFromXml(visElem, "Opacity");
		modelInstance.visual = modelVisual;
		//几何属性
		GeomProperty modelGeom;
		QDomElement GeomElem = p.firstChildElement("GeomProperty");
		modelGeom.type = GeomElem.attribute("type").toInt();
		modelGeom.V = GeomElem.attribute("V").toDouble();
		modelGeom.Area = GeomElem.attribute("Area").toDouble();
		modelInstance.geomProp = modelGeom;
		//质量属性
		MassProperty modelMass;
		QDomElement MassElem = p.firstChildElement("MassProperty");
		QDomElement childMassElem = MassElem.firstChildElement();
		while (!childMassElem.isNull())
		{
			modelMass.Name = childMassElem.attribute("Name");
			modelMass.State = childMassElem.attribute("State").toDouble();
			modelMass.type = childMassElem.attribute("type").toDouble();
			modelMass.Density = childMassElem.attribute("Density").toDouble();
			modelMass.V = childMassElem.attribute("V").toDouble();
			modelMass.Area = childMassElem.attribute("Area").toDouble();
			modelMass.Mass = childMassElem.attribute("Mass").toDouble();
			modelMass.Xc = childMassElem.attribute("Xc").toDouble();
			modelMass.Yc = childMassElem.attribute("Yc").toDouble();
			modelMass.Zc = childMassElem.attribute("Zc").toDouble();
			modelMass.Ixx = childMassElem.attribute("Ixx").toDouble();
			modelMass.Iyy = childMassElem.attribute("Iyy").toDouble();
			modelMass.Izz = childMassElem.attribute("Izz").toDouble();
			modelMass.Ixy = childMassElem.attribute("Ixy").toDouble();
			modelMass.Iyz = childMassElem.attribute("Iyz").toDouble();
			modelMass.Izx = childMassElem.attribute("Izx").toDouble();
			modelMass.M1 = childMassElem.attribute("M1").toDouble();
			modelMass.M2 = childMassElem.attribute("M2").toDouble();
			modelMass.M3 = childMassElem.attribute("M3").toDouble();
			modelMass.M1ox = childMassElem.attribute("M1ox").toDouble();
			modelMass.M1oy = childMassElem.attribute("M1oy").toDouble();
			modelMass.M1oz = childMassElem.attribute("M1oz").toDouble();
			modelMass.M2ox = childMassElem.attribute("M2ox").toDouble();
			modelMass.M2oy = childMassElem.attribute("M2oy").toDouble();
			modelMass.M2oz = childMassElem.attribute("M2oz").toDouble();
			modelMass.ix = childMassElem.attribute("ix").toDouble();
			modelMass.iy = childMassElem.attribute("iy").toDouble();
			modelMass.iz = childMassElem.attribute("iz").toDouble();
			modelMass.jx = childMassElem.attribute("jx").toDouble();
			modelMass.jy = childMassElem.attribute("jy").toDouble();
			modelMass.jz = childMassElem.attribute("jz").toDouble();
			childMassElem = childMassElem.nextSiblingElement();
			modelInstance.massProp.insert(modelMass.Name, modelMass);
		}



		//描述信息
		DescriptionParam modelDesp;

		QDomElement DespElem = p.firstChildElement("Description");
		modelDesp.name = getTextFromXml(DespElem, "Name");
		modelDesp.partInfoClass = getTextFromXml(DespElem, "partInfoClass");
		modelDesp.partInfoStage = getTextFromXml(DespElem, "partInfoStage");
		modelDesp.partInfoSource = getTextFromXml(DespElem, "partInfoSource");
		modelDesp.partInfoType = getTextFromXml(DespElem, "partInfoType");
		modelDesp.partInfoStruct = getTextFromXml(DespElem, "partInfoStruct");
		modelDesp.partInfoDescription = getTextFromXml(DespElem, "partInfoDescription");
		modelInstance.infoProp = modelDesp;
		//等效厚度
		double eqThickness;
		QDomElement EquivalentThicknessElem = p.firstChildElement("EquivalentThickness");
		eqThickness = getDoubleFromXml(p, "EquivalentThickness");
		modelInstance.equivalentThickness = eqThickness;
		instanceSets.append(modelInstance);
	}
	return true;
}

/**
 * @brief stp导出
 * @param
 * - stepPath 导出stp
 * @return
 * - true 导出成功
 * - false 导出失败
 */

bool ModelFunc::exportStep(const QString& stepPath)
{
	Interface_Static::SetIVal("write.step.assembly", 1);
	Interface_Static::SetCVal("write.step.schema", "AP214");
	QFileInfo fileInfo(stepPath);
	QString fileName = fileInfo.fileName();
	//XCAF文档生成装配树
	ModelManager modelManager = ModelManager();
	TDF_Label rootInstance = createHeadAssembly(fileName, &modelManager);
	//添加Part
	for (auto partDef : partDefs)
	{
		//创建PartDefinition
		partDef->shapeLabel = modelManager.createPartDefinition(*partDef);
		//创建Instances
		for (auto Instance : instanceSets)
		{
			if (Instance.def->name != partDef->name)
				continue;
			Instance.instanceLabel = modelManager.addInstance(rootInstance, Instance);
		}
	}
	modelManager.shapeTool()->UpdateAssemblies();
	//导出模型
	STEPCAFControl_Writer writer;
	writer.SetNameMode(true);
	writer.SetColorMode(true);
	writer.SetLayerMode(true);
	if (!writer.Transfer(modelManager.document(), STEPControl_AsIs))
	{
		std::cout << "Transfer failed" << std::endl;
		return false;
	}
	IFSelect_ReturnStatus stat = writer.Write(stepPath.toStdString().c_str());
	if (stat != IFSelect_RetDone)
	{
		std::cout << "STEP Write failed:" << stat << std::endl;
		return false;
	}
	return true;
}
/**
 * @brief 工具函数，递归装配体
 * @param
 * - label 根label
 * - tool shapetool管理类
 * - writer几何转stp控制器
 * - transferred转换后容器
 * @return
 * - true 成功
 * - false 失败
 */
void ModelFunc::transferRecursive(const TDF_Label& label, Handle(XCAFDoc_ShapeTool) tool, STEPCAFControl_Writer& writer, std::vector<TDF_Label>& transferred)
{
	// 避免重复传递同一个 Label
	for (const auto& l : transferred)
		if (l.IsEqual(label))
			return;

	// 获取 label 对应的几何
	TopoDS_Shape shape;
	if (tool->GetShape(label, shape))
	{
		if (!shape.IsNull() &&
			(shape.ShapeType() == TopAbs_SOLID || shape.ShapeType() == TopAbs_SHELL))
		{
			if (!writer.Transfer(label, STEPControl_ManifoldSolidBrep))
				std::cout << "STEP Transfer failed for label" << std::endl;

			transferred.push_back(label);
		}
	}

	// 获取组件（子装配 + 实例）
	TDF_LabelSequence children;
	tool->GetComponents(label, children);
	for (Standard_Integer i = 1; i <= children.Length(); ++i)
	{
		transferRecursive(children.Value(i), tool, writer, transferred);
	}
}
/**
 * @brief 工具函数，标签转路径字符串(目前导入未发现用途)
 * @param
 * - label 指定转换的label
 * @return QString 路径字符串
 */
QString ModelFunc::labelToPath(const TDF_Label& label)
{
	TCollection_AsciiString entry;
	TDF_Tool::Entry(label, entry);
	return QString(entry.ToCString());
}

/**
 * @brief 工具函数，导出xml
 * @param
 * - xmlPath 导出路径
 * @return
 * -true 成功
 * -false 失败
 */
bool ModelFunc::exportXml(const QString& xmlPath)
{
	QFileInfo fileinfo(xmlPath);
	QString name = fileinfo.baseName();
	QDomDocument doc("CADProject");
	QDomElement projectElem = doc.createElement("Project");
	projectElem.setAttribute("name", name);
	projectElem.setAttribute("version", "1.0");
	projectElem.setAttribute("type", "project");
	doc.appendChild(projectElem);
	writePartDefinitions(doc, projectElem, xmlPath);
	writeInstances(doc, projectElem);
	QFile file(xmlPath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
		return false;
	QTextStream out(&file);
	doc.save(out, 2);
	file.close();
	return true;
}

/**
 * @brief 工具函数，写入part信息
 * @param
 * - doc Qt文档对象
 * - projectElem 父元素
 * @return
 */
void ModelFunc::writePartDefinitions(QDomDocument& doc, QDomElement& projectElem, const QString& xmlPath)
{
	QDomElement partsElem = doc.createElement("Parts");
	//添加parts节点
	projectElem.appendChild(partsElem);

	for (const auto& def : partDefs)
	{
		if (!def)
			continue;

		QDomElement partElem = doc.createElement("Part");
		// Name
		QDomElement nameElem = doc.createElement("Name");
		nameElem.appendChild(doc.createTextNode(def->name));
		partElem.appendChild(nameElem);
		//type
		QDomElement typeElem = doc.createElement("Type");
		typeElem.appendChild(doc.createTextNode(QString::number(def->type)));
		partElem.appendChild(typeElem);
		//path
		QDomElement pathElem = doc.createElement("PartPath");
		pathElem.appendChild(doc.createTextNode(def->partPath));
		partElem.appendChild(pathElem);
		// BuilderParams
		if (def->builder)
		{
			QDomElement paramsElem = doc.createElement("BuilderParams");
			auto builderparams = def->builder->Params();
			for (const ParaInfo& it : builderparams)
			{
				QDomElement paramElem = doc.createElement("Param");
				paramElem.setAttribute("name", it.name);
				paramElem.setAttribute("value", it.value);
				paramElem.setAttribute("unit", it.unit);
				writePoints(paramElem, it.PointSet);
				paramsElem.appendChild(paramElem);
			}
			partElem.appendChild(paramsElem);
		}
		//StepRef
		if (!def->shapeLabel.IsNull())
		{
			QDomElement shapeRefElem = doc.createElement("ShapeRef");
			QDomElement labelPathElem = doc.createElement("LabelPath");
			labelPathElem.appendChild(doc.createTextNode(labelToPath(def->shapeLabel)));
			shapeRefElem.appendChild(labelPathElem);
			partElem.appendChild(shapeRefElem);
		}
		partsElem.appendChild(partElem);
	}
}

/**
 * @brief 工具函数，写入实例信息
 * @param
 * - doc Qt文档对象
 * - projectElem 父元素
 * @return
 */
void ModelFunc::writeInstances(QDomDocument& doc, QDomElement& projectElem)
{
	QDomElement instsElem = doc.createElement("Instances");
	projectElem.appendChild(instsElem);
	auto& instances = instanceSets;
	for (const auto& inst : instances)
	{
		if (!inst.def)
		{
			qWarning() << "model: " << inst.instanceId << " has no define";
			continue;
		}
		QDomElement instElem = doc.createElement("Instance");
		instElem.setAttribute("id", inst.instanceId);
		// assenblyPath
		QDomElement assenblyPath = doc.createElement("assenblyPath");
		//assenblyPath.appendChild(doc.createTextNode(labelToPath(inst.parentAssemblyLabel)));
		instElem.appendChild(assenblyPath);
		// DefRef
		QDomElement defRef = doc.createElement("DefRef");
		defRef.appendChild(doc.createTextNode(inst.def->name));
		instElem.appendChild(defRef);
		writePosition(doc, instElem, inst.position);
		writeVisual(doc, instElem, inst.visual);
		//GeomProperty
		QDomElement geomElem = doc.createElement("GeomProperty");
		geomElem.setAttribute("type", inst.geomProp.type);
		geomElem.setAttribute("V", inst.geomProp.V);
		geomElem.setAttribute("Area", inst.geomProp.Area);
		instElem.appendChild(geomElem);
		// ===== MassProperty =====
		{
			QDomElement massElems = doc.createElement("MassProperty");
			for (auto mass : inst.massProp)
			{
				QDomElement massElem = doc.createElement("MassElem");
				massElem.setAttribute("Name", mass.Name);
				massElem.setAttribute("State", mass.State);
				massElem.setAttribute("type", mass.type);
				massElem.setAttribute("Density", mass.Density);
				massElem.setAttribute("V", mass.V);
				massElem.setAttribute("Area", mass.Area);
				massElem.setAttribute("Mass", mass.Mass);

				massElem.setAttribute("Xc", mass.Xc);
				massElem.setAttribute("Yc", mass.Yc);
				massElem.setAttribute("Zc", mass.Zc);

				massElem.setAttribute("Ixx", mass.Ixx);
				massElem.setAttribute("Iyy", mass.Iyy);
				massElem.setAttribute("Izz", mass.Izz);
				massElem.setAttribute("Ixy", mass.Ixy);
				massElem.setAttribute("Iyz", mass.Iyz);
				massElem.setAttribute("Izx", mass.Izx);

				massElem.setAttribute("M1", mass.M1);
				massElem.setAttribute("M2", mass.M2);
				massElem.setAttribute("M3", mass.M3);

				massElem.setAttribute("M1ox", mass.M1ox);
				massElem.setAttribute("M1oy", mass.M1oy);
				massElem.setAttribute("M1oz", mass.M1oz);
				massElem.setAttribute("M2ox", mass.M2ox);
				massElem.setAttribute("M2oy", mass.M2oy);
				massElem.setAttribute("M2oz", mass.M2oz);

				massElem.setAttribute("ix", mass.ix);
				massElem.setAttribute("iy", mass.iy);
				massElem.setAttribute("iz", mass.iz);
				massElem.setAttribute("jx", mass.jx);
				massElem.setAttribute("jy", mass.jy);
				massElem.setAttribute("jz", mass.jz);
				massElems.appendChild(massElem);
			}
			instElem.appendChild(massElems);
		}
		// ===== DescriptionParam =====
		{
			QDomElement descriptionElem = doc.createElement("Description");
			QDomElement nameElem = doc.createElement("Name");
			nameElem.appendChild(doc.createTextNode(inst.infoProp.name));
			descriptionElem.appendChild(nameElem);
			QDomElement classElem = doc.createElement("partInfoClass");
			classElem.appendChild(doc.createTextNode(inst.infoProp.partInfoClass));
			descriptionElem.appendChild(classElem);
			QDomElement stageElem = doc.createElement("partInfoStage");
			stageElem.appendChild(doc.createTextNode(inst.infoProp.partInfoStage));
			descriptionElem.appendChild(stageElem);
			QDomElement sourceElem = doc.createElement("partInfoSource");
			sourceElem.appendChild(doc.createTextNode(inst.infoProp.partInfoSource));
			descriptionElem.appendChild(sourceElem);
			QDomElement typeElem = doc.createElement("partInfoType");
			typeElem.appendChild(doc.createTextNode(inst.infoProp.partInfoType));
			descriptionElem.appendChild(typeElem);
			QDomElement structElem = doc.createElement("partInfoStruct");
			structElem.appendChild(doc.createTextNode(inst.infoProp.partInfoStruct));
			descriptionElem.appendChild(structElem);
			QDomElement desElem = doc.createElement("partInfoDescription");
			desElem.appendChild(doc.createTextNode(inst.infoProp.partInfoDescription));
			descriptionElem.appendChild(desElem);
			instElem.appendChild(descriptionElem);

		}
		// ===== EquivalentThickness =====
		{
			QDomElement EquivalentThicknessElem = doc.createElement("EquivalentThickness");
			EquivalentThicknessElem.appendChild(doc.createTextNode(QString::number(inst.equivalentThickness)));
			instElem.appendChild(EquivalentThicknessElem);
		}
		// ===== Conflicts =====
		if (!inst.conflicts.empty())
		{
			QDomElement confsElem = doc.createElement("Conflicts");
			for (const auto& c : inst.conflicts)
			{
				QDomElement cElem = doc.createElement("Conflict");
				cElem.setAttribute("partfirst", c.partfirst);
				cElem.setAttribute("partsecond", c.partsecond);
				cElem.setAttribute("value", c.value);
				confsElem.appendChild(cElem);
			}
			instElem.appendChild(confsElem);
		}
		// ===== InstanceRef (XCAF) =====
		if (!inst.instanceLabel.IsNull())
		{
			QDomElement instRefElem = doc.createElement("InstanceRef");
			QDomElement pathElem = doc.createElement("LabelPath");
			pathElem.appendChild(
				doc.createTextNode(labelToPath(inst.instanceLabel))
			);
			instRefElem.appendChild(pathElem);
			instElem.appendChild(instRefElem);
		}
		instsElem.appendChild(instElem);
	}
}
/**
 * @brief 工具函数，写入点集
 * @param
 * - paramElem 要添加参数信息part元素
 * - pointSet 点集
 * @return
 */
void ModelFunc::writePoints(QDomElement& paramElem, const QVector<double>& pointSet)
{
	QStringList pointsList;
	for (const auto& point : pointSet)
	{
		pointsList << QString::number(point);
	}
	QString pointsStr = pointsList.join(' ');
	paramElem.setAttribute("points", pointsStr);
}

/**
 * @brief 工具函数，写入位姿信息
 * @param
 * - doc Qt文档对象
 * - instElem 要添加位姿信息的实例元素
 * - pos 位姿信息
 * @return
 */
void ModelFunc::writePosition(QDomDocument& doc, QDomElement& instElem, const modelPositionParams& pos)
{
	QDomElement posElem = doc.createElement("Position");

	auto add = [&](const QString& n, double v)
		{
			QDomElement e = doc.createElement(n);
			e.appendChild(doc.createTextNode(QString::number(v)));
			posElem.appendChild(e);
		};

	add("X", pos.Xo);
	add("Y", pos.Yo);
	add("Z", pos.Zo);
	add("Alpha", pos.Alpha);
	add("Beta", pos.Beta);
	add("Gamma", pos.Gamma);

	instElem.appendChild(posElem);
}

/**
 * @brief 工具函数，写入可视化信息
 * @param
 * - doc Qt文档对象
 * - instElem 要添加可视化信息的实例元素
 * - vis 可视化信息
 * @return
 */
void ModelFunc::writeVisual(QDomDocument& doc, QDomElement& instElem, const modelVisualParams& vis)
{
	QDomElement visElem = doc.createElement("Visual");

	QDomElement visible = doc.createElement("Visible");
	visible.appendChild(doc.createTextNode(vis.IsVisible ? "true" : "false"));
	visElem.appendChild(visible);

	QDomElement color = doc.createElement("Color");
	color.setAttribute("r", vis.R);
	color.setAttribute("g", vis.G);
	color.setAttribute("b", vis.B);
	visElem.appendChild(color);

	QDomElement op = doc.createElement("Opacity");
	op.appendChild(doc.createTextNode(QString::number(vis.Opacity)));
	visElem.appendChild(op);

	instElem.appendChild(visElem);
}

QString ModelFunc::getTextFromXml(const QDomElement& parent, const QString& tag, const QString& def)
{
	QDomElement elem = parent.firstChildElement(tag);
	return elem.isNull() ? def : elem.text().trimmed();
}

double ModelFunc::getDoubleFromXml(const QDomElement& parent, const QString& tag, double def)
{
	QString t = getTextFromXml(parent, tag);
	bool ok = false;
	double val = t.toDouble(&ok);
	return ok ? val : def;
}

int ModelFunc::getIntFromXml(const QDomElement& parent, const QString& tag, int def)
{
	QString t = getTextFromXml(parent, tag);
	bool ok = false;
	double val = t.toDouble(&ok);
	return ok ? val : def;
}

int ModelFunc::buildAssemblyStructure(const QString& assemblyName, ModelManager* modelManager)
{
	//XCAF文档生成装配树
	TDF_Label rootInstance = createHeadAssembly(assemblyName, modelManager);
	//添加Part
	if (partDefs.empty())
	{
		return -1;
	}
	if (instanceSets.empty())
	{
		return -2;
	}
	for (auto partDef : partDefs)
	{
		//创建PartDefinition
		partDef->shapeLabel = modelManager->createPartDefinition(*partDef);
		//创建Instances
		for (auto Instance : instanceSets)
		{
			if (Instance.def->name != partDef->name)
				continue;
			Instance.instanceLabel = modelManager->addInstance(rootInstance, Instance);
		}
	}
	modelManager->shapeTool()->UpdateAssemblies();
	return 0;
}

int ModelFunc::writeMeshFile(const QString& mshPath, std::vector<MeshPart> Parts)
{
	std::ofstream out(mshPath.toStdString().c_str(), std::ios::binary);
	if (!out.is_open())
	{
		qWarning() << "open mesh file failed";
		return -1;
	}
	out << "$..~~~~~~OCCT7.7.0&GMSH4.15~~~~~\n";
	out << "$..~~~~~~只能输出面网格（三节点三角形和四节点四边形）~~~~~\n";
	out << "$..\n";
	out << "$..\n";
	out << "$..         NODES\n";
	out << "$..\n";
	out << "$..CAA\n";
	//输出节点
	for (const auto& part : Parts)
	{
		for (const auto& node : part.nodes)
		{
			out << std::left << std::setw(8) << "GRID*"
				<< std::right << std::setw(16) << node.id
				<< std::setw(16) << ""
				<< std::setw(16) << std::fixed << std::setprecision(9) << node.x
				<< std::setw(16) << node.y
				<< std::setw(8) << node.id
				<< "\n";
			out << std::left << "*" << std::right << std::setw(7) << node.id << std::setw(16) << node.z << "\n";
		}
	}
	out << "$..\n";
	out << "$..        ELEMENTS\n";
	out << "$..\n";
	size_t elemId = 1;
	for (const auto& part : Parts)
	{
		for (const auto& face : part.faces)
		{
			out << std::left << std::setw(8) << "CTRIA3"
				<< std::right
				<< std::setw(8) << elemId++
				<< std::setw(8) << part.id
				<< std::setw(8) << face.n1
				<< std::setw(8) << face.n2
				<< std::setw(8) << face.n3
				<< "\n";
		}
	}
	out << "$..\n";
	out << "$..        INFORMATION\n";
	out << "$..\n";
	for (const auto& part : Parts)
	{
		out << std::left << std::setw(8) << "PART" << std::right << std::setw(8) << part.id << std::setw(16) << part.partName;
		if (0 < part.partType && part.partType < 0x100)
			out << std::setw(16) << "头部" << "\n";
		else if (0x100 < part.partType && part.partType < 0x200)
			out << std::setw(16) << "身部" << "\n";
		else if (0x200 < part.partType && part.partType < 0x300)
			out << std::setw(16) << "升力面" << "\n";
		else
			out << std::setw(16) << "附着物" << "\n";
	}
	out.close();
	return 0;
}

//生成网格时设置气动网格交叠
void ModelFunc::setOverLapForAero(double value,bool isSolid)
{
	//进行模型重构
	for (auto& instanceForMesh : instanceSets)
	{
		if (!instanceForMesh.def)
			continue;
		if (instanceForMesh.def->shape.isEmpty())
			continue;
		instanceForMesh.def->builder->setSolid(isSolid);
		instanceForMesh.def->builder->setAeroMeshAllowance(value);
		instanceForMesh.def->builder->Build();
		instanceForMesh.def->shape = instanceForMesh.def->builder->Shape();
	}
}
